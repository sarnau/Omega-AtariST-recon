# OMEGA Playfield Rendering — how the battlefield is drawn and updated

This document describes how `OMEGA.PRG` draws and incrementally refreshes the
battle playfield while the simulation is running. All references are grounded
in the Ghidra decompilation at the given virtual addresses (TEXT base
`0x10000`). A shared summary of the p-code VM is in `OPCODE_DISASSEMBLY.md`.

## 1. Screen layout and display modes

The SDM arena uses an Atari ST 320×200 low-resolution screen. The battlefield
panel is a **9×9 tile window** at the left of the screen. Each tile is 8×8
pixels, so the viewport is 72×72 pixels. The right side holds the status
panel (bargraphs, compass LEDs, tank-name label, enemy marker).

Three display modes are selectable at any time during a battle:

| Mode | Constant | What's drawn |
|---|---|---|
| **Battlefield** | `SIMULATION_DISPLAY_BATTLEFIELD` | 9×9 zoomed tile view centred on the tracked tank, plus all tank/HQ/projectile sprites |
| **Satellite**   | `SIMULATION_DISPLAY_SATELLITE`   | 64×64-pixel bird's-eye map of the whole battlefield, with blinking tank pixels |
| **Text only**   | `SIMULATION_DISPLAY_TEXT_ONLY`   | Battlefield panel is wiped and replaced with 3 short status strings (used to turn off graphics for speed) |

The active mode is returned by `SIM_get_display_mode()`. The menu handlers
that flip between them are `CSM_toggle_graphics_display` (`0x00018ab0`),
`CSM_toggle_satellite_view` (`0x00018b10`), and
`CSM_toggle_display_numbers` (`0x00018ad0`).

## 2. Battlefield data structures

### `gBattlefield` — the tile array

The map is a single row-major 64×64 byte array at the global
`gBattlefield[0]`. Rows are stored consecutively, so a cell at `(y, x)` is
indexed by `gBattlefield[0][x + (y << 6)]`.

Each byte packs two fields:

| Bits | Meaning |
|---|---|
| 0..6 | **Tile index** (0–127) into the TERRAIN.TLB library, e.g. `TILE_CRATER`, `TILE_HQ_PYRAMID`, `TILE_BRIDGE_NS`, `TILE_DAMAGED_STUMP`, `TILE_WATER_DEEP` |
| 7    | `TILE_FLAG_TANK` — set if a living tank currently occupies this square |

`SIM_battlefield_remove_all_tankmarkers` (`0x0003041a`) clears the flag
across all 4096 cells in one pass (`*bp &= 0x7f`), and
`SIM_battlefield_mark_field_with_tank` (`0x000321e4`) sets it for an
individual cell. This allows the per-cell "is a tank here?" check to be done
in constant time against the tile byte itself, without scanning every tank.

### Lookup tables

* `cSimCPU_BattlefieldTile2Type[128]` — classifies each tile index as
  `OBJECT_TYPE_NONE`, `OBJECT_TYPE_TREE`, `OBJECT_TYPE_WATER`,
  `OBJECT_TYPE_CRATER`, `OBJECT_TYPE_HOUSES_HQ`, or
  `OBJECT_TYPE_BUILDINGS_BARRIERS`. Used both by the scanner and by collision
  damage in `SIM_tank_process_move`.
* `cSimCPU_Tile_Color_Satellite[128]` — one ST palette index per tile, used by
  the satellite draw to render a 1-pixel summary of each tile.
* `cSimCPU_TankDir2YOffset` / `cSimCPU_TankDir2XOffset` — 8-entry Δy/Δx tables
  for the 8 compass directions. Used by the fire-in-direction opcodes and by
  the projectile direction calculator.
* `cSimCPU_TankProjectileSpeedY/X` — per-direction start offsets for
  projectile animations.
* `cProjectileImageIndex` — per-weapon base index into TANKS.TLB for
  projectile sprite selection.

### Tile/sprite library

Tiles and tank sprites come from two tile-library groups:

* **`GROUPIDX_TERRAIN_TLB`** — the 96-tile terrain set loaded from
  `TERRAIN.TLB` by `fileio_read_tile_library` (`0x0002628e`).
* **`GROUPIDX_TANKS_TLB`** — tank bodies (indices 0..7 for the 8 body
  orientations), gun turrets (8..15), scanner-cone overlays (16..23),
  projectile frames (24..n), and the explosion sprite (index `0x2c`).

All tile rendering goes through `blt_render_tile(y, x, group, offset)` at
`0x00027208`, which:

1. Calls `Screen_scale_coordinates` to turn the virtual y/x into physical
   pixel coordinates (they are stored with a fixed offset — see §3).
2. Calls `blt_render_group_element` → `blt_render_standard_element` →
   `blt_render_by_format`, which dispatches based on the tile's encoding
   (direct bitmap, RLE, multi-sprite, composite, group) to the matching
   low-level blitter.

The whole render stack ultimately calls `blt_blit_bytes_masked` /
`blt_blit_words_masked` (`0x0003a424` / `0x0003aa34`) against the current
draw target.

## 3. Coordinate systems

OMEGA mixes three coordinate systems which the render helpers convert between:

1. **Tile coordinates** — integer `(y, x)` on the 64×64 map.
2. **Virtual screen coordinates** — stored with the constant `8000` offset
   (e.g. `8013` is the top of the battlefield panel; `8008` is its left edge;
   `8085` is the bottom; `8080` is the right edge). These constants appear
   unchanged throughout the codebase and are the "logical" coordinates the
   draw API accepts.
3. **Physical pixel coordinates** — derived by `Screen_scale_coordinates`
   (`0x0003be24`) inside `blt_render_tile`. The scaling converts virtual-8000
   coordinates into actual ST screen addresses, which is how OMEGA supports a
   full-screen mode toggle.

Converters:

* `SIM_tank_TilePos2ScreenCoord(yt, xt, &y, &x)` (`0x00030518`) — tile →
  virtual screen. The formula is:
  ```
  x =  (xt - trackedTank_tileX) * 8 + 8008
  y = ((yt - trackedTank_tileY) + 1) * 8 + 8013
  ```
  The viewport origin always keeps the tracked tank near the centre; the
  anchoring is computed by `SIM_tracked_tank_get_tile_x/y`, which clamp the
  raw tank position to `max(tankX - 4, -3)` (the clamp is why the viewport
  can partially leave the map at the edges — off-map cells are simply not
  drawn).
* `SIM_tracked_tank_to_screencoord(y, x, &yt, &xt)` (`0x000304d0`) — virtual
  screen → tile (the inverse).
* `SIM_coord_is_visible_on_mapview(y, x)` (`0x000303b4`) — returns true iff
  `(y, x)` is outside the current 9×9 window. **Beware**: the function is
  named "is_visible" but it actually returns true when **not** visible;
  callers invert with `if (!…)`.
* `SIM_projectile_is_visible(y, x)` (`0x00030984`) — works in virtual screen
  coords, not tile coords, and has the same inverted polarity.

## 4. Per-tick rendering pipeline

The simulation main loop is `SIM_opcode_processing` (`0x0002c496`). It runs
the p-code VM, movement, and scanner updates, but it does **not** call the
renderer directly. Drawing is driven two ways:

1. **State-triggered writes.** Individual opcodes and helpers that change
   something on the map call a targeted redraw for the affected cell(s),
   never the whole screen. Examples:
   * `SIM_change_tile(y, x, newTile)` calls
     `SIM_tank_draw_map_or_satellite(y, x, DRAW_TANK)` after writing to
     `gBattlefield[0]`.
   * `SIM_tank_set_to_new_position` (inside `SIM_tank_process_move`) updates
     the tank bookkeeping and then calls the redraw for both the old and new
     tiles.
   * `SIM_projectile_draw` saves the screen, animates the projectile pixel
     by pixel, redraws only the 4 tiles the projectile might overlap, and
     then restores.
2. **Full redraws on mode changes.** `SIM_simulation_render_all` (`0x0003167c`)
   repaints from scratch when the player toggles Satellite/Text-only mode,
   when a new battle starts, or after a dialog closes and needs to uncover
   the playfield.

### `SIM_simulation_render_all` (`0x0003167c`)

```c
mode = SIM_get_display_mode();
if (mode == BATTLEFIELD) {
    SIM_map_draw_battlefield(0, true);
    SIM_tank_render_all();
}
else if (mode == TEXT_ONLY) {
    SIM_screen_save();                        // flip to back buffer
    blt_fill_rect(8013, 8008, 8085, 8080, BLACK);
    // print 3 status lines via printf_to_scr_sp
    SIM_screen_restore();                     // flip back
}
else /* SATELLITE */ {
    SIM_screen_restore();
    SIM_satellite_map_draw();
}
```

Tanks, projectiles, and tile damage are layered on top by the state-triggered
calls; the renderer does not hold any persistent scene graph.

## 5. Drawing the 9×9 battlefield window

`SIM_map_draw_battlefield(forceRedraw, scrRestoreFlag)` (`0x0003059e`) is the
terrain half of the battlefield view. It:

1. Flips drawing to the back buffer via `SIM_screen_save` (`0x00030470`,
   which calls `blt_save_screen` and sets the back-buffer draw target).
2. Wipes the panel to black with `blt_fill_rect(8013, 8008, 8085, 72, 0)`.
3. Computes the top-left tile `(ty, tx)` of the viewport from
   `SIM_tracked_tank_get_tile_y/x`.
4. Walks a 9×9 window `(y, x) ∈ [ty..ty+9) × [tx..tx+9)`, computing screen
   offsets `(y2, x2)` with a step of 8 pixels per tile. For each cell in
   range it:
   * reads the tile byte with the `& 0x7f` mask (stripping the tank flag),
   * calls `blt_render_tile(y2, x2, GROUPIDX_TERRAIN_TLB, tileIndex)`,
   * if the "plop mode" (SIMULATION_OPTIONS_PLOB_MODE) and
     DISPLAY_BLOCKS flags allow it, draws an XOR highlight via
     `SIM_draw_tile_selection(y, x)` when the cell matches the current tank
     position or has the tile-block marker bit set.
5. If `forceRedraw` is non-zero, redraws the block-configuration overlay
   (`blockconfig_draw(false)`).
6. `SIM_screen_restore` (`0x0003044a`) copies the back buffer to the visible
   page.

Off-map cells (outside the 64×64 map) are skipped entirely via
`SIM_coord_is_valid_range`. They stay black from step 2.

## 6. Drawing tanks

### `SIM_tank_render_all` (`0x00031896`)

Iterates all tanks in `gSIMCPU_File.numberOfTanks`. For each:

1. `SIM_tracked_tank_update_variables(tankIndex)` copies the tank's
   `TANKX/TANKY/TANKDIR/GUNDIR` into the globals
   `gSim_TrackedTankX/Y/Dir/GunDir` (despite the name, this is used as a
   temporary register block by the renderer, not just for the
   user-selected tank).
2. If the tile is on-screen, calls
   `SIM_tank_render_in_battlefield(y, x, dir, gunDir, tankIndex, false)`.

### `SIM_tank_render_in_battlefield` (`0x0003178e`)

```c
SIM_tank_TilePos2ScreenCoord(y, x, &ys, &xs);
if (redrawTile)  // caller wants terrain restored first
    blt_render_tile(ys, xs, TERRAIN_TLB, tile & 0x7f);

if (!ISDEAD) {
    if (SHOW_NUMBERS option is off) {
        bodyIdx = (dir == 0 ? 7 : dir - 1);     // TANKS_TLB 0..7
        blt_render_tile(ys, xs, TANKS_TLB, bodyIdx);
        gunIdx  = (gun == 0 ? u4  : gun + 7);   // TANKS_TLB 8..15
        blt_render_tile(ys, xs, TANKS_TLB, gunIdx);
    } else {
        printf_to_scr(ys - 6, xs, STANDARD, "%02d", tankIndex + 1);
    }
}
```

A live tank is therefore **two overlaid sprites**: body (direction 0–7) and
gun turret (direction 0–7). If the player has toggled "show numbers" instead
of graphics (via `CSM_toggle_display_numbers`), the body+gun pair is
replaced by the two-digit tank slot printed at the same screen position.
Dead tanks render neither — they appear only as a crater tile (set by
`SIM_tank_damage_battlefield_tile`).

### `SIM_tank_redraw` (`0x0003174c`)

Thin wrapper used by incremental updates: refresh the tracked-tank globals,
then call `SIM_tank_render_in_battlefield(…, redrawTile = true)`. Passing
`redrawTile=true` first re-blits the terrain underneath, erasing whatever was
there (enemy sprite, crater, etc.) before drawing the tank on top.

### `SIM_tank_draw_map_or_satellite(y, x, mode)` (`0x000307d2`)

This is the single-point refresh called by every cell mutation. It does the
correct thing for all three display modes:

```c
if (tank is currently invisible /* off-map or in text-only mode */) {
    if (!satellite_view_option) return;      // nothing to draw
    SIM_satellite_draw_pixel(y, x);          // 1-pixel satellite update
} else if (coord is on-screen) {
    tankIdx = (mode == DRAW_TANK) ? SIM_tank_find_on_tile(y, x) : 0;
    SIM_tank_TilePos2ScreenCoord(y, x, &sy, &sx);
    if (tankIdx == 0)
        blt_render_tile(sy, sx, TERRAIN_TLB, tile & 0x7f);
    else
        SIM_tank_redraw(tankIdx - 1, true);   // redraws tile then tank+gun
}
```

In the battlefield mode this is the only cell-level repaint path: whether the
cell had a tank, terrain, crater, or HQ, the same function re-blits the right
thing.

## 7. Drawing the HQ

`SIM_draw_HQ` (`0x0003220a`) paints both team HQs on top of the tile layer.
For each of the two HQ positions in `gSIMCPU_File.HQx/HQy`:

* skip if the position is `(0,0)` (i.e. not placed),
* skip if the tile is off the viewport,
* otherwise `blt_render_tile(ys, xs, TERRAIN_TLB, TILE_HQ_PYRAMID)`.

HQ destruction is modelled in `SIM_tank_damage_battlefield_tile` (`0x000288b0`)
which turns the HQ tile into `TILE_DAMAGED_HQ` and clears the owning team's
`teamMemberCount`, effectively ending the battle for that side.

## 8. Drawing the scanner cone

`SIM_tank_draw_scanner` (`0x00031110`) renders the scanner overlay one tile
in front of the gun direction. It:

1. Computes `(y, x) = tank_pos + unit_vector(GUNDIR)` via
   `SIM_tank_offset_by_angle`.
2. Skips if the result is off-map or the tank is invisible.
3. Picks the scanner-cone sprite index from TANKS_TLB using `gunDir` (with a
   special wrap for NORTH).
4. `blt_render_tile` the cone.
5. `SIM_delay_75Hz(8)` — blocks for 8 ticks at the 75 Hz timer, so the cone
   flash is visible to the player.
6. Redraws the tile it covered via `SIM_tank_draw_map_or_satellite(y, x,
   DRAW_TANK)` so the cone doesn't linger.

That delay is what makes scans visible as brief flashes; without it the
sprite would be overwritten faster than the screen could refresh.

## 9. Projectiles and explosions

`SIM_projectile_draw(tankIndex, posY, posX, weapon)` (`0x00030b44`) owns the
animation of weapon fire. It:

1. Checks `SIMULATION_OPTIONS_DISPLAY_GRAPHICS`; if graphics is off, returns
   immediately (no animation is drawn and the damage is still applied by the
   caller).
2. Computes the shot direction with `SIM_projectile_calc_yx1_yx2_direction_for_shot`
   — this is the 8-compass bearing from the firing tank to the impact tile.
3. `SIM_tank_animate_gun(tankIndex, dir)` snaps the gun turret to the shot
   direction for a couple of frames so it looks like the gun recoiled.
4. Converts both the tank and target tiles into virtual screen coords and
   offsets them using `cSimCPU_TankProjectileSpeedY/X` so the projectile is
   launched from the muzzle, not the tile centre.
5. `blt_save_screen()` saves the current frame so the animation can be
   wiped without redrawing everything.
6. **HEAT** weapons use a different path — a single `line_draw` from the
   tank to the target in colour 1 (white), a 40-tick beep, then
   `blt_restore_screen()`. No projectile travels.
7. All other weapons animate frame-by-frame:
   * compute `stepCount = max(|dx|, |dy|) / 2`,
   * at each step:
     * draw the projectile sprite on the front buffer via
       `SIM_projectile_blt_to_screen` (`0x000309c2`), which picks the correct
       weapon-specific TANKS_TLB index and advances a 2-frame animation using
       `(x & 3)` to pick one of 5 sub-positions within a tile,
     * `blt_restore_screen()` wipes it from the back buffer again,
     * `SIM_delay_75Hz` synchronises to ~37 fps,
     * `SIM_projectile_redraw_battlefield(tempY+4, tempX-4)` repaints the 4
       tiles surrounding the projectile's previous position so the next
       frame starts from a clean background.
8. On impact, draws the explosion sprite `GROUPIDX_TANKS_TLB:0x2c`, beeps
   `SOUND_EFFECT_EXPL_2`, delays 32 ticks, and finally calls
   `SIM_tank_draw_map_or_satellite(posY, posX, DRAW_TANK)` to repaint the
   impact tile (which the damage code may have just mutated into a crater).

`SIM_projectile_redraw_battlefield` (`0x00030ac2`) is the neat incremental
trick: it only repaints **four** tiles — the two rows (current and above)
spanning the 2-tile wide path of the projectile — rather than the whole
window. This keeps the animation cheap enough to run at 75 Hz.

## 10. Tile mutation (damage, craters, HQ destruction)

`SIM_change_tile(y, x, newTile)` (`0x000308b6`) is the central mutator:

```c
if (newTile is valid && (y,x) on map) {
    gBattlefield[0][x + (y<<6)] = newTile;
    if (newTile != HQ_PYRAMID && tank_on_tile) {
        // preserve the "tank here" marker
        gBattlefield[0][x + (y<<6)] |= TILE_FLAG_TANK;
    }
    SIM_tank_draw_map_or_satellite(y, x, DRAW_TANK);  // 1-cell repaint
}
```

Callers:

* `SIM_tank_damage_battlefield_tile(y, x)` (`0x000288b0`) — called when a
  weapon hits a cell. Maps tile-type to new tile:
  * trees/houses → `TILE_CRATER`,
  * bridges N/S / E/W → `TILE_WATER_DEEP`,
  * HQ → `TILE_DAMAGED_HQ` **and** zeroes the owning team's tank counter,
  * water/buildings → not crater-able (function returns without change).
* `SIM_tank_process_move` (`0x0002bb32`) — collision with trees/houses turns
  the tile into `TILE_DAMAGED_STUMP` or `TILE_CRATER` on a `rand_value(4)`
  coin flip, and collisions also damage the tank's ARM/INT/TREADS.

Because `SIM_change_tile` always calls `SIM_tank_draw_map_or_satellite`, the
correct mode is automatically redrawn — no other code path needs to know
whether the player is in battlefield or satellite view.

## 11. Satellite view

`SIM_satellite_map_draw` (`0x00031dee`) renders the entire map to a 64×64
pixel region at `(8021..8085) × (8012..8076)`:

1. Clears the panel.
2. Prints the header strings `"OSICOM I Orbital"` / `"Satellite  Relay"`
   above it.
3. Walks the map row by row; at each cell, fills the corresponding 1-pixel
   rect with `cSimCPU_Tile_Color_Satellite[tile & 0x7f]`. After every row
   the code busy-waits on `time_read_hz75` (and pumps the 200 Hz idle
   timer) so the map paints progressively rather than instantaneously —
   this is the "scanning" animation the player sees when entering
   satellite mode.
4. If graphics is on, draws a yellow 9×9 outline box around the tracked
   tank's tile window via `blt_draw_rect_outline`.
5. Resets the tank-blink timer so the next idle update redraws the tank
   pixels.

`SIM_satellite_draw_pixel(y, x)` (`0x00032126`) is the per-cell update used
from `SIM_tank_draw_map_or_satellite`:

* If the `TILE_FLAG_TANK` bit is clear, paint the cell with its static
  satellite colour.
* Otherwise, look up which tank is there. If it is the tracked tank, blink
  between dark-blue and yellow. Otherwise blink with the global
  `gSimSatelliteBlinkColor`.

`SIM_satellite_idle` (`0x00032066`) runs off the dispatch loop's idle timer.
Every 30 × (1/75 s) ≈ 0.4 s it toggles the blink colour (`WHITE - colour`
flips between 0 and 1) and redraws all live tank pixels via
`SIM_satellite_idle_draw_tank`. Dead tanks are also repainted in a second
pass so their kill markers persist.

## 12. Double-buffering and update cadence

OMEGA uses a small back-buffer that the renderer flips to for heavy repaints:

* `SIM_screen_save` (`0x00030470`) — if currently drawing to the visible
  page, saves the page and switches target to the back buffer.
* `SIM_screen_restore` (`0x0003044a`) — if currently drawing to the back
  buffer, blits the buffer back to the visible page and switches target.
* The predicate `blt_is_drawing_to_back_buffer` guards against redundant
  switches so nested calls (e.g. `SIM_map_draw_battlefield` invoked by
  `SIM_simulation_render_all`) are idempotent.

The back-buffer switch is used by three operations that would otherwise
flicker: full-panel fills, the "text only" mode repaint, and the projectile
animation. Individual per-cell redraws (`SIM_tank_draw_map_or_satellite`)
write directly to the visible page, which is safe because they touch only a
single 8×8 tile.

Timing is driven by `time_read_hz75()` (the ST vertical-blank clock, 75 Hz in
this configuration) and `SIM_delay_75Hz(n)` — a spin-loop waiting for the
counter to advance by `n`. That's how scanner cones flash for ~100 ms,
projectiles animate at ~37 fps, and the satellite map unfolds one row at a
time.

## 13. Status panel — `SIM_display_update_if_changed`

`SIM_display_update_if_changed` (`0x00016024`) is the incremental-diff
renderer for the right-hand status panel. It runs every simulation frame but
only issues draw calls for values that changed since the last frame, using
`gBattleDispValueTable` as a shadow-copy cache.

Things it tracks per frame:

* **Tank name / slot label** — redraws only when the tracked tank changes.
* **6 bargraphs** (FUEL, INT, ARM, TREADS, SCAN, WEAP) — one call to
  `SIM_display_bargraph` per changed bar.
* **Battle counters** — `gSimulationNumBattlesToRun`, battle index,
  `VICTORIES` for the current tank, and the active-tank counter.
* **Compass LEDs** — two LEDs (body direction red, scanner direction blue)
  that merge into a single violet LED when aligned. On a direction change
  the old LEDs are cleared with `BLT_COLORS_0_BLACK` and the new ones drawn.
* **LOCKEDSTATE LED** — lights green when the tank has a target lock.
* **SHIELDUP LED** — lights green when the shield is up.
* **"Being scanned" LED** — lights green if any other tank's LOCKEDSTATE
  low-nibble equals this tank's slot and this tank has the Listener item.
* **Enemy marker** — a 16×16 radar-style blob at the enemy's bearing. Old
  marker is erased (black) before the new one is drawn.

In Test Simulation mode the panel switches to the full variable-page listing
`CTM_draw_varpage_values(false)` instead of the bargraph set.

The caching is why the simulator can run tens of thousands of ticks per
second even when drawing — most ticks only redraw the two compass LEDs, and
most of those only when the tracked tank actually turns.

## 14. Order of operations per simulation tick

Putting it all together, one simulation tick (driven by the dispatcher in
`SIM_opcode_processing`) produces the following render work in a typical
frame:

1. `SIM_opcode_processing` executes one opcode per tank whose
   `neededCPUCycles == 0`. Opcodes that change tile state (`FIRE …`,
   explosions, `REPAIR*`, `RAISE SHIELD`) reach into `SIM_change_tile`,
   `SIM_tank_damage_battlefield_tile`, or `SIM_projectile_draw`, each of
   which does its own incremental draw through
   `SIM_tank_draw_map_or_satellite` or the projectile path.
2. After opcode dispatch, the outer loop runs per-tank:
   * if fuel > 0, `SIM_tank_scanner_lock_tracking` may flash the scanner
     cone and, on a state change, update the tank's scanner vars,
   * `SIM_tank_process_move` advances the tank one tile toward
     `TANKDEST`, which calls `SIM_tank_set_to_new_position` →
     `SIM_tank_draw_map_or_satellite(old)` then `…(new)` to repaint both
     tiles.
3. When the player tracks a different tank (keyboard), the renderer
   recentres the 9×9 window on the new tank, fires a full
   `SIM_map_draw_battlefield` + `SIM_tank_render_all`, then resumes
   incremental mode.
4. `SIM_display_update_if_changed` runs each frame and pushes only the
   diffed values to the status panel.
5. In satellite mode the animation is almost entirely driven by
   `SIM_satellite_idle`'s 30-tick blink cadence; tile mutations still
   reach the view via `SIM_satellite_draw_pixel`.

There is **no** single "refresh frame" function that repaints the whole
scene on every tick. All steady-state updates are driven by cell-level
writes through `SIM_tank_draw_map_or_satellite`, and full redraws happen
only at viewport changes, mode toggles, and battle start/end.

## 15. Quirks worth knowing

1. **"is_visible" returns true when not visible.** Both
   `SIM_coord_is_visible_on_mapview` and `SIM_projectile_is_visible` are
   off-by-one in naming — callers always use `if (!is_visible)`. Preserve
   this if you mirror the API in a port.
2. **Tank marker is stored inside the tile byte.** If you serialise the
   battlefield, mask off bit 7 unless you deliberately want to round-trip
   tank occupancy. `SIM_battlefield_remove_all_tankmarkers` is the single
   purge path; the game calls it between battles.
3. **The "text only" mode still runs the simulation.** It only skips the
   battlefield draw. This is what makes OMEGA faster when graphics are off —
   the opcode loop, scanner tracking, damage, and fuel burn all still run.
4. **Projectile animation is gated on `SIMULATION_OPTIONS_DISPLAY_GRAPHICS`.**
   With graphics off, `SIM_projectile_draw` returns immediately; damage is
   still applied by `SIM_tank_fire_weapon`, but the weapon-engine sound, the
   line-of-sight animation, and the explosion are all skipped. That is why
   CCL programs running at speed-5 with graphics off can burn through
   thousands of ticks per visible frame.
5. **The 9×9 window scrolls only when the tracked tank moves.** The
   viewport's top-left is `max(trackedTank_tileX - 4, -3)`. There's no
   smooth scroll — when the tracked tank crosses the midpoint, the whole
   panel jumps 8 pixels and a full `SIM_map_draw_battlefield` is issued.
6. **HEAT uses `line_draw`, not a sprite.** A HEAT weapon hit draws a
   single white line from tank to target. It is the only weapon path that
   does not go through `blt_render_tile` for the projectile.
7. **Scanner cones are synchronous.** `SIM_tank_draw_scanner` uses
   `SIM_delay_75Hz(8)` to block the entire simulation while the cone is
   visible. This is how the original achieves a consistent ~100 ms flash
   regardless of simulation speed — drawing is part of the logical update,
   not decoupled.
8. **Satellite draws HQ pyramids as coloured pixels, not icons.** The HQ
   "icon" only exists in the 9×9 battlefield mode via `SIM_draw_HQ`; on the
   satellite map the HQ is whatever colour
   `cSimCPU_Tile_Color_Satellite[TILE_HQ_PYRAMID]` is.
9. **Damaged bridges turn into deep water permanently.** There is no repair
   opcode for terrain. Destroyed bridges become impassable for non-swimming
   tanks (`cSimCPU_TankClassCanSwim[tankClass] == 0`), which is a persistent
   battlefield change that affects path-finding for the rest of the battle.
10. **The `u4`, `u5`, `u7`, etc. names in the decompile are Ghidra globals**
    — typically small constants (padding, tile sizes, panel edges) that
    Ghidra hasn't yet been retyped. Treat them as integer constants in
    `0..80` range for porting purposes.

## 16. Source map

| Function | Address | Role |
|---|---|---|
| `SIM_simulation_render_all` | `0x0003167c` | Dispatch full redraw by mode |
| `SIM_map_draw_battlefield` | `0x0003059e` | 9×9 terrain panel |
| `SIM_tank_render_all` | `0x00031896` | All tanks in the window |
| `SIM_tank_render_in_battlefield` | `0x0003178e` | Body + gun sprites |
| `SIM_tank_redraw` | `0x0003174c` | Per-tank refresh |
| `SIM_tank_draw_map_or_satellite` | `0x000307d2` | Universal 1-cell refresh |
| `SIM_tank_TilePos2ScreenCoord` | `0x00030518` | Tile → virtual screen |
| `SIM_tracked_tank_to_screencoord` | `0x000304d0` | Screen → tile |
| `SIM_coord_is_visible_on_mapview` | `0x000303b4` | Viewport bounds check |
| `SIM_tracked_tank_update_variables` | `0x0003031a` | Refresh tracked-tank globals |
| `SIM_tracked_tank_get_tile_x` | `0x00030490` | Viewport anchor |
| `SIM_draw_tile_selection` | `0x00030556` | XOR tile highlight |
| `SIM_draw_HQ` | `0x0003220a` | Draw both team HQs |
| `SIM_change_tile` | `0x000308b6` | Mutate + redraw single cell |
| `SIM_tank_damage_battlefield_tile` | `0x000288b0` | Weapon impact tile mutation |
| `SIM_battlefield_mark_field_with_tank` | `0x000321e4` | Set bit-7 flag |
| `SIM_battlefield_remove_all_tankmarkers` | `0x0003041a` | Clear bit-7 flags |
| `SIM_tank_find_on_tile` | `0x00030762` | Occupancy query |
| `SIM_tank_draw_scanner` | `0x00031110` | Scanner cone flash |
| `SIM_projectile_draw` | `0x00030b44` | Main projectile animation |
| `SIM_projectile_is_visible` | `0x00030984` | Inverted viewport check |
| `SIM_projectile_blt_to_screen` | `0x000309c2` | One projectile frame |
| `SIM_projectile_redraw_battlefield` | `0x00030ac2` | Clean 4-tile footprint |
| `SIM_satellite_map_draw` | `0x00031dee` | Full satellite render |
| `SIM_satellite_idle` | `0x00032066` | Blink loop |
| `SIM_satellite_idle_draw_tank` | `0x00031f94` | Blink one tank pixel |
| `SIM_satellite_draw_pixel` | `0x00032126` | Per-cell satellite update |
| `SIM_screen_save` / `SIM_screen_restore` | `0x00030470` / `0x0003044a` | Back-buffer flip |
| `SIM_display_update_if_changed` | `0x00016024` | Status panel diff render |
| `SIM_tilewind_set_position` | `0x00031d16` | Set viewport origin globals |
| `blt_render_tile` | `0x00027208` | Core tile blitter |
| `Screen_scale_coordinates` | `0x0003be24` | Virtual → pixel conversion |
| `blt_save_screen` / `blt_restore_screen` | `0x00039e16` / `0x00039d6c` | Back-buffer primitives |
| `CSM_toggle_graphics_display` | `0x00018ab0` | Toggle text-only mode |
| `CSM_toggle_satellite_view` | `0x00018b10` | Toggle satellite mode |
| `CSM_toggle_display_numbers` | `0x00018ad0` | Toggle tank-number labels |

## Reference

* Binary: `Omega Game Code/OMEGA.PRG` (Atari ST, OMEGA by Origin Systems, 1989)
* Ghidra project: `Omega Game Code/OMEGA.rep`
* Dispatch loop that drives these renders: `SIM_opcode_processing` at
  `0x0002c496` (see `OPCODE_DISASSEMBLY.md`).
* Tile-library loader: `fileio_read_tile_library` at `0x0002628e`, reading
  `TERRAIN.TLB` and `TANKS.TLB`.
