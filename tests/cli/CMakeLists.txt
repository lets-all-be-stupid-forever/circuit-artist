# ca_cli tests. Add end-to-end cases with ca_cli_case().

add_executable(test_cli_args test_cli_args.c)
target_link_libraries(test_cli_args ca_cli_core)
target_include_directories(test_cli_args PRIVATE ${PROJECT_SOURCE_DIR}/src)
add_test(NAME cli_args_unit COMMAND test_cli_args)

add_executable(test_cli_paths test_cli_paths.c)
target_link_libraries(test_cli_paths ca_cli_core)
target_include_directories(test_cli_paths PRIVATE ${PROJECT_SOURCE_DIR}/src)
add_test(NAME cli_paths_unit COMMAND test_cli_paths)

add_executable(test_cli_out test_cli_out.c)
target_link_libraries(test_cli_out ca_cli_core)
target_include_directories(test_cli_out PRIVATE ${PROJECT_SOURCE_DIR}/src)
add_test(NAME cli_out_unit COMMAND test_cli_out)

# ca_cli_case(NAME EXPECT_CODE ARGS... [STDOUT_REGEX r] [STDERR_REGEX r] [WORKDIR d])
# Runs ca_cli with ARGS and checks the exit code and optional output regexes.
function(ca_cli_case name expect_code)
  cmake_parse_arguments(C "" "STDOUT_REGEX;STDERR_REGEX;WORKDIR" "ARGS" ${ARGN})
  add_test(NAME cli_${name}
    COMMAND ${CMAKE_COMMAND}
      "-DEXE=$<TARGET_FILE:ca_cli>"
      "-DARGS=${C_ARGS}"
      "-DEXPECT_CODE=${expect_code}"
      "-DSTDOUT_REGEX=${C_STDOUT_REGEX}"
      "-DSTDERR_REGEX=${C_STDERR_REGEX}"
      "-DWORKDIR=${C_WORKDIR}"
      -P ${CMAKE_CURRENT_SOURCE_DIR}/expect.cmake)
  set_tests_properties(cli_${name} PROPERTIES TIMEOUT 300)
endfunction()

ca_cli_case(usage_noargs 64 STDERR_REGEX "usage|ca_cli \\[options\\]")
ca_cli_case(help 0 ARGS --help STDOUT_REGEX "--timeout-ticks")
ca_cli_case(missing_png 64
  ARGS "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt" "${CMAKE_CURRENT_SOURCE_DIR}/no_such.png"
  STDERR_REGEX "cannot read")
