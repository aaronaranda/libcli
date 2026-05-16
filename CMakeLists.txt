cmake_minimum_required(VERSION 4.3.2)

project(
  libcli
  VERSION 0.1.0
  DESCRIPTION "C++26 reflection-driven command-line parser"
  HOMEPAGE_URL "https://github.com/aaronaranda/libcli"
  LANGUAGES CXX)

# Detect whether libcli is the top-level project (vs being consumed via
# add_subdirectory / FetchContent). We only enable testing/install by default
# when we're the top-level project.
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.21)
  # PROJECT_IS_TOP_LEVEL is automatic
else()
  if("${CMAKE_SOURCE_DIR}" STREQUAL "${CMAKE_CURRENT_SOURCE_DIR}")
    set(PROJECT_IS_TOP_LEVEL ON)
  else()
    set(PROJECT_IS_TOP_LEVEL OFF)
  endif()
endif()

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(PROJECT_IS_TOP_LEVEL)
  set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif()

# Modules ##########################################################################################

list(
  APPEND
  CMAKE_MODULE_PATH
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/dependencies)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# Options ##########################################################################################

option(LIBCLI_BUILD_DOCS "Build Doxygen API documentation" OFF)
option(LIBCLI_BUILD_TESTS "Build the test suite" ${PROJECT_IS_TOP_LEVEL})
option(LIBCLI_BUILD_EXAMPLES "Build the example programs" ${PROJECT_IS_TOP_LEVEL})
option(LIBCLI_BUILD_BENCHMARKS "Build the benchmark suite" OFF)
option(LIBCLI_INSTALL "Generate install rules" ${PROJECT_IS_TOP_LEVEL})

# Library ##########################################################################################

add_library(cli INTERFACE)
add_library(libcli::cli ALIAS cli)

target_include_directories(
  cli
  INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

target_compile_features(cli INTERFACE cxx_std_26)
target_compile_options(cli INTERFACE "-freflection")

add_subdirectory(src/cli)

# Optional features ################################################################################

if(LIBCLI_BUILD_DOCS)
  find_package(Doxygen)
  add_subdirectory(docs)
endif()

if(LIBCLI_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

if(LIBCLI_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()

if(LIBCLI_BUILD_BENCHMARKS)
  add_subdirectory(benchmarks)
endif()

# Install ##########################################################################################

if(LIBCLI_INSTALL)
  install(
    TARGETS cli
    EXPORT libcliTargets
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

  install(
    DIRECTORY src/cli
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILES_MATCHING
    PATTERN "*.hpp")

  install(
    EXPORT libcliTargets
    NAMESPACE libcli::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libcli)

  configure_package_config_file(
    cmake/libcliConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/libcliConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libcli)

  write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/libcliConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
    ARCH_INDEPENDENT)

  install(
    FILES
      ${CMAKE_CURRENT_BINARY_DIR}/libcliConfig.cmake
      ${CMAKE_CURRENT_BINARY_DIR}/libcliConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libcli)
endif()
