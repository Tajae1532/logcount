#include <gtest/gtest.h>

#include <stdexcept>

#include "rules/rules.h"

namespace {

core::Failure failure_with(const std::string& message, const std::string& details = "") {
    core::Failure f;
    f.suite = "suite";
    f.test = "test";
    f.kind = "failure";
    f.message = message;
    f.details = details;
    return f;
}

rules::Diagnosis diagnose(const std::string& message, const std::string& details = "") {
    static const rules::Engine engine(rules::default_rules());
    return engine.diagnose(failure_with(message, details));
}

}  // namespace

TEST(Rules, UnmatchedFailureIsUnknown) {
    rules::Diagnosis d = diagnose("something nobody has seen before");
    EXPECT_EQ(d.rule_id, "unknown");
    EXPECT_EQ(d.category, "unknown");
}

TEST(Rules, MatchesTheDetailsTextToo) {
    rules::Diagnosis d = diagnose("build failed", "java.lang.OutOfMemoryError: Java heap space");
    EXPECT_EQ(d.rule_id, "out-of-memory");
    EXPECT_EQ(d.category, "platform_issue");
}

// The case a keyword classifier gets wrong: Maven's message mentions the
// repository URL, but the real cause is coordinates that don't exist.
TEST(Rules, WrongCoordinatesAreUserErrorNotNetwork) {
    rules::Diagnosis d = diagnose(
        "Could not resolve dependencies for project com.example:app:jar:1.0: "
        "Could not find artifact com.example:lib:jar:9.9.9 in central (https://repo.maven.apache.org/maven2)");
    EXPECT_EQ(d.rule_id, "maven-artifact-not-found");
    EXPECT_EQ(d.category, "user_error");
}

TEST(Rules, SpecificRuleBeatsCatchAll) {
    rules::Diagnosis d = diagnose(
        "Could not resolve dependencies for project com.example:app:jar:1.0: "
        "Could not transfer artifact com.example:lib:jar:1.0: Connection refused");
    EXPECT_EQ(d.rule_id, "network-unreachable");  // priority 10 beats maven-resolve-failed at 1
}

TEST(Rules, PlatformProblemOutranksTheTestFailureItCaused) {
    rules::Diagnosis d = diagnose("AssertionError: expected 3", "Process finished with exit code 137");
    EXPECT_EQ(d.rule_id, "out-of-memory");  // 30 beats test-assertion at 5
}

TEST(Rules, ReadTimeoutIsNetworkNotGenericTimeout) {
    rules::Diagnosis d = diagnose("java.net.SocketTimeoutException: Read timed out");
    EXPECT_EQ(d.rule_id, "network-unreachable");  // 10 beats timeout at 1
}

TEST(Rules, RecognizesEachEcosystem) {
    EXPECT_EQ(diagnose("npm error 404 Not Found - GET https://registry.npmjs.org/left-padd").rule_id,
              "npm-package-not-found");
    EXPECT_EQ(diagnose("ERROR: No matching distribution found for requests==99.0").rule_id,
              "pip-no-matching-version");
    EXPECT_EQ(diagnose("[ERROR] COMPILATION ERROR :").rule_id, "compile-error");
    EXPECT_EQ(diagnose("write failed: No space left on device").rule_id, "disk-full");
    EXPECT_EQ(diagnose("sun.security.validator.ValidatorException: PKIX path building failed").rule_id,
              "tls-certificate");
}

TEST(Rules, TieGoesToTheRuleListedFirst) {
    rules::Engine engine({
        {"first", "user_error", "boom", "first rule", 5},
        {"second", "platform_issue", "boom", "second rule", 5},
    });
    EXPECT_EQ(engine.diagnose(failure_with("boom")).rule_id, "first");
}

TEST(Rules, BadPatternThrowsAndNamesTheRule) {
    try {
        rules::Engine engine({{"broken", "user_error", "(unclosed", "x", 1}});
        FAIL() << "expected std::invalid_argument";
    } catch (const std::invalid_argument& e) {
        EXPECT_NE(std::string(e.what()).find("broken"), std::string::npos);
    }
}

TEST(Rules, DefaultRulesAllCompile) {
    EXPECT_NO_THROW(rules::Engine engine(rules::default_rules()));
}
