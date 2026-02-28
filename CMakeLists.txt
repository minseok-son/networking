cmake_minimum_required(VERSION 3.10)

# Project name and version
project(EpollServer VERSION 1.0)

# Specify the C++ standard (C++11 or higher is good for this)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add compiler flags: -Wall (all warnings), -Wextra, and -g (debug info)
add_compile_options(-Wall -Wextra -g)

# Define the executable and the source file
add_executable(server main.cpp)

# Output message to confirm setup
message(STATUS "Configuration complete for ${PROJECT_NAME}")