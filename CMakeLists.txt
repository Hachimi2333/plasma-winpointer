cmake_minimum_required(VERSION 3.25)
project(
  plasma-winpointer
  VERSION 1.0.0
  LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(GNUInstallDirs)
include(CTest)

option(PW_BUILD_DESKTOP "Build KWin plugin, CLI, Kirigami GUI, and diagnostic probes" ON)

add_compile_options(-Wall -Wextra -Wpedantic)

# 1. Pure C++23 frozen Windows 11 pointer engine (no Qt/KWin dependency)
add_library(pw_engine STATIC src/core/pointer_engine.cpp)
target_include_directories(pw_engine PUBLIC src)

if(NOT PW_BUILD_DESKTOP)
  if(BUILD_TESTING)
    add_subdirectory(tests)
  endif()
  return()
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_package(Qt6 REQUIRED COMPONENTS Core DBus Gui Widgets Qml Quick QuickControls2)
find_package(KWin 6.7 REQUIRED)
if(KWin_VERSION VERSION_GREATER_EQUAL 6.9)
  message(FATAL_ERROR "KWin 6.9 or newer needs an adapter review. Supported series: 6.7, 6.8.")
endif()
find_package(KF6Config REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBINPUT REQUIRED IMPORTED_TARGET libinput)
pkg_check_modules(UDEV REQUIRED IMPORTED_TARGET libudev)

foreach(_prop IMPORTED_LOCATION_NONE IMPORTED_LOCATION_RELEASE IMPORTED_LOCATION_RELWITHDEBINFO IMPORTED_LOCATION)
  get_target_property(PW_KWIN_LIBRARY KWin::kwin ${_prop})
  if(PW_KWIN_LIBRARY)
    break()
  endif()
endforeach()
if(NOT PW_KWIN_LIBRARY)
  message(FATAL_ERROR "Unable to locate libkwin library from KWin::kwin target")
endif()
file(REAL_PATH "${PW_KWIN_LIBRARY}" PW_KWIN_LIBRARY)
file(SHA256 "${PW_KWIN_LIBRARY}" PW_KWIN_SHA256)

set(PW_KWIN_EXECUTABLE /usr/bin/kwin_wayland)
file(SHA256 "${PW_KWIN_EXECUTABLE}" PW_EXECUTABLE_SHA256)

execute_process(
  COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/gen_compat.py" kwin-pkg-version
  OUTPUT_VARIABLE PW_KWIN_PACKAGE_VERSION
  OUTPUT_STRIP_TRAILING_WHITESPACE
  COMMAND_ERROR_IS_FATAL ANY)

foreach(PW_IMAGE KWIN EXECUTABLE)
  if(PW_IMAGE STREQUAL "KWIN")
    set(PW_IMAGE_PATH "${PW_KWIN_LIBRARY}")
  else()
    set(PW_IMAGE_PATH "${PW_KWIN_EXECUTABLE}")
  endif()
  execute_process(
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/gen_compat.py" elf-id "${PW_IMAGE_PATH}"
    OUTPUT_VARIABLE PW_${PW_IMAGE}_BUILD_ID
    OUTPUT_STRIP_TRAILING_WHITESPACE
    COMMAND_ERROR_IS_FATAL ANY)
endforeach()

configure_file(src/platform/build_info.hpp.in generated/build_info.hpp @ONLY)

# 2. Platform, config, runtime metadata, and input capture layers
add_library(pw_platform STATIC
  src/platform/paths.cpp
  src/platform/json_io.cpp
  src/platform/runtime_identity.cpp)
target_include_directories(pw_platform PUBLIC src)
target_link_libraries(pw_platform PUBLIC Qt6::Core ${CMAKE_DL_LIBS})

add_library(pw_config STATIC
  src/config/config.cpp
  src/config/repository.cpp)
target_link_libraries(pw_config PUBLIC pw_engine pw_platform)

add_library(pw_runtime_info STATIC src/platform/build_metadata.cpp)
target_include_directories(pw_runtime_info PUBLIC "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_link_libraries(pw_runtime_info PUBLIC pw_platform)

add_library(pw_input_validation STATIC src/input/validation.cpp)
target_link_libraries(pw_input_validation PUBLIC pw_engine)

set(PW_CAPTURE_SOURCES src/input/capture.cpp src/input/import_hooks.cpp)
add_library(pw_capture STATIC ${PW_CAPTURE_SOURCES})
target_include_directories(pw_capture PUBLIC src)
target_link_libraries(pw_capture PUBLIC Qt6::Core PkgConfig::LIBINPUT ${CMAKE_DL_LIBS})

# 3. Native KWin plugin module
set(PW_KWIN_SOURCES
  src/kwin/plugin_control.hpp
  src/kwin/plugin.cpp
  src/kwin/runtime.cpp
  src/kwin/input_session.cpp
  src/kwin/input_batch.cpp
  src/kwin/motion_replay.cpp
  src/kwin/devices.cpp
  src/kwin/diagnostics.cpp)

function(pw_kwin_target target capture stage)
  add_library(${target} MODULE ${PW_KWIN_SOURCES} ${ARGN})
  target_link_libraries(
    ${target}
    PRIVATE pw_config
            pw_runtime_info
            pw_input_validation
            ${capture}
            KWin::kwin
            Qt6::DBus
            PkgConfig::UDEV)
  set_target_properties(
    ${target}
    PROPERTIES PREFIX ""
               OUTPUT_NAME plasma_winpointer_kwin
               LIBRARY_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/${stage}/qt6/plugins/kwin/plugins")
endfunction()

pw_kwin_target(plasma_winpointer_kwin pw_capture stage)

# Generate Ubuntu compatibility.json matching the freshly built production KWin module
set(PW_COMPAT_JSON "${CMAKE_CURRENT_BINARY_DIR}/generated/compatibility.json")
add_custom_command(
  OUTPUT "${PW_COMPAT_JSON}"
  COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/gen_compat.py" compat-json
          "${PW_COMPAT_JSON}"
          "${KWin_VERSION}"
          "${PW_KWIN_PACKAGE_VERSION}"
          "${PW_KWIN_LIBRARY}"
          "${PW_KWIN_EXECUTABLE}"
          "$<TARGET_FILE:plasma_winpointer_kwin>"
  DEPENDS plasma_winpointer_kwin "${CMAKE_CURRENT_SOURCE_DIR}/scripts/gen_compat.py"
  COMMENT "Generating Ubuntu KWin compatibility manifest")
add_custom_target(plasma_winpointer_compat ALL DEPENDS "${PW_COMPAT_JSON}")

# 4. Ubuntu/dpkg startup gating, session watcher, and D-Bus control client
set(PW_MAINTENANCE_SOURCES
  src/maintenance/context.cpp
  src/maintenance/installation.cpp
  src/maintenance/startup.cpp
  src/maintenance/startup_facts.cpp
  src/maintenance/startup_policy.cpp
  src/maintenance/session_watch.cpp
  src/maintenance/watch_paths.cpp)
add_library(pw_maintenance STATIC ${PW_MAINTENANCE_SOURCES})
target_link_libraries(pw_maintenance PUBLIC pw_platform Qt6::DBus KF6::ConfigCore)

set(PW_CONTROL_SOURCES
  src/control/client.cpp
  src/control/transport.cpp
  src/control/status.cpp)
add_library(pw_control STATIC ${PW_CONTROL_SOURCES})
target_link_libraries(pw_control PUBLIC pw_config pw_maintenance)

# 5. Lightweight CLI (no Qt Gui/Quick/QML/Widgets dependency)
set(PW_CLI_SOURCES src/cli/main.cpp)
add_executable(plasma-winpointer-ctl ${PW_CLI_SOURCES})
target_link_libraries(plasma-winpointer-ctl PRIVATE pw_control pw_runtime_info)

# 6. Kirigami QML desktop control panel (no KWin private dependency)
add_library(pw_gui STATIC
  src/gui/draft.cpp
  src/gui/controller.cpp
  src/gui/worker.cpp
  src/gui/device_model.cpp
  src/gui/qml.qrc)
target_include_directories(pw_gui PUBLIC src/gui)
target_link_libraries(pw_gui PUBLIC pw_control Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2)

add_executable(plasma-winpointer src/gui/main.cpp)
target_link_libraries(plasma-winpointer PRIVATE pw_gui Qt6::Widgets)

# 7. Native Wayland & XWayland raw input diagnostic probes
pkg_check_modules(WAYLAND_CLIENT REQUIRED IMPORTED_TARGET wayland-client)
pkg_check_modules(XINPUT REQUIRED IMPORTED_TARGET xi x11)
find_program(WAYLAND_SCANNER wayland-scanner REQUIRED)
pkg_get_variable(WAYLAND_PROTOCOLS_DIR wayland-protocols pkgdatadir)

foreach(PROTOCOL xdg-shell relative-pointer)
  if(PROTOCOL STREQUAL "xdg-shell")
    set(XML "${WAYLAND_PROTOCOLS_DIR}/stable/xdg-shell/xdg-shell.xml")
  else()
    set(XML "${WAYLAND_PROTOCOLS_DIR}/unstable/relative-pointer/relative-pointer-unstable-v1.xml")
  endif()
  add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/${PROTOCOL}-client-protocol.h"
    COMMAND "${WAYLAND_SCANNER}" client-header "${XML}"
            "${CMAKE_CURRENT_BINARY_DIR}/generated/${PROTOCOL}-client-protocol.h"
    DEPENDS "${XML}")
  add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/${PROTOCOL}-protocol.c"
    COMMAND "${WAYLAND_SCANNER}" private-code "${XML}"
            "${CMAKE_CURRENT_BINARY_DIR}/generated/${PROTOCOL}-protocol.c"
    DEPENDS "${XML}")
endforeach()

add_executable(plasma-winpointer-raw-wayland
  src/probes/raw_wayland.c
  "${CMAKE_CURRENT_BINARY_DIR}/generated/xdg-shell-client-protocol.h"
  "${CMAKE_CURRENT_BINARY_DIR}/generated/xdg-shell-protocol.c"
  "${CMAKE_CURRENT_BINARY_DIR}/generated/relative-pointer-client-protocol.h"
  "${CMAKE_CURRENT_BINARY_DIR}/generated/relative-pointer-protocol.c")
target_include_directories(plasma-winpointer-raw-wayland PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_link_libraries(plasma-winpointer-raw-wayland PRIVATE PkgConfig::WAYLAND_CLIENT)

add_executable(plasma-winpointer-raw-x11 src/probes/raw_x11.cpp)
target_link_libraries(plasma-winpointer-raw-x11 PRIVATE PkgConfig::XINPUT)

# 8. Automated tests
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()

# 9. Systemd user service & desktop entry generation
configure_file(
  packaging/systemd/plasma-winpointer-session.service.in
  "${CMAKE_CURRENT_BINARY_DIR}/generated/plasma-winpointer-session.service"
  @ONLY)
configure_file(
  packaging/desktop/top.hachimi2333.plasmawinpointer.desktop.in
  "${CMAKE_CURRENT_BINARY_DIR}/generated/top.hachimi2333.plasmawinpointer.desktop"
  @ONLY)

# 10. FHS install rules (Debian/Ubuntu multiarch layout)
install(TARGETS plasma-winpointer plasma-winpointer-ctl
  RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(TARGETS plasma-winpointer-raw-wayland plasma-winpointer-raw-x11
  RUNTIME DESTINATION "${CMAKE_INSTALL_LIBDIR}/plasma-winpointer")
install(TARGETS plasma_winpointer_kwin
  LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}/qt6/plugins/kwin/plugins")
install(FILES "${PW_COMPAT_JSON}"
  DESTINATION "${CMAKE_INSTALL_DATADIR}/plasma-winpointer")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/generated/plasma-winpointer-session.service"
  DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/systemd/user")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/generated/top.hachimi2333.plasmawinpointer.desktop"
  DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
install(FILES packaging/icons/plasma-winpointer.svg
  DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps")
install(FILES packaging/deb/copyright LICENSE THIRD_PARTY_LICENSES.md LICENSES/BSD-3-Clause-windows-pointer-linux.txt
  DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/plasma-winpointer")

# 11. CPack Debian (.deb) packaging
foreach(_script postinst prerm postrm)
  configure_file(
    "packaging/deb/${_script}"
    "${CMAKE_CURRENT_BINARY_DIR}/deb-control/${_script}"
    COPYONLY)
  file(CHMOD "${CMAKE_CURRENT_BINARY_DIR}/deb-control/${_script}"
    PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
endforeach()

execute_process(
  COMMAND dpkg --print-architecture
  OUTPUT_VARIABLE DEB_ARCH
  OUTPUT_STRIP_TRAILING_WHITESPACE
  ERROR_QUIET)
if(NOT DEB_ARCH)
  set(DEB_ARCH "amd64")
endif()

set(CPACK_GENERATOR "DEB")
set(CPACK_STRIP_FILES OFF)
set(CPACK_PACKAGE_NAME "plasma-winpointer")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_CONTACT "hachimi2333 <admin@hachimi2333.top>")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://hachimi2333.top")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Windows 11 pointer ballistics for KDE Plasma Wayland with preserved raw input")
set(CPACK_PACKAGE_DESCRIPTION "Plasma WinPointer brings the Windows 11 Q16.16 pointer ballistics engine from windows-pointer-linux to KDE Plasma 6 Wayland as a native KWin module that preserves unaccelerated raw input for games, paired with a Kirigami desktop control panel and lightweight CLI.")

set(CPACK_SET_DESTDIR OFF)
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "${DEB_ARCH}")
set(CPACK_DEBIAN_FILE_NAME "DEB-DEFAULT")
set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_GENERATE_SHLIBS OFF)
set(CPACK_DEBIAN_PACKAGE_DEPENDS
  "kwin-wayland, libkwin6, qml6-module-org-kde-kirigami, qml6-module-org-kde-desktop, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, qml6-module-qtquick-dialogs")
set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA
  "${CMAKE_CURRENT_BINARY_DIR}/deb-control/postinst;${CMAKE_CURRENT_BINARY_DIR}/deb-control/prerm;${CMAKE_CURRENT_BINARY_DIR}/deb-control/postrm")

include(CPack)
