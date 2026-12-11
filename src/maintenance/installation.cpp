#include "installation.hpp"
#include "context.hpp"
#include "platform/paths.hpp"
#include <QCryptographicHash>
#include <QFileInfo>
#include <QStandardPaths>
#include <unistd.h>

namespace winpointer
{
using namespace maintenance;

QString installedSystemDataRoot()
{
	const auto root = qEnvironmentVariable("PLASMA_WINPOINTER_TEST_SYSTEM_ROOT");
	return testing() && !root.isEmpty() ? root + "/share" : systemDataRoot();
}

QString installedPluginPath()
{
	const auto root = qEnvironmentVariable("PLASMA_WINPOINTER_TEST_SYSTEM_ROOT");
	return testing() && !root.isEmpty() ? root + "/plugins/plasma_winpointer_kwin.so" : pluginPath();
}

QString installedCompatibilityPath()
{
	return installedSystemDataRoot() + "/compatibility.json";
}

bool sessionServiceConfigured()
{
	const auto root = qEnvironmentVariable("PLASMA_WINPOINTER_TEST_SYSTEM_ROOT");
	if (testing() && !root.isEmpty())
	{
		return QFileInfo::exists(root + "/systemd/user/plasma-winpointer-session.service");
	}
	if (!QFileInfo::exists(sessionUnitPath()))
		return false;
	const QString globalLink = "/etc/systemd/user/plasma-workspace.target.wants/plasma-winpointer-session.service";
	const QString userLink = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) +
	                         "/systemd/user/plasma-workspace.target.wants/plasma-winpointer-session.service";
	return QFileInfo(globalLink).isSymLink() || QFileInfo(userLink).isSymLink();
}

QString maintenanceLockPath()
{
	return "/tmp/plasma-winpointer-" + QString::number(getuid()) + "-" +
	       QString::fromLatin1(QCryptographicHash::hash(stateRoot().toUtf8(), QCryptographicHash::Sha256).toHex()) +
	       ".lock";
}
} // namespace winpointer
