# Fuel in OMEGA

How the game spends fuel, taken from the byte-identical C reconstruction in
`recon/omega/` (the only reference), and where `omega_sim` does the same.
File:line references are to `recon/omega/`.

## The fuel clock: `usefuel()` (usefuel.c:69-88)

An opcode does not burn a unit of fuel. It calls `usefuel()`, which takes
`CLK_STEP` (3) off the running tank's clock, `tkclock[simcur]`. Only when the
clock reaches zero or less is one unit of `FUELLEVEL` (register 18) burnt:

```c
tkclock[simcur] -= CLK_STEP;
if (tkclock[simcur] <= 0) {
        tkclock[simcur] = cpuspd[curtnk->tr_part[PART_DRIVE]];
        if (curtnk->tr_spcl[SI_MISER])
                tkclock[simcur] = tkclock[simcur] << 1;
        fuel = curtnk->tr_reg[R_FUELLEVEL] - 1;
        if (fuel <= 0 && curtnk->tr_reg[R_FUELLEVEL]) {
                curtnk->tr_reg[R_SHIELDUP] = 0;
                simstat.tmlive[TEAMOF(simcur)]--;
                killist[simcpu.numtank - simstat.numlive] = simcur;
                simstat.numlive--;
                fuel = 0;
        }
        INVSet(simcur, R_FUELLEVEL, fuel);
}
```

- **The refill** comes from `cpuspd[]` (operand.c:244), indexed by the
  **drive** part (`PART_DRIVE`, index 2):
  `{0, 159, 116, 95, 116, 159, 95, 116, 159, 116, 159}`. The Energy Miser
  (`SI_MISER`) doubles the refill.
- **Calls per unit** are `ceil(refill / 3)`: 32, 39 or 53 calls for a
  refill of 95, 116 or 159, and 64, 78 or 106 with the Miser.
  Drive part 0 has a refill of 0, so every call burns a unit.
- **Clamping.** `INVSet` stores `max(0, min(v, 100))` (invget.c). An empty
  tank computes `fuel = -1` and stores 0. The clock keeps running on an
  empty tank, but nothing else happens.
- **Running dry.** The call that takes `FUELLEVEL` from 1 to 0 lowers the
  shield and books the tank out of the battle: `tmlive[]` and `numlive`
  go down, and the tank is added to `killist[]`. These are the same three
  lines `simkill()` uses. `R_ISDEAD` is **not** set.

Python: `burn_fuel()` in `omega_sim/sim/opcodes/_helpers.py`. The clock is
`TankState.fuel_cycle_weight`, the refill is `_reset_fuel_cycle_weight()`
(`DRIVE_WEIGHTS` in `config.py`, doubled by the Miser), and the booking is
`SimState.book_out()`.

## Battle start (batlset.c:100-101)

```c
curtnk->tr_reg[R_FUELLEVEL] = curtnk->tr_part[PART_FUEL] * 10;
tkclock[i] = cpuspd[curtnk->tr_part[PART_DRIVE]];
```

The first clock is **not** doubled by the Miser. Only a refill inside
`usefuel()` is doubled, so a Miser tank's first unit costs as many calls as
it would without the Miser. Python: `TankState._initial_fuel_clock()` and
`_init_vars()` (`FUELLEVEL = fuel_cells * 10`), `omega_sim/sim/tank.py`.

## A tank that runs dry

The tank is out of the battle but is **not destroyed**. It stays on its
square with the tank bit set, so it still blocks movement and can be scanned
and shot. The interpreter keeps running it (simexec.c skips only tanks with
`R_ISDEAD` set). What changes:

| Where | Gate on `FUELLEVEL` | Effect of an empty tank |
|---|---|---|
| simexec.c:161 | `if (FUELLEVEL)` around `scnlock()`, `tnkmove()`, `tnkdist()` | No movement steps, no scanner-lock tracking, no distance update. A tank whose destination differs from its position never fetches another opcode (simexec.c only runs an opcode at the destination). So a MOVE issued while dry, or a move that ran dry partway, **freezes its program**. |
| dofire.c:84-88 | `!FUELLEVEL` returns (after both `usefuel()`) | Cannot fire |
| doscan.c:91-96 | `!FUELLEVEL` returns (sweeps only, after `usefuel()`) | SCAN FOR finds nothing. DETECT still works. |
| oprot.c:124-126, 143-145 | `FUELLEVEL` required | Cannot turn the tank or rotate the scanner (the 16-cycle wait is still charged) |
| movshld.c:231 | `SI_SHIELD && FUELLEVEL` | Cannot raise the shield |
| simkill.c:98 | `if (FUELLEVEL)` before booking | A dry tank that is later destroyed is not booked out a second time |
| endbatl.c:80 | `!ISDEAD && FUELLEVEL && tmlive[team]` | A dry tank never gets the win |
| simthen.c:333-336, 388-391 | none | IF FUEL IS REMAINING / IF FUEL IS EMPTY have empty bodies: they test nothing and never branch. |

Nothing else checks fuel. A dry tank can still REPAIR (the kit is used and
the damage is repaired), LOCK, UNLOCK, JAM, LAUNCH a remote scanner, LOWER
its shield, DETECT, use the CommLink, set variables and SELF DESTRUCT. A dry
tank cannot move or fire, so it never resets `stalltm` (dofire.c:89,
tnkmove.c:132).

Python: `vm._run_tank_step()` (`if tank.get_var('FUELLEVEL')`),
`vm._process_deaths()`, `SimState.winners()`, `SimState.is_live()`
(`index not in killist and not is_dead`), and the gates in `combat.py`,
`scanning/_scantbl.py`, `movement.py`, `scanning/__init__.py` and
`special.py`. `op_if_fuel_remaining` and `op_if_fuel_empty` are empty
(`conditionals.py`).

## The shield drain (simexec.c:159-160)

```c
if (curtnk->tr_reg[R_SHIELDUP])
        usefuel();
```

This runs once per **turn**, after the opcode, whenever the tank's `tr_wait`
has reached 0. It does not run on every pass. It also runs on turns where
the tank is still moving and fetches no opcode. A RAISE SHIELD therefore
makes two `usefuel()` calls in its turn (raishld's own call and the drain).
A LOWER SHIELD makes one, because the shield is already down when the drain
test runs. Python: `vm._run_tank_step()`.

## `usefuel()` calls per opcode

"Calls" counts `usefuel()` calls, each worth 3 clock ticks. It does not
count fuel units. "Always" means the call comes before any test, so the call
is made even when the opcode then does nothing.

| Opcodes (optab index) | C handler | Calls | When | Wait (`tr_wait`) |
|---|---|---:|---|---|
| FIRE AT OBJ 3, AT TANK 30, AT XY 53, TANK DIR 90, SCANNER DIR 91, OBSTRUCTION 92, ENEMY HQ 99 | `dofire` (dofire.c:82-83) | 2 | always; then the shot needs `WEAPDAMAGE<100`, a weapon, `FUELLEVEL`, shield down | 50/30/40 by weapon, only if fired |
| SCAN FOR ENEMY HQ 13, OBJECT 20, ENEMY 58 | `doscan` (doscan.c:81) | 1 | always; then the sweep needs `SCANDAMAGE<100`, a scanner, `FUELLEVEL` | 8, always |
| DETECT AT DIR 10, TANK DIR 36, SCANNER DIR 37 | `doscan` | 1 | always; no part or fuel gate | 4, always |
| TURN LEFT 5, RIGHT 6, TO DIR 7, TO XY 8, TO ENEMY HQ 11, TO ENEMY 12, ALIGN TANK 38 | `opturn` (oprot.c:147) | 1 | only if `TREADDAMAGE<100`, a drive, `FUELLEVEL` | 16, always |
| ROTATE SCANNER LEFT 21, RIGHT 22, TO DIR 23, TO XY 56, TO ENEMY 57, ALIGN SCANNER 80 | `oprot` (oprot.c:128) | 1 | only if `WEAPDAMAGE<100`, a **weapon**, `FUELLEVEL` | 16, always |
| LOCK 24 | `lokscan` (lokscan.c:102) | 1 | always | 5, only if a lock is set |
| JAM 33 | `jamscan` (jamscan.c:76) | 1 | always | 8, only with the Jammer |
| LAUNCH 35 | `launscn` (launscn.c:98) | 1 | always | 15, only if launched |
| RAISE SHIELD 77 | `raishld` (movshld.c:230) | 1 | always (plus the drain, see above) | 10, only with Shield and fuel |
| LOWER SHIELD 78 | `lowshld` (movshld.c:87) | 1 | always | 5, only with Shield |
| REPAIR INTERNAL 81, ARMOR 82, TREADS 83, SCANNER 84, WEAPON 85 | `repair` (repair.c:111-112) | 2 | only if `KITSLEFT` and the register is non-zero (the kit is used up even when the register is 0) | 60, only if repaired |
| movement step (not an opcode) | `tnkmove` (tnkmove.c:130-131) | 2 | each step; called only with `FUELLEVEL` (simexec.c:161); needs `TREADDAMAGE<100` and a drive | 40 + class + drive adjustment |
| shield drain (not an opcode) | `simexec` (simexec.c:160) | 1 | each turn with `SHIELDUP` | — |

Every other opcode makes **no** `usefuel()` call. That covers MOVE FORWARD
and MOVE BACKWARD (`setdest` only sets the destination and the 40-cycle
wait), UNLOCK, all IF opcodes, the branch, DO, RESUME and END opcodes,
SET/SETADD/SETSUB, SELF DESTRUCT, GET DISTANCE, GET RANDOM and GET RANDOM
TO, the five CommLink opcodes, BEEP and BREAK. `grep usefuel recon/omega/*.c`
finds only the callers listed in the table.

**Python check.** Each of the 108 `OPCODE_TABLE` handlers was run twice: once
with every gate passing, and once with no weapon, destroyed treads and no
special items. The change in `fuel_cycle_weight` matched the table above for
all 216 runs. The Python call sites are `combat.fire_weapon`,
`scanning/_scantbl.doscan`, `movement._turn_tank`,
`scanning._turn_scanner`, `scanning.op_lock_scanner`,
`special.op_jam_scanner`, `special.op_launch_remote`,
`special.op_raise_shield`, `special.op_lower_shield`, `special._repair`,
`movement.process_movement` and `vm._run_tank_step`.

## Tests

- Clock and refill: `test_obstruction_fuel_tick.py`
  (`test_fuel_does_not_drop_on_first_call`,
  `test_fuel_drops_only_after_weight_reaches_zero`,
  `test_weight_resets_after_decrement`, `test_energy_miser_doubles_weight`),
  `test_tank_properties.py`
  (`test_reset_fuel_cycle_weight_returns_table_value`,
  `test_energy_miser_doubles_the_weight`), `test_special_items.py`
  (`test_fuel_cycle_weight_doubled`, `test_without_energy_miser_normal_weight`,
  `test_fuel_burns_slower_with_miser`).
- Running dry: `test_regressions_fuel_move_repair.py`
  (`test_fuel_drain_to_zero_does_not_set_isdead`,
  `test_fuel_drain_to_zero_drops_shield`), `opcodes/test_helpers.py`
  (`test_burn_fuel_on_empty_tank_leaves_shield`,
  `test_burn_fuel_drops_shield_when_fuel_runs_out`), `test_c_foundations.py`
  (`test_booking`, `test_killed_later_is_not_booked_twice`),
  `test_c_battle_loop.py` (`test_out_of_fuel_tank_is_out_but_not_destroyed`,
  `test_no_tracking_without_fuel`), `test_hq_victory.py`
  (`test_winner_needs_fuel`).
- Shield drain: `opcodes/test_vm.py` (`test_run_one_tick_burns_fuel_for_shield`).
- Calls per opcode: `test_fuel_burn_audit.py` (scanner rotation and its three
  skip cases, scan, lock, and the no-fuel opcodes), `test_regressions_fuel_move_repair.py`
  (`test_turn_burns_one_fuel_cycle`, `test_turn_skips_when_fuel_empty`,
  `test_repair_burns_two_fuel_cycles`, `test_raise_shield_burns_fuel`,
  `test_raise_shield_requires_fuel_above_zero`, `test_lower_shield_burns_fuel`),
  `test_regressions_random_lock_commlink.py` (`test_jam_burns_fuel`),
  `test_manual_compliance.py` (`test_detect_burns_fuel`,
  `test_detect_runs_with_empty_fuel`), `test_c_move_combat.py`
  (`test_wait_and_fuel`), `test_c_scan_cond.py` (`test_gates_and_fuel`),
  `opcodes/test_scanning.py` (`test_scan_skipped_when_no_fuel`),
  `opcodes/test_combat.py` (`test_fire_skipped_when_out_of_fuel`).
- Empty IF FUEL bodies: `test_opcode_behavior.py` (`test_fuel_remaining`,
  `test_fuel_empty`).

## History

An earlier version of this file was an audit against the Ghidra
decompilation. It got several things wrong:

- Its "Fuel" column counted `usefuel()` calls as fuel units.
- It listed firing and scanning as burning fuel only once their gates
  passed. Both burn before any test.
- It gave wrong opcode numbers in the zero-fuel list: 0x50 is ALIGN
  SCANNER, 0x43 is an IF, 0x4B is IF KIT, and 0x00 is END, not NOP.
- It described the shield drain as happening on every tick.

The scanner-rotation fix it recorded, where `oprot` needs a working weapon
and makes one call, is correct and is still in place.
