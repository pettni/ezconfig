cmake_minimum_required(VERSION 3.15)
project(ezconfig_consumer LANGUAGES CXX)

find_package(ezconfig 0.2 CONFIG QUIET)
if(ezconfig_FOUND)
  message(FATAL_ERROR "The installed package accepted an incompatible 0.2 request")
endif()
find_package(ezconfig 0.3 CONFIG REQUIRED)

set(CMAKE_CXX_STANDARD 17)
add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE ezconfig::ezconfig)
