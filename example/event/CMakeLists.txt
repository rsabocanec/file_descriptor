cmake_minimum_required(VERSION 3.22)
project(fifo)

set(CMAKE_CXX_STANDARD 23)

add_executable(event main.cpp)

add_dependencies(event fd)

target_include_directories(event PRIVATE ${CMAKE_SOURCE_DIR})

target_link_libraries(event PRIVATE fd CLI11::CLI11 fmt::fmt spdlog::spdlog)
