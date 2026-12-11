#include "context.hpp"
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>

namespace winpointer::maintenance
{
bool testing()
{
#ifdef PW_TESTING
	return qEnvironmentVariable("PLASMA_WINPOINTER_ISOLATED_TEST") == "1";
#else
	return false;
#endif
}

QString readText(const QString& path)
{
	QFile f(path);
	return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()).trimmed() : QString();
}

QString owner()
{
	auto* interface = QDBusConnection::sessionBus().interface();
	if (!interface)
		return {};
	const auto reply = interface->serviceOwner("org.kde.KWin");
	return reply.isValid() ? reply.value() : QString();
}

QString parseDebianUpstreamVersion(const QString& debVersion)
{
	QString v = debVersion.trimmed();
	const auto colon = v.indexOf(':');
	if (colon >= 0)
		v = v.mid(colon + 1);
	const auto dash = v.lastIndexOf('-');
	if (dash >= 0)
		v = v.left(dash);
	return v;
}

bool installedKWinPackageVersions(QString* upstreamVersion, QString* packageVersion)
{
	QProcess dpkg;
	dpkg.start("dpkg-query", {"-W", "-f=${Package}\t${Status}\t${Version}\n", "kwin-wayland", "libkwin6"});
	if (!dpkg.waitForFinished(3000) || dpkg.exitCode() != 0)
		return false;
	const auto lines = QString::fromUtf8(dpkg.readAllStandardOutput()).split('\n', Qt::SkipEmptyParts);
	if (lines.size() != 2)
		return false;
	QString commonVersion;
	for (const auto& line : lines)
	{
		const auto fields = line.split('\t');
		if (fields.size() != 3 || fields[1] != "install ok installed" || fields[2].isEmpty())
			return false;
		if (commonVersion.isEmpty())
			commonVersion = fields[2];
		else if (commonVersion != fields[2])
			return false;
	}
	if (packageVersion)
		*packageVersion = commonVersion;
	if (upstreamVersion)
		*upstreamVersion = parseDebianUpstreamVersion(commonVersion);
	return true;
}
} // namespace winpointer::maintenance
