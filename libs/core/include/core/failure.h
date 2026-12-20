#pragma once

#include <string>

namespace core {

//One failed or errored test, whatever report format it came from
struct Failure {
    std:: string suite; //e.g. "parser.Summarize"
    std::string test; //e.g. "FindsSlowestJob"
    std::string kind; // "failure" (assertion) or "error" (crash/exception)
    std::string message; //short one-line message
    std::string details; // full text: stack trace, assertion output, log
};

} //namespace core