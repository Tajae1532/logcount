#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

// One parsed job line, e.g.
// 2026-11-20T09:14:02 build=4821 job=compile status=SUCCESS duration=312
struct Slowest {
    std::string build;
    std::string job;
    int duration = 0;
};

struct FirstFailure {
    std::string timestamp;
    std::string build;
    std::string job;
};

struct Summary {
    std::map<std::string, int> status_counts;  // status -> count
    std::optional<Slowest> slowest;            // empty if no jobs
    std::optional<FirstFailure> first_failure; // empty if no failures
    int skipped_lines = 0;
};

Summary summarize(const std::vector<std::string>& lines);