#ifndef CA_LEVEL_H
#define CA_LEVEL_H

#include <lua.h>

#include "buffer.h"
#include "common.h"
#include "game_registry.h"
#include "pin_spec.h"
#include "sim.h"
#include "status.h"
#include "stdbool.h"

Status lua_level_create(LevelAPI* lvl, LevelDef* ldef);

// If fn is non-NULL, init_level_lua registers it as the global "print" of every
// new level state. The game never sets it (behaviour unchanged); ca_cli does.
void lua_level_set_print_hook(lua_CFunction fn);

#endif
