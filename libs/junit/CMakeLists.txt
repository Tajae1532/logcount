add_library(junit src/junit.cpp)
target_include_directories(junit PUBLIC include)
# PUBLIC: junit.h includes core/failure.h, so anyone using junit needs core too.
# PRIVATE: only junit.cpp uses pugixml, so it stays hidden from everyone else.
target_link_libraries(junit PUBLIC core PRIVATE pugixml::pugixml)

add_executable(junit_tests tests/junit_test.cpp)
target_link_libraries(junit_tests PRIVATE junit GTest::gtest_main)
gtest_discover_tests(junit_tests)