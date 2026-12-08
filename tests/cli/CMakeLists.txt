# ca_cli tests (built with -DCA_CLI_TESTS=ON). Add end-to-end cases with
# ca_cli_case().
# Labels: unit (no GL), gui (every ca_cli run; needs a GL context, hidden or
# not), window (additionally: opens a visible window).
# Use `ctest -L unit` for the unit tests, `ctest -LE window` to skip windows.
if(CMAKE_VERSION VERSION_LESS 3.12)
  message(FATAL_ERROR "ca_cli tests need CMake >= 3.12 (CONFIGURE_DEPENDS, RESULTS_VARIABLE)")
endif()

add_executable(test_cli_args test_cli_args.c)
target_link_libraries(test_cli_args ca_cli_core)
add_test(NAME cli_args_unit COMMAND test_cli_args)
set_tests_properties(cli_args_unit PROPERTIES LABELS unit)

add_executable(test_cli_paths test_cli_paths.c)
target_link_libraries(test_cli_paths ca_cli_core)
add_test(NAME cli_paths_unit COMMAND test_cli_paths)
set_tests_properties(cli_paths_unit PROPERTIES LABELS unit)

add_executable(test_cli_out test_cli_out.c)
target_link_libraries(test_cli_out ca_cli_core)
add_test(NAME cli_out_unit COMMAND test_cli_out)
set_tests_properties(cli_out_unit PROPERTIES LABELS unit)

# ca_cli_case(NAME EXPECT_CODE ARGS... [STDOUT_REGEX r] [STDOUT_NOT_REGEX r]
#             [STDERR_REGEX r] [WORKDIR d] [WINDOW])
# Runs ca_cli with ARGS and checks the exit code and optional output regexes
# (see expect.cmake: the two characters \n in a regex mean a newline).
function(ca_cli_case name expect_code)
  cmake_parse_arguments(C "WINDOW" "STDOUT_REGEX;STDOUT_NOT_REGEX;STDERR_REGEX;WORKDIR"
    "ARGS;ENV" ${ARGN})
  add_test(NAME cli_${name}
    COMMAND ${CMAKE_COMMAND}
      "-DEXE=$<TARGET_FILE:ca_cli>"
      "-DARGS=${C_ARGS}"
      "-DEXPECT_CODE=${expect_code}"
      "-DSTDOUT_REGEX=${C_STDOUT_REGEX}"
      "-DSTDOUT_NOT_REGEX=${C_STDOUT_NOT_REGEX}"
      "-DSTDERR_REGEX=${C_STDERR_REGEX}"
      "-DWORKDIR=${C_WORKDIR}"
      -P ${CMAKE_CURRENT_SOURCE_DIR}/expect.cmake)
  set_tests_properties(cli_${name} PROPERTIES TIMEOUT 300 LABELS gui)
  if(C_ENV)
    set_tests_properties(cli_${name} PROPERTIES ENVIRONMENT "${C_ENV}")
  endif()
  if(C_WINDOW)
    set_property(TEST cli_${name} APPEND PROPERTY LABELS window)
  endif()
endfunction()

ca_cli_case(usage_noargs 64 STDERR_REGEX "usage|ca_cli \\[options\\]")
ca_cli_case(help 0 ARGS --help STDOUT_REGEX "--timeout-ticks")
ca_cli_case(missing_png 64
  ARGS "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt" "${CMAKE_CURRENT_SOURCE_DIR}/no_such.png"
  STDERR_REGEX "cannot read")
ca_cli_case(missing_script 64
  ARGS "${CMAKE_CURRENT_SOURCE_DIR}/no_such.lua" "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt"
  STDERR_REGEX "cannot read")
ca_cli_case(script_is_directory 64
  ARGS "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt"
  STDERR_REGEX "cannot read")

# Run pipeline (spec 6.2-6.6). All runs use --hidden. In the regexes below,
# "\\n" reaches expect.cmake as the two characters \n (= newline there).
set(_src ${PROJECT_SOURCE_DIR})
set(_fix ${CMAKE_CURRENT_SOURCE_DIR}/fixtures)
set(_kernels ${_src}/assets/default_mod/levels/kernels)
set(_and_png ${_src}/campaign_solutions/01_basics1/and.png)
# The last stdout line is "RESULT: PASS ticks=<n>", starting at column 0.
set(_pass_re "^(.*\\n)?RESULT: PASS ticks=[0-9]+\\n?$")

# Golden runs: every campaign solution against its level script. These two PNGs
# are unknown levels with no level script; disregarded (the user, 2026-12-07).
# Any other PNG without a matching kernel script is an error.
set(_golden_skip 05_aplusb/absval.png 06_shifter/rotorv.png)
file(GLOB _golden_pngs CONFIGURE_DEPENDS ${_src}/campaign_solutions/*/*.png)
foreach(_png ${_golden_pngs})
  get_filename_component(_name ${_png} NAME_WE)
  get_filename_component(_dir ${_png} DIRECTORY)
  get_filename_component(_dir ${_dir} NAME)
  if("${_dir}/${_name}.png" IN_LIST _golden_skip)
    continue()
  endif()
  if(NOT EXISTS ${_kernels}/${_name}.lua)
    message(FATAL_ERROR "ca_cli: no level script for ${_dir}/${_name}.png; "
      "add it to _golden_skip if it is not a known level")
  endif()
  ca_cli_case(golden_${_dir}_${_name} 0
    ARGS --hidden ${_kernels}/${_name}.lua ${_png}
    STDOUT_REGEX "${_pass_re}")
endforeach()

ca_cli_case(xor_on_and_level 1
  ARGS --hidden ${_kernels}/and.lua ${_src}/campaign_solutions/01_basics1/xor.png
  STDOUT_REGEX "FAIL case [0-9]+: port [A-Za-z0-9_]+ expected [^ ]+ got [^ ]+\\n(.*\\n)?RESULT: FAIL ticks=[0-9]+\\n?$")
ca_cli_case(lua_syntax_error 3
  ARGS --hidden ${_fix}/syntax_error.lua ${_and_png}
  STDOUT_REGEX "LUA ERROR:.*\\nRESULT: LUA_ERROR\\n?$")
ca_cli_case(timeout_ticks 4
  ARGS --hidden --timeout-ticks 100000 ${_fix}/never_pauses.lua ${_and_png}
  STDOUT_REGEX "(^|\\n)RESULT: TIMEOUT ticks=[0-9]+ sec=[0-9]+[.][0-9]\\n?$")
ca_cli_case(quiet_keeps_lua_print 0
  ARGS --hidden -q --root ${_src}/assets/default_mod ${_fix}/prints_on_setup.lua ${_and_png}
  STDOUT_REGEX "(^|\\n)hello from setup\\n(.*\\n)?RESULT: PASS ticks=[0-9]+\\n?$"
  STDOUT_NOT_REGEX "num_nands=")
ca_cli_case(user_script_root 0
  ARGS --hidden --root ${_src}/assets/default_mod "${_fix}/user dir/user_and.lua" ${_and_png}
  STDOUT_REGEX "${_pass_re}")
ca_cli_case(user_script_no_root 3
  ARGS --hidden "${_fix}/user dir/user_and.lua" ${_and_png}
  STDOUT_REGEX "LUA ERROR:.*shared/comb_level.lua.*\\nRESULT: LUA_ERROR\\n?$")
ca_cli_case(root_missing 64
  ARGS --hidden --root ${_fix}/no_such_root ${_kernels}/and.lua ${_and_png}
  STDERR_REGEX "--root directory not found")
# CA_DATA_DIR below a regular file can't be created: infrastructure error, not FAIL.
ca_cli_case(data_dir_unusable 64
  ENV "CA_DATA_DIR=${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt/data"
  ARGS --hidden ${_kernels}/and.lua ${_and_png}
  STDERR_REGEX "cannot create data directory")
# --pause with no window ever shown (Lua error at load).
ca_cli_case(pause_no_window_note 3
  ARGS --pause ${_fix}/syntax_error.lua ${_and_png}
  STDOUT_REGEX "\\nRESULT: LUA_ERROR\\n?$"
  STDERR_REGEX "note: --pause ignored [(]no window was shown[)]")
ca_cli_case(relative_paths 0
  WORKDIR ${CMAKE_CURRENT_SOURCE_DIR}
  ARGS --hidden "fixtures/user dir/user_and.lua" ../../campaign_solutions/01_basics1/and.png
       --root ../../assets/default_mod
  STDOUT_REGEX "${_pass_re}")
ca_cli_case(rgb_png 0
  ARGS --hidden ${_kernels}/and.lua ${_fix}/and_rgb.png
  STDOUT_REGEX "${_pass_re}"
  STDERR_REGEX "WARNING: PNG is not 8-bit RGBA")
ca_cli_case(odd_size_png 0
  ARGS --hidden ${_kernels}/and.lua ${_fix}/and_odd.png
  STDOUT_REGEX "${_pass_re}")
ca_cli_case(disconnected 2
  ARGS --hidden ${_kernels}/and.lua ${_fix}/and_disconnected.png
  STDOUT_REGEX "\\nDISCONNECTED at 2,12\\n(.*\\n)?RESULT: CIRCUIT_ERROR DISCONNECTED\\n?$")
ca_cli_case(conflict 2
  ARGS --hidden ${_kernels}/and.lua ${_fix}/conflict.png
  STDOUT_REGEX "\\nCONFLICT at [0-9]+,[0-9]+\\n(.*\\n)?RESULT: CIRCUIT_ERROR ([A-Z]+,)*CONFLICT(,[A-Z]+)*\\n?$")

# Window (spec 6.7): the first two open a visible window.
ca_cli_case(visible_window_pass 0 WINDOW
  ARGS ${_kernels}/and.lua ${_and_png}
  STDOUT_REGEX "${_pass_re}")
ca_cli_case(visible_circuit_error 2 WINDOW
  ARGS ${_kernels}/and.lua ${_fix}/conflict.png
  STDOUT_REGEX "(^|\\n)RESULT: CIRCUIT_ERROR ([A-Z]+,)*CONFLICT(,[A-Z]+)*\\n?$")
ca_cli_case(pause_hidden_note 0
  ARGS --hidden --pause ${_kernels}/and.lua ${_and_png}
  STDOUT_REGEX "${_pass_re}"
  STDERR_REGEX "note: --pause ignored with --hidden")

# Two runs at once with CA_DATA_DIR unset (both use the default temp data dir).
add_test(NAME cli_parallel_runs
  COMMAND ${CMAKE_COMMAND}
    "-DEXE=$<TARGET_FILE:ca_cli>"
    "-DSCRIPT=${_kernels}/adder4bit.lua"
    "-DPNG=${_src}/campaign_solutions/05_aplusb/adder4bit.png"
    "-DWORKDIR=${CMAKE_CURRENT_BINARY_DIR}/parallel_wd"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/parallel.cmake)
set_tests_properties(cli_parallel_runs PROPERTIES TIMEOUT 300)
