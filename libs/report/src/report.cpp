#include "report/report.h"

#include <map>
#include <sstream>

#include <nlohmann/json.hpp>

namespace report {

namespace {

// How many failures fall in each category, in a stable order.
std::map<std::string, int> count_by_category(const Report& r) {
    std::map<std::string, int> counts;
    for (const Entry& e : r.entries) counts[e.diagnosis.category]++;
    return counts;
}

std::string passed_count(const Report& r) {
    return std::to_string(r.tests - r.failures - r.errors - r.skipped);
}

// Markdown table cells can't contain '|' or newlines.
std::string md_cell(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '|') out += "\\|";
        else if (c == '\n' || c == '\r') out += ' ';
        else out += c;
    }
    return out;
}

}  // namespace

Report build(const junit::Result& result, const rules::Engine& engine) {
    Report r;
    r.tests = result.tests;
    r.failures = result.failures;
    r.errors = result.errors;
    r.skipped = result.skipped;
    for (const core::Failure& f : result.failed) {
        r.entries.push_back({f, engine.diagnose(f)});
    }
    return r;
}

std::string to_text(const Report& r) {
    std::ostringstream out;
    out << r.tests << " tests: " << passed_count(r) << " passed, " << r.failures << " failed, "
        << r.errors << " errors, " << r.skipped << " skipped\n";
    if (r.entries.empty()) {
        out << "No failures.\n";
        return out.str();
    }
    for (const auto& [category, count] : count_by_category(r)) {
        out << "  " << category << ": " << count << "\n";
    }
    for (const Entry& e : r.entries) {
        out << "\n[" << e.diagnosis.category << "] " << e.failure.suite << "." << e.failure.test << "\n"
            << "  rule:    " << e.diagnosis.rule_id << "\n"
            << "  why:     " << e.diagnosis.explanation << "\n";
        if (!e.failure.message.empty()) out << "  message: " << e.failure.message << "\n";
    }
    return out.str();
}

std::string to_json(const Report& r) {
    nlohmann::json j;
    j["tests"] = r.tests;
    j["passed"] = r.tests - r.failures - r.errors - r.skipped;
    j["failures"] = r.failures;
    j["errors"] = r.errors;
    j["skipped"] = r.skipped;
    j["by_category"] = count_by_category(r);
    j["entries"] = nlohmann::json::array();
    for (const Entry& e : r.entries) {
        j["entries"].push_back({
            {"suite", e.failure.suite},
            {"test", e.failure.test},
            {"kind", e.failure.kind},
            {"message", e.failure.message},
            {"rule_id", e.diagnosis.rule_id},
            {"category", e.diagnosis.category},
            {"explanation", e.diagnosis.explanation},
        });
    }
    return j.dump(2) + "\n";
}

std::string to_markdown(const Report& r) {
    std::ostringstream out;
    out << "## Test failure summary\n\n"
        << "**" << r.tests << " tests:** " << passed_count(r) << " passed, " << r.failures << " failed, "
        << r.errors << " errors, " << r.skipped << " skipped\n\n";
    if (r.entries.empty()) {
        out << "No failures.\n";
        return out.str();
    }
    out << "| Category | Count |\n|---|---|\n";
    for (const auto& [category, count] : count_by_category(r)) {
        out << "| " << category << " | " << count << " |\n";
    }
    out << "\n| Test | Category | Diagnosis |\n|---|---|---|\n";
    for (const Entry& e : r.entries) {
        out << "| `" << md_cell(e.failure.suite + "." + e.failure.test) << "` | " << e.diagnosis.category
            << " | " << md_cell(e.diagnosis.explanation) << " |\n";
    }
    return out.str();
}

}  // namespace report
