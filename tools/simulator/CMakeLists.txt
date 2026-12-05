cmake_minimum_required(VERSION 3.10)
project(pid_sim CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SKETCH_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../PIDHeater)

add_executable(pid_sim main.cpp ${SKETCH_DIR}/ControlLoop.cpp ${SKETCH_DIR}/ThermalPlant.cpp)
target_include_directories(pid_sim PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/fake ${SKETCH_DIR})

if(MSVC)
  target_compile_options(pid_sim PRIVATE /W3 /wd4244 /wd4305 /D_CRT_SECURE_NO_WARNINGS)
else()
  target_compile_options(pid_sim PRIVATE -Wall -Wextra)
endif()
