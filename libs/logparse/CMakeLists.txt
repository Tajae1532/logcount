add_library(logparse src/parser.cpp)
target_include_directories(logparse PUBLIC include)

add_executable(logparse_tests tests/parser_test.cpp)
target_link_libraries(logparse_tests PRIVATE logparse GTest::gtest_main)
gtest_discover_tests(logparse_tests)