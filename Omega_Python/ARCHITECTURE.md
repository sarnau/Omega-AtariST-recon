# Architecture

This document describes the internal structure and implementation details of the OMEGA Python simulator. For usage instructions see [README.md](README.md).

## Overview

The simulator is organized into four subsystems:

1. **Data layer** (`omega_sim/data/`) -- binary file parsers and the unified asset loader
2. **Simulation engine** (`omega_sim/sim/`) -- P-code VM, battle state, tank state, and 108 opcode handlers
3. **Rendering** (`omega_sim/render/`) -- SDL2 desktop and PIL web renderers with a shared layout module
4. **Tools** (`omega_sim/tools/`) -- CLI utilities for disassembly, compilation, tracing, inspection, and tournaments

The entry point is `main.py`, which parses command-line arguments and dispatches to the appropriate mode (SDL2 battle, web server, headless runner, tournament, or replay).

```
main.py
  |
  +-- omega_sim.data.game_data.GameData     # loads all game files
  +-- omega_sim.sim.sim_state.SimState      # constructs a battle
  +-- omega_sim.sim.vm.run_one_tick()       # advances the simulation
  +-- omega_sim.render.renderer             # draws frames (SDL2)
  +-- omega_sim.render.web_server           # serves frames (HTTP)
  +-- omega_sim.tools.battle                # headless battle runner
  +-- omega_sim.tools.tournament            # round-robin tournaments
  +-- omega_sim.tools.replay                # deterministic replay
```

---

## Data Layer

### File Readers (`omega_sim/data/file_readers.py`)

All binary file formats from the original Atari ST disk are supported. Each reader takes a file path and returns a Python data structure. Every format was verified against the Ghidra decompilation of `OMEGA.PRG` and the original game manual.

| Function | Format | Returns |
|----------|--------|---------|
| `load_tank(path)` | `.TN` / `.TNK` | `SimpleNamespace` with pcode, equipment, special items |
| `load_battlefield(path)` | `.FL` / `.FLD` | 64x64 list-of-lists of tile indices |
| `load_sim(path)` | `.SIM` (272 bytes) | `SimConfig` with tanks, teams, battlefield, rankings |
| `save_sim(path, sim)` | `.SIM` | Writes a SimConfig back to disk |
| `load_scantbl(path)` | `SCANTBL.DAT` | `(offsets, scan_data)` tuple for scanner sweeps |
| `load_newsyn(path)` | `NEW_SYN.DAT` | List of 108 opcode description byte sequences |
| `load_syntax(path)` | `SYNTAX.DAT` | Parser state-transition table for the CCL compiler |
| `load_font(path)` | `OMEGA.FON` | Dict of ASCII code to PIL RGBA image (8x8 glyphs) |
| `load_btx(path)` | `.BTX` | List of message strings |
| `TLBReader.load(path)` | `.TLB` | List of `OmegaTile` objects (PIL images with metadata) |

### .TN Tank File Format

```
Offset  Size  Field
0x00    2     Password hash (zeroed during checksum validation)
0x02    1     Tank class (1--10)
0x03    1     Fuel cells (0--7)
0x04    1     Drive system (0--10)
0x05    1     Weapon (0--8)
0x06    1     Scanner (0--10)
0x07    9     Special items (9 bytes; non-zero = equipped)
0x10    2     File size (little-endian -- unique exception in OMEGA)
0x12    1     Checksum (all bytes including this one must sum to 0)
0x13    1     Version (must be 1)
0x14    108   Reserved padding
0x80    ...   P-code bytecode (rest of file)
```

### .SIM Configuration File Format

```
Offset  Size  Field
0x00    2     Number of tanks (little-endian)
0x02    2     Number of battles (little-endian)
0x04    135   Tank names (15 x 9 bytes, null-padded ASCII)
0x8B    15    Tank teams (low nibble = team 1--2, high nibble = order)
0x9A    9     Battlefield name (null-padded ASCII)
0xA3    4     Padding
0xA7    105   Tank rankings (15 x 7 bytes -- placement counts)
0x10C   4     Trailing padding
```

Total: 272 bytes. The rankings grid tracks how many times each tank placed 1st through 7th across all simulations (per the manual's "Simulation Statistics" screen).

### GameData (`omega_sim/data/game_data.py`)

The `GameData` class loads and caches all game files at startup. It provides case-insensitive file lookup with automatic fallback to the `USER/` subdirectory where player-authored content lives. Asset loading (TLB tiles, OMEGA.FON) requires Pillow; set `load_assets=False` for headless tools.

```python
gd = GameData('./disk', load_assets=True)
tank = gd.load_tank('OGRE')       # loads OGRE.TN
bf   = gd.load_battlefield('AUSTIN')  # loads AUSTIN.FL
sim  = gd.load_sim('ORIENTAT')    # loads USER/ORIENTAT.SIM
gd.save_sim('ORIENTAT', sim)      # writes back to USER/ORIENTAT.SIM
```

---

## Simulation Engine

### Battle State (`omega_sim/sim/sim_state.py`)

`SimState` is the top-level container for a running battle. It holds:

- **Battlefield grid** -- a `Battlefield` wrapping the 64x64 tile array
- **Tank list** -- 1 to 15 `TankState` instances, each on a team
- **CommLink state** -- `commlink_enabled` set and `broadcast_codes` dict
- **HQ ownership** -- `hq_owners` dict mapping `(y, x)` to owning team, and `team_hqs` for fast per-team lookup
- **Visual events** -- projectile trails, beam flashes, and explosions for the renderer
- **Tick counter** and **idle counter** for timeout detection

#### Team Assignment

Teams are resolved at construction time:

- `team == 0` is converted to a unique team per tank (free-for-all mode)
- `team > 0` groups tanks into cooperating teams
- Tanks are placed in team-specific quadrants: 2-team battles get opposite corners; 3+ teams get 4-quadrant rotation

#### HQ Ownership

At construction, every HQ pyramid tile on the battlefield is assigned to the team with the nearest tank (Chebyshev distance). Each tank's `ALLYHQX`/`ALLYHQY` system variables are set to the nearest friendly HQ. Ownership is stored in `hq_owners` and queried by `hq_team_at(y, x)`.

#### Victory Conditions

`battle_winner()` implements two routes per the OMEGA manual:

1. **Tank elimination** -- a team loses when all its tanks are dead
2. **HQ destruction** -- a team loses when every HQ tile it owns has been destroyed (converted from `TILE_HQ_PYRAMID` to `TILE_DAMAGED_HQ`)

Both routes are checked simultaneously. Teams without HQ tiles are only affected by route 1. The method returns:

- `> 0` -- winning team id
- `0` -- battle still in progress
- `-1` -- draw (no teams remaining)

#### CommLink

The CommLink system enables team communication:

- `commlink_enabled` -- set of tank indices that have executed `Switch CommLink On`
- `broadcast_codes` -- dict mapping tank index to last transmitted code value
- `nearest_ally_with_commlink(tank)` -- finds the closest alive teammate with CommLink enabled (Chebyshev distance), used by `Copy CommLink Data`

### Tank State (`omega_sim/sim/tank.py`)

Each cybertank has:

| Property | Description |
|----------|-------------|
| `pcode` | P-code bytecode (from .TN file, offset 0x80+) |
| `pc` | Program counter (current byte offset into pcode) |
| `call_stack` | Up to 8 return addresses for GOSUB/RETURN |
| `needed_cycles` | CPU cycle debt (multi-tick actions like firing or turning) |
| `vars[64]` | System variables (scanner results, damage, position, etc.) |
| `user_vars[48]` | User-defined variables (CCL script storage) |
| `fuel_cycle_weight` | Fuel drain rate counter (based on drive weight) |
| `is_dead` | Death flag |
| `shield_up` | Property reading `SHIELDUP` system variable |

#### Variable Encoding

P-code operands encode variable references as single bytes:

- `0x00--0x3F` -- literal values (0--63)
- `0x80--0xAF` -- user variables 0--47
- `0xB0--0xEB` -- system variables 0--59

Direction variables (`TANKDIR`, `SCANDIR`) are auto-normalized to 0--7 on write. All other variables are masked to 8 bits (0--255).

#### System Variables

64 system variables track all runtime state. Key groups:

| Vars | Purpose |
|------|---------|
| `TANKX`, `TANKY`, `TANKDIR` | Tank position and facing direction |
| `TANKDESTX`, `TANKDESTY` | Movement destination |
| `ENEMYX`, `ENEMYY`, `ENEMYDIST`, `ENEMYTYPE` | Last scanned enemy tank |
| `OBJX`, `OBJY`, `OBJDIST`, `OBJTYPE` | Last scanned closest object |
| `OBSTACLEX`, `OBSTACLEY`, `OBSTACLEDIST`, `OBSTACLETYPE` | Last detected obstruction |
| `ENEMYHQX`, `ENEMYHQY`, `ENEMYHQDIST` | Last scanned enemy HQ |
| `ALLYHQX`, `ALLYHQY` | Nearest friendly HQ (set at spawn) |
| `ALLYX`..`ALLYCODE`, `COPYX`..`COPYCODE` | CommLink ally data (two slots) |
| `INTDAMAGE`, `ARMORDAMAGE`, `TREADDAMAGE`, `WEAPDAMAGE`, `SCANDAMAGE` | Five damage subsystems |
| `FUELLEVEL` | Current fuel (0--100) |
| `LOCKEDSTATE` | Scanner lock encoding |
| `KITSLEFT`, `REMOTESLEFT` | Repair kit and launcher charges |
| `SHIELDUP`, `ISDEAD`, `SCANMODE` | Status flags |

### Battlefield (`omega_sim/sim/battlefield.py`)

The 64x64 tile grid uses the original Atari ST encoding:

- Bits 0--6: terrain tile index (0--95)
- Bit 7: tank presence flag (0x80)

Tile indices map to 7 object types via the `TILE_TO_TYPE` table extracted from OMEGA.PRG:

| Type | Name | Passable | Destructible | Blocks LOS |
|------|------|----------|--------------|------------|
| 0 | Open ground | Yes | -- | No |
| 1 | Road/grass | Yes | -- | No |
| 2 | Water | Only amphibious | No | No |
| 3 | Crater/rubble | Yes | -- | No |
| 4 | Trees | Yes (crushable) | Yes | Yes |
| 5 | Houses/HQ | No | Yes | Yes |
| 6 | Buildings | No | No | Yes |

Destruction replaces tiles:

- HQ pyramids (tile 83) become damaged HQ (tile 84)
- Bridges become deep water (tile 52)
- All other destructible tiles become craters (tile 79)
- Tank presence flags are preserved through destruction

### P-code Virtual Machine (`omega_sim/sim/vm.py`)

`run_one_tick(state)` is the simulation heartbeat. One call advances the battle by one logical tick. The implementation is a direct translation of `SIM_opcode_processing()` from the Ghidra decompilation.

#### Tick Loop Structure

```
run_one_tick(state):
    increment tick_count and idle_counter
    for up to 4096 spins:                        # spin until something happens
        for each tank (round-robin):
            if dead: skip
            if toggle_flag and no accelerator: skip    # alternating-round gating
            if needed_cycles > 0: decrement and skip   # burning cycle debt
            if at destination:
                read opcode byte
                dispatch via OPCODE_TABLE[opcode]       # execute one instruction
            if shield_up: burn 1 fuel
            if fuel > 0:
                auto-track scanner lock
                process movement toward destination
                refresh scanner distance variables
        process deaths                            # promote ISDEAD flags
        flip toggle_flag
        if any tank executed an opcode: break     # at least one action this tick
    advance visual event frame counters
```

Key details:

- **Spin loop**: prevents wasted ticks when all tanks are burning cycle debt. The loop repeats the round-robin until at least one tank actually executes an opcode.
- **Accelerator gating**: tanks without the Accelerator special item are skipped on alternating rounds (the `toggle_flag`). Accelerated tanks with cycle debt < 11 run every round.
- **Scanner distance refresh**: only runs when the tank moved or its scanner lock updated this tick. An earlier version refreshed unconditionally, which stomped on `OBSTACLEDIST=0` and caused `IF OBSTRUCTED` loops to hang.

#### Scanner Lock Auto-Tracking

Each tick, `scanner_lock_calculation()` updates any held scanner lock:

- `LOCKEDSTATE` encoding: `0x20 | target_index` for enemy locks, `0x80 | type` for object locks, `0x10` for lost-lock marker, `0x00` for no lock
- For enemy locks: verifies the target is alive, checks line-of-sight via Bresenham, then updates `ENEMYX`/`ENEMYY` and `SCANDIR` to track the target
- Drops the lock if the target dies, moves out of LOS, or the tank's scanner is destroyed

### Opcode Handlers (`omega_sim/sim/opcodes/`)

The 108 opcodes (0x00--0x6B) are split across six modules by function:

| Module | Opcodes | Examples |
|--------|---------|---------|
| `movement.py` | 9 | Move Forward, Turn Left, Align With Scanner |
| `combat.py` | 8 | Fire At Enemy, Fire At XY, Fire At Obstruction |
| `scanning/` | 20+ | Scan For Enemy, Rotate Scanner, Detect Obstruction, Lock Scanner |
| `conditionals.py` | 43 | If Enemy Found, If Fuel Low, If Obstruction Is Ally HQ |
| `control.py` | 12 | Branch To, Gosub, Resume, Set Variable, Get Random |
| `special.py` | 16 | Raise Shield, Repair, CommLink On/Off, Transmit Code, Jam Scanner |

All handlers have the signature `handler(state, tank)` and are registered in `table.py`'s `OPCODE_TABLE` list. The table is validated at import time against `NEW_SYN.DAT` to ensure all 108 slots are filled.

#### Shared Helpers (`_helpers.py`)

| Function | Purpose |
|----------|---------|
| `read_byte(tank)` | Read next byte from pcode, wrapping PC to 0 at end |
| `read_var_or_value(tank)` | Decode a variable-or-literal operand byte |
| `write_var_at(tank, slot, value)` | Write to a system or user variable |
| `do_branch(tank, condition)` | Consume a 2-byte label; jump if condition is true |
| `burn_fuel(tank)` | Decrement fuel cycle counter; drain fuel level when it expires |
| `calc_direction_to(y1, x1, y2, x2)` | 8-direction from (y1,x1) toward (y2,x2) via dot-product |
| `calc_distance(y1, x1, y2, x2)` | Chebyshev distance (max of abs deltas) |
| `calc_line_to_destination(...)` | Bresenham integer step along a line |
| `apply_damage(state, idx, var, amount)` | Apply random 0--amount damage, flag death at 100 |

#### Scanner Architecture (`scanning/`)

The scanner subsystem supports 6 scan modes:

| Mode | Description | Result Variables |
|------|-------------|-----------------|
| `enemy_tank` | Find closest alive enemy in scan cone | ENEMYX/Y/DIST/TYPE |
| `closest_object` | Find closest terrain object (tree, building, etc.) | OBJX/Y/DIST/TYPE |
| `enemy_hq` | Find closest enemy HQ tile | ENEMYHQX/Y/DIST |
| `obstacle_at_xy` | Check specific coordinates | OBSTACLEX/Y/DIST/TYPE |
| `obstacle_at_tank_dir` | Probe ahead in TANKDIR | OBSTACLEX/Y/DIST/TYPE |
| `obstacle_at_scanner_dir` | Probe ahead in SCANDIR | OBSTACLEX/Y/DIST/TYPE |

Two scan implementations exist:

- **`_scantbl.py`** -- Uses the original SCANTBL.DAT precomputed sweep tables (5 angles x 8 directions). Each entry is a list of `(dy, dx)` signed-byte pairs defining the line-of-sight path. This is the primary implementation when `state.scan_table` is loaded.
- **`_cone.py`** -- A simplified 5-tile-wide cone fallback used by tests that don't load full game data, or when `SCANANGLE` is out of the valid 0--4 range.

#### Conditional Branch Opcodes (`conditionals.py`)

43 `If...Then` opcodes covering:

- Comparison operators: `=`, `<>`, `<`, `>`, `<=`, `>=` on variable pairs
- Scan results: enemy found/not found, object found, HQ found
- Damage thresholds: specific subsystem damage levels
- State checks: shield up, being scanned (requires Listener), fuel level, key pressed
- Obstruction type: ally HQ, enemy HQ, specific object types
- Ally status: ally active, ally within range

Each conditional reads a 2-byte branch label. Bit 15 of the label controls whether the current PC is pushed onto the call stack (gosub-style) or not.

#### Combat (`combat.py`)

`fire_weapon()` traces a Bresenham line from the tank to the target for up to `WEAPON_MAX_RANGE` (4) tiles:

- If the line hits a tank: `damage_tank_by_weapon()` applies the `HIT_DAMAGE` table values across all 5 damage subsystems, reduced by `SHIELD_PROTECTION_SHIFT` if the target's shield is up, and by `TANK_CLASS_REDUCTION` based on chassis
- If the line hits a destructible tile: `battlefield.destroy_tile()` replaces it with rubble
- Every shot queues a visual trail event for the renderer (projectile, laser, or plasma beam)

Shield effects when raised:

- Reduces incoming damage (weapon-type-specific shift: >>1 for nuke/plasma, >>2 for laser, >>3 for piercing)
- Halves scanner range
- Prevents weapon firing
- Burns 1 fuel per tick

#### Movement (`movement.py`)

`process_movement()` steps the tank one tile toward its destination each time it's called:

- **Water**: non-amphibious tanks take double armor damage (2 hits of up to `ARMORDAMAGE 2`)
- **Trees**: 1-in-5 chance of being blocked; otherwise the tree is crushed to a stump
- **Buildings and water for non-amphibious**: movement blocked, tank stays in place
- **Fuel burn**: every step triggers `burn_fuel()`

Movement cycle cost = 40 + drive weight + chassis modifier (from config tables).

---

## Game Constants (`omega_sim/config.py`)

All numeric values were extracted from the Atari ST binary and verified against the game manual.

### Damage Table

8 weapon types x 5 damage categories (extracted from `cSimCPU_HitDamageTable` at 0x42f7e):

| Weapon | Armor | Internal | Treads | Scanner | Weapon |
|--------|-------|----------|--------|---------|--------|
| 1. Piercing | 10 | 8 | 4 | 4 | 4 |
| 2. Explosive | 15 | 10 | 10 | 10 | 10 |
| 3. HEAT | 18 | 23 | 15 | 15 | 15 |
| 4. Laser | 23 | 28 | 18 | 10 | 10 |
| 5. Turbo Laser | 28 | 40 | 35 | 15 | 15 |
| 6. Gauss Gun | 15 | 56 | 15 | 15 | 61 |
| 7. Plasma Gun | 40 | 23 | 45 | 61 | 61 |
| 8. Nuke | 61 | 61 | 45 | 45 | 45 |

### Shield Protection Shifts

| Weapon | Shift | Damage Reduction |
|--------|-------|-----------------|
| Piercing, Explosive, HEAT | >>3 | 87.5% |
| Laser, Turbo Laser | >>2 | 75% |
| Gauss, Plasma, Nuke | >>1 | 50% |

### Tank Chassis (10 types)

| # | Name | Cost | Armor Reduction | Amphibious | CPU Modifier |
|---|------|------|-----------------|------------|--------------|
| 1 | Cougar X | 200 | 0 | No | +0 |
| 2 | Sherman M7 | 350 | 0 | Yes | +5 |
| 3 | Olympia | 500 | 2 | No | +10 |
| 4 | Bradley M4 | 650 | 0 | No | +0 |
| 5 | Mercury | 750 | 2 | Yes | +5 |
| 6 | Centaur | 825 | 0 | No | +5 |
| 7 | Challenger | 975 | 2 | No | +0 |
| 8 | M5 Turtle | 1100 | 1 | Yes | +10 |
| 9 | Britannia | 1500 | 1 | Yes | +5 |
| 10 | Bentley | 2000 | 0 | No | +0 |

### Drive Systems (10 types)

| # | Name | Cost | Weight | CPU Modifier | Speed |
|---|------|------|--------|--------------|-------|
| 1 | Light | 150 | 159 | +8 | 1 |
| 2 | Standard | 275 | 116 | +4 | 2 |
| 3 | Heavy | 400 | 95 | +0 | 3 |
| 4 | Turbo | 525 | 116 | -3 | 3 |
| 5 | Dual-Turbo | 700 | 159 | -6 | 3 |
| 6 | Gyro | 900 | 95 | -7 | 4 |
| 7 | Flux | 1200 | 116 | -10 | 4 |
| 8 | Fission | 1500 | 159 | -13 | 4 |
| 9 | Fusion | 2000 | 116 | -17 | 5 |
| 10 | Ion | 2500 | 159 | -20 | 5 |

Drive weight determines fuel drain rate: higher weight = faster burn. The Energy Miser special item doubles the effective weight counter, halving drain rate.

### Weapons (8 types)

| # | Name | Cost | Fire Cycles |
|---|------|------|-------------|
| 1 | Piercing | 175 | 50 |
| 2 | Explosive | 250 | 50 |
| 3 | HEAT | 475 | 50 |
| 4 | Laser | 675 | 30 |
| 5 | Turbo Laser | 750 | 30 |
| 6 | Gauss Gun | 900 | 40 |
| 7 | Plasma Gun | 1300 | 40 |
| 8 | Nuke | 1800 | 50 |

All weapons have a maximum range of 4 hectometers (tiles).

### Scanners (10 types)

| # | Cost | Range | Angle |
|---|------|-------|-------|
| 1 | 100 | 20 | 30 deg |
| 2 | 150 | 20 | 45 deg |
| 3 | 225 | 20 | 60 deg |
| 4 | 300 | 35 | 30 deg |
| 5 | 375 | 35 | 45 deg |
| 6 | 500 | 35 | 60 deg |
| 7 | 650 | 50 | 30 deg |
| 8 | 750 | 50 | 45 deg |
| 9 | 850 | 50 | 60 deg |
| 10 | 1000 | 50 | 90 deg |

### Special Items (9 types)

| # | Name | Cost | Effect |
|---|------|------|--------|
| 0 | Energy Miser | 250 | Halves fuel drain rate |
| 1 | Comm-Link | 325 | Team data sharing |
| 2 | Repair Kit | 375 | 4 charges; partially restores a damaged subsystem |
| 3 | Scanner Lock | 450 | Auto-tracks scanned targets between ticks |
| 4 | Listener | 500 | Detects when an enemy has locked their scanner on you |
| 5 | Jammer | 750 | Breaks enemy scanner locks on this tank |
| 6 | Launcher | 800 | 4 remote scanner charges (instant full-map scan) |
| 7 | Shield | 1450 | Damage reduction; burns fuel while active |
| 8 | Accelerator | 1975 | Eligible for execution on alternating rounds |

### Direction System

8 directions encoded as integers 0--7:

```
       7=NW  0=N   1=NE
         \    |    /
    6=W  --- + ---  2=E
         /    |    \
       5=SW  4=S   3=SE
```

Direction deltas (extracted from binary at 0x42ef6/0x42f06):

```
Direction:  N   NE   E   SE   S   SW   W   NW
       DY: -1   -1   0    1   1    1   0   -1
       DX:  0    1   1    1   0   -1  -1   -1
```

---

## Rendering

### Architecture

The simulator provides two parallel renderer implementations sharing a common layout module:

- **`renderer.py`** (734 lines) -- SDL2-based desktop renderer using PySDL2. Renders terrain tiles from TLB sprite sheets, team-tinted tank sprites, projectile/beam trail animations, and a debug panel.
- **`web_renderer.py`** (693 lines) -- PIL-based renderer that generates PNG frames. Served by `web_server.py` as an HTTP endpoint for browser-based preview.
- **`_layout.py`** (119 lines) -- Shared constants: viewport dimensions, panel geometry, color palettes, damage subsystem labels, and special-item abbreviations.
- **`code_trace.py`** -- Per-tank ring-buffered execution trace that feeds the optional live P-code view overlay in both renderers.

Both renderers produce identical layouts. The split is necessary because SDL2 and PIL have fundamentally different drawing APIs (texture blitting vs. pixel drawing).

### Display Layout

```
+---------------------------------------+
|                                        |
|        Battlefield Viewport            |
|        (24 x 24 tiles, centered        |
|         on tracked tank)               |
|                                        |
+---------------------------------------+
|  Tank 1 Debug Panel  | Tank 2 Panel   |
|  Name, Team, Status  | Name, Team...  |
|  Fuel bar             | Fuel bar       |
|  Damage bars (5)      | Damage bars    |
|  Special items        | Special items  |
|  Enemy scan info      | Enemy scan     |
+------------------+----+---------------+
|                  | Minimap (64x64)     |
| Tick: N          | 3px per cell        |
| Active: A/T      | 192x192 pixels      |
| Teams alive: K   |                     |
+------------------+--------------------+
```

For battles with more than 2 tanks, the tracked tank gets a full debug column; other tanks get compact 1-line rows showing name, fuel bar, and average damage.

### Visual Events

Combat actions queue visual events that the renderer animates:

| Type | Style | Duration |
|------|-------|----------|
| `projectile` | Single dot sliding along path | `max(4, path_length)` frames |
| `laser` | Full line flash, then fade | 2 frames |
| `plasma` | Full line flash, then fade | 3 frames |
| `explosion` | Point bloom, then fade | 8 frames |

Trail events carry a `path` (list of `(y, x)` tiles) that the renderer interpolates for sliding projectiles or flashes for beams.

### Live P-code View

When the user passes `--show-code`, the main entry point constructs a `LiveCodeTrace` (from `code_trace.py`) and wires it into every SimState via `state.trace_hook`. The VM dispatcher in `vm.py` invokes this hook once per opcode dispatch (only when the attribute is present -- zero cost otherwise):

```python
hook = getattr(state, 'trace_hook', None)
if hook is not None:
    hook(state, tank, pc_before, opcode)
```

The `LiveCodeTrace` maintains a per-tank `collections.deque(maxlen=N)` (default 16 entries). Each entry is `(tick, pc, disassembled_text)`. The renderer queries `trace.get_lines(tank_name)` each frame to populate the code panel, which replaces the minimap region when toggled on.

Between battles in a `.SIM` lineup, `make_state()` calls `trace.clear()` so the new battle starts with an empty trace rather than showing stale opcodes from the previous matchup.

The toggle surface:

- **SDL2 keyboard** -- press `C` in the window; `renderer.toggle_code()` flips `show_code` and the next `draw_frame()` swaps the minimap for the code panel.
- **SDL2 button** -- click the `CODE: ON / CODE: OFF` button drawn in the top-center of the debug panel. `_draw_code_button()` records its hit rectangle in `_code_btn_rect`; `poll_events()` yields `CLICK` events for every left mouse-button press; `handle_click(x, y)` checks the rect and calls `toggle_code()` on a hit.
- **Web keyboard** -- press `C` in the browser; JavaScript sends `POST /control` with `action=toggle_code`.
- **Web button** -- click the HTML `<button id="btnCode">` below the frame. The browser polls `/state.json` every 100 ms and updates the button's label (`CODE: ON` / `CODE: OFF`) and active-state CSS class from the `show_code` and `code_available` fields. The button hides itself entirely when `code_available` is false, so running without `--show-code` doesn't surface a dead control.

---

## CCL Compiler (`omega_sim/tools/ccl/`)

The CCL (Cybertank Command Language) compiler translates human-readable tank programs into P-code bytecode. The compilation pipeline mirrors the original game's compiler.

### Pipeline

```
CCL Source Text
    |
    v
[Tokenizer]  tokenizer.py  -- Lexer: keywords, operators, literals, whitespace
    |
    v
[Symbol Collector]  symbols.py  -- Allocate user vars, register labels
    |
    v
[Compiler]  compiler.py  -- SYNTAX.DAT-driven state walker, emits P-code
    |
    v
[Tank Writer]  tank_writer.py  -- Writes .TN file with header + P-code
    |
    v
[Source Map]  sourcemap.py  -- Optional P-code offset to source line mapping
```

### SYNTAX.DAT-Driven Compilation

The compiler uses the same SYNTAX.DAT state-transition table that the original game used. Starting from state 0, each CCL keyword token advances the walker to the next state. States contain meta-byte directives:

- `0xEE` -- emit the following byte as a P-code opcode
- `0xAD` -- consume a numeric literal operand
- `0xAB` -- optional keyword (skip if not present)
- `0xB0` -- consume a variable reference operand
- `0xED` -- fall through to the next state without consuming a token

This data-driven approach means the compiler doesn't hard-code any CCL grammar -- it's entirely driven by the binary table, ensuring fidelity to the original game's parser.

### Round-Trip Guarantee

The compiler and disassembler are verified to round-trip: disassembling any `.TN` file and recompiling the output produces byte-identical P-code. This is tested across the entire shipped `.TN` corpus in `test_ccl_tn_roundtrip.py`.

---

## Tools

### Battle Runner (`tools/battle.py`)

`run_headless_battle(state, max_ticks=100000)` spins `run_one_tick()` until `battle_winner() != 0` or the tick budget expires. Returns a `BattleResult` with winner, tick count, timeout status, and per-tank `TankOutcome` snapshots (alive/dead, fuel, all 5 damage values).

### .SIM Runner (`tools/sim_runner.py`)

`run_sim_file(game_data, sim, seed=None)` executes every battle declared in a `.SIM` configuration file. Each battle gets a derived RNG seed (`seed + battle_index`) for reproducible but varied spawns. After each battle, the tank rankings grid is updated:

1. **Placement algorithm** (`rank_tanks_from_battle`): alive tanks outrank dead tanks; among alive tanks, lower average damage ranks higher; among dead tanks, higher remaining fuel ranks higher; ties break by tank index.
2. **Grid update** (`update_sim_rankings`): increments the appropriate column (0 = 1st place, ..., 6 = 7th place) in the 15x7 `sim.tank_rankings` array.
3. **Persistence**: callers can use `save_sim()` or `GameData.save_sim()` to write the updated rankings back to disk.

### Tournament (`tools/tournament.py`)

Round-robin tournament: every pair of tanks plays `N` matches (default 2, for home + away spawn balance). Scoring: win = 1.0, draw = 0.5, timeout = 0.25 points. Results include per-tank rankings and an optional pairwise win/loss matrix.

### Replay (`tools/replay.py`)

Records a `BattleRecord` JSON containing tank names, teams, battlefield, RNG seed, and P-code hashes. Replaying re-runs the battle with the recorded seed and asserts the outcome matches. This verifies that simulation behavior is fully deterministic.

### Disassembler (`tools/disasm.py`)

Translates P-code bytecode to human-readable CCL mnemonics using `NEW_SYN.DAT` opcode descriptions and a 208-entry `TOKEN_STRINGS` constant. Automatically resolves branch targets to `L####` labels and identifies subroutine entries.

### Execution Tracer (`tools/trace.py`)

Hooks into the VM via `state.trace_hook` to log every opcode dispatch with program counter, mnemonic, operands, and cycle cost. Supports `.MAP` sidecar files for source-level overlay showing the corresponding CCL source line.

---

## Test Suite

648 tests organized into three tiers:

### Unit Tests (`tests/opcodes/`)

11 test files exercising individual opcode groups against synthetic state. Shared helpers in `opcodes/_common.py`:

- `empty_grid()` -- blank 64x64 battlefield
- `fake_tank_data()` -- synthetic tank with configurable equipment
- `make_state()` -- build a SimState with N tanks on separate teams
- `place()` -- move a tank to a specific tile, keeping occupancy flags in sync
- `set_pcode()` -- install fresh P-code bytes and reset PC

### Integration Tests

| Test File | What It Pins |
|-----------|-------------|
| `test_opcode_behavior.py` | All 108 opcodes: state changes, operand consumption |
| `test_cycle_costs.py` | Cycle debt for every opcode matches original game |
| `test_special_items.py` | Equipment interactions (shield, repair, CommLink, etc.) |
| `test_golden_battles.py` | Deterministic outcomes for campaign matchups |
| `test_scout_striker_commlink.py` | Live 4-tank CommLink data pipeline |
| `test_scantbl_scan.py` | SCANTBL.DAT scanner sweep correctness |
| `test_hq_victory.py` | HQ destruction as victory condition |
| `test_ccl_compiler.py` | CCL compilation with disassembler round-trip |
| `test_ccl_tn_roundtrip.py` | Byte-for-byte round-trip of shipped .TN corpus |
| `test_sim_save_and_rankings.py` | .SIM read/write and tank ranking logic |
| `test_replay.py` | Recorded battles replay identically |

### Regression Tests

Golden-value tests pin specific numeric outputs (damage values, positions, fuel levels) against hand-verified values from the original binary. Campaign tank properties (chassis, weapons, special items) are compared against hardcoded expected dictionaries.
