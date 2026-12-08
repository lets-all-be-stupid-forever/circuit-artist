# Starts two ca_cli runs of the same level at once (execute_process runs its
# COMMANDs concurrently) and requires both to exit 0. CA_DATA_DIR is unset so
# both use the default temp data dir; the working directory must stay empty.
#   cmake -P parallel.cmake -DEXE=... -DSCRIPT=... -DPNG=... -DWORKDIR=...
unset(ENV{CA_DATA_DIR})
file(REMOVE_RECURSE "${WORKDIR}")
file(MAKE_DIRECTORY "${WORKDIR}")
execute_process(
  COMMAND "${EXE}" --hidden "${SCRIPT}" "${PNG}"
  COMMAND "${EXE}" --hidden "${SCRIPT}" "${PNG}"
  WORKING_DIRECTORY "${WORKDIR}"
  RESULTS_VARIABLE _codes
  OUTPUT_VARIABLE _out
  ERROR_VARIABLE _err)
file(GLOB _left "${WORKDIR}/*")
if(NOT "${_codes}" STREQUAL "0;0" OR _left)
  message(STATUS "---- stdout (second run) ----\n${_out}")
  message(STATUS "---- stderr ----\n${_err}")
  message(FATAL_ERROR "exit codes '${_codes}' (expected '0;0'); files left in cwd: '${_left}'")
endif()
