#pragma once

#include <string>
#include <vector>

#include "core/failure.h"
#include "junit/junit.h"
#include "rules/rules.h"

namespace report {

struct Entry {
    core::Failure failure;
    rules::Diagnosis diagnosis;
};

struct Report {
    int tests = 0;
    int failures = 0;
    int errors = 0;
    int skipped = 0;
    std::vector<Entry> entries;  // one per failed or errored test, in file order
};

// Diagnose every failure in a parsed JUnit result.
Report build(const junit::Result& result, const rules::Engine& engine);

// Same report, three formats.
std::string to_text(const Report& r);      // for a terminal or CI log
std::string to_json(const Report& r);      // for other tools
std::string to_markdown(const Report& r);  // for PR comments and job summaries

}  // namespace report
