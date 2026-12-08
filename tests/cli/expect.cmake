# Runs EXE with ARGS and fails unless the exit code and output match.
#   cmake -P expect.cmake -DEXE=... -DARGS="a;b" -DEXPECT_CODE=0
#         [-DSTDOUT_REGEX=...] [-DSTDERR_REGEX=...] [-DWORKDIR=...]
if(NOT DEFINED EXE OR NOT DEFINED EXPECT_CODE)
  message(FATAL_ERROR "expect.cmake: EXE and EXPECT_CODE are required")
endif()

if(DEFINED WORKDIR AND NOT WORKDIR STREQUAL "")
  set(_wd WORKING_DIRECTORY "${WORKDIR}")
else()
  set(_wd "")
endif()

execute_process(
  COMMAND "${EXE}" ${ARGS}
  ${_wd}
  RESULT_VARIABLE _code
  OUTPUT_VARIABLE _out
  ERROR_VARIABLE _err)

set(_fail FALSE)
if(NOT "${_code}" STREQUAL "${EXPECT_CODE}")
  message(SEND_ERROR "exit code ${_code}, expected ${EXPECT_CODE}")
  set(_fail TRUE)
endif()
if(DEFINED STDOUT_REGEX AND NOT STDOUT_REGEX STREQUAL "")
  if(NOT _out MATCHES "${STDOUT_REGEX}")
    message(SEND_ERROR "stdout does not match '${STDOUT_REGEX}'")
    set(_fail TRUE)
  endif()
endif()
if(DEFINED STDERR_REGEX AND NOT STDERR_REGEX STREQUAL "")
  if(NOT _err MATCHES "${STDERR_REGEX}")
    message(SEND_ERROR "stderr does not match '${STDERR_REGEX}'")
    set(_fail TRUE)
  endif()
endif()

if(_fail)
  message(STATUS "---- stdout ----\n${_out}")
  message(STATUS "---- stderr ----\n${_err}")
  message(FATAL_ERROR "expectation failed")
endif()
