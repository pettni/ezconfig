cmake_minimum_required(VERSION 3.15)
project(ezconfig_consumer LANGUAGES CXX)

find_package(ezconfig 0.1 CONFIG QUIET)
if(ezconfig_FOUND)
  message(FATAL_ERROR "The installed package accepted an incompatible 0.1 request")
endif()
find_package(ezconfig 0.2 CONFIG REQUIRED)

set(CMAKE_CXX_STANDARD 17)
add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE ezconfig::ezconfig)

# Compile one translation unit per public header using only installed include paths.
if(CHECK_HEADERS)
  file(GLOB_RECURSE headers RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/../../include"
       "${CMAKE_CURRENT_SOURCE_DIR}/../../include/*.hpp")
  list(FILTER headers EXCLUDE REGEX "/(external|detail)/|_impl[.]hpp$")
  add_library(public_headers OBJECT)
  target_link_libraries(public_headers PRIVATE ezconfig::ezconfig)
  find_package(Eigen3 REQUIRED)
  find_package(Boost REQUIRED)
  find_package(yaml-cpp CONFIG REQUIRED)
  find_package(nlohmann_json CONFIG REQUIRED)
  target_link_libraries(public_headers PRIVATE Eigen3::Eigen Boost::headers yaml-cpp::yaml-cpp nlohmann_json::nlohmann_json)
  target_include_directories(public_headers PRIVATE
    "${TEST_BUILD}/_deps/magic_enum-src/include"
    "${TEST_BUILD}/_deps/smooth-src/include"
    "${TEST_BUILD}/tests/include")
  foreach(header IN LISTS headers)
    set(source "${CMAKE_CURRENT_BINARY_DIR}/${header}.cpp")
    file(WRITE "${source}" "#include <${header}>\n")
    target_sources(public_headers PRIVATE "${source}")
  endforeach()
endif()
