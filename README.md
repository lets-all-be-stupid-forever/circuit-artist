<div align="center">
  
![Image](assets/imgs/logo2.png)

### A Digital Logic Simulation Game 
#### Every Circuit Is An Image
##### [:art: Check the Web Demo](https://lets-all-be-stupid-forever.github.io/circuit-artist/)

[![Steam](https://img.shields.io/badge/Steam-Buy%20On%20Steam-1b2838?logo=steam&logoColor=white)](https://store.steampowered.com/app/3139580)

[![Discord](https://img.shields.io/badge/Discord-Join%20Community-5865F2)](https://discord.gg/McpSTEW5jU)
[![WordPress](https://img.shields.io/badge/WordPress-Blog-21759B?logo=wordpress&logoColor=white)](https://circuitartistgame.com/)
[![License](https://img.shields.io/github/license/lets-all-be-stupid-forever/circuit-artist)](https://github.com/lets-all-be-stupid-forever/circuit-artist/blob/main/LICENSE)
![Linux](https://img.shields.io/badge/Linux-FCC624?logo=linux&logoColor=black)
![macOS](https://img.shields.io/badge/macOS-000000?logo=apple&logoColor=white)
![Windows](https://img.shields.io/badge/Windows-0078D4?logoColor=white)
![C](https://img.shields.io/badge/C-A8B9CC?logo=c&logoColor=black)
![Moddable](https://img.shields.io/badge/Moddable-Lua%20Scripting-2C2D72?logo=lua&logoColor=white)
[![Made with raylib](https://img.shields.io/badge/Made%20with-raylib-f5484a?logo=raylib&logoColor=white)](https://www.raylib.com)



</div>

---

## Game Rules 

- Little pixel triangles are NANDs.
- Black pixels are background.
- Everything else is a wire.


## Screenshots :eyes:

<table>
    <tr>
<td width="33%">
 <img src="https://github.com/lets-all-be-stupid-forever/circuit-artist/blob/main/assets/screenshots/mof3_before.png"/>
 
</td>
<td width="33%">
<img src="https://github.com/lets-all-be-stupid-forever/circuit-artist/blob/main/assets/screenshots/travel.png"/>
</td>
<td width="33%">
<img src="https://github.com/lets-all-be-stupid-forever/circuit-artist/blob/main/assets/screenshots/campaign.png"/>
</td>
        
</tr>
<tr>
<td width="33%">
<img src="https://github.com/user-attachments/assets/0bb1a7d2-9ee1-4059-b794-561d2809948f"/>
</td>
<td width="33%">
<img src="https://github.com/user-attachments/assets/c85ed8f2-d367-43b9-ae3d-49100df4d740"/>
</td>
<td width="33%">
<img src="https://github.com/user-attachments/assets/b5a1b21d-5920-4d14-b2af-e8450a96fb24"/>
</td>
  </tr>
  <tr>
<td width="33%">
<img src="https://github.com/user-attachments/assets/5b655739-0cfd-4bb1-b73f-0f7315160bc0"/>
</td>
<td width="33%">
<img src="https://github.com/user-attachments/assets/361a9a42-3f4a-4043-bb19-6f13ae5758ab"/>
</td>
<td width="33%">
<img src="https://github.com/user-attachments/assets/ca215187-4ad6-4618-9700-dfa31cf6481c"/>
</td>
    </tr>

</table>

## Changes in 1.1 :muscle:

- :wrench: I've reworked the simulation engine to use a variable-delay event-driven simulation taking into account the topology of the wires to create a distance / propagation delay map based on elmore delay calculation for trees. It also takes into account fanout nands, so you have things like the higher the fanout the higher the delay, trees propagating differently then "lines" etc, to a have a more "accurate" simulation so players can play/develop intuition for real circuit design (sort of).

- :mag: The distances are mapped to pixels so players can visualize the wires "propagating" with glow, which I find cool and helps understand how things work. Rendering is done in real time with some shaders.

- :clock930: I've also added a delta-based design on the simulation to allow simulation to be paused and controlled back and forth so players can interact with it. Particularly useful for debugging "cyclic" circuits.

- :cake: Players can also add layers as in photoshop, (up to 3 layers), and layer wires can connect with neighboor layers, although NANDs are only allowed on the bottom layer. Wires on upper layers have a higher "propagation" speed.

- :trophy: Added a lower-pace campaign system so new users can solve problems little by little and learn concepts gradually, testing/refining solutions and tracking progress. It's still on early days, plan to put more stuff later.

- :handbag: I've added an inventory-like UI for placing blueprints so players can build it's library and re-use it, which also adds a new progression dimension to the game.

- :sound: Added a bit of sound to circuits, so when they simulate they will "beep" in function of the circuit activity.

- :godmode: The simulation also is no longer "immediate", players can build their own clocks on sandbox mode by just exploring the delay mechanism. Clocked/Synchronous components won't work for free, need to make them efficient, adding an extra challenge/fun dimension to the game.

- :construction: There's also a simplified energy calculation formula/metric to explore circuit energy efficiency vs speed (even though its still not fully developed yet in the game).

[Check the physics doc for more info (work in progress) ](docs/PHYSICS.md)

## Building

### Windows

For windows, you can use CMake + Visual Studio.

### Linux/MacOS

```
git clone https://github.com/lets-all-be-stupid-forever/circuit-artist.git
cd circuit-artist/
git submodule init
git submodule update
mkdir build
cd build/
cmake ..
make
```

### WASM

First need to install emsdk:

```
cd path/to/emsdk
./emsdk install latest     # only needed the first time
./emsdk activate latest
source ./emsdk_env.sh      # Windows: emsdk_env.bat
```

Then:

```
mkdir b_wasm && cd b_wasm 
emcmake cmake .. -DPLATFORM=Web
emmake make
```

Then the html is generated in b_wasm folder, you can serve it via `python -m http.server` for example.

## Command-line runner (ca_cli)

`ca_cli` runs a level script against a circuit PNG using the game's real simulator and reports whether the level
passes. It opens a small circuit-only window (the game's renderer needs OpenGL, so it needs a desktop session; there is
no headless mode, `--hidden` only hides the window). It is built by default; configure with `-DCA_BUILD_CLI=OFF` to skip
it, and build the target with `cmake --build build --target ca_cli`.

```
ca_cli [options] <script.lua> <design.png>
  --assets DIR     CA asset root (default: $CA_ASSET_DIR, else <exe dir>/../assets, else ../assets from cwd)
  --root DIR       Import/LoadTexture root for the script (default: <assets>/default_mod for built-in levels, else the script's folder)
  --hidden         don't show the window (still created; GL is required)
  --pause          after the result, keep the window open until closed (X or Esc)
  --timeout-ticks N   fail with TIMEOUT after N sim ticks without a verdict (default 10,000,000)
  --timeout-sec S     fail with TIMEOUT after S wall-clock seconds, counted from start-up, so load/compile time is included (default 60)
  -q, --quiet      suppress the engine's own progress printfs (Lua print output is never suppressed)
  -h, --help
```

Script and design paths may be relative (to the working directory) or contain spaces. The asset root can also be set
with the `CA_ASSET_DIR` environment variable. Levels that belong to another mod (scripts that import that mod's files)
need `--root <mod dir>`. `--help` prints the usage to stdout and exits 0 without a `RESULT:` line.

**Result.** The contract is the exit code **and** the matching `RESULT:` line, the last line written to stdout, which
starts at column 0 and is exactly one of the following. Treat a missing `RESULT:` line as an error: a crash, abort or
infrastructure failure may exit with some other code.

| Exit | Last line | Meaning |
|-----:|-----------|---------|
| 0 | `RESULT: PASS ticks=<n>` | the level called `NotifyLevelComplete()` |
| 1 | `RESULT: FAIL ticks=<n>` | the script paused the simulation without completing |
| 2 | `RESULT: CIRCUIT_ERROR <kinds>` | `<kinds>` = any of `DISCONNECTED,CONFLICT,TOOSLOW`, comma-separated, in that order |
| 3 | `RESULT: LUA_ERROR` | script error (text is printed before the result line) |
| 4 | `RESULT: TIMEOUT ticks=<n> sec=<s>` | no verdict within `--timeout-ticks` / `--timeout-sec` |
| 5 | `RESULT: ABORTED` | Esc pressed or the window closed before a verdict |
| 64 | (none) | usage error (message on stderr) |

stdout carries the script's `print` output, engine messages (unless `--quiet`), circuit-error details, Lua error text
and the result line; stderr carries usage errors, `WARNING:` and `note:` lines. Levels that use
`shared/comb_level.lua` (the built-in combinational levels) print `FAIL case <i>: port <name> expected <x> got <y>`
when an output is wrong.

The script runs in the same sandbox as in the game, with the same import roots and image decoding. PASS means the
script called `NotifyLevelComplete()`, so custom levels built on `assets/lua_shared/_combinational_framework.lua` or
`_submit_level.lua`, which do not call it, report FAIL (not supported for now).

Tests are opt-in and need CMake >= 3.12 and a desktop session (every `ca_cli` run needs a GL context, even with
`--hidden`). Configure with `-DCA_CLI_TESTS=ON`, build, then:

```
ctest --test-dir build --output-on-failure        # everything
ctest --test-dir build -L unit                    # unit tests only (no GL)
ctest --test-dir build -LE window                 # everything except cases that open a visible window
```

Labels: `unit` (no GL), `gui` (every `ca_cli` run), `window` (also opens a visible window).
