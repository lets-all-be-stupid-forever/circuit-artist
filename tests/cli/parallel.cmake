# Starts two ca_cli runs of the same level at once and requires both to pass.
# execute_process runs its COMMANDs concurrently as a pipeline, so each COMMAND
# is a run_one.cmake wrapper that captures ca_cli's stdout itself and writes
# nothing to stdout (no write into a pipe the next process never reads, so no
# SIGPIPE on POSIX). CA_DATA_DIR is unset so both use the default temp data
# dir; the working directory must stay empty.
#   cmake -P parallel.cmake -DEXE=... -DSCRIPT=... -DPNG=... -DWORKDIR=...
unset(ENV{CA_DATA_DIR})
file(REMOVE_RECURSE "${WORKDIR}")
file(MAKE_DIRECTORY "${WORKDIR}")
set(_run "${CMAKE_COMMAND}" "-DEXE=${EXE}" "-DSCRIPT=${SCRIPT}" "-DPNG=${PNG}"
  -P "${CMAKE_CURRENT_LIST_DIR}/run_one.cmake")
execute_process(
  COMMAND ${_run}
  COMMAND ${_run}
  WORKING_DIRECTORY "${WORKDIR}"
  RESULTS_VARIABLE _codes
  OUTPUT_VARIABLE _out
  ERROR_VARIABLE _err)
file(GLOB _left "${WORKDIR}/*")
if(NOT "${_codes}" STREQUAL "0;0" OR _left)
  message(STATUS "---- stdout ----\n${_out}")
  message(STATUS "---- stderr (both runs) ----\n${_err}")
  message(FATAL_ERROR "exit codes '${_codes}' (expected '0;0'); files left in cwd: '${_left}'")
endif()
