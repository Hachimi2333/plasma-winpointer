#include "paths.hpp"
#include <QDir>
#include <QStandardPaths>

namespace winpointer
{
QString configRoot()
{
	return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/plasma-winpointer";
}

QString stateRoot()
{
	auto base = qEnvironmentVariable("XDG_STATE_HOME");
	if (base.isEmpty())
		base = QDir::homePath() + "/.local/state";
	return base + "/plasma-winpointer";
}

QString configPath()
{
	return configRoot() + "/config.json";
}

QString kwinConfigPath()
{
	return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/kwinrc";
}

QString pluginPath()
{
	return "/usr/lib/x86_64-linux-gnu/qt6/plugins/kwin/plugins/plasma_winpointer_kwin.so";
}

QString systemDataRoot()
{
	return "/usr/share/plasma-winpointer";
}

QString compatibilityPath()
{
	return systemDataRoot() + "/compatibility.json";
}

QString sessionUnitPath()
{
	return "/usr/lib/systemd/user/plasma-winpointer-session.service";
}

QString probesDir()
{
	return "/usr/lib/x86_64-linux-gnu/plasma-winpointer";
}

QString kwinLibraryLinkPath()
{
	return "/usr/lib/x86_64-linux-gnu/libkwin.so.6";
}

QString kwinExecutablePath()
{
	return "/usr/bin/kwin_wayland";
}
} // namespace winpointer
