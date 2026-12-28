cmake_minimum_required(VERSION 3.16)
project(RobotsEvolution LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set Debug mode
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# Find system SDL2 package
find_package(SDL2 REQUIRED)

# Executable target
add_executable(run
    src/main.cpp
    src/Human.cpp
    src/Actions.cpp
)

# Link SDL2 to the target
target_include_directories(run PRIVATE ${SDL2_INCLUDE_DIRS} include)
target_link_libraries(run PRIVATE ${SDL2_LIBRARIES})

# Regression tests for the hormonal model and Utility AI.
enable_testing()

add_executable(test_hormones tests/test_hormones.cpp)
target_include_directories(test_hormones PRIVATE include)
add_test(NAME hormones COMMAND test_hormones)

add_executable(test_utility_ai tests/test_utility_ai.cpp src/Human.cpp src/Actions.cpp)
target_include_directories(test_utility_ai PRIVATE include)
add_test(NAME utility_ai COMMAND test_utility_ai)

add_executable(test_actions tests/test_actions.cpp src/Human.cpp src/Actions.cpp)
target_include_directories(test_actions PRIVATE include)
add_test(NAME actions COMMAND test_actions)

add_executable(test_environmental tests/test_environmental.cpp src/Human.cpp
                                  src/Actions.cpp)
target_include_directories(test_environmental PRIVATE include)
add_test(NAME environmental COMMAND test_environmental)

add_test(NAME application_runs COMMAND run)

# Operadores evolutivos independentes da avaliacao biologica.
add_library(genetic_algorithm src/GeneticAlgorithm.cpp)
target_include_directories(genetic_algorithm PUBLIC include)
add_executable(test_genetic_algorithm tests/test_genetic_algorithm.cpp)
target_link_libraries(test_genetic_algorithm PRIVATE genetic_algorithm)
add_test(NAME genetic_algorithm COMMAND test_genetic_algorithm)

# Demonstracao artificial separada da main hormonal.
add_executable(genetic_demo src/genetic_demo.cpp)
target_link_libraries(genetic_demo PRIVATE genetic_algorithm)
add_test(NAME genetic_demo_runs COMMAND genetic_demo)
