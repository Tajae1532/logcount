#include <gtest/gtest.h>

#include "logparse/parser.h"

// The example log from the problem statement
static const std::vector<std::string> kExampleLines = {
    "2026-11-20T09:14:02 build=4821 job=compile status=SUCCESS duration=312",
    "2026-11-20T09:15:40 build=4821 job=unit_tests status=FAILED duration=845",
    "2026-11-20T09:16:05 build=4822 job=compile status=SUCCESS duration=298",
    "2026-11-20T09:20:11 build=4822 job=lint status=SKIPPED duration=0",
    "2026-11-20T09:31:47 build=4822 job=unit_tests status=FAILED duration=1203",
    "heartbeat ok",
    "2026-11-20T09:33:02 build=4823 job=compile status=SUCCESS duration=330",
};

TEST(Summarize, CountsEachStatus) {
    Summary s = summarize(kExampleLines);
    EXPECT_EQ(s.status_counts.at("SUCCESS"), 3);
    EXPECT_EQ(s.status_counts.at("FAILED"), 2);
    EXPECT_EQ(s.status_counts.at("SKIPPED"), 1);
}

TEST(Summarize, FindsSlowestJob) {
    Summary s = summarize(kExampleLines);
    ASSERT_TRUE(s.slowest.has_value());  // stop here if empty
    EXPECT_EQ(s.slowest->build, "4822");
    EXPECT_EQ(s.slowest->job, "unit_tests");
    EXPECT_EQ(s.slowest->duration, 1203);
}

TEST(Summarize, FindsFirstFailure) {
    Summary s = summarize(kExampleLines);
    ASSERT_TRUE(s.first_failure.has_value());
    EXPECT_EQ(s.first_failure->timestamp, "2026-11-20T09:15:40");
    EXPECT_EQ(s.first_failure->build, "4821");
    EXPECT_EQ(s.first_failure->job, "unit_tests");
}

TEST(Summarize, CountsSkippedLines) {
    Summary s = summarize(kExampleLines);
    EXPECT_EQ(s.skipped_lines, 1);
}

TEST(Summarize, EmptyInput) {
    Summary s = summarize({});
    EXPECT_TRUE(s.status_counts.empty());
    EXPECT_FALSE(s.slowest.has_value());
    EXPECT_FALSE(s.first_failure.has_value());
    EXPECT_EQ(s.skipped_lines, 0);
}

TEST(Summarize, OnlyJunkLines) {
    Summary s = summarize({"", "   ", "heartbeat ok"});
    EXPECT_TRUE(s.status_counts.empty());
    EXPECT_EQ(s.skipped_lines, 3);
}

TEST(Summarize, SkippedStatusIsStillAJob) {
    Summary s = summarize({"t build=1 job=lint status=SKIPPED duration=0"});
    EXPECT_EQ(s.status_counts.at("SKIPPED"), 1);
    EXPECT_EQ(s.skipped_lines, 0);
}

TEST(Summarize, BadDurationIsSkipped) {
    Summary s = summarize({"t build=1 job=compile status=SUCCESS duration=abc"});
    EXPECT_TRUE(s.status_counts.empty());
    EXPECT_EQ(s.skipped_lines, 1);
}