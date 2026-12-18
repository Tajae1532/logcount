#include <iostream>
#include <string>
#include <vector>

#include "logparse/parser.h"

void print_summary(const Summary& s) {
    std::cout << "status_counts: {";
    bool first = true;
    for (const auto& [status, count] : s.status_counts) {
        std::cout << (first ? "" : ",  ") << status << ": " << count;
        first = false;
    }
    std::cout << "}\n";

    if (s.slowest) {
        std::cout << "slowest: " << s.slowest->build << " " << s.slowest->job << " " << s.slowest->duration << "\n";
    } else {
        std::cout << "slowest: None\n";
    }

    if (s.first_failure) {
        std::cout << "first_failure: " << s.first_failure->timestamp << " " << s.first_failure->build << " " << s.first_failure->job << "\n";
    } else {
        std::cout << "first_failure: None\n";
    }

    std::cout << "skipped_lines: " << s.skipped_lines << "\n";
}

int main() {
    std::vector<std::string> lines = {
        "2026-11-20T09:14:02 build=4821 job=compile status=SUCCESS duration=312",
        "2026-11-20T09:15:40 build=4821 job=unit_tests status=FAILED duration=845",
        "2026-11-20T09:16:05 build=4822 job=compile status=SUCCESS duration=298",
        "2026-11-20T09:20:11 build=4822 job=lint status=SKIPPED duration=0",
        "2026-11-20T09:31:47 build=4822 job=unit_tests status=FAILED duration=1203",
        "heartbeat ok",
        "2026-11-20T09:33:02 build=4823 job=compile status=SUCCESS duration=330",
    };

    print_summary(summarize(lines));
    print_summary(summarize({}));
    print_summary(summarize({"", "   ", "heartbeat ok"}));
    return 0;
}