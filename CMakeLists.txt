cmake_minimum_required(VERSION 3.12)
project(aSockets CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Library
add_library(handler STATIC
    src/handler.cpp
)
target_include_directories(handler PUBLIC include)

# Test Executable
add_executable(test_handler
    tests/test_handler.cpp
)
target_link_libraries(test_handler PRIVATE handler)
