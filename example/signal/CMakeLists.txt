cmake_minimum_required(VERSION 3.22)
project(fifo)

set(CMAKE_CXX_STANDARD 23)

add_executable(signal main.cpp)

add_dependencies(signal fd)

target_include_directories(signal PRIVATE ${CMAKE_SOURCE_DIR})

target_link_libraries(signal PRIVATE fd CLI11::CLI11 fmt::fmt spdlog::spdlog)
