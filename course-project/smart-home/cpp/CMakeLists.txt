cmake_minimum_required(VERSION 3.20)
project(SmartHomeSimulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(smart_home_cpp
    src/main.cpp
    src/base_device.cpp
    src/sensor.cpp
    src/actuator.cpp
    src/room.cpp
    src/scenario.cpp
    src/smart_hub.cpp
    src/house.cpp
    src/simulator_app.cpp
)

if(MSVC)
    target_compile_options(smart_home_cpp PRIVATE /W4 /EHsc /utf-8)
else()
    target_compile_options(smart_home_cpp PRIVATE -Wall -Wextra -Wpedantic)
endif()
