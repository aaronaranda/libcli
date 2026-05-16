if(NOT DOXYGEN_FOUND)
  message(WARNING "Doxygen not found; skipping docs target.")
  return()
endif()

set(DOXYGEN_INPUT_DIR ${CMAKE_SOURCE_DIR}/src/cli)
set(DOXYGEN_OUTPUT_DIR ${CMAKE_BINARY_DIR}/docs)
set(DOXYGEN_PROJECT_VERSION ${PROJECT_VERSION})
set(DOXYGEN_PROJECT_BRIEF "${PROJECT_DESCRIPTION}")

configure_file(Doxyfile.in ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile @ONLY)

add_custom_target(
  docs
  COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMENT "Generating Doxygen API docs into ${DOXYGEN_OUTPUT_DIR}/html"
  VERBATIM)
