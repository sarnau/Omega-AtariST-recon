# OMEGA CCL P-code Opcode Implementation — 68000 Assembly Notes

This document catalogues every opcode implemented by the simulator VM inside
`OMEGA.PRG` (Atari ST, Motorola 68000, big-endian). Each entry is grounded in
the actual Ghidra decompilation of the handler at the given virtual address.

All addresses are as loaded into Ghidra's virtual memory (TEXT base `0x10000`).
The stored pointer inside the binary's opcode table is `addr - 0x10000`.

## Dispatch

The dispatcher is `SIM_opcode_processing` at `0x0002c496`. It round-robins
every live tank: it fetches a single byte from the current tank's PC, validates
that it is in range `0..0x6B`, and jumps through the 108-entry table
`cSimCPU_OpcodeTable` at `0x00042d2a`:

```c
temp = *gSimCPU_CurrentPC++;
if (temp < 0 || temp > 107) fatal_error("Opcode %d ...");
(**(code **)(cSimCPU_OpcodeTable + temp*4))();
```

After every opcode:
* If `SHIELDUP` is set, `SIM_tank_burn_fuel_cycle()` is called.
* If the tank still has fuel, the scanner-lock tracker runs, a movement step
  is processed, and if either of those made a scanner state change, the scan
  vars get updated.

Tanks are skipped on the off-round unless they carry the **Accelerator**
special item (cycle toggled via `gSimCPU_STATE.toggleFlagEachRound`), which is
why Accelerator tanks execute CCL roughly twice as fast.

## Common helpers

These are shared by many opcodes and are referenced below instead of being
inlined per-opcode.

| Helper | Address | Purpose |
|---|---|---|
| `SIM_pcode_get_var_or_value()` | — | Reads one operand byte. If high bit set, the low 7 bits index a tank variable; otherwise the byte is a literal. Values `0x00..0x2F` mean "program variable 0..47", values `0x30..0x7F` mean "system variable" offset from VAR_INDEX base. |
| `SIM_pcode_get_label_destination()` | — | Reads a big-endian 16-bit label. |
| `SIM_pcode_compare(a, op, b)` | — | Applies the comparison operator byte (`==`, `!=`, `<`, `>`, `<=`, `>=`). |
| `SIM_pcode_assign_variable(idx, value)` | — | Writes a 7-bit variable (clamped to valid range). |
| `SIM_OPCODE_IF(cond)` | — | If `cond` true, falls through to the taken branch via `SIM_OPCODE_31_GOTO()`; otherwise advances PC by 2 to skip the label. |
| `SIM_OPCODE_DO(destAddr)` | — | Pushes current PC onto a call stack (depth 8, `memmove`-slides on overflow — deepest frame is lost, not oldest), then jumps to `pcode + (destAddr & 0x7fff)`. |
| `SIM_tank_burn_fuel_cycle()` | — | Consumes 1 fuel unit if `FUELLEVEL > 0`. |
| `SIM_tank_fire_weapon(y, x)` | `0x00029484` | Fires the current weapon at an absolute map tile. Consumes fuel, enforces the "weapon functional" check, and cycles the `neededCPUCycles` cooldown based on the weapon table. |
| `SIM_tank_scan(mode, resultVar)` | — | Drives the scanner: selects a cone based on `SCANANGLE`, walks tiles, and writes the found object/tank/HQ into the named result variable. |
| `SIM_turn_tank(dir)` | — | Queues a tank rotation; actual rotation is animated by `SIM_tank_process_move`. |
| `SIM_turn_scanner(dir)` | — | Rotates the scanner head (`SCANDIR`) to `dir & 7`. |
| `SIM_tank_turn_to_xy(y, x)` | — | Computes compass direction from tank→(x,y) using `SIM_calc_dir_from_yx1_yx2`, then calls `SIM_turn_tank`. |
| `SIM_tank_rotate_scanner(y, x)` | `0x0002b256` | Same but for the scanner head. |
| `SIM_tank_set_move_destination(n, dir)` | `0x0002ae7e` | Sets `TANKDESTX/Y` to current tank position stepped `n` tiles along `dir`. The per-tick mover in `SIM_tank_process_move` then walks toward it. |
| `SIM_tank_repair(varIndex)` | `0x0002b06a` | If `KITSLEFT > 0`, drops the named damage variable by a fixed amount and decrements `KITSLEFT`. |
| `SIM_helper_if_tank_is_facing_yx(y, x)` | `0x00029be8` | Calls `SIM_OPCODE_IF(true)` if computed direction to (y,x) matches `TANKDIR`. |
| `SIM_helper_if_tank_not_facing_yx(y, x)` | `0x00029c4a` | Inverted form of the above. |
| `cSimCPU_TankDir2YOffset / cSimCPU_TankDir2XOffset` | data | 8-entry big-endian tables converting compass direction `0..7` to Δy/Δx in tile units. Fire-in-direction opcodes multiply by 4 to aim 4 tiles ahead. |

## Tank variable conventions

These names come from Ghidra's reconstructed struct. They match the CCL
assembler's variable list and the Python port's `Tank.vars`:

* **Position**: `TANKX`, `TANKY`, `TANKDIR`, `TANKDESTX`, `TANKDESTY`
* **Scanner**: `SCANDIR`, `SCANANGLE`, `SCANMODE`, `SCANDAMAGE`, `LOCKEDSTATE`
* **Weapon / armor**: `WEAPDAMAGE`, `ARMORDAMAGE`, `INTDAMAGE`, `TREADDAMAGE`
* **Fuel / specials**: `FUELLEVEL`, `KITSLEFT`, `REMOTESLEFT`, `SHIELDUP`, `SWITCHED_ON`
* **Detections**: `ENEMYTYPE`, `ENEMYX/Y/DIST`, `ENEMYHQX/Y/DIST`, `OBJTYPE`, `OBJX/Y/DIST`, `OBSTACLETYPE`, `OBSTACLEX/Y/DIST`, `XYDIST`
* **CommLink**: `ALLYX/Y/DIR/CODE/NUM/ENEMYX/ENEMYY/ENEMYDIR`, `COPYX.../COPYCODE/COPYNUM`
* **Misc**: `RANDOMNUM`, `ISDEAD`, `UserVar0..UserVar7` (program variables)

## Opcode reference

Operand byte counts include only the bytes consumed *after* the opcode byte
itself. A `+2` on conditional opcodes is the big-endian label word the
`SIM_OPCODE_IF` helper consumes on the not-taken path.

### Control flow

#### 0x00 — RESUME (`SIM_OPCODE_00_RESUME` @ `0x0002b1ba`)

```
if (stackIndex == 0) PC = pcode_base;  // restart program
else                 SIM_OPCODE_33_RETURN();
```
If called at program top-level it restarts the tank program from offset 0; if
inside a subroutine it acts as `RETURN`. Operands: 0.

#### 0x04 — SELF DESTRUCT (`SIM_OPCODE_04_SELF_DESTRUCT` @ `0x0002b33e`)

```
if (!ISDEAD) ISDEAD = true;
```
Marks the tank dead in-place (no explosion animation; the death is picked up by
`SIM_tank_process_deaths` at the end of the round). Operands: 0.

#### 0x31 — GOTO (`SIM_OPCODE_31_GOTO` @ `0x00029b88`)

```
destAddr = read_label();            // big-endian 16-bit
if (destAddr & 0x8000) DO(destAddr);
else                   PC = pcode_base + destAddr;
```
The high bit doubles as a gosub flag — the CCL compiler sets bit 15 when it
wants a `DO` instead of a plain `BRANCH TO` (subroutines are implemented via
the same target bytes). Operands: 2.

#### 0x32 — DO (`SIM_OPCODE_32_DO` @ `0x00029b70`)

```
destAddr = read_label();
DO(destAddr);   // unconditional gosub; PC pushed, PC := pcode + (dest & 0x7fff)
```
Operands: 2.

#### 0x33 — RETURN (`SIM_OPCODE_33_RETURN` @ `0x0002b17c`)

```
if (stackIndex != 0) {
    stackIndex--;
    PC = stack[stackIndex];
}
```
Silently no-ops at top level (which is why the RESUME/RETURN overlap is safe).
Operands: 0.

#### 0x6A — BEEP (`SIM_OPCODE_6A_BEEP` @ `0x000296c6`)

Plays the debug beep only when the currently executing tank is the one being
traced (`gSim_TrackedTankIndex`). Operands: 0.

#### 0x6B — BREAK (`SIM_OPCODE_6B_BREAK` @ `0x000296e6`)

```
if (tracked && mode == TEST) { single_step = true; running = false; }
```
In Test Simulation mode, switches the debugger into single-step. In battle
mode this is effectively a no-op. Operands: 0.

### Variable arithmetic

#### 0x34 — VAR ASSIGNMENT (`SIM_OPCODE_34_VAR_ASSIGNMENT` @ `0x0002ac64`)

```
A   = *PC++;                 // destination index (raw byte)
val = get_var_or_value();    // next operand byte
assign_variable(A, val);
```
Unlike the source operand, the destination is a raw byte — it always names a
variable, never a literal. Operands: 2 (always raw A byte + encoded source).

#### 0x36 — A = B + C (`SIM_OPCODE_36_VAR_ASSIGN_PLUS` @ `0x0002ac94`)

```
A = *PC++;
b = get_var_or_value();
c = get_var_or_value();
assign_variable(A, b + c);
```
Operands: 3.

#### 0x37 — A = B − C (`SIM_OPCODE_37_VAR_ASSIGN_MINUS` @ `0x0002acd2`)

```
A = *PC++;
b = get_var_or_value();
c = get_var_or_value();
assign_variable(A, b - c);
```
Operands: 3.

#### 0x59 — GET DISTANCE TO XY (`SIM_OPCODE_59_GET_DISTANCE_TO_XY` @ `0x00029a20`)

```
dx = |TANKX - X|;
dy = |TANKY - Y|;
XYDIST = max(dx, dy);
```
**Chebyshev** distance (L∞), consistent with the 8-connected grid. The result
goes into the `XYDIST` system variable. Operands: 2.

#### 0x68 — GET RANDOM (`SIM_OPCODE_68_GET_RANDOM` @ `0x00029a96`)

```
RANDOMNUM = rand(99) + 1;   // range 1..100
```
Note: manual example "If RandomNum > 50 ..." gives a ~50/50 split. Operands: 0.

#### 0x69 — GET RANDOM TO N (`SIM_OPCODE_69_GET_RANDOM_TO` @ `0x00029aba`)

```
n = get_var_or_value();
RANDOMNUM = rand(n) + 1;   // range 1..n+1
```
Operands: 1.

### Tank movement

#### 0x01 — MOVE FORWARD n (`SIM_OPCODE_01_MOVE_FORWARD` @ `0x0002af6e`)

```
n = get_var_or_value();
set_move_destination(n, TANKDIR);
```
Operands: 1.

#### 0x02 — MOVE BACKWARD n (`SIM_OPCODE_02_MOVE_BACKWARD` @ `0x0002af3e`)

```
n = get_var_or_value();
set_move_destination(n, (TANKDIR + 4) & 7);   // 180° flip
```
Operands: 1. Direction wraps in the 8-compass.

#### 0x05 — TURN LEFT n (`SIM_OPCODE_05_TURN_LEFT` @ `0x0002b698`)

```
n = get_var_or_value();
turn_tank(TANKDIR - n);
```
Operands: 1. Sign-extended through the same `& 7` masking that `turn_tank`
applies internally.

#### 0x06 — TURN RIGHT n (`SIM_OPCODE_06_TURN_RIGHT` @ `0x0002b6c4`)

```
n = get_var_or_value();
turn_tank(TANKDIR + n);
```
Operands: 1.

#### 0x07 — TURN TO dir (`SIM_OPCODE_07_TURN_TANK_TO_DIR` @ `0x0002b6f0`)

```
dir = get_var_or_value();
turn_tank(dir);
```
Operands: 1.

#### 0x08 — TURN TO XY (`SIM_OPCODE_08_TURN_TANK_TO_XY` @ `0x0002b7b6`)

```
x = get_var_or_value();
y = get_var_or_value();
tank_turn_to_xy(y, x);      // computes bearing, then turn_tank
```
Operands: 2. The Y-first internal call order matches the disassembler's
(y,x) argument convention despite the user-facing `X,Y` syntax.

#### 0x0B — TURN TO FACE ENEMY HQ (`0x0002b74e`)

```
tank_turn_to_xy(ENEMYHQY, ENEMYHQX);
```
Operands: 0.

#### 0x0C — TURN TO FACE ENEMY TANK (`0x0002b782`)

```
tank_turn_to_xy(ENEMYY, ENEMYX);
```
Operands: 0.

#### 0x26 — ALIGN TANK WITH SCANNER (`0x00029682`)

```
turn_tank(SCANDIR);
```
Operands: 0.

#### 0x50 — ALIGN SCANNER WITH TANK (`0x000296a4`)

```
turn_scanner(TANKDIR);
```
Operands: 0.

### Scanner

#### 0x0A — DETECT AT (`SIM_OPCODE_0A_DETECT_OBSTRUCTION_AT_ANGLE` @ `0x000297fa`)

```
tank_scan(SCANNING_TYPE_AT_XY, OBSTACLETYPE);
```
Scans a single tile (reads `{x, y}` from p-code via the scan helper). Despite
the "AT_ANGLE" name, the handler's scan mode is AT_XY. Operands: 2 (consumed
inside `tank_scan`).

#### 0x0D — SCAN FOR ENEMY HQ (`0x0002b2f6`)

```
tank_scan(SCANNING_TYPE_ENEMY_HQ, RANDOMNUM /* unused */);
```
Operands: 0.

#### 0x14 — SCAN FOR OBJECT (`0x0002b30e`)

```
tank_scan(SCANNING_TYPE_CLOSEST_OBJECT, OBJTYPE);
```
Writes `OBJX/Y/DIST/TYPE`. Operands: 0.

#### 0x15 — ROTATE SCANNER LEFT n (`0x0002b1e6`)
Operands: 1. `turn_scanner(SCANDIR - n)`.

#### 0x16 — ROTATE SCANNER RIGHT n (`0x0002b212`)
Operands: 1. `turn_scanner(SCANDIR + n)`.

#### 0x17 — ROTATE SCANNER TO dir (`0x0002b23e`)
Operands: 1. `turn_scanner(dir)`.

#### 0x18 — LOCK (`SIM_OPCODE_18_LOCK` @ `0x0002ad14`)

```
burn_fuel_cycle();
if (!ScannerLock OR SCANDAMAGE==100 OR WEAPDAMAGE==100) return;
obj = (SCANMODE == CLOSEST_OBJECT) ? OBJTYPE : ENEMYTYPE;
if (obj == OBJECT_TYPE_NONE) return;
LOCKEDSTATE = obj | (LOST_LOCK or IS_OBJECT/IS_ENEMY flag);
neededCPUCycles = 5;
```
Writes a packed lock word: low nibble = tank-index/object-slot, high bits encode
whether the target is an OBJECT, an ENEMY, or is in LOST_LOCK (cooldown
before the per-tick tracker re-acquires). Operands: 0.

#### 0x19 — UNLOCK (`SIM_OPCODE_19_UNLOCK` @ `0x0002b7dc`)

```
if (ScannerLock) { LOCKEDSTATE = NONE; neededCPUCycles = 5; }
```
Operands: 0.

#### 0x21 — JAM (`SIM_OPCODE_21_JAM_SCANNER_SIGNAL` @ `0x0002a982`)

```
burn_fuel_cycle();
if (!Jammer) return;
for each other tank:
    if LOCKEDSTATE targets us -> clear it;
LOCKEDSTATE = NONE;
neededCPUCycles = 8;
```
Operands: 0.

#### 0x23 — LAUNCH REMOTE SCANNER (`0x0002aa02`)

```
burn_fuel_cycle();
if (!Launcher || REMOTESLEFT==0) return;
REMOTESLEFT--;
for each enemy tank: pick closest-alive (Chebyshev);
ENEMYX/Y = pos; ENEMYDIST = dist; SCANMODE = ENEMY_TANK;
ENEMYTYPE = index | LOST_LOCK   (or NONE if nothing found)
neededCPUCycles = 15;
```
Writes the same ENEMY* variables a normal scanner would but bypasses the cone
— a free omniscient lookup at the cost of one remote. `LOST_LOCK` means the
tank knows the position but must re-acquire before firing latency is zero.
Operands: 0.

#### 0x24 — DETECT AT TANK DIR (`0x0002982a`)

```
tank_scan(SCANNING_TYPE_OBSTRUCTION_AT_TANK_DIR, OBSTACLETYPE);
```
Operands: 0. Cone along `TANKDIR`.

#### 0x25 — DETECT AT SCANNER DIR (`0x00029812`)

```
tank_scan(SCANNING_TYPE_OBSTRUCTION_AT_SCANNER_DIR, OBSTACLETYPE);
```
Operands: 0. Cone along `SCANDIR`.

#### 0x38 — ROTATE SCANNER TO XY (`0x0002b2d0`)
Operands: 2. `x,y = get_var_or_value(); rotate_scanner(y, x)`.

#### 0x39 — ROTATE SCANNER TO ENEMY TANK (`0x0002b29c`)

```
rotate_scanner(ENEMYY, ENEMYX);
```
Operands: 0.

#### 0x3A — SCAN FOR ENEMY TANK (`0x0002b326`)

```
tank_scan(SCANNING_TYPE_ENEMY_TANK, ENEMYTYPE);
```
Operands: 0.

### Combat

All fire handlers call the shared `SIM_tank_fire_weapon(y, x)`, which:
* consumes a fuel cycle,
* requires `WEAPDAMAGE < 100`,
* consumes the weapon-specific cooldown (`neededCPUCycles`) from the weapon
  table,
* spawns a projectile/muzzle-flash animation,
* calls `SIM_TankCmd_apply_damage` against the target at (y,x) using the
  ARM/INT/TREADS/SCAN/WEP damage table for the active weapon.

#### 0x03 — FIRE AT OBJECT (`0x00029876`)

```
fire_weapon(OBJY, OBJX);
```
Uses the last `SCAN FOR OBJECT` result. Operands: 0.

#### 0x1E — FIRE AT ENEMY TANK (`0x00029952`)

```
fire_weapon(ENEMYY, ENEMYX);
```
Operands: 0.

#### 0x35 — FIRE AT XY (`0x000299fa`)

```
x = get_var_or_value(); y = get_var_or_value();
fire_weapon(y, x);
```
Operands: 2.

#### 0x5A — FIRE AT TANK DIR (`0x00029986`)

```
fire_weapon(TANKY + 4*dy[TANKDIR], TANKX + 4*dx[TANKDIR]);
```
Aim 4 tiles ahead in the body direction. Operands: 0.

#### 0x5B — FIRE AT SCANNER DIR (`0x000298de`)

```
fire_weapon(TANKY + 4*dy[SCANDIR], TANKX + 4*dx[SCANDIR]);
```
Operands: 0.

#### 0x5C — FIRE AT OBSTRUCTION (`0x000298aa`)

```
fire_weapon(OBSTACLEY, OBSTACLEX);
```
Operands: 0.

#### 0x63 — FIRE AT ENEMY HQ (`0x00029842`)

```
fire_weapon(ENEMYHQY, ENEMYHQX);
```
Operands: 0.

### Repair and shields

#### 0x51..0x55 — REPAIR INTERNAL / ARMOR / TREADS / SCANNER / WEAPON

| Op | Address | Target variable |
|---|---|---|
| 0x51 INTERNAL | `0x0002b12c` | `INTDAMAGE` |
| 0x52 ARMOR    | `0x0002b118` | `ARMORDAMAGE` |
| 0x53 TREADS   | `0x0002b154` | `TREADDAMAGE` |
| 0x54 SCANNER  | `0x0002b140` | `SCANDAMAGE` |
| 0x55 WEAPON   | `0x0002b168` | `WEAPDAMAGE` |

All five are identical: `SIM_tank_repair(var)`. Consumes one `KITSLEFT`, sets
a `neededCPUCycles` cooldown, and drops the named damage variable. Operands: 0.

#### 0x4D — RAISE SHIELD (`0x0002af98`)

```
burn_fuel_cycle();
if (Shield && FUELLEVEL > 0) { SHIELDUP = true; neededCPUCycles = 10; }
```
The `SHIELDUP` flag causes an extra fuel burn every tick inside the
dispatcher, so shields drain fuel even when the tank is idle. Operands: 0.

#### 0x4E — LOWER SHIELD (`0x0002ae46`)

```
burn_fuel_cycle();
if (Shield) { SHIELDUP = false; neededCPUCycles = 5; }
```
Operands: 0.

### CommLink

#### 0x3D — SWITCH OFF (`0x0002b366`) — Operands: 0. `SWITCHED_ON = false` (gated on `CommLink`).
#### 0x57 — SWITCH ON  (`0x0002b38c`) — Operands: 0. `SWITCHED_ON = true`.

#### 0x3E — COPY DATA (`0x0002976c`)

```
if (CommLink) {
    for (i=0; i<8; ++i) vars[COPYX+i] = vars[ALLYX+i];
    COPYCODE = ALLYCODE;
    COPYNUM  = ALLYNUM;
}
```
Snapshots the 8-word ally-data block into the COPY area so a later `TRANSMIT`
doesn't overwrite it. Operands: 0.

#### 0x58 — CLEAR DATA (`0x0002972c`)

```
if (CommLink) for (i=0; i<10; ++i) vars[ALLYX+i] = 0;
```
The inline comment in the decompile reads *"This should be 8, not 10!"* —
the original OMEGA source apparently over-clears two extra words past
`ALLYCODE`/`ALLYNUM`, nuking the two bytes that in the struct happen to be
`ENEMYHQX/Y`. Faithful ports should reproduce the off-by-two. Operands: 0.

#### 0x56 — TRANSMIT CODE (`0x0002b3b4`)

```
value = get_var_or_value();
if (!CommLink || !SWITCHED_ON || team==0) return;
for each live ally (same team, switched on, with LaserInterface):
    write TANKX/Y/ENEMYX/Y/HQ/etc. into their ALLY* fields,
    compute ALLYDIR from ally's position to us,
    ALLYCODE = value,
    ALLYNUM  = our tank slot within team,
    re-run SIM_tank_update_scanner_vars on them.
```
Operands: 1.

### Special: debug key input

#### 0x5D — IF LAST KEY PRESSED (`0x0002afe2`)

```
IF(lastKeyPressed != 0);
```
Operands: 2 (consumed by `SIM_OPCODE_IF`).

#### 0x5E — IF KEY EQUALS (`0x0002affc`)

```
k = *PC++;
if (toupper(lastKeyPressed) == toupper(k & 0x7f)) {
    lastKeyPressed = 0;   // consume
    IF(true);
} else IF(false);
```
Operands: 3 (key byte + 2-byte label). Case-insensitive.

### Conditionals — simple state flags

All of the following consume 2 operand bytes (the label) via `SIM_OPCODE_IF`.
They read a single variable or derived condition.

| Op | Name | Address | Condition (true ⇒ take branch) |
|---|---|---|---|
| 0x09 | IF NOT BEING SCANNED | `0x0002a12c` | Listener item AND no other tank's `LOCKEDSTATE` targets us |
| 0x0E | IF TREADS FUNCTIONAL | `0x0002a82c` | `TREADDAMAGE < 100` |
| 0x0F | IF TREADS NOT FUNCTIONAL | `0x0002a20e` | `TREADDAMAGE >= 100` |
| 0x10 | IF FUEL REMAINING | `0x00029f98` | `FUELLEVEL != 0` |
| 0x11 | IF FUEL EMPTY | `0x0002a098` | `FUELLEVEL == 0` *(see note below)* |
| 0x12 | IF SHIELD UP | `0x0002a766` | `SHIELDUP` |
| 0x13 | IF SHIELD DOWN | `0x0002a740` | `!SHIELDUP` |
| 0x1A | IF SCANNER LOCKED | `0x0002a5e0` | `LOCKEDSTATE != 0` AND scanner functional |
| 0x1B | IF SCANNER UNLOCKED | `0x0002a6e8` | `LOCKEDSTATE == 0` OR scanner broken |
| 0x1C | IF SCANNER FUNCTIONAL | `0x0002a6a8` | `SCANDAMAGE < 100` AND scanner installed |
| 0x1D | IF SCANNER NOT FUNCTIONAL | `0x0002a1a6` | otherwise |
| 0x1F | IF WEAPON FUNCTIONAL | `0x0002a956` | `WEAPDAMAGE < 100` AND weapon installed |
| 0x20 | IF WEAPON NOT FUNCTIONAL | `0x0002a23a` | otherwise |
| 0x22 | IF BEING SCANNED | `0x0002a634` | Listener item AND any other tank's `LOCKEDSTATE` targets us |
| 0x27 | IF MOVEMENT OBSTRUCTED | `0x0002a592` | `OBSTACLEDIST == 1` |
| 0x28 | IF MOVEMENT NOT OBSTRUCTED | `0x0002a0da` | `OBSTACLEDIST != 1` |
| 0x29 | IF SCANNER ALIGNED | `0x00029cac` | `SCANDIR == TANKDIR` |
| 0x2A | IF SCANNER NOT ALIGNED | `0x00029fd6` | `SCANDIR != TANKDIR` |
| 0x2D | IF REMOTE AVAILABLE | `0x0002a5be` | `REMOTESLEFT != 0` |
| 0x2E | IF REMOTE UNAVAILABLE | `0x0002a106` | `REMOTESLEFT == 0` |
| 0x3B | IF ENEMY TANK FOUND | `0x0002a788` | `ENEMYTYPE != 0` |
| 0x3C | IF ENEMY TANK NOT FOUND | `0x0002a1e8` | `ENEMYTYPE == 0` |
| 0x3F | IF OBJECT FOUND | `0x0002a302` | `OBJTYPE != 0` |
| 0x41 | IF ENEMY HQ FOUND | `0x00029e40` | `ENEMYHQX != 0` |
| 0x44 | IF ENEMY HQ NOT FOUND | `0x00029ea2` | `ENEMYHQX == 0` |
| 0x46 | IF OBJECT NOT FOUND | `0x0002a3fa` | `OBJTYPE == 0` |
| 0x4B | IF REPAIR AVAILABLE | `0x00029fb4` | `KITSLEFT != 0` |
| 0x4C | IF REPAIR UNAVAILABLE | `0x0002a0b4` | `KITSLEFT == 0` |
| 0x5D | IF LAST KEY PRESSED | `0x0002afe2` | `lastKeyPressed != 0` |

**Bug note (0x10 vs 0x11).** Both `IF FUEL REMAINING` and `IF FUEL EMPTY`
decompile to the same body: `return (bool)FUELLEVEL`. Opcode 0x11 as shipped
tests the *same* condition as 0x10 (true if fuel > 0), making `IF FUEL EMPTY`
equivalent to `IF FUEL REMAINING`. The missing complement is a bug in the
original binary. The Python port at
`omega_sim/sim/opcodes/conditionals.py:op_if_fuel_empty` replicates the buggy
behaviour intentionally so that campaign tanks written to the broken semantic
continue to work.

Similarly `IF WEAPON FUNCTIONAL` (0x1F) and `IF WEAPON NOT FUNCTIONAL` (0x20)
return the same value in the decompile view, but Ghidra is over-collapsing:
both functions end with `return (bool)result;`, leaving the inversion up to
the `SIM_OPCODE_IF` dispatcher via register state not captured by the
decompiler. The inversion is visible in the raw 68k (one branch flips the
`scc` polarity).

### Conditionals — range checks

All operand: 2 (label). Range test compares against 4, matching the short-range
scanner buckets (1..4 = "within weapon range", 0 or ≥5 = "beyond").

| Op | Name | Address | Condition |
|---|---|---|---|
| 0x47 | IF ENEMY WITHIN WEAPON RANGE | `0x0002a7aa` | `1 <= ENEMYDIST <= 4` |
| 0x48 | IF ENEMY BEYOND WEAPON RANGE | `0x0002a7ea` | `ENEMYDIST == 0 \|\| ENEMYDIST > 4` |
| 0x49 | IF OBJECT WITHIN RANGE | `0x0002a3ba` | `1 <= OBJDIST <= 4` |
| 0x4A | IF OBJECT BEYOND RANGE | `0x0002a420` | `OBJDIST == 0 \|\| OBJDIST > 4` |
| 0x64 | IF ENEMY HQ WITHIN RANGE | `0x00029e62` | `1 <= ENEMYHQDIST <= 4` |
| 0x65 | IF ENEMY HQ BEYOND RANGE | `0x00029ec8` | otherwise |

### Conditionals — facing

| Op | Name | Address | Delegate |
|---|---|---|---|
| 0x2B | IF FACING ENEMY TANK | `0x00029f3e` | `helper_is_facing(ENEMYY, ENEMYX)` |
| 0x2C | IF NOT FACING ENEMY TANK | `0x0002a03e` | `helper_not_facing(ENEMYY, ENEMYX)` |
| 0x2F | IF FACING ENEMY HQ | `0x00029f0a` | `helper_is_facing(ENEMYHQY, ENEMYHQX)` |
| 0x30 | IF NOT FACING ENEMY HQ | `0x0002a00a` | `helper_not_facing(ENEMYHQY, ENEMYHQX)` |
| 0x45 | IF FACING XY | `0x00029f72` | reads 2 bytes, then `helper_is_facing(y, x)` |
| 0x4F | IF NOT FACING XY | `0x0002a072` | reads 2 bytes, then `helper_not_facing(y, x)` |

Operands: 2 (2B/2C/2F/30) or 4 (45/4F). The helpers call
`SIM_calc_dir_from_yx1_yx2` for the bearing, compare against `TANKDIR`, and
then invoke `SIM_OPCODE_IF`.

### Conditionals — HQ identity

All operand: 2.

| Op | Name | Address | Logic |
|---|---|---|---|
| 0x5F | IF OBJECT IS ENEMY HQ | `0x0002a268` | compare `(OBJY, OBJX)` to `HQ[enemy_team_idx]` |
| 0x60 | IF OBJECT IS ALLY HQ | `0x0002a324` | compare `(OBJY, OBJX)` to `HQ[our_team_idx]` |
| 0x61 | IF OBSTRUCTION IS ENEMY HQ | `0x0002a462` | compare `(OBSTACLEY, X)` to enemy HQ |
| 0x62 | IF OBSTRUCTION IS ALLY HQ | `0x0002a4fc` | compare `(OBSTACLEY, X)` to own HQ |

Tanks on team 0 (no-team) always return false. Enemy team index is computed as
`2 - (our_team & 0xf)`, which implicitly only works for the 2-team model the
base campaign ships with.

### Conditionals — 3-operand compare

#### 0x40 — IF A `cmp` B (`0x0002a858`)

```
a  = get_var_or_value();
op = *PC++;                     // 0..5: ==, !=, <, >, <=, >=
b  = get_var_or_value();
IF(compare(a, op, b));
```
Operands: 5 (a + op + b + 2-byte label).

#### 0x42 — IF A `cmp` (B + C) (`0x0002a8a2`)

Same shape with an extra operand that is added to B before the comparison.
Operands: 6.

#### 0x43 — IF A `cmp` (B − C) (`0x0002a8fa`)

Same but subtraction. Operands: 6.

### Conditionals — ally status

All consume 1 data byte (tank number) + 2-byte label = 3 operands.

#### 0x66 — IF ALLY n ACTIVE (`0x00029ce0`)

```
n = get_var_or_value();
for each other tank in same team:
    if tankNum(within team) == n && !ISDEAD:
        take branch (SIM_OPCODE_31_GOTO);  break
PC += 2;  // skip label on not-found
```

#### 0x67 — IF ALLY n INACTIVE (`0x00029d90`)

Symmetric — branches when any matching ally is dead. (The compiler pairs this
with 0x66 for typical "is this ally alive?" checks.)

## Python port parity

The dispatcher and every opcode implemented here has a 1:1 counterpart in the
Python port under `Omega_Python/omega_sim/sim/opcodes/`:

| Ghidra handler | Python handler |
|---|---|
| `SIM_OPCODE_00_RESUME` | `control.op_resume` |
| `SIM_OPCODE_01_MOVE_FORWARD` | `movement.op_move_forward` |
| `SIM_OPCODE_02_MOVE_BACKWARD` | `movement.op_move_backward` |
| `SIM_OPCODE_05/06/07_TURN_*` | `movement.op_turn_tank_left/right`, `op_turn_to_direction` |
| `SIM_OPCODE_08_TURN_TANK_TO_XY` | `movement.op_turn_to_xy` |
| `SIM_OPCODE_0A_DETECT_OBSTRUCTION_AT_ANGLE` | `scanning.op_detect_obstruction_at_dir` |
| `SIM_OPCODE_0B/0C_TURN_TANK_TO_FACE_*` | `movement.op_turn_to_face_enemy_hq/_tank` |
| `SIM_OPCODE_0D_SCAN_FOR_ENEMY_HQ` | `scanning.op_scan_for_enemy_hq` |
| `SIM_OPCODE_14_SCAN_FOR_OBJECT` | `scanning.op_scan_for_closest_object` |
| `SIM_OPCODE_15/16/17_ROTATE_SCANNER_*` | `scanning.op_rotate_scanner_*` |
| `SIM_OPCODE_18/19_LOCK/UNLOCK` | `scanning.op_lock_scanner / op_unlock_scanner` |
| `SIM_OPCODE_1E/03/35/5A/5B/5C/63_FIRE_*` | `combat.op_fire_at_*` |
| `SIM_OPCODE_21_JAM_SCANNER_SIGNAL` | `special.op_jam_scanner` |
| `SIM_OPCODE_22_IF_BEING_SCANNED` | `conditionals.op_if_being_scanned` |
| `SIM_OPCODE_23_LAUNCH_REMOTE_SCANNER` | `special.op_launch_remote` |
| `SIM_OPCODE_31/32/33_GOTO/DO/RETURN` | `control.op_branch_to / op_do_gosub / op_resume` |
| `SIM_OPCODE_34/36/37_VAR_*` | `control.op_set_var / op_set_var_plus / op_set_var_minus` |
| `SIM_OPCODE_3D/3E/57/58_COMMLINK_*` | `special.op_commlink_off / op_copy_commlink_data / op_commlink_on / op_clear_commlink_data` |
| `SIM_OPCODE_40/42/43_IF_A_CMP_*` | `conditionals.op_if_var_cmp_value / _plus / _minus` |
| `SIM_OPCODE_4D/4E_RAISE/LOWER_SHIELD` | `special.op_raise_shield / op_lower_shield` |
| `SIM_OPCODE_51..55_REPAIR_*` | `special.op_repair_*` |
| `SIM_OPCODE_56_TRANSMIT_CODE_TO_TEAM` | `special.op_transmit_code` |
| `SIM_OPCODE_59_GET_DISTANCE_TO_XY` | `control.op_get_distance` |
| `SIM_OPCODE_66/67_IF_ALLY_*` | `conditionals.op_if_ally_active / _inactive` |
| `SIM_OPCODE_68/69_GET_RANDOM*` | `control.op_get_random / op_get_random_to` |
| `SIM_OPCODE_6A_BEEP` | `control.op_beep` |
| `SIM_OPCODE_6B_BREAK` | `control.op_break` |

Every IF_* opcode maps to the correspondingly-named handler in
`conditionals.py`. The authoritative dispatch mapping (all 108 slots) is
`omega_sim/sim/opcodes/table.py`; it was regenerated against `NEW_SYN.DAT`
(the game's own opcode description table) and cross-checked against the
`cSimCPU_OpcodeTable` ordering dumped here.

## Quirks worth knowing for porters

1. **Fuel-zero is fatal in the outer loop, not in an opcode.** No opcode here
   checks `FUELLEVEL != 0` before doing work *except* when the effect is an
   action that actually burns a cycle (fire, shield, jam, launch, lock). The
   dispatcher loop skips per-tick scanner / movement / fuel-burn work when
   `FUELLEVEL == 0`, which is why a tank that runs out of fuel still executes
   CCL but stops moving, scanning, and dying.
2. **CLEAR DATA (0x58) overruns by 2 words.** Preserved for compatibility.
3. **IF FUEL EMPTY (0x11) is identical to IF FUEL REMAINING (0x10).** Shipped
   bug in the binary; Python port matches.
4. **Opcode 0x31 doubles as GOTO and DO.** The high bit of the label word
   selects DO semantics. This lets the compiler emit one opcode byte for both
   cases.
5. **Call stack overflow is handled by sliding**, not clobbering the top. The
   oldest frame is dropped via `memmove`, keeping the most-recent 8 returns
   reachable. In practice CCL programs never nest that deeply.
6. **Accelerator runs CCL every tick; non-Accelerator tanks every other tick.**
   See `toggleFlagEachRound` in `SIM_opcode_processing`.
7. **Weapon-cycle cost is not in the opcode.** It comes from the weapon table
   consumed inside `SIM_tank_fire_weapon` (sets `neededCPUCycles`); the
   dispatcher then idles the tank for that many cycles before running the
   next opcode.
8. **`LOCKEDSTATE` encodes both target kind and index.** Low 4 bits = target
   slot/tank index, high bits = flags (`IS_OBJECT`, `IS_ENEMY`, `LOST_LOCK`).
   Many conditionals inspect it directly.

## Source

* Binary: `Omega Game Code/OMEGA.PRG` (Atari ST, OMEGA by Origin Systems, 1989)
* Ghidra project: `Omega Game Code/OMEGA.rep`
* Dispatch loop: `SIM_opcode_processing` @ `0x0002c496`
* Dispatch table: `cSimCPU_OpcodeTable` @ `0x00042d2a` (108 big-endian 32-bit pointers)
* Python port entry: `Omega_Python/omega_sim/sim/opcodes/table.py`
