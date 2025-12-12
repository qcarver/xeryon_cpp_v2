cmake_minimum_required(VERSION 3.16)
project(XeryonTest LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Add ~/.local to the search path
list(APPEND CMAKE_PREFIX_PATH "$ENV{HOME}/.local")

# Find the installed xeryon library
find_package(xeryon REQUIRED)

# Create test executable
add_executable(xeryon_test main.cpp)

# Link against the installed xeryon library
target_link_libraries(xeryon_test PRIVATE xeryon::xeryon)

message(STATUS "Using xeryon library from: ${xeryon_DIR}")
