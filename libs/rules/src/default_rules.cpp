#include "rules/rules.h"

namespace rules {

// Priority guide:
//   30  runner/machine problems: they explain everything else in the log
//   20  exact "this thing doesn't exist" errors
//   10-15  specific network/auth/compile problems
//   1-5   broad catch-alls that more specific rules should beat
std::vector<Rule> default_rules() {
    return {
        // ---- platform_issue: the runner or environment, not the code ----
        {"out-of-memory", "platform_issue",
         R"(OutOfMemoryError|JavaScript heap out of memory|Cannot allocate memory|exit code 137|Killed signal)",
         "The build ran out of memory and was killed. Raise the runner's memory or the JVM/Node heap limit.", 30},
        {"disk-full", "platform_issue",
         R"(No space left on device|ENOSPC)",
         "The runner's disk is full. Clean caches/workspaces or use a runner with more disk.", 30},
        {"runner-lost", "platform_issue",
         R"((?i)runner .*(lost communication|shutdown signal)|agent .* (went offline|disconnected))",
         "The CI runner died or disconnected mid-job. Rerun; if it repeats, report it to the CI platform team.", 25},
        {"tls-certificate", "platform_issue",
         R"(PKIX path building failed|unable to find valid certification path|CERTIFICATE_VERIFY_FAILED|certificate verify failed)",
         "The runner doesn't trust the server's TLS certificate, usually a missing company CA in the runner image.", 15},
        {"registry-auth", "platform_issue",
         R"(401 Unauthorized|403 Forbidden|status code: 40[13]|ENEEDAUTH)",
         "The registry rejected the pipeline's credentials. If this worked before, the token probably expired.", 15},

        // ---- user_error: something in the repo needs fixing ----
        {"maven-artifact-not-found", "user_error",
         R"(Could not find artifact|Failure to find \S+ in https?://)",
         "A dependency's groupId:artifactId:version doesn't exist in the repository. Check for a typo or a version that was never published.", 20},
        {"npm-package-not-found", "user_error",
         R"(npm (ERR!|error) 404|\bE404\b)",
         "An npm package or version in package.json doesn't exist. Check the name and version.", 20},
        {"pip-no-matching-version", "user_error",
         R"(No matching distribution found for)",
         "pip couldn't find that package version for this Python. Check the pin in requirements and the Python version.", 20},
        {"compile-error", "user_error",
         R"(COMPILATION ERROR|error: cannot find symbol|error TS\d+:|SyntaxError:)",
         "The code doesn't compile. Fix the first compiler error in the log; later ones often follow from it.", 10},
        {"test-assertion", "user_error",
         R"(AssertionError|expected:? ?<.*> but was|Expected equality)",
         "A test's assertion failed: the code or the test's expectation needs fixing.", 5},

        // ---- external_dependency: something outside the repo and the runner ----
        {"rate-limited", "external_dependency",
         R"(429 Too Many Requests|(?i)rate limit)",
         "A registry or API rate-limited the build. Retry later, or authenticate to get a higher limit.", 15},
        {"network-unreachable", "external_dependency",
         R"(Could not transfer artifact|Connection (refused|reset|timed out)|ECONNREFUSED|ETIMEDOUT|Read timed out)",
         "A registry or service couldn't be reached. Usually temporary; retry, and check the service's status if it keeps happening.", 10},
        {"maven-resolve-failed", "external_dependency",
         R"(Could not resolve dependencies)",
         "Maven couldn't resolve a dependency. More specific rules usually explain why.", 1},
        {"timeout", "external_dependency",
         R"((?i)timed out|deadline exceeded)",
         "Something took too long and timed out. Check whether a service was slow or a test hung.", 1},
    };
}

}  // namespace rules
