#pragma once

#include <memory>
#include <string>
#include <vector>

#include "core/failure.h"

// Forward declaration: users of rules.h never need RE2's headers
namespace re2 { class RE2; }

namespace rules {

struct Rule {
    std::string id;           // "maven-artifact-not-found"
    std::string category;     // "user_error" | "external_dependency" | "platform_issue"
    std::string pattern;      // RE2 regex, matched against message + details
    std::string explanation;  // plain-English diagnosis
    int priority = 0;         // higher = more specific; wins over lower
};

struct Diagnosis {
    std::string rule_id;      // "unknown" if no rule matched
    std::string category;     // "unknown" if no rule matched
    std::string explanation;
};

class Engine {
public:
    // Compiles every pattern up front. Throws std::invalid_argument naming
    // the rule if any pattern is not valid RE2.
    explicit Engine(std::vector<Rule> rules);
    ~Engine();  // defined in rules.cpp, where RE2 is a complete type

    // Highest-priority matching rule wins; on a tie, the rule listed first wins.
    Diagnosis diagnose(const core::Failure& failure) const;

private:
    std::vector<Rule> rules_;
    std::vector<std::unique_ptr<re2::RE2>> compiled_;  // same order as rules_
};

// Starter rules for Maven, npm, pip, and runner failures
std::vector<Rule> default_rules();

}  // namespace rules
