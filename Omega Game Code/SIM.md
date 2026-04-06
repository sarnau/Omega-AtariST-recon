# OMEGA Simulation Engine & CCL Virtual Machine

## Overview

The heart of OMEGA is the simulation engine, which executes cybertank AI programs concurrently on a shared battlefield. Each cybertank's AI is written in the Cybertank Command Language (CCL), compiled ("authorized") into p-code bytecode stored in `.TN` files, and interpreted by an onboard virtual machine during combat simulations.

## Cybertank Command Language (CCL)

CCL is a domain-specific language designed for cybertank behavior programming. It reads like structured English and compiles to a compact bytecode format. The compiler is driven by syntax rules in SYNTAX.DAT and NEW_SYN.DAT. The CCL Construction Panel (defined by BUTTONS.DAT) provides a point-and-click interface for building CCL commands.

### Language Elements

**Labels** — Named entry points for code segments, up to 10 characters. Used with `Branch To` and `Do` (gosub) commands. Stored in `.SYM` symbol table files alongside the compiled `.TN` file.

**System Variables** — 51 read-only variables reflecting the cybertank's sensors and status. Key variables include: `TankX`, `TankY`, `TankDir`, `FuelLevel`, `EnemyDist`, `EnemyX`, `EnemyY`, `ScanDir`, `ArmorDamage`, `WeapDamage`, `ScanDamage`, `TreadDamage`, `IntDamage`, `KitsLeft`, `RemotesLeft`, `ObstacleDist`, `ObstacleType`, `ObjType`, `ObjDist`, `RandomNum`, and team communication variables (`AllyCode`, `AllyDir`, `AllyDist`, `CopyCode`, `CopyDir`, etc.).

**User Variables** — Designer-defined variables that can be read and written. In the p-code, variables are encoded as a single byte with bit 7 indicating variable (1) vs. literal (0). Variable indices 0x00–0x2F are user variables; indices 0x30–0x3B are system variables (offset by 0x30 from the system variable table).

**Operators** — Comparison operators for `If...Then` commands: `=` (0), `<>` (1), `<` (2), `>` (3), `>=` (4), `<=` (5). Arithmetic: `+`, `-` for `Set` commands.

### Command Categories

**Action Commands** (variable cycle cost) — Mechanical operations:
- Movement: `Move Tank Forward/Backward N`, `Turn Tank Left/Right N`, `Align Tank with Scanner`
- Scanning: `Scan for Enemy Tank/Object/HQ`, `Rotate Scanner Left/Right N`, `Lock Scanner on Tank`, `Unlock Scanner`, `Launch Remote Scanner`
- Combat: `Fire Weapon at Enemy Tank/Closest Object/Obstruction/Enemy HQ/Scanner Direction/X Y`
- Defense: `Raise Shield` (10 cyc), `Lower Shield` (5 cyc)
- Repair: `Repair Internal/Armor/Treads/Scanner/Weapon` (60 cyc each)
- Communication: `CommLink On/Off`, `Transmit Code N`, `Copy Data from Ally`
- Special: `Self Destruct`, `Beep`, `Break` (debugger breakpoint)

**Decision Commands** (1 cycle) — Conditional branching with `If...Then Branch To/Do "Label"`:
- Enemy detection, movement obstruction, tank facing, shield state, fuel level
- Component status (weapon/scanner/treads functional/not functional)
- Range checks (within/beyond weapon range), key presses
- General comparison: `If var op value Then...`

**Sequence Commands** (1 cycle) — Flow control:
- `Branch To` / `Goto` — Unconditional jump
- `Do` / `Gosub` — Subroutine call (up to 8 levels deep)
- `Resume` / `Return` — Return from subroutine
- `Include "Capsule"` — Inline inclusion of pre-built AI capsule routines

**Computation Commands** (1 cycle) — Arithmetic:
- `Set var = value`, `Set var = varA + varB`, `Set var = varA - varB`
- `Get Random` — Random value 0–99 → RANDOMNUM
- `Get Random to N` — Random value 0–N → RANDOMNUM
- `Get Distance X Y` — Distance from cybertank to coordinates → XYDIST

## Cycle Count System

Every CCL command has an associated CPU cycle cost. The simulation processes cybertanks in round-robin order. Logic commands (If, Set, Branch) cost 1 cycle. Action commands vary: `Rotate Scanner Left 1` = 10 cycles, `Turn Tank Left 1` = more cycles, `Repair Weapon` = 60 cycles. Costs scale linearly with parameters.

Cybertanks with the **Accelerator** special item get double processing time when their accumulated cycle count is below 11.

## P-Code Virtual Machine

### Architecture

The VM is a simple bytecode interpreter with:
- **Program Counter** (`gSimCPU_CurrentPC`) — Points into the compiled p-code buffer at offset 0x80 in the `.TN` file
- **Current Tank Pointer** (`gSimCPU_CurrentTankPtr`) — Points to the active `TANK_SIMULATOR_STRUCT`
- **Call Stack** — 8-level return address stack for `Do`/`Gosub`/`Resume`
- **Tank Variables** — Per-tank system and user variable storage

### Opcode Dispatch

The main execution loop is `SIM_opcode_processing()`. It iterates through all tanks each tick, reads the next opcode byte, and dispatches through a function pointer table. Each opcode handler is named `SIM_OPCODE_XX_DESCRIPTION` where XX is the hex opcode number. There are 108 opcodes (0x00–0x6B), described by NEW_SYN.DAT.

### Cycle Cost Table

Every CCL command has a CPU cycle cost. The manual documents these costs; the actual binary code confirms them (with Fire commands varying by weapon type in code but listed as a flat 40 in the manual).

| Cycles | Commands |
|--------|----------|
| 0 | Comment (`*`), Include Capsule |
| 1 | All `If...Then` conditionals, `Branch To`, `Goto`, `Do`, `Gosub`, `Resume`, `Set var`, `Get Random`, `Get Distance`, `Beep`, `Self Destruct`, `Transmit Code`, `Switch CommLink On/Off`, `Clear/Copy CommLink Data` |
| 4 | `Detect Obstruction` (all variants) |
| 5 | `Lock Scanner`, `Unlock Scanner`, `Lower Shield` |
| 8 | `Scan for Enemy Tank`, `Scan for Enemy HQ`, `Scan for Closest Object`, `Jam Scanner Signal` |
| 10 | `Raise Shield` |
| 15 | `Launch Remote Scanner` |
| 16 | `Turn Tank` (all variants), `Align Tank with Scanner`, `Rotate Scanner` (all variants), `Align Scanner with Tank` |
| 40 | `Move Tank Forward/Backward`, `Fire Weapon` (all variants — manual says 40; code uses 30 for Laser/Turbo Laser, 40 for Gauss/Plasma, 50 for Piercing/Explosive/HEAT/Nuke) |
| 60 | `Repair` (Internal, Armor, Treads, Scanner, Weapon) |

### Key Opcodes (partial list)

| Opcode | Name | Cycles | Description |
|--------|------|--------|-------------|
| 0x01 | MOVE_FORWARD | 40 | Move tank forward N hectometers |
| 0x03 | FIRE_AT_CLOSEST_OBJECT | 30–50† | Fire at nearest detected object |
| 0x06 | SCAN_FOR_ENEMY_TANK | 8 | Scan in scanner direction |
| 0x08 | ROTATE_SCANNER_LEFT | 16 | Rotate scanner left N positions |
| 0x0A | TURN_TANK_LEFT | 16 | Turn tank body left N directions |
| 0x12 | IF_SHIELD_UP | 1 | Conditional: is defense shield raised? |
| 0x1E | FIRE_AT_ENEMY_TANK | 30–50† | Fire at last detected enemy position |
| 0x27 | IF_MOVEMENT_OBSTRUCTED | 1 | Conditional: path blocked? |
| 0x34 | VAR_ASSIGNMENT | 1 | `Set var = value` |
| 0x36 | VAR_ASSIGN_PLUS | 1 | `Set A = B + C` |
| 0x40 | BRANCH_TO | 1 | Unconditional jump |
| 0x41 | DO_GOSUB | 1 | Subroutine call |
| 0x42 | RESUME_RETURN | 1 | Return from subroutine |
| 0x68 | GET_RANDOM | 1 | Random 0–99 → RANDOMNUM |
| 0x69 | GET_RANDOM_TO | 1 | Random 0–N → RANDOMNUM |

†Fire cycle cost varies by weapon type in code: Laser/Turbo Laser = 30, Gauss Gun/Plasma Gun = 40, Piercing/Explosive/HEAT/Nuke = 50. The manual lists all Fire variants as 40 cycles.

### P-Code Value Encoding

`SIM_pcode_get_var_or_value()` reads the next operand byte:
- Bit 7 clear (0x00–0x7F): literal value (0–100)
- Bit 7 set (0x80–0xFF): variable reference. Bits 0–6 are the variable index. Indices ≥ 0x30 map to system variables (subtract 0x30 for the system variable table offset); indices < 0x30 are user variables.

### Conditional Branch Mechanism

All `If...Then` commands call `SIM_OPCODE_IF(bool condition)`. The branch target is a 14-bit label offset encoded in 2 bytes (masked with 0x3FFF). Bit 15 of the first byte distinguishes `Branch To` (set) from `Do` (clear). If the condition is true, the PC jumps to the target; if false, the 2 target bytes are skipped.

## Simulation State

### Per-Simulation (`gSimCPU_STATE`, 0x30 bytes)

Global simulation state: idle counter, toggle flag for round-robin alternation, tank positions, team member counts, active tank count, last key pressed. Saved for in-progress simulation persistence.

### Per-Tank (`TANK_SIMULATOR_STRUCT`)

Each tank has a complete state block: all system/user variables, p-code program buffer, program counter, call stack (8 levels), special item flags, CPU cycle accumulator, combat state (alive/dead, shield status), scanner range/angle. Up to 15 tank state blocks allocated via `gSimTankStatesPtr`.

### Simulation Config (`gSIMCPU_File`, 0x110 bytes)

Loaded from `.SIM` files. Contains: number of tanks/battles, tank filenames (9 bytes × 15), team assignments, battlefield name, cumulative rankings.

## Battlefield

The battlefield is a 64×64 grid loaded from `.FL`/`.FLD` files (4,096 bytes). Each byte is a tile index (0–95) into TERRAIN.TLB. Terrain types include open ground, grass, trees (destructible), buildings (small = destructible, large = indestructible), brick walls (indestructible), water (damages non-amphibious tanks), roads, bridges, fences, headquarters, rubble, and craters.

Scanner line-of-sight calculations use pre-computed lookup tables from SCANTBL.DAT (5 scanner angles × 8 directions).

## Combat Mechanics

### Weapons

| Weapon | Speed | Damage | Type | Cost | Cycles |
|--------|-------|--------|------|------|--------|
| Piercing | Slow | Light | Ext. armor/instruments | 175 | 50 |
| Explosive | Slow | Light-Med | Ext. armor/instruments | 250 | 50 |
| HEAT | Slow | Medium | Ext. armor/instruments | 475 | 50 |
| Laser | Fast | Medium | Internal | 675 | 30 |
| Turbo Laser | Fast | Med-Heavy | Internal | 750 | 30 |
| Gauss Gun | Average | Heavy | Ext. instruments/weapon | 900 | 40 |
| Plasma Gun | Average | Heavy | Ext. armor | 1300 | 40 |
| Nuke | Slow | Heavy | Ext. + Internal | 1800 | 50 |

All weapons have a maximum firing range of 4 hectometers. Weapons cannot fire through the cybertank's own defense shield. The manual lists all Fire commands as 40 cycles, but the actual code varies: Laser/Turbo Laser = 30 (fastest), Gauss/Plasma = 40, Piercing/Explosive/HEAT/Nuke = 50 (slowest).

### Damage System

Damage is tracked across five subsystems: armor, internal, treads, scanner, and weapon. When destroyed: no treads = no movement, no scanner = no scanning, no weapon = defenseless. Repair kits (4 uses) can partially restore damaged subsystems.

### Tank Classes

| Class | Weight | Armor | Amphibious | Cost |
|-------|--------|-------|------------|------|
| Cougar X | Medium | Weak | No | 200 |
| Sherman M7 | Heavy | Weak | Yes | 350 |
| Olympia (V) | Light | Weak | No | 500 |
| Bradley M4 | Medium | Average | No | 650 |
| Mercury | Medium | Weak | Yes | 750 |
| Centaur | Light | Average | No | 825 |
| Challenger | Heavy | Strong | No | 975 |
| M5 Turtle | Medium | Average | Yes | 1100 |
| Britannia | Medium | Strong | Yes | 1500 |
| Bentley | Light | Strong | Yes | 2000 |

### Drive System Weight Table

Each drive system has a weight value affecting movement speed and fuel consumption: Light=159, Standard=116, Heavy=95, Turbo=116, Dual-Turbo=159, Gyro=95, Flux=116, Fission=159, Fusion=116, Ion=159. Stored at binary address `0x032ef6`.

### Defense Shield

Reduces incoming damage but: reduces scanner range, prevents weapon firing, and consumes fuel while raised. Raise = 10 cycles, lower = 5 cycles.

### Fuel

All mechanical operations consume fuel. Running out disables movement, scanning, weapons, shield, and CommLink. Energy Miser reduces consumption by ~50%. Initial fuel = `fuelCells × 10`.
