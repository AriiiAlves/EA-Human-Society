cmake_minimum_required(VERSION 3.16)
project(RobotsEvolution LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set Debug mode
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# The current terminal demonstration does not use SDL2, so this core target
# remains buildable without making the graphical dependency mandatory.

# Executable target
add_executable(run
    src/main.cpp
    src/Human.cpp
)

target_include_directories(run PRIVATE include)

# Regression tests for the hormonal model and Utility AI.
enable_testing()

add_executable(test_hormones tests/test_hormones.cpp)
target_include_directories(test_hormones PRIVATE include)
add_test(NAME hormones COMMAND test_hormones)

add_executable(test_utility_ai tests/test_utility_ai.cpp src/Human.cpp)
target_include_directories(test_utility_ai PRIVATE include)
add_test(NAME utility_ai COMMAND test_utility_ai)

add_test(NAME application_runs COMMAND run)
