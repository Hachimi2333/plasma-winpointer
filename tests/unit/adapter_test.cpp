#include "config/config.hpp"
#include "control/protocol.hpp"
#include "input/validation.hpp"
#include "platform/build_metadata.hpp"
#include "platform/json_io.hpp"
#include "platform/paths.hpp"
#include "platform/runtime_identity.hpp"
#include <QTemporaryFile>
#include <cmath>
#include <gtest/gtest.h>
#include <limits>

TEST(Compatibility, ReadsTheMappedExecutableBuildIdAndRejectsMissingOrWrongRuntime)
{
	const auto actual = winpointer::runtimeIdentity();
	const auto file = winpointer::elfBuildId("/proc/self/exe");
	ASSERT_FALSE(file.isEmpty());
	EXPECT_EQ(actual["executable_build_id"].toString(), file);
	QString error;
	EXPECT_FALSE(winpointer::runtimeCompatible({}, &error));
	EXPECT_FALSE(error.isEmpty());
	EXPECT_FALSE(winpointer::runtimeCompatible({{"kwin_build_id", "bad"}, {"executable_build_id", file}}, &error));
	QTemporaryFile invalid;
	ASSERT_TRUE(invalid.open());
	invalid.write("not an ELF");
	invalid.flush();
	EXPECT_TRUE(winpointer::elfBuildId(invalid.fileName()).isEmpty());
}

TEST(Adapter, RejectsTransformedOrInvalidRawCoordinates)
{
	EXPECT_FALSE(winpointer::rawMotion(0.5, 1));
	EXPECT_FALSE(winpointer::rawMotion(INFINITY, 1));
	EXPECT_FALSE(winpointer::rawMotion(2147483648.0, 0));
	EXPECT_TRUE(winpointer::rawMotion(-2147483648.0, 2147483647.0));
}

TEST(Adapter, ValidatesCoalescedReportsAndDetectsMissingOrDuplicatedInput)
{
	PwReport reports[] = {{2, 3, 1, 2, 100, "event1"}, {4, -1, 3, -2, 101, "event2"}};
	EXPECT_TRUE(winpointer::batchMatches(reports, 6, 2, 4, 0, 101, "event1"));
	EXPECT_FALSE(winpointer::batchMatches(reports, 6, 2, 4, 0, 100, "event1"));
	EXPECT_FALSE(winpointer::batchMatches(reports, 6, 2, 4, 0, 101, "event2"));
	EXPECT_FALSE(winpointer::batchMatches(reports, 6, 2, 3, 0, 101, "event1"));
	EXPECT_FALSE(winpointer::batchMatches(std::span(reports).first(1), 6, 2, 4, 0, 101, "event1"));
}

TEST(Adapter, PerReportEvaluationDiffersFromEvaluatingMergedInput)
{
	winpointer::PointerEngine separate, merged;
	winpointer::Motion sum{};
	for (int i = 0; i < 10; ++i)
	{
		auto out = separate.apply({1, 1}, 96);
		sum.x += out.x;
		sum.y += out.y;
	}
	EXPECT_NE(sum, merged.apply({10, 10}, 96));
}
