# One ca_cli --hidden run for parallel.cmake. Captures ca_cli's output and
# writes only to stderr; exits non-zero unless ca_cli exits 0 and its last
# stdout line is "RESULT: PASS ticks=<n>".
#   cmake -P run_one.cmake -DEXE=... -DSCRIPT=... -DPNG=...
execute_process(
  COMMAND "${EXE}" --hidden "${SCRIPT}" "${PNG}"
  RESULT_VARIABLE _code
  OUTPUT_VARIABLE _out
  ERROR_VARIABLE _err)
string(REPLACE "\r\n" "\n" _out "${_out}")
if(NOT "${_code}" STREQUAL "0" OR NOT _out MATCHES "(^|\n)RESULT: PASS ticks=[0-9]+\n?$")
  message(FATAL_ERROR "ca_cli exit code ${_code}, expected 0 and a PASS result\n"
    "---- stdout ----\n${_out}\n---- stderr ----\n${_err}")
endif()
