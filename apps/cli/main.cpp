#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <CLI/CLI.hpp>

#include "logparse/parser.h"
#include "report/report.h"

namespace {

void print_summary(const Summary& s) {
    std::cout << "status_counts: {";
    bool first = true;
    for (const auto& [status, count] : s.status_counts) {
        std::cout << (first ? "" : ", ") << status << ": " << count;
        first = false;
    }
    std::cout << "}\n";

    if (s.slowest) {
        std::cout << "slowest: " << s.slowest->build << " " << s.slowest->job << " " << s.slowest->duration << "\n";
    } else {
        std::cout << "slowest: None\n";
    }

    if (s.first_failure) {
        std::cout << "first_failure: " << s.first_failure->timestamp << " " << s.first_failure->build << " "
                  << s.first_failure->job << "\n";
    } else {
        std::cout << "first_failure: None\n";
    }

    std::cout << "skipped_lines: " << s.skipped_lines << "\n";
}

// logcount summary <log>: the original job-log summary
int run_summary(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        std::cerr << "error: cannot open " << path << "\n";
        return 1;
    }
    std::vector<std::string> lines;
    for (std::string line; std::getline(in, line);) lines.push_back(line);
    print_summary(summarize(lines));
    return 0;
}

// logcount analyze <junit.xml>...: diagnose every failure
int run_analyze(const std::vector<std::string>& paths, const std::string& format, const std::string& output) {
    junit::Result all;
    for (const std::string& path : paths) {
        junit::Result one = junit::parse_file(path);  // throws on a bad or missing file
        all.tests += one.tests;
        all.failures += one.failures;
        all.errors += one.errors;
        all.skipped += one.skipped;
        all.failed.insert(all.failed.end(), one.failed.begin(), one.failed.end());
    }

    rules::Engine engine(rules::default_rules());
    report::Report r = report::build(all, engine);

    std::string text = format == "json"       ? report::to_json(r)
                       : format == "markdown" ? report::to_markdown(r)
                                              : report::to_text(r);

    if (output.empty()) {
        std::cout << text;
    } else {
        // Append, so several steps can add to one file (like $GITHUB_STEP_SUMMARY)
        std::ofstream out(output, std::ios::app);
        if (!out) {
            std::cerr << "error: cannot write " << output << "\n";
            return 1;
        }
        out << text;
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    CLI::App app{"logcount: summarize CI job logs and diagnose test failures"};
    app.require_subcommand(1);

    std::string log_path;
    CLI::App* summary = app.add_subcommand("summary", "Summarize a job log (one job per line)");
    summary->add_option("log", log_path, "Job log file")->required();

    std::vector<std::string> xml_paths;
    std::string format = "text";
    std::string output;
    CLI::App* analyze = app.add_subcommand("analyze", "Diagnose failures in JUnit XML reports");
    analyze->add_option("reports", xml_paths, "JUnit XML files")->required();
    analyze->add_option("-f,--format", format, "Output format")
        ->check(CLI::IsMember({"text", "json", "markdown"}))
        ->capture_default_str();
    analyze->add_option("-o,--output", output, "Append the report to this file instead of printing it");

    CLI11_PARSE(app, argc, argv);

    try {
        if (*summary) return run_summary(log_path);
        return run_analyze(xml_paths, format, output);
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
}
