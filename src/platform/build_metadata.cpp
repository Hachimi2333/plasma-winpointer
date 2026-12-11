#include "build_metadata.hpp"
#include "build_info.hpp"
#include "input/report.hpp"
#include "runtime_identity.hpp"

namespace winpointer
{
QJsonObject buildInfo()
{
	return {{"version", PW_VERSION},
	    {"kwin_version", PW_KWIN_VERSION},
	    {"kwin_package_version", PW_KWIN_PACKAGE_VERSION},
	    {"image_build_id", imageBuildId(reinterpret_cast<const void*>(&buildInfo))},
	    {"kwin_library", PW_KWIN_LIBRARY},
	    {"kwin_sha256", PW_KWIN_SHA256},
	    {"kwin_executable", PW_KWIN_EXECUTABLE},
	    {"executable_sha256", PW_EXECUTABLE_SHA256},
	    {"kwin_build_id", PW_KWIN_BUILD_ID},
	    {"executable_build_id", PW_EXECUTABLE_BUILD_ID},
	    {"kwin_iid", "org.kde.kwin.PluginFactoryInterface" PW_KWIN_VERSION},
	    {"engine", "windows-pointer-linux 1.0.0 (BSD-3-Clause)"},
	    {"dpi_policy", "wayland-logical-96"},
	    {"capture_abi", 1},
	    {"report_capacity", static_cast<int>(PW_REPORT_CAPACITY)}};
}
} // namespace winpointer
