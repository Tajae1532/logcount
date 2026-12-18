#include "rules/rules.h"

#include <stdexcept>

#include <re2/re2.h>

namespace rules {

Engine::Engine(std::vector<Rule> rules) : rules_(std::move(rules)) {
    for (const Rule& r : rules_) {
        auto re = std::make_unique<re2::RE2>(r.pattern, re2::RE2::Quiet);
        if (!re->ok()) {
            throw std::invalid_argument("rule '" + r.id + "' has a bad pattern: " + re->error());
        }
        compiled_.push_back(std::move(re));
    }
}

Engine::~Engine() = default;

Diagnosis Engine::diagnose(const core::Failure& failure) const {
    const std::string text = failure.message + "\n" + failure.details;

    const Rule* best = nullptr;
    for (size_t i = 0; i < rules_.size(); ++i) {
        // Strictly greater, so on a tie the earlier rule keeps the win
        if (best && rules_[i].priority <= best->priority) continue;
        if (re2::RE2::PartialMatch(text, *compiled_[i])) best = &rules_[i];
    }

    if (!best) {
        return {"unknown", "unknown", "No rule matched this failure. Read the log, then add a rule for it."};
    }
    return {best->id, best->category, best->explanation};
}

}  // namespace rules
