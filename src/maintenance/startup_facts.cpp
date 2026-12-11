#include "startup_facts.hpp"
#include "context.hpp"
#include "control/protocol.hpp"
#include "installation.hpp"
#include "platform/json_io.hpp"
#include "platform/paths.hpp"
#include <KConfig>
#include <KConfigGroup>
#include <QDBusInterface>
#include <QDBusReply>
#include <QFileInfo>
#include <QRegularExpression>

namespace winpointer
{
StartupFacts collectStartupFacts()
{
	using namespace maintenance;
	StartupFacts facts;
	const auto pluginFile = installedPluginPath();
	const auto recordPath = installedCompatibilityPath();
	facts.modulePresent = QFileInfo::exists(pluginFile);
	facts.recordPresent = QFileInfo::exists(recordPath);
	if (!facts.modulePresent || !facts.recordPresent)
		return facts;
	if (!testing())
	{
		for (const auto& info : {QFileInfo(recordPath), QFileInfo(pluginFile), QFileInfo(installedSystemDataRoot())})
		{
			if (!info.exists() || info.isSymLink() || info.ownerId() != 0 ||
			    (info.permissions() & (QFileDevice::WriteGroup | QFileDevice::WriteOther)))
				facts.systemTrusted = false;
		}
	}
	if (!facts.systemTrusted)
		return facts;
	facts.record = readJson(recordPath, &facts.recordError);
	if (evaluateStartup(facts).installedBuild.isEmpty())
		return facts;
	facts.moduleDigest = digest(pluginFile);
	facts.directAutostart =
	    KConfig(kwinConfigPath(), KConfig::SimpleConfig).group("Plugins").readEntry(kwinPluginConfigKey, false);
	facts.serviceConfigured = sessionServiceConfigured();
	if (evaluateStartup(facts).installedVersion == std::nullopt)
		return facts;
	installedKWinPackageVersions(&facts.version, &facts.packageVersion);
	facts.libraryPath = QFileInfo(kwinLibraryLinkPath()).canonicalFilePath();
	if (!supportedKWinVersion(facts.version))
		return facts;
	facts.libraryDigest = digest(facts.libraryPath);
	facts.executableDigest = digest(kwinExecutablePath());
	if (!evaluateStartup(facts).compatible)
		return facts;
	facts.kwinOwner = owner();
	if (facts.kwinOwner.isEmpty())
		return facts;
	QDBusInterface kwin(facts.kwinOwner, "/KWin", "org.kde.KWin");
	kwin.setTimeout(3000);
	const QDBusReply<QString> info = kwin.call("supportInformation");
	const auto match = QRegularExpression("KWin version: ([^\\n]+)").match(info.isValid() ? info.value() : QString());
	if (match.hasMatch())
		facts.runningVersion = match.captured(1).trimmed();
	return facts;
}
} // namespace winpointer
