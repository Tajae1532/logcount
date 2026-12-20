#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "report/report.h"

namespace {

// One OOM (platform), one missing artifact (user), one nobody has seen before
const char* kXml = R"(<testsuites>
  <testsuite name="build">
    <testcase classname="app.Build" name="Compiles"/>
    <testcase classname="app.Build" name="Resolves">
      <failure message="Could not find artifact com.example:lib:jar:9.9.9">details</failure>
    </testcase>
    <testcase classname="app.Integration" name="Runs">
      <error message="crashed">Process finished with exit code 137</error>
    </testcase>
    <testcase classname="app.Weird" name="Odd">
      <failure message="the frobnicator is sad"/>
    </testcase>
    <testcase classname="app.Weird" name="Later"><skipped/></testcase>
  </testsuite>
</testsuites>)";

report::Report sample() {
    static const rules::Engine engine(rules::default_rules());
    return report::build(junit::parse(kXml), engine);
}

}  // namespace

TEST(Report, CarriesCountsAndDiagnosesEveryFailure) {
    report::Report r = sample();
    EXPECT_EQ(r.tests, 5);
    EXPECT_EQ(r.failures, 2);
    EXPECT_EQ(r.errors, 1);
    EXPECT_EQ(r.skipped, 1);
    ASSERT_EQ(r.entries.size(), 3u);
    EXPECT_EQ(r.entries[0].diagnosis.rule_id, "maven-artifact-not-found");
    EXPECT_EQ(r.entries[1].diagnosis.rule_id, "out-of-memory");
    EXPECT_EQ(r.entries[2].diagnosis.rule_id, "unknown");
}

TEST(Report, TextNamesEachFailureAndItsCategory) {
    std::string text = report::to_text(sample());
    EXPECT_NE(text.find("5 tests: 1 passed, 2 failed, 1 errors, 1 skipped"), std::string::npos);
    EXPECT_NE(text.find("[platform_issue] app.Integration.Runs"), std::string::npos);
    EXPECT_NE(text.find("unknown: 1"), std::string::npos);
}

TEST(Report, JsonRoundTrips) {
    nlohmann::json j = nlohmann::json::parse(report::to_json(sample()));
    EXPECT_EQ(j["tests"], 5);
    EXPECT_EQ(j["passed"], 1);
    EXPECT_EQ(j["by_category"]["user_error"], 1);
    ASSERT_EQ(j["entries"].size(), 3u);
    EXPECT_EQ(j["entries"][1]["category"], "platform_issue");
}

TEST(Report, MarkdownHasSummaryTables) {
    std::string md = report::to_markdown(sample());
    EXPECT_NE(md.find("| Category | Count |"), std::string::npos);
    EXPECT_NE(md.find("| `app.Build.Resolves` | user_error |"), std::string::npos);
}

TEST(Report, MarkdownEscapesPipesInCells) {
    junit::Result result;
    result.tests = 1;
    result.failures = 1;
    result.failed.push_back({"a|b", "t", "failure", "m", ""});
    rules::Engine engine({});
    std::string md = report::to_markdown(report::build(result, engine));
    EXPECT_NE(md.find("a\\|b"), std::string::npos);
}

TEST(Report, NoFailuresSaysSo) {
    rules::Engine engine({});
    report::Report r = report::build(junit::parse(R"(<testsuite><testcase name="ok"/></testsuite>)"), engine);
    EXPECT_NE(report::to_text(r).find("No failures."), std::string::npos);
    EXPECT_NE(report::to_markdown(r).find("No failures."), std::string::npos);
}
