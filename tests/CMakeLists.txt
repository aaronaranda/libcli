find_package(googletest REQUIRED)
include(GoogleTest)


add_executable(cli-tests)
target_link_libraries(cli-tests PUBLIC cli GTest::gtest_main)

if(CODE_COVERAGE)
  include(code-coverage)
  append_coverage_compiler_flags()

  setup_target_for_coverage_gcovr_html(
    NAME
    cli-tests-coverage
    EXECUTABLE
    ctest
    -j
    ${PROCESSOR_COUNT}
    EXCLUDE
    "build/*"
    "tests/*"
    DEPENDENCIES
    cli-tests)
endif()

file(GLOB_RECURSE ALL_TESTS "test_*.cpp")
target_sources(cli-tests PUBLIC ${ALL_TESTS})
gtest_discover_tests(cli-tests SOURCES ${ALL_TESTS})

add_custom_target(
  clean_coverage_data
  COMMAND ${CMAKE_COMMAND} -E echo "Cleaning up stale .gcda files…"
  COMMAND find ${CMAKE_BINARY_DIR} -type f -name '*.gcda' -delete)

add_dependencies(cli-tests clean_coverage_data)   
