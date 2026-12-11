set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
find_package(GTest REQUIRED)
include(GoogleTest)

add_test(NAME frozen_engine COMMAND ${CMAKE_COMMAND} -DPW_SOURCE_DIR=${PROJECT_SOURCE_DIR} -P
                                    ${PROJECT_SOURCE_DIR}/cmake/VerifyFrozen.cmake)
set_tests_properties(frozen_engine PROPERTIES LABELS "contract;unit" TIMEOUT 10)

add_executable(pw_engine_test
  engine/engine_test.cpp
  engine/model_test.cpp
  engine/scenario_test.cpp
  engine/state_test.cpp)
target_link_libraries(pw_engine_test PRIVATE pw_engine GTest::gtest_main)
set_target_properties(pw_engine_test PROPERTIES AUTOMOC OFF)
gtest_discover_tests(
  pw_engine_test
  PROPERTIES LABELS unit
  TIMEOUT 20)

if(NOT PW_BUILD_DESKTOP)
  return()
endif()

find_package(Qt6 REQUIRED COMPONENTS Test)

add_executable(pw_core_test unit/adapter_test.cpp)
target_link_libraries(pw_core_test PRIVATE pw_engine pw_platform pw_input_validation pw_config pw_runtime_info GTest::gtest_main)
gtest_discover_tests(
  pw_core_test
  PROPERTIES LABELS unit
  TIMEOUT 20)

add_executable(pw_config_test unit/config_test.cpp)
target_link_libraries(pw_config_test PRIVATE pw_config GTest::gtest_main)
gtest_discover_tests(
  pw_config_test
  PROPERTIES LABELS unit
  TIMEOUT 20)

add_executable(pw_draft_test unit/draft_test.cpp ${PROJECT_SOURCE_DIR}/src/gui/draft.cpp)
target_link_libraries(pw_draft_test PRIVATE pw_config GTest::gtest_main)
gtest_discover_tests(
  pw_draft_test
  PROPERTIES LABELS unit
  TIMEOUT 20)

add_executable(pw_startup_test unit/startup_test.cpp)
target_link_libraries(pw_startup_test PRIVATE pw_control GTest::gtest_main)
gtest_discover_tests(
  pw_startup_test
  PROPERTIES LABELS unit
  TIMEOUT 20)

add_library(pw_fake_libinput SHARED support/fake_libinput.cpp)
add_library(pw_fake_consumer SHARED support/fake_consumer.cpp)
target_link_libraries(pw_fake_consumer PRIVATE pw_fake_libinput)
target_link_options(pw_fake_consumer PRIVATE -Wl,-z,relro,-z,now)

add_executable(pw_capture_test integration/capture_test.cpp)
target_include_directories(pw_capture_test PRIVATE ${PROJECT_SOURCE_DIR}/src ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(pw_capture_test PRIVATE pw_capture pw_fake_consumer pw_fake_libinput GTest::gtest_main)
gtest_discover_tests(
  pw_capture_test
  PROPERTIES LABELS integration
  TIMEOUT 20)

add_executable(pw_gui_test integration/gui_test.cpp)
target_link_libraries(pw_gui_test PRIVATE pw_gui Qt6::Widgets Qt6::Test)
add_test(NAME gui_kirigami
         COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/support/qt_runner.py
                 ${PROJECT_BINARY_DIR} $<TARGET_FILE:pw_gui_test>)
set_tests_properties(gui_kirigami PROPERTIES LABELS integration TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

foreach(source_list PW_CAPTURE_SOURCES PW_KWIN_SOURCES)
  list(TRANSFORM ${source_list} PREPEND "${PROJECT_SOURCE_DIR}/")
endforeach()

add_library(pw_capture_test_support STATIC ${PW_CAPTURE_SOURCES})
target_include_directories(pw_capture_test_support PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_compile_definitions(pw_capture_test_support PUBLIC PW_TESTING)
target_link_libraries(pw_capture_test_support PUBLIC Qt6::Core PkgConfig::LIBINPUT ${CMAKE_DL_LIBS})

pw_kwin_target(plasma_winpointer_kwin_test pw_capture_test_support teststage support/kwin_test_support.cpp)
target_include_directories(plasma_winpointer_kwin_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

pw_kwin_target(plasma_winpointer_kwin_mismatch pw_capture mismatchstage)
target_compile_definitions(plasma_winpointer_kwin_mismatch PRIVATE PW_TEST_RUNTIME_MISMATCH)

add_test(NAME nested_kwin
         COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/system/nested_test.py" "${PROJECT_BINARY_DIR}")
set_tests_properties(nested_kwin PROPERTIES LABELS integration TIMEOUT 60
                     ENVIRONMENT "PYTHONPATH=${CMAKE_CURRENT_SOURCE_DIR}/support")

add_test(NAME artifact_boundaries
         COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/unit/artifact_test.py" "${PROJECT_BINARY_DIR}")
set_tests_properties(artifact_boundaries PROPERTIES LABELS contract TIMEOUT 20)
