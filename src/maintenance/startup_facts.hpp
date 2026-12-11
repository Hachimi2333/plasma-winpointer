#pragma once
#include <QJsonObject>
#include <QString>
#include <optional>

namespace winpointer
{
enum class StartupState
{
	Blocked,
	NotInstalled,
	Unsupported,
	RepairRequired,
	PendingLogin,
	PendingKWin,
	Ready
};

struct StartupFacts
{
	bool modulePresent = false;
	bool recordPresent = false;
	bool systemTrusted = true;
	QString recordError;
	QJsonObject record;
	QString moduleDigest;
	bool directAutostart = false;
	bool serviceConfigured = false;
	QString version;
	QString packageVersion;
	QString libraryPath;
	QString libraryDigest;
	QString executableDigest;
	QString kwinOwner;
	QString runningVersion;
};

struct StartupResult
{
	StartupState state = StartupState::Blocked;
	QString error;
	bool compatible = false;
	bool repairRequired = false;
	bool reloginRequired = false;
	bool modulePresent = false;
	bool moduleValid = false;
	QJsonObject installedBuild;
	std::optional<QString> installedVersion;
	std::optional<QString> kwinOwner;
	QJsonObject toJson() const;
};

bool supportedKWinVersion(const QString& version);
StartupFacts collectStartupFacts();
StartupResult evaluateStartup(const StartupFacts& facts);
} // namespace winpointer
