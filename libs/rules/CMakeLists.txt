add_library(rules src/rules.cpp src/default_rules.cpp)
target_include_directories(rules PUBLIC include)
# PUBLIC: rules.h uses core::Failure. PRIVATE: RE2 is hidden behind the Engine class.
target_link_libraries(rules PUBLIC core PRIVATE re2::re2)

add_executable(rules_tests tests/rules_test.cpp)
target_link_libraries(rules_tests PRIVATE rules GTest::gtest_main)
gtest_discover_tests(rules_tests)
