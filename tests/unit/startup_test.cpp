#include "control/status.hpp"
#include "maintenance/context.hpp"
#include "maintenance/startup_facts.hpp"
#include <gtest/gtest.h>

namespace
{
winpointer::StartupFacts healthyFacts()
{
	const QString sha(64, 'a');
	winpointer::StartupFacts f;
	f.modulePresent = true;
	f.recordPresent = true;
	f.systemTrusted = true;
	f.moduleDigest = sha;
	f.serviceConfigured = true;
	f.version = "6.7.5";
	f.packageVersion = "4:6.7.5-0ubuntu1";
	f.libraryPath = "/usr/lib/x86_64-linux-gnu/libkwin.so.6.7.5";
	f.libraryDigest = "libsha";
	f.executableDigest = "exesha";
	f.kwinOwner = ":1.42";
	f.runningVersion = "6.7.5";
	f.record = {{"schema", 1},
	    {"kwin_version", "6.7.5"},
	    {"kwin_package_version", "4:6.7.5-0ubuntu1"},
	    {"kwin_iid", "org.kde.kwin.PluginFactoryInterface6.7.5"},
	    {"kwin_library", f.libraryPath},
	    {"kwin_executable", "/usr/bin/kwin_wayland"},
	    {"kwin_sha256", f.libraryDigest},
	    {"executable_sha256", f.executableDigest},
	    {"module_sha256", sha},
	    {"module_build_id", "deadbeef"}};
	return f;
}
} // namespace

TEST(StartupPolicy, ParsesDebianUpstreamVersions)
{
	EXPECT_EQ(winpointer::maintenance::parseDebianUpstreamVersion("4:6.7.5-0ubuntu1"), "6.7.5");
	EXPECT_EQ(winpointer::maintenance::parseDebianUpstreamVersion("6.8.2-1"), "6.8.2");
	EXPECT_EQ(winpointer::maintenance::parseDebianUpstreamVersion("6.7.5"), "6.7.5");
}

TEST(StartupPolicy, EvaluatesHealthyAndDegradedStates)
{
	const auto ready = winpointer::evaluateStartup(healthyFacts());
	EXPECT_EQ(ready.state, winpointer::StartupState::Ready);
	EXPECT_TRUE(ready.compatible);
	EXPECT_TRUE(ready.moduleValid);
	EXPECT_FALSE(ready.reloginRequired);

	{
		winpointer::StartupFacts none;
		EXPECT_EQ(winpointer::evaluateStartup(none).state, winpointer::StartupState::NotInstalled);
	}
	{
		auto f = healthyFacts();
		f.moduleDigest = QString(64, 'b');
		const auto r = winpointer::evaluateStartup(f);
		EXPECT_EQ(r.state, winpointer::StartupState::Blocked);
		EXPECT_FALSE(r.moduleValid);
	}
	{
		auto f = healthyFacts();
		f.directAutostart = true;
		EXPECT_EQ(winpointer::evaluateStartup(f).state, winpointer::StartupState::Blocked);
	}
	{
		auto f = healthyFacts();
		f.version = "6.9.0";
		const auto r = winpointer::evaluateStartup(f);
		EXPECT_EQ(r.state, winpointer::StartupState::Unsupported);
		EXPECT_TRUE(r.repairRequired);
	}
	{
		auto f = healthyFacts();
		f.libraryDigest = "updated-sha";
		const auto r = winpointer::evaluateStartup(f);
		EXPECT_EQ(r.state, winpointer::StartupState::RepairRequired);
		EXPECT_TRUE(r.repairRequired);
	}
	{
		auto f = healthyFacts();
		f.runningVersion = "6.7.4";
		const auto r = winpointer::evaluateStartup(f);
		EXPECT_EQ(r.state, winpointer::StartupState::PendingLogin);
		EXPECT_TRUE(r.reloginRequired);
	}
	{
		auto f = healthyFacts();
		f.kwinOwner.clear();
		EXPECT_EQ(winpointer::evaluateStartup(f).state, winpointer::StartupState::PendingKWin);
	}
}

TEST(StatusCompose, FlagsReloginWhenLoadedModuleDiffersFromInstalledBuild)
{
	const auto startup = winpointer::evaluateStartup(healthyFacts()).toJson();
	winpointer::ConfigSnapshot snap;
	QJsonObject runtime{{"loaded", true},
	    {"active", true},
	    {"healthy", true},
	    {"compatible", true},
	    {"running_compatible", true},
	    {"state", "active"},
	    {"running_build", QJsonObject{{"image_build_id", "old-module-id"}}}};
	const auto composed = winpointer::composeStatus(snap, startup, runtime, {}, true, false, true);
	EXPECT_TRUE(composed["relogin_required"].toBool());
	EXPECT_EQ(composed["startup_state"].toString(), "pending-login");
	EXPECT_FALSE(composed["healthy"].toBool());
}
