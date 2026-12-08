#ifndef CA_CLI_OUT_H
#define CA_CLI_OUT_H

#include <lua.h>
#include <stdbool.h>
#include <stdio.h>

// Null device path, for reopening stdout.
#ifdef _WIN32
#define CLI_NULL_DEV "NUL"
#else
#define CLI_NULL_DEV "/dev/null"
#endif

// out/err are used for every CLI write (tests pass tmpfile()s). Resets the
// "last byte written" tracking used by cli_out_result.
void cli_out_init(FILE* out, FILE* err);

// Dups the process stdout to a new unbuffered FILE* and returns it. If quiet,
// C stdout is then reopened onto the null device so engine printfs vanish.
// Returns NULL on failure.
FILE* cli_out_take_stdout(bool quiet);

void cli_out_write(const char* s, size_t n);
void cli_out_printf(const char* fmt, ...);

// Writes '\n' first if output was written and did not end in one, then
// "RESULT: <text>\n", and flushes.
void cli_out_result(const char* fmt, ...);

// Ends the output: later cli_out writes (including Lua print) are dropped, so
// the result line stays the last line. cli_out_init starts it again.
void cli_out_end(void);

void cli_err_printf(const char* fmt, ...);

// Lua print replacement: tostring each arg, '\t' between, '\n' at the end.
int cli_lua_print(lua_State* L);

#endif
