# Runs EXE with ARGS and fails unless the exit code and output match.
#   cmake -P expect.cmake -DEXE=... -DARGS="a;b" -DEXPECT_CODE=0
#         [-DSTDOUT_REGEX=...] [-DSTDOUT_NOT_REGEX=...] [-DSTDERR_REGEX=...]
#         [-DWORKDIR=...]
# Output is matched with CRLF turned into LF, and the two characters \n in a
# regex stand for a newline (so regexes survive the command line).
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

string(REPLACE "\r\n" "\n" _out "${_out}")
string(REPLACE "\r\n" "\n" _err "${_err}")
foreach(_r STDOUT_REGEX STDOUT_NOT_REGEX STDERR_REGEX)
  if(DEFINED ${_r})
    string(REPLACE "\\n" "\n" ${_r} "${${_r}}")
  endif()
endforeach()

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
if(DEFINED STDOUT_NOT_REGEX AND NOT STDOUT_NOT_REGEX STREQUAL "")
  if(_out MATCHES "${STDOUT_NOT_REGEX}")
    message(SEND_ERROR "stdout matches '${STDOUT_NOT_REGEX}'")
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
