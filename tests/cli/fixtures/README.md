# ca_cli test fixtures

Used by `tests/cli/CMakeLists.txt`.

## Level scripts

- `syntax_error.lua`: the single line `this is not lua` (load fails, LUA_ERROR).
- `never_pauses.lua`: declares the same ports as `kernels/and.lua` (`a`, `b` in; `a_and_b` out) but `_Update`
  never calls `Pause()` or `NotifyLevelComplete()`, so a run only ends by timeout.
- `prints_on_setup.lua`: `kernels/and.lua` whose `_Setup` also does `print("hello from setup")` (wraps the
  `_Setup` that `shared/comb_level.lua` defines). Needs `--root <assets>/default_mod`.
- `user dir/user_and.lua` (the directory name has a space): an exact copy of `kernels/and.lua`. Its
  `Import "shared/comb_level.lua"` resolves only with `--root <assets>/default_mod`.

## PNGs

All made from `campaign_solutions/01_basics1/and.png` (8x32, RGBA, black `(0,0,0,255)` background, white
`(255,255,255,255)` wires) with Python and Pillow. All are RGBA except `and_rgb.png`. Coordinates are `(x, y)`.

- `and_rgb.png`: `and.png` converted to 3-channel RGB (`Image.convert("RGB")`).
- `and_odd.png`: `and.png` pasted at `(0, 0)` on an 11x37 black RGBA canvas (3 black columns right, 5 black rows
  bottom), so the CLI must pad it to a multiple of 8 as the game does.
- `and_disconnected.png`: `and.png` with pixel `(2, 12)` set to black. That pixel is an input socket of the first
  NAND (core at `(2,14) (4,14) (3,15)`, inputs at `(2,12)` and `(4,12)`). A NAND socket whose pixel is not on a wire
  is a hard DISCONNECTED error (`wire_graph.c`, socket loop: `wire_img[idx] == -1` with `i < 2 * num_nands`).
  Expected line: `DISCONNECTED at 2,12`.
- `conflict.png`: `and.png` with white pixels added at `(5,17) (6,17) (6,18)..(6,22) (4,22) (5,22)`, joining the
  first NAND's output wire (row 17) to the second NAND's output wire (row 22) through column 6, outside both
  NAND pattern boxes. One wire with two NAND drivers is a CONFLICT (`wire_graph.c`, driver loop). Expected lines:
  `CONFLICT at 3,17` and `CONFLICT at 3,22`.

Steps (Python, Pillow):

```python
from PIL import Image
src = Image.open("campaign_solutions/01_basics1/and.png").convert("RGBA")
BLACK, WIRE = (0, 0, 0, 255), (255, 255, 255, 255)
src.convert("RGB").save("and_rgb.png")
odd = Image.new("RGBA", (src.width + 3, src.height + 5), BLACK); odd.paste(src, (0, 0)); odd.save("and_odd.png")
dis = src.copy(); dis.putpixel((2, 12), BLACK); dis.save("and_disconnected.png")
con = src.copy()
for p in [(5, 17), (6, 17)] + [(6, y) for y in range(18, 23)] + [(4, 22), (5, 22)]:
    con.putpixel(p, WIRE)
con.save("conflict.png")
```
