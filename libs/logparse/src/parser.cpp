#include "logparse/parser.h"

#include <sstream>

namespace {

//Python: line.strip() == ""
bool is_blank(const std::string& line) {
    return line.find_first_not_of(" \t\n\r") == std::string::npos;
}

//Python: part.startswith(prefix)
bool starts_with(const std::string& s, const std::string& prefix) {
    return s.rfind(prefix, 0) == 0;
}

//Python: part.split("=", 1)[1]
std::string value_after_equals(const std::string& part) {
    return part.substr(part.find('=') + 1);
}

} //namespace

Summary summarize(const std::vector<std::string>& lines) {
    Summary result;

    for (const std::string& line : lines) {
        if (is_blank(line) || line.find("status=") == std::string::npos) {
            result.skipped_lines++;
            continue;
        }

        //Python: parts = line.split()
        std::istringstream stream(line);
        std::vector<std::string> parts;
        std::string part;
        while (stream >> part) {
            parts.push_back(part);
        }
        std::string timestamp = parts[0];

        std::optional<std::string> build, job, status;
        std::optional<int> duration;

        for (const std::string& p : parts) {
            if (starts_with(p, "build=")) build = value_after_equals(p);
            else if (starts_with(p, "job=")) job = value_after_equals(p);
            else if (starts_with(p, "status=")) status = value_after_equals(p);
            else if (starts_with(p, "duration=")) {
                try {
                    duration = std::stoi(value_after_equals(p));
                } catch (const std::exception&) {
                    // bad number: leave duration empty so the line is skipped
                }
            }
        }
        
        if (!build || !job || !status || !duration) {
            result.skipped_lines++;
            continue;
        }

        //Python: if status in status_counts ... else ..(operator[] starts at 0)
        result.status_counts[*status]++;

        if (!result.slowest || *duration > result.slowest->duration) {
            result.slowest = Slowest{*build, *job, *duration};
        }

        if (*status == "FAILED" && !result.first_failure) {
            result.first_failure = FirstFailure{timestamp, *build, *job};
        }
    }
    return result;
}