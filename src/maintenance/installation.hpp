#pragma once
#include <QString>

namespace winpointer
{
QString installedPluginPath();
QString installedCompatibilityPath();
QString installedSystemDataRoot();
bool sessionServiceConfigured();
QString maintenanceLockPath();
} // namespace winpointer
