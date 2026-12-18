#include <gtest/gtest.h>

#include <stdexcept>

#include "junit/junit.h"

// A report with one pass, one failure, one skip, and one error
static const char* kSample = R"(<?xml version="1.0" encoding="UTF-8"?>
<testsuites>
  <testsuite name="parser" tests="3">
    <testcase classname="parser.Summarize" name="CountsEachStatus" time="0.01"/>
    <testcase classname="parser.Summarize" name="FindsSlowestJob" time="0.02">
      <failure message="expected 1203, got 845">parser_test.cpp:42
Expected equality of these values</failure>
    </testcase>
    <testcase classname="parser.Summarize" name="Flaky" time="0.00">
      <skipped/>
    </testcase>
  </testsuite>
  <testsuite name="net" tests="1">
    <testcase classname="net.Client" name="Connects" time="5.0">
      <error message="connection refused">ECONNREFUSED 127.0.0.1:8080</error>
    </testcase>
  </testsuite>
</testsuites>)";

TEST(Junit, CountsEveryOutcome) {
    junit::Result r = junit::parse(kSample);
    EXPECT_EQ(r.tests, 4);
    EXPECT_EQ(r.failures, 1);
    EXPECT_EQ(r.errors, 1);
    EXPECT_EQ(r.skipped, 1);
    EXPECT_EQ(r.failed.size(), 2u);
}

TEST(Junit, RecordsFailureDetails) {
    junit::Result r = junit::parse(kSample);
    ASSERT_GE(r.failed.size(), 1u);
    const core::Failure& f = r.failed[0];
    EXPECT_EQ(f.suite, "parser.Summarize");
    EXPECT_EQ(f.test, "FindsSlowestJob");
    EXPECT_EQ(f.kind, "failure");
    EXPECT_EQ(f.message, "expected 1203, got 845");
    EXPECT_NE(f.details.find("parser_test.cpp:42"), std::string::npos);
}

TEST(Junit, RecordsErrorsSeparately) {
    junit::Result r = junit::parse(kSample);
    ASSERT_EQ(r.failed.size(), 2u);
    EXPECT_EQ(r.failed[1].kind, "error");
    EXPECT_EQ(r.failed[1].message, "connection refused");
}

TEST(Junit, AcceptsSingleTestsuiteRoot) {
    junit::Result r = junit::parse(
        R"(<testsuite name="s"><testcase classname="c" name="t"/></testsuite>)");
    EXPECT_EQ(r.tests, 1);
    EXPECT_TRUE(r.failed.empty());
}

TEST(Junit, FallsBackToSuiteNameWithoutClassname) {
    junit::Result r = junit::parse(
        R"(<testsuite name="smoke"><testcase name="t"><failure message="m"/></testcase></testsuite>)");
    ASSERT_EQ(r.failed.size(), 1u);
    EXPECT_EQ(r.failed[0].suite, "smoke");
}

TEST(Junit, EmptyReportHasNoTests) {
    junit::Result r = junit::parse("<testsuites/>");
    EXPECT_EQ(r.tests, 0);
    EXPECT_TRUE(r.failed.empty());
}

TEST(Junit, MalformedXmlThrows) {
    EXPECT_THROW(junit::parse("<testsuite>"), std::runtime_error);
}

TEST(Junit, MissingFileThrows) {
    EXPECT_THROW(junit::parse_file("does-not-exist.xml"), std::runtime_error);
}