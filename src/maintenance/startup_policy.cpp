#include "startup_facts.hpp"
#include "platform/paths.hpp"
#include <QRegularExpression>

namespace winpointer
{
bool supportedKWinVersion(const QString& version)
{
	return QRegularExpression("^6\\.(7|8)\\.\\d+$").match(version).hasMatch();
}

QJsonObject StartupResult::toJson() const
{
	const char* name = "blocked";
	switch (state)
	{
	case StartupState::Blocked:
		break;
	case StartupState::NotInstalled:
		name = "not-installed";
		break;
	case StartupState::Unsupported:
		name = "unsupported";
		break;
	case StartupState::RepairRequired:
		name = "repair-required";
		break;
	case StartupState::PendingLogin:
		name = "pending-login";
		break;
	case StartupState::PendingKWin:
		name = "pending-kwin";
		break;
	case StartupState::Ready:
		name = "ready";
		break;
	}
	QJsonObject result{{"startup_state", name},
	    {"startup_compatible", compatible},
	    {"repair_required", repairRequired},
	    {"relogin_required", reloginRequired},
	    {"module_file_present", modulePresent},
	    {"module_file_valid", moduleValid},
	    {"error", error}};
	if (!installedBuild.isEmpty())
		result["installed_build"] = installedBuild;
	if (installedVersion)
		result["installed_kwin_version"] = *installedVersion;
	if (kwinOwner)
		result["kwin_owner"] = *kwinOwner;
	return result;
}

StartupResult evaluateStartup(const StartupFacts& f)
{
	StartupResult result;
	result.modulePresent = f.modulePresent;
	const auto stop = [&](StartupState state, const QString& error, bool repair = false)
	{
		result.state = state;
		result.error = error;
		result.repairRequired = repair;
		return result;
	};
	if (!f.modulePresent && !f.recordPresent)
		return stop(StartupState::NotInstalled, "Plasma WinPointer 未安装。");
	if (!f.modulePresent || !f.recordPresent)
		return stop(StartupState::Blocked, "系统模块或兼容清单缺失，请重新安装 plasma-winpointer .deb。");
	if (!f.systemTrusted)
		return stop(StartupState::Blocked, "系统模块或兼容清单的所有权、权限无效。");
	const auto& record = f.record;
	const auto expectedDigest = record["module_sha256"].toString();
	const bool hex64 = QRegularExpression("^[a-f0-9]{64}$").match(expectedDigest).hasMatch();
	if (!f.recordError.isEmpty() || record["schema"].toInt() != 1 || !hex64 ||
	    record["module_build_id"].toString().isEmpty() ||
	    record["kwin_iid"].toString() != "org.kde.kwin.PluginFactoryInterface" + record["kwin_version"].toString())
		return stop(StartupState::Blocked, "系统兼容清单无效，请重新编译并安装 plasma-winpointer .deb。");
	result.installedBuild = record;
	result.moduleValid = f.moduleDigest.size() == 64 && f.moduleDigest == expectedDigest;
	if (!result.moduleValid)
		return stop(StartupState::Blocked, "系统模块校验失败，已阻止加载。");
	if (f.directAutostart)
		return stop(StartupState::Blocked, "kwinrc 中仍开启了直接自启，请移除该项以通过安全启动校验加载。");
	if (!f.serviceConfigured)
		return stop(StartupState::Blocked, "会话检查服务未配置或未启用。");
	result.installedVersion = f.version;
	if (f.version.isEmpty())
		return stop(StartupState::Blocked, "无法通过 dpkg 确认已安装的 KWin 版本（或 kwin-wayland 与 libkwin6 版本不一致）。");
	if (!supportedKWinVersion(f.version))
		return stop(StartupState::Unsupported,
		    "KWin " + f.version + " 尚未适配；支持系列为 6.7、6.8，需要代码审查；重新编译不能解决。",
		    true);
	const bool pkgMatch = record["kwin_package_version"].toString().isEmpty() ||
	                      f.packageVersion == record["kwin_package_version"].toString();
	if (record["kwin_library"].toString() != f.libraryPath ||
	    record["kwin_executable"].toString() != kwinExecutablePath() ||
	    f.version != record["kwin_version"].toString() || !pkgMatch ||
	    f.libraryDigest != record["kwin_sha256"].toString() ||
	    f.executableDigest != record["executable_sha256"].toString())
		return stop(StartupState::RepairRequired,
		    "KWin 已更新，请重新编译并安装 plasma-winpointer .deb；当前已加载模块可继续使用。",
		    true);
	result.compatible = true;
	result.kwinOwner = f.kwinOwner;
	if (f.kwinOwner.isEmpty())
		return stop(StartupState::PendingKWin, "等待 Plasma Wayland 会话。");
	if (!f.runningVersion.isEmpty() && f.runningVersion != f.version)
	{
		result.reloginRequired = true;
		return stop(StartupState::PendingLogin, "运行中的 KWin 版本与磁盘不同，请重新登录。");
	}
	return stop(StartupState::Ready, {});
}
} // namespace winpointer
