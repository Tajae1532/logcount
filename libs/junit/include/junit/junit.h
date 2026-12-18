#pragma once

#include <string>
#include <vector>

#include "core/failure.h"

namespace junit {
struct Result {
    int tests = 0;
    int failures = 0; //assertion failures
    int errors = 0; //crashes, exceptions
    int skipped = 0;
    std::vector<core::Failure> failed;
};

// Parse JUnit XML text. Throws std::runtime_error if the XML is malformed.
Result parse(const std::string& xml);

// Read a JUnit XML file and parse it. Throws std::runtime_error on errors.
Result parse_file(const std::string& path);

} //namespace junit