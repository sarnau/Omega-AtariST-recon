# OMEGA Simulation Engine & CCL Virtual Machine

## Overview

The heart of OMEGA is the simulation engine, which executes cybertank AI programs concurrently on a shared battlefield. Each cybertank's AI is written in the Cybertank Command Language (CCL), a high-level scripting language that is compiled ("authorized") into p-code and then interpreted by an onboard virtual machine during combat simulations.

## Cybertank Command Language (CCL)

CCL is a domain-specific language designed for cybertank behavior programming. It reads like structured English and compiles to a compact bytecode format.

### Language Elements

**Labels** — Named entry points for code segments, up to 10 characters. Used with `Branch To` and `Do` (gosub) commands.

**System Variables** — Read-only state reflecting the cybertank's sensors and status: `TankX`, `TankY`, `TankDir`, `FuelLevel`, `EnemyDist`, `EnemyX`, `EnemyY`, `ScanDir`, `ArmorDamage`, `WeapDamage`, `ScanDamage`, `TreadDamage`, `IntDamage`, `KitsLeft`, `RemotesLeft`, `ObstacleDist`, `ObstacleType`, `ObjType`, `ObjDist`, `RandomNum`, and team communication variables (`AllyCode`, `AllyDir`, `AllyDist`, etc.).

**User Variables** — Designer-defined variables that can be read and written. Used for tracking state across execution cycles.

**Operators** — Arithmetic (`+`, `-`), comparison (`=`, `>`, `<`, `>=`, `<=`, `<>`), used in `Set` and `If` commands.

### Command Categories

**Action Commands** (variable cycle cost) — Mechanical operations:
- Movement: `Move Tank Forward/Backward N`, `Turn Tank Left/Right N`, `Align Tank with Scanner`
- Scanning: `Scan for Enemy Tank/Object/HQ`, `Rotate Scanner Left/Right N`, `Lock Scanner on Tank`, `Unlock Scanner`, `Launch Remote Scanner`
- Combat: `Fire Weapon at Enemy Tank/Closest Object/Obstruction/Enemy HQ/Scanner Direction/X Y`
- Defense: `Raise Shield`, `Lower Shield`
- Repair: `Repair Internal/Armor/Treads/Scanner/Weapon`
- Communication: `CommLink On/Off`, `Transmit Code N`, `Copy Data from Ally`
- Special: `Self Destruct`, `Beep`, `Break` (debugger breakpoint)

**Decision Commands** (1 cycle) — Conditional branching:
- `If Enemy Tank Found/Not Found Then Branch To/Do "Label"`
- `If Movement Obstructed/Not Obstructed Then ...`
- `If Tank Facing Enemy Tank/HQ Then ...`
- `If Shield Up/Down Then ...`
- `If Fuel Empty/Remaining Then ...`
- `If Weapon/Scanner/Treads Functional/Not Functional Then ...`
- `If Tank/Object Within/Beyond Weapon Range Then ...`
- `If Key Pressed = "X" Then ...`
- `If var op value Then ...` (general comparison)

**Sequence Commands** (1 cycle) — Flow control:
- `Branch To "Label"` / `Goto "Label"` — Unconditional jump
- `Do "Label"` / `Gosub "Label"` — Subroutine call (up to 8 levels deep)
- `Resume` / `Return` — Return from subroutine
- `Include "Capsule"` — Inline inclusion of pre-built AI capsule routines

**Computation Commands** (1 cycle) — Arithmetic and assignment:
- `Set var = value`
- `Set var = varA + varB`
- `Set var = varA - varB`
- `Get Random` — Random value 0–99 into RANDOMNUM
- `Get Random to N` — Random value 0–N into RANDOMNUM
- `Get Distance X Y` — Distance from cybertank to coordinates

## Cycle Count System

Every CCL command has an associated CPU cycle cost. The simulation processes cybertanks in round-robin order, and each cybertank executes instructions until it accumulates enough cycles, then yields to the next. Logic commands (If, Set, Branch) cost 1 cycle. Action commands vary: `Rotate Scanner Left 1` = 10 cycles, `Turn Tank Left 1` = more cycles, `Repair Weapon` = 60 cycles. Costs scale linearly with parameters (e.g., `Rotate Scanner Left 4` = 40 cycles).

Cybertanks with the **Accelerator** special item get double processing time when their cycle count is below 11, effectively letting them execute more logic per simulation tick.

## P-Code Virtual Machine

### Architecture

The VM is a simple bytecode interpreter with:
- **Program Counter** (`gSimCPU_CurrentPC`) — Points into the compiled p-code buffer
- **Current Tank Pointer** (`gSimCPU_CurrentTankPtr`) — Points to the active `TANK_SIMULATOR_STRUCT`
- **Call Stack** — 8-level return address stack for `Do`/`Gosub`/`Resume`
- **Tank Variables** — Per-tank system and user variable storage within the `TANK_SIMULATOR_STRUCT`

### Opcode Dispatch

The main execution loop is `SIM_opcode_processing()`. It iterates through all tanks each tick, reads the next opcode byte, and dispatches through a function pointer table. Each opcode handler is named `SIM_OPCODE_XX_DESCRIPTION` where XX is the hex opcode number.

### Key Opcodes (partial list)

| Opcode | Name | Description |
|--------|------|-------------|
| 0x01 | MOVE_FORWARD | Move tank forward N hectometers |
| 0x02 | MOVE_BACKWARD | Move tank backward N hectometers |
| 0x03 | FIRE_WEAPON_AT_CLOSEST_OBJECT | Fire at nearest detected object |
| 0x06 | SCAN_FOR_ENEMY_TANK | Scan in scanner direction for enemy |
| 0x08 | ROTATE_SCANNER_LEFT | Rotate scanner left N positions |
| 0x09 | ROTATE_SCANNER_RIGHT | Rotate scanner right N positions |
| 0x0A | TURN_TANK_LEFT | Turn tank body left N directions |
| 0x12 | IF_SHIELD_UP | Conditional: is defense shield raised? |
| 0x1E | FIRE_WEAPON_AT_ENEMY_TANK | Fire at last detected enemy position |
| 0x27 | IF_MOVEMENT_OBSTRUCTED | Conditional: path blocked? |
| 0x34 | VAR_ASSIGNMENT | `Set var = value` |
| 0x36 | VAR_ASSIGN_PLUS | `Set A = B + C` |
| 0x40 | BRANCH_TO | Unconditional jump to label |
| 0x41 | DO_GOSUB | Subroutine call |
| 0x42 | RESUME_RETURN | Return from subroutine |
| 0x4B | IF_REPAIR_KIT_AVAILABLE | Check repair kit availability |
| 0x5B | FIRE_WEAPON_AT_SCANNER_DIRECTION | Fire in scanner facing direction |
| 0x63 | FIRE_WEAPON_AT_ENEMY_HQ | Fire at enemy headquarters |
| 0x68 | GET_RANDOM | Random value 0–99 → RANDOMNUM |
| 0x69 | GET_RANDOM_TO | Random value 0–N → RANDOMNUM |

### P-Code Value Encoding

The `SIM_pcode_get_var_or_value()` function reads the next operand from the p-code stream. Values can be literal constants or variable references (system or user), distinguished by a tag byte in the p-code.

### Conditional Branch Mechanism

All `If...Then` commands call `SIM_OPCODE_IF(bool condition)`. If the condition is true, the branch target is read from the p-code and the PC is updated. If false, the target bytes are skipped and execution continues sequentially.

## Simulation State

### Per-Simulation State (`gSimCPU_STATE`, 0x30 bytes)

Contains global simulation state: idle counter, toggle flag for round-robin, and other simulation-wide parameters. Saved/loaded for in-progress simulation persistence.

### Per-Tank State (`TANK_SIMULATOR_STRUCT`)

Each tank has a complete state block containing:
- All system variables (position, facing, damage levels, fuel, scan results)
- User-defined variables
- P-code program buffer (compiled AI)
- Program counter and call stack
- Special item flags and quantities
- CPU cycle accumulator
- Combat state (alive/dead, shield status)

Up to 15 tank state blocks are allocated, pointed to by `gSimTankStatesPtr`.

### Simulation Configuration (`gSIMCPU_File`, 0x110 bytes)

Loaded from `.SIM` files. Contains:
- Number of tanks and battles
- Tank filenames (9 bytes each, up to 15 tanks)
- Team assignments (4 bits team + 4 bits order per tank)
- Battlefield filename
- Cumulative ranking data (7 ranking columns per tank)

## Battlefield

The battlefield is a 64×64 grid of tiles stored in `gBattlefield` (4,096 bytes, loaded from `.FLD` files). Each byte represents a terrain type:
- Open ground, trees, small/large buildings, brick walls, water
- Some terrain is destructible (trees, small buildings), some indestructible (large buildings, brick walls, water)
- The `ObstacleType` and `ObjType` system variables identify what the scanner or movement sensor has detected

## Combat Mechanics

### Weapons

Each weapon type has different speed, damage, and damage type characteristics:

| Weapon | Speed | Damage | Type |
|--------|-------|--------|------|
| Piercing | Slow | Light | External armor/instruments |
| Explosive | Slow | Light-Medium | External armor/instruments |
| HEAT | Slow | Medium | External armor/instruments |
| Laser | Fast | Medium | Internal |
| Turbo Laser | Fast | Medium-Heavy | Internal |
| Gauss Gun | Average | Heavy | External instruments/weapon |
| Plasma Gun | Average | Heavy | External armor |
| Nuke | Slow | Heavy | External + Internal |

All weapons have a maximum firing range of 4 hectometers. Weapons cannot fire through the cybertank's own defense shield. Different weapons consume different CPU cycle costs: Piercing/Explosive/HEAT = 50 cycles, Laser/Turbo Laser = 30 cycles, Gauss/Plasma = 40 cycles.

### Damage System

Damage is tracked across five subsystems: armor, internal, treads, scanner, and weapon. When a subsystem is destroyed, its functions become unavailable (e.g., destroyed treads = no movement, destroyed scanner = no scanning). Repair kits (4 uses per kit) can partially restore damaged subsystems.

### Defense Shield

The defense shield reduces incoming damage but has three drawbacks: it reduces scanner range, prevents weapon firing, and consumes fuel while raised. Raising costs 10 cycles, lowering costs 5 cycles.

### Fuel

All mechanical operations consume fuel. Running out of fuel disables movement, scanning, weapons, shield, and CommLink. The Energy Miser special item reduces fuel consumption by approximately 50%.

## Rendering During Simulation

The simulation runs in real-time with the renderer updating the visible battlefield area around the tracked cybertank. The display includes:
- Scrolling tile-based battlefield view
- Status bars for each visible tank (fuel, armor, damage indicators)
- Cybertank Vision Indicator (CVI) showing weapon range and enemy positions
- Satellite view (overview of the entire battlefield)
- Optional tank number display and graphics toggle
