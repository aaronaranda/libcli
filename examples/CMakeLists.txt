# Each example is a tiny standalone program demonstrating one feature area.
# Add new ones by appending to this list — they're built with the same options.
set(LIBCLI_EXAMPLES
    01_hello
    02_flags
    03_validation
    04_subcommands
    05_advanced)

foreach(example IN LISTS LIBCLI_EXAMPLES)
  add_executable(example_${example} ${example}.cpp)
  target_link_libraries(example_${example} PRIVATE libcli::cli)
  set_target_properties(example_${example} PROPERTIES OUTPUT_NAME ${example})
endforeach()
