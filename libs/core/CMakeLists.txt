# Header-only: shared types every other library can use
add_library(core INTERFACE)
target_include_directories(core INTERFACE include)