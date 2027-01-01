include(${CMAKE_CURRENT_LIST_DIR}/../cmake/CPM.cmake)

find_package(Catch2 3 CONFIG QUIET)
if(Catch2_FOUND)
  list(APPEND CMAKE_MODULE_PATH "${Catch2_DIR}")
  include(Catch)
else()
  cpmaddpackage("gh:catchorg/Catch2@3.16.1")
  include(${Catch2_SOURCE_DIR}/extras/Catch.cmake)
endif()

find_package(yaml-cpp 0.8 CONFIG QUIET)
if(NOT yaml-cpp_FOUND)
  cpmaddpackage("gh:jbeder/yaml-cpp#yaml-cpp-0.9.0@0.9.0")
endif()

find_package(nlohmann_json 3.11 CONFIG QUIET)
if(NOT nlohmann_json_FOUND)
  cpmaddpackage("gh:nlohmann/json@3.12.0")
endif()

find_package(Eigen3 3.4 CONFIG QUIET)
if(TARGET Eigen3::Eigen)
  add_library(Eigen ALIAS Eigen3::Eigen)
else()
  cpmaddpackage(
    NAME Eigen
    VERSION 3.4.1
    URL https://gitlab.com/libeigen/eigen/-/archive/3.4.1/eigen-3.4.1.tar.gz
    DOWNLOAD_ONLY YES
  )
  if(Eigen_ADDED)
    add_library(Eigen INTERFACE IMPORTED)
    target_include_directories(Eigen INTERFACE ${Eigen_SOURCE_DIR})
  endif()
endif()

find_package(Boost QUIET)
if(TARGET Boost::headers)
  add_library(Hana ALIAS Boost::headers)
else()
  cpmaddpackage(
    NAME Hana
    VERSION 1.93.0
    GIT_REPOSITORY https://github.com/boostorg/hana.git
    GIT_TAG boost-1.93.0
    DOWNLOAD_ONLY YES
  )
  if(Hana_ADDED)
    add_library(Hana INTERFACE IMPORTED)
    target_include_directories(Hana INTERFACE ${Hana_SOURCE_DIR}/include)
  endif()
endif()

set(smooth_version 1.1.0)
cpmaddpackage(
  NAME smooth
  VERSION ${smooth_version}
  GIT_REPOSITORY https://github.com/pettni/smooth.git
  GIT_TAG 201a25a858eb4e6183a174bede8af9d975aff596
  DOWNLOAD_ONLY YES
)
if(smooth_ADDED)
  add_library(smooth INTERFACE IMPORTED)
  target_include_directories(smooth INTERFACE ${CMAKE_CURRENT_BINARY_DIR}/include ${smooth_SOURCE_DIR}/include)
  # Support both generations of smooth's version template.
  block()
    set(CMAKE_PROJECT_VERSION ${smooth_version})
    string(REPLACE "." ";" parts "${smooth_version}")
    list(GET parts 0 CMAKE_PROJECT_VERSION_MAJOR)
    list(GET parts 1 CMAKE_PROJECT_VERSION_MINOR)
    list(GET parts 2 CMAKE_PROJECT_VERSION_PATCH)
    set(PROJECT_VERSION ${smooth_version})
    set(PROJECT_VERSION_MAJOR ${CMAKE_PROJECT_VERSION_MAJOR})
    set(PROJECT_VERSION_MINOR ${CMAKE_PROJECT_VERSION_MINOR})
    set(PROJECT_VERSION_PATCH ${CMAKE_PROJECT_VERSION_PATCH})
    configure_file(
      ${smooth_SOURCE_DIR}/config/version.hpp.in
      ${CMAKE_CURRENT_BINARY_DIR}/include/smooth/version.hpp @ONLY
    )
  endblock()
endif()

cpmaddpackage(
  NAME magic_enum
  VERSION v0.10.0
  GIT_REPOSITORY https://github.com/Neargye/magic_enum.git
  GIT_TAG v0.10.0
  DOWNLOAD_ONLY YES
)
if(magic_enum_ADDED)
  add_library(magic_enum INTERFACE IMPORTED)
  target_include_directories(magic_enum INTERFACE ${magic_enum_SOURCE_DIR}/include)
endif()
