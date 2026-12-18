cmake_minimum_required(VERSION 3.20)
project(logcount CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Use ccache if it's installed; otherwise build normally
find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
  message(STATUS "Using ccache: ${CCACHE_PROGRAM}")
  set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
endif()

# The library: the parsing logic
add_library(logparser src/parser.cpp)
target_include_directories(logparser PUBLIC include)

# The app: uses the library
add_executable(logcount src/main.cpp)
target_link_libraries(logcount PRIVATE logparser)

# ---- Tests ----
include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.17.0
)
# Windows: use the same C runtime as the rest of the project
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(parser_tests tests/parser_test.cpp)
target_link_libraries(parser_tests PRIVATE logparser GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(parser_tests)