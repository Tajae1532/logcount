#include "junit/junit.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

#include <pugixml.hpp>

namespace junit {

Result parse(const std::string& xml) {
    pugi::xml_document doc;
    pugi::xml_parse_result ok = doc.load_string(xml.c_str());
    if (!ok) {
        throw std::runtime_error(std::string("invalid JUnit XML: ") + ok.description());
    }

    Result result;
    // Count from the <testcase> elements themselves rather than trusting the
    // tests=/failures= attributes, which some tools get wrong or leave out.
    // "//testcase" finds them at any depth, so <testsuites>, a single
    // <testsuite>, and nested suites all work.
    for (const pugi::xpath_node& xn : doc.select_nodes("//testcase")) {
        pugi::xml_node tc = xn.node();
        result.tests++;

        pugi::xml_node bad = tc.child("failure");
        std::string kind = "failure";
        if (!bad) {
            bad = tc.child("error");
            kind = "error";
        }

        if (bad) {
            if (kind == "failure") result.failures++;
            else result.errors++;

            core::Failure f;
            f.suite = tc.attribute("classname").as_string();
            if (f.suite.empty()) f.suite = tc.parent().attribute("name").as_string();
            f.test = tc.attribute("name").as_string();
            f.kind = kind;
            f.message = bad.attribute("message").as_string();
            f.details = bad.text().as_string();
            result.failed.push_back(f);
        } else if (tc.child("skipped")) {
            result.skipped++;
        }
    }
    return result;
}

Result parse_file(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open " + path);
    std::stringstream buffer;
    buffer << in.rdbuf();
    return parse(buffer.str());
}

}  // namespace junit