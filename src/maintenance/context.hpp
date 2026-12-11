#pragma once
#include <QString>

namespace winpointer::maintenance
{
bool testing();
QString readText(const QString& path);
QString owner();
bool installedKWinPackageVersions(QString* upstreamVersion, QString* packageVersion);
QString parseDebianUpstreamVersion(const QString& debVersion);
} // namespace winpointer::maintenance
