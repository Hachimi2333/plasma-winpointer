#include "watch_paths.hpp"
#include "installation.hpp"
#include "platform/paths.hpp"
#include <sys/stat.h>

namespace winpointer
{
QStringList installationWatchPaths()
{
	QStringList paths{configPath(),
	    kwinConfigPath(),
	    sessionUnitPath(),
	    "/etc/systemd/user/plasma-workspace.target.wants/plasma-winpointer-session.service",
	    installedPluginPath(),
	    installedSystemDataRoot(),
	    installedCompatibilityPath(),
	    kwinExecutablePath(),
	    kwinLibraryLinkPath(),
	    "/var/lib/dpkg/status"};
	paths.removeDuplicates();
	return paths;
}

QByteArray fileAttributes(const QStringList& paths)
{
	QByteArray attributes;
	for (const auto& path : paths)
	{
		struct stat s{};
		const bool exists = ::stat(path.toLocal8Bit().constData(), &s) == 0;
		attributes += path.toUtf8() + ':' + QByteArray::number(exists) + ':' + QByteArray::number(s.st_ino) + ':' +
		              QByteArray::number(s.st_size) + ':' + QByteArray::number(s.st_mtim.tv_sec) + ':' +
		              QByteArray::number(s.st_mtim.tv_nsec) + ':' + QByteArray::number(s.st_ctim.tv_sec) + ':' +
		              QByteArray::number(s.st_ctim.tv_nsec) + ';';
	}
	return attributes;
}
} // namespace winpointer
