add_executable(logcount main.cpp)
target_link_libraries(logcount PRIVATE logparse report CLI11::CLI11)

# End-to-end tests: run the real binary on a sample report
add_test(NAME cli.AnalyzeSample
         COMMAND logcount analyze ${CMAKE_CURRENT_SOURCE_DIR}/testdata/sample-junit.xml)
set_tests_properties(cli.AnalyzeSample PROPERTIES
         PASS_REGULAR_EXPRESSION "maven-artifact-not-found")

add_test(NAME cli.MissingFileFails
         COMMAND logcount analyze does-not-exist.xml)
set_tests_properties(cli.MissingFileFails PROPERTIES WILL_FAIL TRUE)
