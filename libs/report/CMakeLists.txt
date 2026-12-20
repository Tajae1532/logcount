add_library(report src/report.cpp)
target_include_directories(report PUBLIC include)
# PUBLIC: report.h uses junit::Result and rules::Engine/Diagnosis.
# PRIVATE: only report.cpp builds JSON.
target_link_libraries(report PUBLIC junit rules PRIVATE nlohmann_json::nlohmann_json)

add_executable(report_tests tests/report_test.cpp)
# The test parses the JSON output back, so it needs the json library itself
target_link_libraries(report_tests PRIVATE report nlohmann_json::nlohmann_json GTest::gtest_main)
gtest_discover_tests(report_tests)
