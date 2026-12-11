#pragma once
#include <QByteArray>
#include <QStringList>

namespace winpointer
{
QStringList installationWatchPaths();
QByteArray fileAttributes(const QStringList& paths);
} // namespace winpointer
