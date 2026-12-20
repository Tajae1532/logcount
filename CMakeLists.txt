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

enable_testing()
include(cmake/Dependencies.cmake)
include(GoogleTest)

add_subdirectory(libs/core)
add_subdirectory(libs/logparse)
add_subdirectory(libs/junit)
add_subdirectory(libs/rules)
add_subdirectory(libs/report)
add_subdirectory(apps/cli)