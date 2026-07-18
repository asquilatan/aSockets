cmake_minimum_required(VERSION 3.12)
project(aSockets CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Define hint path for OpenSSL on Windows
if(WIN32)
    set(OPENSSL_ROOT_DIR "C:/Program Files/OpenSSL-Win64")
endif()

# Find the OpenSSL package
find_package(OpenSSL REQUIRED)

# Library
add_library(handler STATIC
    src/handler.cpp
    src/socket.cpp
    src/websocket.cpp
)
target_include_directories(handler PUBLIC include)

# Link OpenSSL::Crypto to the handler library
target_link_libraries(handler PUBLIC OpenSSL::Crypto)

# Link Winsock for Windows builds
if(WIN32)
    target_link_libraries(handler PUBLIC ws2_32)
endif()

# Main Application Executable
add_executable(asockets_server
    src/main.cpp
)
target_link_libraries(asockets_server PRIVATE handler)

# Test Executable
add_executable(test_handler
    tests/test_handler.cpp
)
target_link_libraries(test_handler PRIVATE handler)
