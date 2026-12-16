cmake_minimum_required(VERSION 3.10)
project(SmartCampusParking CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB CORE_SRC controller/*.cpp repository/Storage.cpp app/App.cpp)
add_library(core STATIC ${CORE_SRC})

add_executable(parking main.cpp)
target_link_libraries(parking core)

add_executable(run_tests tests/tests.cpp)
target_link_libraries(run_tests core)

enable_testing()
add_test(NAME acceptance_tests COMMAND run_tests)
