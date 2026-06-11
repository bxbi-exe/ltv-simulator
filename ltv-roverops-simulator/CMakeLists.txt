cmake_minimum_required(VERSION 3.16)

project(ltv-roverops-simulator VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_library(roverops
    src/Rover.cpp
    src/CommandProcessor.cpp
    src/FaultManager.cpp
    src/Navigation.cpp
    src/TelemetryPublisher.cpp
)

target_include_directories(roverops PUBLIC src)
target_link_libraries(roverops PUBLIC Threads::Threads)

add_executable(ltv-roverops-simulator src/main.cpp)
target_link_libraries(ltv-roverops-simulator PRIVATE roverops)

enable_testing()

foreach(test_name IN ITEMS test_rover test_commands test_faults test_navigation test_telemetry test_periodic_task test_shared_state test_rtos_queue test_watchdog)
    add_executable(${test_name} tests/${test_name}.cpp)
    target_link_libraries(${test_name} PRIVATE roverops)
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
