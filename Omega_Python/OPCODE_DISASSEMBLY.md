# OMEGA P-code Opcode Reference

This is a reference for all 108 opcodes of the cybertank CPU in `OMEGA.PRG`
(Atari ST, Origin Systems, 1989). Everything here comes from the
byte-identical C reconstruction in `recon/omega/`. `make omega-prg` rebuilds
`OMEGA.PRG` byte for byte from that source, so the C is the reference. Each
row was checked against the C handler and against the Python handler that
`omega_sim/sim/opcodes/table.py` puts in the same slot.

An earlier version of this file was based on the Ghidra decompilation. That
version had wrong semantics for several opcodes, for example IF FUEL,
IF WEAPON, CLEAR DATA, the ally tests and the scan rules. Ghidra's function
names now appear only in the appendix. They are there so that you can match
this file to the Ghidra project.

## Sources and conventions

| What | Where |
|---|---|
| Opcode numbers and names | `recon/omega/opcodes.h` (`OP_*`, `NOPCODE` = 108) |
| Statement text | `NEW_SYN.DAT`, rendered with `recon/tools/opcodes.py`. The optional-word marker (`?ab`, written `<the>` in the C headers) is left out below. |
| Dispatch table | `optab[]` in `recon/omega/operand.c`, at data offset 0x32d2a |
| Handler offsets | the 108 pointers read from `optab[]` in `OMEGA.PRG`. They match the offsets in each C file's header. |
| Register numbers | `recon/omega/tnkrec.h` (`R_*`), with `CY_*` for cycle costs and `SI_*` for special items |
| Python | `omega_sim/sim/opcodes/table.py` and the handler modules it imports |

**Offsets.** Offsets are text offsets, as the recon tooling uses them. To get
a Ghidra address, add 0x10000 (so `opresum` at 0x1b1ba is Ghidra 0x2b1ba).

**Operand bytes** are the bytes that follow the opcode byte:

- `v`: one value operand, read by `opval()` (operand.c). A byte with bit 7
  clear is a literal from 0 to 127. A byte with bit 7 set names a register,
  which is read as a *signed* BYTE:
  - `0x80 | n` with n < 48 is user variable n, `tr_reg[66 + n]`. For n from
    32 to 47 that index runs past `tr_reg[]` into the first program bytes.
  - `0x80 | n` with n ≥ 48 is `tr_reg[n - 48]`.
- `b`: one raw byte, read with `*simpc++`. It is the assignment target, the
  relational operator or the key.
- `L2`: a two-byte big-endian label, read by `oplab()` or skipped by
  `simthen()`.

**Wait** is the value an opcode loads into `tr_wait`. That value is the number
of the tank's later turns that `simexec()` skips before the tank's next
opcode runs. "-" means the opcode leaves `tr_wait` at 0, so it costs only the
turn it runs in.

**usefuel** is the number of `usefuel()` calls (usefuel.c 0x185b4). One call is
not one unit of fuel:

- Each call subtracts 3 from the tank's clock `tkclock[]`.
- When the clock reaches 0 or less, it is reloaded from `cpuspd[drive]`, and
  doubled with the Energy Miser. Then `FUELLEVEL` drops by 1.
- When `FUELLEVEL` reaches 0, the shield drops and the tank leaves the live
  counts (`tmlive`, `numlive`, `killist`). `R_ISDEAD` is not set, so the tank
  stays on the map and keeps running its program.

## Dispatch (simexec.c, module at 0x1c48e)

Each pass of `simexec()` does the following:

1. It bumps the stall timer.
2. It gives every tank a turn, in roster order. On a turn:
   - A dead tank is skipped.
   - On the "flip" pass, a tank is skipped unless it has the Accelerator
     and owes no more than `CY_FASTPASS` (10) cycles.
   - A tank that owes cycles pays one (`tr_wait--`) and does nothing else.
   - Otherwise the tank acts:
     - If it stands on its destination (`TANKX/Y == TANKDESTX/Y`), one opcode
       byte is fetched and dispatched through `optab[]`.
     - A byte that fails `op < 0 || op >= NOPCODE` goes to `Error()`. That
       covers 108 to 127 and, because `op` is a signed BYTE, 128 to 255.
       `Error()` prints the message, beeps and waits for a key (`q` quits the
       program). Execution then goes on at the next byte.
     - Whether or not an opcode ran, a raised shield calls `usefuel()`. Then,
       if the tank still has fuel, the following runs: `scnlock()` (only with
       a working scanner and a non-zero `SCANANGLE`), then `tnkmove()`. If
       either of them changed something and the scanner test holds,
       `tnkdist()` runs.
3. If any tank acted, `simkill()` blows up every tank marked `DEAD_HIT`.
4. The flip flag toggles.

The loop repeats until some tank has acted. A MOVE therefore sets only the
destination. `tnkmove()` then walks one square per acting turn, and the
program does not continue until the tank arrives or the move is cancelled
(`clrdest()`).

`vm.py` (`run_one_tick`, `_run_tank_step`, `_process_deaths`,
`scanner_lock_calculation`) follows this step for step.

## Shared helpers

| Helper | File, offset | What it does |
|---|---|---|
| `opval()` | operand.c 0x18392 | Reads one value operand (see above). |
| `opset(reg, val)` | operand.c 0x18404 | Clamps `val` to 0..100 and stores it into `tr_reg[66 + (reg & 31)]`. The destination is always a user variable. |
| `oplab()` | operand.c 0x1844a | Reads the high byte, then the low byte. If the low 14 bits reach the end of the program, it reports `Lab 0x%x/0x%x tnk %d off 0x%x` through `Error()`. The label comes back unmasked. |
| `oprel(a, rel, b)` | operand.c 0x18504 | Masks both operands to a byte, so the compare is **unsigned** and sums and differences wrap. `rel` 0..5 is `==`, `!=`, `<`, `>`, `>=`, `<=`. Any other `rel` is false. |
| `simthen(cond)` | simthen.c 0x19bcc | If `cond` (a BYTE) is non-zero, calls `branch()`. Otherwise it skips the two label bytes. |
| `branch()` / `opcall(ofs)` | branch.c | See OP_BRANCH and OP_DO below. `opcall` pushes `simpc` onto `tr_seg[]`. At depth 8 it first slides the stack down with `memmove`, which drops the oldest entry. It then jumps to `tr_mem[ofs & 0x7fff]`. |
| `oprot(dir)` | oprot.c 0x18d26 | `tr_wait = CY_ROTATE` (16) always. If `WEAPDAMAGE < 100`, a weapon is fitted and `FUELLEVEL != 0`, it calls `usefuel()`, `tnkrot()` (which sets `DRAWDIR`, reg 62) and `SCANDIR = dir & 7`. The scanner turns with the gun, so a working weapon is required, not a working scanner. |
| `opturn(dir)` | oprot.c 0x18da0 | `tr_wait = 16` always. If `TREADDAMAGE < 100`, a drive is fitted and `FUELLEVEL != 0`, it calls `usefuel()` and `tnkturn(..., -1)`. That sets `TANKDIR` and `DRAWDIR` to `dir & 7`. |
| `dirto(y, x, ty, tx)` | rand.c | Gives the heading from the signs of the differences only. Due north returns 8 and the tank's own square returns -1. Callers mask with 7, so these become 0 and 7 (north-west). |
| `setdest(dist, dir)` | movshld.c 0x1ae7e | `tr_wait = CY_MOVE` (40). Sets `TANKDESTY/X` (21/20) to the tank's square plus `dist` steps along `dir`, each clamped to 0..63. |
| `doscan(what, lastreg)` | doscan.c 0x18e22 | The scans and detects. See "Scanning" below. |
| `dofire(row, col)` | dofire.c 0x19484 | The shot. See "Combat" below. |
| `repair(reg)` | repair.c 0x1b06a | See "Repair" below. |
| `tnkhurt(t, reg, amt)` | usefuel.c | `amt >>= clsred[class - 1]`, then `rand(amt) + 1`, capped at 100. Sets `DEAD_HIT` when `INTDAMAGE` or `ARMORDAMAGE` reaches 100. |
| `rand(n)` | rand.c | Returns 0..n-1. For n ≤ 1 it returns 0 and leaves the seed alone. Uses the LCG `rseed * 27941 + 1`. |
| `cansee(r, c, r2, c2)` | cansee.c 0x18b90 | Steps `stpline()` toward the target. It fails on a tank bit or on terrain class ≥ `TT_TREES` (4) before the target. The target square itself is not tested. |
| `tnkdist(t)` | tnkdist.c 0x1bfee | Recomputes the eight DIST registers from their X/Y pairs. The distance is Chebyshev. An X of 0 gives a distance of 0. |

## Opcode table

| Op | Hex | Name (opcodes.h) | Statement (NEW_SYN.DAT) | C handler | Offset | Operand bytes | Wait | usefuel | Python handler |
|---:|---:|---|---|---|---:|---|---|---|---|
| 0 | 0x00 | `OP_END` | `RESUME` | `opresum` (rotscn.c) | 0x1b1ba | - | - | - | `control.op_end` |
| 1 | 0x01 | `OP_MOVEFWD` | `MOVE TANK FORWARD <n>` | `movfwd` (movshld.c) | 0x1af6e | v | 40 | - (mover: 2 per step) | `movement.op_move_forward` |
| 2 | 0x02 | `OP_MOVEBACK` | `MOVE TANK BACKWARD <n>` | `movback` (movshld.c) | 0x1af3e | v | 40 | - (mover: 2 per step) | `movement.op_move_backward` |
| 3 | 0x03 | `OP_FIREOBJ` | `FIRE WEAPON AT CLOSEST OBJECT` | `firobj` (fireops.c) | 0x19876 | - | 50/30/40 if fired | 2 | `combat.op_fire_at_closest_object` |
| 4 | 0x04 | `OP_SELFDESTRUCT` | `SELF DESTRUCT` | `selfdst` (scnfor.c) | 0x1b33e | - | - | - | `control.op_self_destruct` |
| 5 | 0x05 | `OP_TURNLEFT` | `TURN TANK LEFT <n>` | `turnlft` (turntnk.c) | 0x1b698 | v | 16 always | 1 if turned | `movement.op_turn_tank_left` |
| 6 | 0x06 | `OP_TURNRIGHT` | `TURN TANK RIGHT <n>` | `turnrgt` (turntnk.c) | 0x1b6c4 | v | 16 always | 1 if turned | `movement.op_turn_tank_right` |
| 7 | 0x07 | `OP_TURNDIR` | `TURN TANK TO <n>` | `turndir` (turntnk.c) | 0x1b6f0 | v | 16 always | 1 if turned | `movement.op_turn_to_direction` |
| 8 | 0x08 | `OP_TURNXY` | `TURN TANK TO <n> <n>` | `trntoxy` (trnface.c) | 0x1b7b6 | v v | 16 always | 1 if turned | `movement.op_turn_to_xy` |
| 9 | 0x09 | `OP_IFNOTSCANNED` | `IF TANK IS NOT BEING SCANNED THEN` | `notscan` (simthen.c) | 0x1a12c | L2 | - | - | `conditionals.op_if_not_being_scanned` |
| 10 | 0x0A | `OP_DETECTDIR` | `DETECT OBSTRUCTION AT <n>` | `detobs` (fireops.c) | 0x197fa | v | 4 | 1 | `scanning.op_detect_obstruction_at_dir` |
| 11 | 0x0B | `OP_TURNEHQ` | `TURN TANK TO FACE ENEMY HQ` | `trnehq` (trnface.c) | 0x1b74e | - | 16 always | 1 if turned | `movement.op_turn_to_face_enemy_hq` |
| 12 | 0x0C | `OP_TURNENEMY` | `TURN TANK TO FACE ENEMY TANK` | `trnenm` (trnface.c) | 0x1b782 | - | 16 always | 1 if turned | `movement.op_turn_to_face_enemy_tank` |
| 13 | 0x0D | `OP_SCANEHQ` | `SCAN FOR ENEMY HQ` | `scnehq` (scnfor.c) | 0x1b2f6 | - | 8 | 1 | `scanning.op_scan_for_enemy_hq` |
| 14 | 0x0E | `OP_IFTREADSOK` | `IF TANK TREADS ARE FUNCTIONAL THEN` | `trdfunc` (ifrange.c) | 0x1a82c | L2 | - | - | `conditionals.op_if_treads_functional` |
| 15 | 0x0F | `OP_IFTREADSBAD` | `IF TANK TREADS ARE NOT FUNCTIONAL THEN` | `ntrdfnc` (ifnot.c) | 0x1a20e | L2 | - | - | `conditionals.op_if_treads_not_functional` |
| 16 | 0x10 | `OP_IFFUEL` | `IF FUEL IS REMAINING THEN` | `hasfuel` (simthen.c) | 0x19f98 | - (L2 runs as code) | - | - | `conditionals.op_if_fuel_remaining` |
| 17 | 0x11 | `OP_IFNOFUEL` | `IF FUEL IS EMPTY THEN` | `nofuel` (simthen.c) | 0x1a098 | - (L2 runs as code) | - | - | `conditionals.op_if_fuel_empty` |
| 18 | 0x12 | `OP_IFSHIELDUP` | `IF SHIELD IS UP THEN` | `shldup` (shlddwn.c) | 0x1a766 | L2 | - | - | `conditionals.op_if_shield_up` |
| 19 | 0x13 | `OP_IFSHIELDDOWN` | `IF SHIELD IS DOWN THEN` | `shlddwn` (shlddwn.c) | 0x1a740 | L2 | - | - | `conditionals.op_if_shield_down` |
| 20 | 0x14 | `OP_SCANOBJ` | `SCAN FOR CLOSEST OBJECT` | `scnobj` (scnfor.c) | 0x1b30e | - | 8 | 1 | `scanning.op_scan_for_closest_object` |
| 21 | 0x15 | `OP_ROTLEFT` | `ROTATE SCANNER LEFT <n>` | `rotlft` (rotscn.c) | 0x1b1e6 | v | 16 always | 1 if turned | `scanning.op_rotate_scanner_left` |
| 22 | 0x16 | `OP_ROTRIGHT` | `ROTATE SCANNER RIGHT <n>` | `rotrgt` (rotscn.c) | 0x1b212 | v | 16 always | 1 if turned | `scanning.op_rotate_scanner_right` |
| 23 | 0x17 | `OP_ROTDIR` | `ROTATE SCANNER TO <n>` | `rotdir` (rotscn.c) | 0x1b23e | v | 16 always | 1 if turned | `scanning.op_rotate_scanner_to` |
| 24 | 0x18 | `OP_LOCK` | `LOCK SCANNER` | `lokscan` (lokscan.c) | 0x1ad14 | - | 5 if locked | 1 | `scanning.op_lock_scanner` |
| 25 | 0x19 | `OP_UNLOCK` | `UNLOCK SCANNER` | `unlscn` (trnface.c) | 0x1b7dc | - | 5 if item | - | `scanning.op_unlock_scanner` |
| 26 | 0x1A | `OP_IFLOCKED` | `IF SCANNER IS LOCKED THEN` | `scnlckd` (ifobstr.c) | 0x1a5e0 | L2 | - | - | `conditionals.op_if_scanner_locked` |
| 27 | 0x1B | `OP_IFUNLOCKED` | `IF SCANNER IS UNLOCKED THEN` | `scnunlk` (ifscan.c) | 0x1a6e8 | L2 | - | - | `conditionals.op_if_scanner_unlocked` |
| 28 | 0x1C | `OP_IFSCANOK` | `IF SCANNER IS FUNCTIONAL THEN` | `scnfunc` (ifscan.c) | 0x1a6a8 | L2 | - | - | `conditionals.op_if_scanner_functional` |
| 29 | 0x1D | `OP_IFSCANBAD` | `IF SCANNER IS NOT FUNCTIONAL THEN` | `nscnfnc` (ifnot.c) | 0x1a1a6 | L2 | - | - | `conditionals.op_if_scanner_not_functional` |
| 30 | 0x1E | `OP_FIRETANK` | `FIRE WEAPON AT ENEMY TANK` | `firetnk` (fireops.c) | 0x19952 | - | 50/30/40 if fired | 2 | `combat.op_fire_at_enemy_tank` |
| 31 | 0x1F | `OP_IFWEAPOK` | `IF WEAPON IS FUNCTIONAL THEN` | `wpnok` (ifops.c) | 0x1a956 | - (L2 runs as code) | - | - | `conditionals.op_if_weapon_functional` |
| 32 | 0x20 | `OP_IFWEAPBAD` | `IF WEAPON IS NOT FUNCTIONAL THEN` | `nwpnok` (ifnot.c) | 0x1a23a | - (L2 runs as code) | - | - | `conditionals.op_if_weapon_not_functional` |
| 33 | 0x21 | `OP_JAM` | `JAM SCANNER SIGNAL` | `jamscan` (jamscan.c) | 0x1a982 | - | 8 if item | 1 | `special.op_jam_scanner` |
| 34 | 0x22 | `OP_IFSCANNED` | `IF TANK IS BEING SCANNED THEN` | `scanned` (ifscan.c) | 0x1a634 | L2 | - | - | `conditionals.op_if_being_scanned` |
| 35 | 0x23 | `OP_LAUNCH` | `LAUNCH REMOTE SCANNER` | `launscn` (launscn.c) | 0x1aa02 | - | 15 if launched | 1 | `special.op_launch_remote` |
| 36 | 0x24 | `OP_DETECTTANKDIR` | `DETECT OBSTRUCTION AT TANK DIRECTION` | `dettnk` (fireops.c) | 0x1982a | - | 4 | 1 | `scanning.op_detect_at_tank_dir` |
| 37 | 0x25 | `OP_DETECTSCANDIR` | `DETECT OBSTRUCTION AT SCANNER DIRECTION` | `detscn` (fireops.c) | 0x19812 | - | 4 | 1 | `scanning.op_detect_at_scanner_dir` |
| 38 | 0x26 | `OP_ALIGNTANK` | `ALIGN TANK WITH SCANNER` | `algntnk` (fireops.c) | 0x19682 | - | 16 always | 1 if turned | `movement.op_align_tank_with_scanner` |
| 39 | 0x27 | `OP_IFOBSTRUCTED` | `IF MOVEMENT IS OBSTRUCTED THEN` | `obstrct` (ifobstr.c) | 0x1a592 | L2 | - | - | `conditionals.op_if_movement_obstructed` |
| 40 | 0x28 | `OP_IFNOTOBSTRUCTED` | `IF MOVEMENT IS NOT OBSTRUCTED THEN` | `notobst` (simthen.c) | 0x1a0da | L2 | - | - | `conditionals.op_if_movement_not_obstructed` |
| 41 | 0x29 | `OP_IFALIGNED` | `IF TANK IS ALIGNED WITH SCANNER THEN` | `alignsc` (simthen.c) | 0x19cac | L2 | - | - | `conditionals.op_if_scanner_aligned` |
| 42 | 0x2A | `OP_IFNOTALIGNED` | `IF TANK IS NOT ALIGNED WITH SCANNER THEN` | `nalign` (simthen.c) | 0x19fd6 | L2 | - | - | `conditionals.op_if_scanner_not_aligned` |
| 43 | 0x2B | `OP_IFFACINGENEMY` | `IF TANK IS FACING ENEMY TANK THEN` | `facenm` (simthen.c) | 0x19f3e | L2 | - | - | `conditionals.op_if_tank_facing_enemy` |
| 44 | 0x2C | `OP_IFNOTFACINGENEMY` | `IF TANK IS NOT FACING ENEMY TANK THEN` | `nfacenm` (simthen.c) | 0x1a03e | L2 | - | - | `conditionals.op_if_tank_not_facing_enemy` |
| 45 | 0x2D | `OP_IFREMOTE` | `IF REMOTE SCANNER IS AVAILABLE THEN` | `remavl` (ifobstr.c) | 0x1a5be | L2 | - | - | `conditionals.op_if_remote_available` |
| 46 | 0x2E | `OP_IFNOREMOTE` | `IF REMOTE SCANNER IS UNAVAILABLE THEN` | `remunav` (simthen.c) | 0x1a106 | L2 | - | - | `conditionals.op_if_remote_unavailable` |
| 47 | 0x2F | `OP_IFFACINGEHQ` | `IF TANK IS FACING ENEMY HQ THEN` | `facehq` (simthen.c) | 0x19f0a | L2 | - | - | `conditionals.op_if_facing_enemy_hq` |
| 48 | 0x30 | `OP_IFNOTFACINGEHQ` | `IF TANK IS NOT FACING ENEMY HQ THEN` | `nfacehq` (simthen.c) | 0x1a00a | L2 | - | - | `conditionals.op_if_not_facing_enemy_hq` |
| 49 | 0x31 | `OP_BRANCH` | `BRANCH TO <label>` | `branch` (branch.c) | 0x19b88 | L2 | - | - | `control.op_branch_to` |
| 50 | 0x32 | `OP_DO` | `DO <label>` | `opdo` (branch.c) | 0x19b70 | L2 | - | - | `control.op_do_gosub` |
| 51 | 0x33 | `OP_RESUME` | `RESUME` | `opret` (repops.c) | 0x1b17c | - | - | - | `control.op_resume` |
| 52 | 0x34 | `OP_SET` | `<var> = <value>` | `opasgn` (asgops.c) | 0x1ac64 | b v | - | - | `control.op_set_var` |
| 53 | 0x35 | `OP_FIREXY` | `FIRE WEAPON AT <n> <n>` | `firexy` (fireops.c) | 0x199fa | v v | 50/30/40 if fired | 2 | `combat.op_fire_at_xy` |
| 54 | 0x36 | `OP_SETADD` | `<var> = <var> + <value>` | `opadd` (asgops.c) | 0x1ac94 | b v v | - | - | `control.op_set_var_plus` |
| 55 | 0x37 | `OP_SETSUB` | `<var> = <var> - <value>` | `opsub` (asgops.c) | 0x1acd2 | b v v | - | - | `control.op_set_var_minus` |
| 56 | 0x38 | `OP_ROTXY` | `ROTATE SCANNER TO <n> <n>` | `rottoxy` (rotface.c) | 0x1b2d0 | v v | 16 always | 1 if turned | `scanning.op_rotate_scanner_to_xy` |
| 57 | 0x39 | `OP_ROTENEMY` | `ROTATE SCANNER TO FACE ENEMY TANK` | `rotenm` (rotface.c) | 0x1b29c | - | 16 always | 1 if turned | `scanning.op_rotate_scanner_to_face_enemy` |
| 58 | 0x3A | `OP_SCANENEMY` | `SCAN FOR ENEMY TANK` | `scnenm` (scnfor.c) | 0x1b326 | - | 8 | 1 | `scanning.op_scan_for_enemy_tank` |
| 59 | 0x3B | `OP_IFENEMYFOUND` | `IF ENEMY TANK WAS FOUND THEN` | `enmfnd` (shlddwn.c) | 0x1a788 | L2 | - | - | `conditionals.op_if_enemy_found` |
| 60 | 0x3C | `OP_IFNOENEMY` | `IF ENEMY TANK WAS NOT FOUND THEN` | `nenmfnd` (ifnot.c) | 0x1a1e8 | L2 | - | - | `conditionals.op_if_enemy_not_found` |
| 61 | 0x3D | `OP_COMMOFF` | `SWITCH COMMLINK OFF` | `comoff` (comlink.c) | 0x1b366 | - | - | - | `special.op_commlink_off` |
| 62 | 0x3E | `OP_COPYDATA` | `COPY COMMLINK DATA` | `comcpy` (fireops.c) | 0x1976c | - | - | - | `special.op_copy_commlink_data` |
| 63 | 0x3F | `OP_IFOBJFOUND` | `IF CLOSEST OBJECT WAS FOUND THEN` | `objfnd` (ifobj.c) | 0x1a302 | L2 | - | - | `conditionals.op_if_object_found` |
| 64 | 0x40 | `OP_IFREL` | `IF <var> <rel> <value> THEN` | `ifrel` (ifrange.c) | 0x1a858 | v b v L2 | - | - | `conditionals.op_if_var_cmp_value` |
| 65 | 0x41 | `OP_IFEHQFOUND` | `IF ENEMY HQ WAS FOUND THEN` | `ehqfnd` (simthen.c) | 0x19e40 | L2 | - | - | `conditionals.op_if_enemy_hq_found` |
| 66 | 0x42 | `OP_IFRELADD` | `IF <var> <rel> <var> + <value> THEN` | `ifadd` (ifops.c) | 0x1a8a2 | v b v v L2 | - | - | `conditionals.op_if_var_cmp_var_plus` |
| 67 | 0x43 | `OP_IFRELSUB` | `IF <var> <rel> <var> - <value> THEN` | `ifsub` (ifops.c) | 0x1a8fa | v b v v L2 | - | - | `conditionals.op_if_var_cmp_var_minus` |
| 68 | 0x44 | `OP_IFNOEHQ` | `IF ENEMY HQ WAS NOT FOUND THEN` | `ehqnfnd` (simthen.c) | 0x19ea2 | L2 | - | - | `conditionals.op_if_enemy_hq_not_found` |
| 69 | 0x45 | `OP_IFFACINGXY` | `IF TANK FACING <n> <n> THEN` | `facexy` (simthen.c) | 0x19f72 | v v L2 | - | - | `conditionals.op_if_facing_xy` |
| 70 | 0x46 | `OP_IFNOOBJ` | `IF CLOSEST OBJECT WAS NOT FOUND THEN` | `objnfnd` (ifobj.c) | 0x1a3fa | L2 | - | - | `conditionals.op_if_object_not_found` |
| 71 | 0x47 | `OP_IFENEMYNEAR` | `IF ENEMY TANK IS WITHIN WEAPON RANGE THEN` | `enmnear` (shlddwn.c) | 0x1a7aa | L2 | - | - | `conditionals.op_if_within_weapon_range` |
| 72 | 0x48 | `OP_IFENEMYFAR` | `IF ENEMY TANK IS BEYOND WEAPON RANGE THEN` | `enmbeyd` (ifrange.c) | 0x1a7ea | L2 | - | - | `conditionals.op_if_beyond_weapon_range` |
| 73 | 0x49 | `OP_IFOBJNEAR` | `IF CLOSEST OBJECT IS WITHIN WEAPON RANGE THEN` | `objnear` (ifobj.c) | 0x1a3ba | L2 | - | - | `conditionals.op_if_obj_within_range` |
| 74 | 0x4A | `OP_IFOBJFAR` | `IF CLOSEST OBJECT IS BEYOND WEAPON RANGE THEN` | `objbeyd` (ifobj.c) | 0x1a420 | L2 | - | - | `conditionals.op_if_obj_beyond_range` |
| 75 | 0x4B | `OP_IFKIT` | `IF REPAIR KIT IS AVAILABLE THEN` | `haskit` (simthen.c) | 0x19fb4 | L2 | - | - | `conditionals.op_if_kit_available` |
| 76 | 0x4C | `OP_IFNOKIT` | `IF REPAIR KIT IS UNAVAILABLE THEN` | `nokit` (simthen.c) | 0x1a0b4 | L2 | - | - | `conditionals.op_if_kit_unavailable` |
| 77 | 0x4D | `OP_RAISESHIELD` | `RAISE SHIELD` | `raishld` (movshld.c) | 0x1af98 | - | 10 if raised | 1 | `special.op_raise_shield` |
| 78 | 0x4E | `OP_LOWERSHIELD` | `LOWER SHIELD` | `lowshld` (movshld.c) | 0x1ae46 | - | 5 if item | 1 | `special.op_lower_shield` |
| 79 | 0x4F | `OP_IFNOTFACINGXY` | `IF TANK NOT FACING <n> <n> THEN` | `nfacexy` (simthen.c) | 0x1a072 | v v L2 | - | - | `conditionals.op_if_not_facing_xy` |
| 80 | 0x50 | `OP_ALIGNSCAN` | `ALIGN SCANNER WITH TANK` | `algnscn` (fireops.c) | 0x196a4 | - | 16 always | 1 if turned | `scanning.op_align_scanner_with_tank` |
| 81 | 0x51 | `OP_REPINTERNAL` | `REPAIR INTERNAL` | `repintl` (repops.c) | 0x1b12c | - | 60 if repaired | 2 if repaired | `special.op_repair_internal` |
| 82 | 0x52 | `OP_REPARMOR` | `REPAIR ARMOR` | `reparmr` (repops.c) | 0x1b118 | - | 60 if repaired | 2 if repaired | `special.op_repair_armor` |
| 83 | 0x53 | `OP_REPTREADS` | `REPAIR TREADS` | `reptred` (repops.c) | 0x1b154 | - | 60 if repaired | 2 if repaired | `special.op_repair_treads` |
| 84 | 0x54 | `OP_REPSCANNER` | `REPAIR SCANNER` | `repscan` (repops.c) | 0x1b140 | - | 60 if repaired | 2 if repaired | `special.op_repair_scanner` |
| 85 | 0x55 | `OP_REPWEAPON` | `REPAIR WEAPON` | `repweap` (repops.c) | 0x1b168 | - | 60 if repaired | 2 if repaired | `special.op_repair_weapon` |
| 86 | 0x56 | `OP_TRANSMIT` | `TRANSMIT CODE <value> TO TEAM` | `transmit` (comlink.c) | 0x1b3b4 | v | - | - | `special.op_transmit_code` |
| 87 | 0x57 | `OP_COMMON` | `SWITCH COMMLINK ON` | `comon` (comlink.c) | 0x1b38c | - | - | - | `special.op_commlink_on` |
| 88 | 0x58 | `OP_COMMCLEAR` | `CLEAR COMMLINK DATA` | `comclr` (fireops.c) | 0x1972c | - | - | - | `special.op_clear_commlink_data` |
| 89 | 0x59 | `OP_GETDIST` | `GET DISTANCE TO <n> <n>` | `getdist` (fireops.c) | 0x19a20 | v v | - | - | `control.op_get_distance` |
| 90 | 0x5A | `OP_FIRETANKDIR` | `FIRE WEAPON AT TANK DIRECTION` | `firetdr` (fireops.c) | 0x19986 | - | 50/30/40 if fired | 2 | `combat.op_fire_at_tank_dir` |
| 91 | 0x5B | `OP_FIRESCANDIR` | `FIRE WEAPON AT SCANNER DIRECTION` | `firscn` (fireops.c) | 0x198de | - | 50/30/40 if fired | 2 | `combat.op_fire_at_scanner_dir` |
| 92 | 0x5C | `OP_FIREOBSTR` | `FIRE WEAPON AT OBSTRUCTION` | `firobs` (fireops.c) | 0x198aa | - | 50/30/40 if fired | 2 | `combat.op_fire_at_obstruction` |
| 93 | 0x5D | `OP_IFKEY` | `IF LAST KEY PRESSED THEN` | `keypres` (ifkey.c) | 0x1afe2 | L2 | - | - | `conditionals.op_if_any_key_pressed` |
| 94 | 0x5E | `OP_IFKEYEQ` | `IF LAST KEY PRESSED = <key> THEN` | `keyeq` (ifkey.c) | 0x1affc | b L2 | - | - | `special.op_key_pressed` |
| 95 | 0x5F | `OP_IFOBJEHQ` | `IF CLOSEST OBJECT IS ENEMY HQ THEN` | `objehq` (ifobj.c) | 0x1a268 | L2 | - | - | `conditionals.op_if_object_is_enemy_hq` |
| 96 | 0x60 | `OP_IFOBJALLYHQ` | `IF CLOSEST OBJECT IS ALLY HQ THEN` | `objally` (ifobj.c) | 0x1a324 | L2 | - | - | `conditionals.op_if_object_is_ally_hq` |
| 97 | 0x61 | `OP_IFOBSTREHQ` | `IF OBSTRUCTION IS ENEMY HQ THEN` | `obsenhq` (ifobj.c) | 0x1a462 | L2 | - | - | `conditionals.op_if_obstruction_is_enemy_hq` |
| 98 | 0x62 | `OP_IFOBSTRALLYHQ` | `IF OBSTRUCTION IS ALLY HQ THEN` | `obsally` (ifobj.c) | 0x1a4fc | L2 | - | - | `conditionals.op_if_obstruction_ally_hq` |
| 99 | 0x63 | `OP_FIREEHQ` | `FIRE WEAPON AT ENEMY HQ` | `firehq` (fireops.c) | 0x19842 | - | 50/30/40 if fired | 2 | `combat.op_fire_at_enemy_hq` |
| 100 | 0x64 | `OP_IFEHQNEAR` | `IF ENEMY HQ IS WITHIN WEAPON RANGE THEN` | `ehqnear` (simthen.c) | 0x19e62 | L2 | - | - | `conditionals.op_if_hq_within_range` |
| 101 | 0x65 | `OP_IFEHQFAR` | `IF ENEMY HQ IS BEYOND WEAPON RANGE THEN` | `ehqbeyd` (simthen.c) | 0x19ec8 | L2 | - | - | `conditionals.op_if_hq_beyond_range` |
| 102 | 0x66 | `OP_IFALLYACTIVE` | `IF ALLY TANK <value> IS ACTIVE THEN` | `alyact` (simthen.c) | 0x19ce0 | v L2 (see bugs) | - | - | `conditionals.op_if_ally_active` |
| 103 | 0x67 | `OP_IFALLYINACTIVE` | `IF ALLY TANK <value> IS INACTIVE THEN` | `alyinac` (simthen.c) | 0x19d90 | v L2 (see bugs) | - | - | `conditionals.op_if_ally_inactive` |
| 104 | 0x68 | `OP_GETRANDOM` | `GET RANDOM` | `getrand` (fireops.c) | 0x19a96 | - | - | - | `control.op_get_random` |
| 105 | 0x69 | `OP_GETRANDOMTO` | `GET RANDOM TO <value>` | `getrndt` (fireops.c) | 0x19aba | v | - | - | `control.op_get_random_to` |
| 106 | 0x6A | `OP_BEEP` | `BEEP` | `opbeep` (fireops.c) | 0x196c6 | - | - | - | `control.op_beep` |
| 107 | 0x6B | `OP_BREAK` | `BREAK` | `opbreak` (fireops.c) | 0x196e6 | - | - | - | `control.op_break` |

"Wait: 16 always" means the wait is loaded even when the turn or rotation is
refused. "50/30/40" means shell or nuke / laser / gauss or plasma. Every
handler above was compared with its C function. For 54 of them the
comparison also ran as a random-state brute-force test (see
`OPCODE_VERIFICATION.md`).

## Behaviour by group

Register names are `tnkrec.h`'s. "Item" is a special item (`tr_spcl[SI_*]`).
"Part" is a chassis choice (`tr_part[PART_*]`).

### Program flow and variables

| Op | Reads | Writes | Notes |
|---|---|---|---|
| 0 RESUME (`OP_END`) | `tr_depth` | `simpc`, `tr_depth` | At depth 0 the program restarts at offset 0. Otherwise it behaves as `opret()`. The compiler ends every program with this byte. |
| 49 BRANCH TO | label | `simpc`, stack | If bit 15 of the label is set, calls `opcall()` (push and jump): this is how a compiled THEN DO comes back. Otherwise jumps to `tr_mem[label]`. |
| 50 DO | label | `simpc`, stack | Always `opcall(label)`. The ninth nested DO drops the oldest return address. |
| 51 RESUME (`OP_RESUME`) | `tr_depth`, `tr_seg[]` | `simpc`, `tr_depth` | Pops one return address. Does nothing at depth 0. |
| 52 `<var> = <value>` | operand | user var `b & 31` | Clamped to 0..100 by `opset`. |
| 54 `<var> = <var> + <value>` | operands | user var `b & 31` | The sum is clamped to 0..100. |
| 55 `<var> = <var> - <value>` | operands | user var `b & 31` | The difference is clamped to 0..100. |
| 89 GET DISTANCE TO x y | `TANKX`, `TANKY`, x then y | `XYDIST` (41) | `max(|TANKY - y|, |TANKX - x|)`, stored as a byte without clamping. |
| 104 GET RANDOM | - | `RANDOMNUM` (45) | `rand(99) + 1`, which is **1..99**. |
| 105 GET RANDOM TO n | n | `RANDOMNUM` | `rand(n) + 1`, which is 1..n. The result is 1 for n ≤ 1. |
| 4 SELF DESTRUCT | `ISDEAD` | `ISDEAD` = `DEAD_HIT` | The tank explodes in `simkill()` at the end of the pass. |
| 106 BEEP | `simcur`, `curtank` | - | Beeps only for the tank the display follows. Python: no-op. |
| 107 BREAK | `simmode` | `simstep`, `simrun` | Only in Test mode and only for the followed tank: switches to single step and ticks the menu item. Python: no-op. |

### Movement and turning

| Op | Reads | Writes | Gate / notes |
|---|---|---|---|
| 1 MOVE FORWARD n | `TANKDIR`, `TANKX/Y` | `TANKDESTX/Y`, wait 40 | No gate. A negative n moves backwards. |
| 2 MOVE BACKWARD n | same | same | Heading `(TANKDIR + 4) & 7`. |
| 5 / 6 TURN LEFT / RIGHT n | `TANKDIR` | `TANKDIR`, `DRAWDIR` | `opturn(TANKDIR ∓ n)`. |
| 7 TURN TO dir | - | `TANKDIR`, `DRAWDIR` | `opturn(dir)`. The value is masked with 7. |
| 8 TURN TO x y | `TANKX/Y` | `TANKDIR`, `DRAWDIR` | `opturn(dirto(...))`. The tank's own square turns it to 7. |
| 11 TURN TO FACE ENEMY HQ | `ENEMYHQX/Y` | same | Same as 8. |
| 12 TURN TO FACE ENEMY TANK | `ENEMYX/Y` | same | Same as 8. |
| 38 ALIGN TANK WITH SCANNER | `SCANDIR` | same | `opturn(SCANDIR)`. |

All turns: wait 16 always. The turn happens only when treads work, a drive is
fitted and fuel remains.

**The mover, `tnkmove()`** (tnkmove.c 0x1bb32) runs on every acting turn while
the tank is off its destination:

- With broken treads or no drive, it calls `clrdest()` and stops.
- Otherwise it takes one step (`stepto`), calls `usefuel()` twice, resets the
  stall timer and sets the wait to `40 + mvcost[class] + cpuadj[drive]`.
- Entering a tank square hurts both tanks: 3/2/1 to the mover's armour,
  internals and treads, and 7/4/2 to the tank hit. The move is then
  cancelled.
- By terrain class of the new square:
  - Class 3 (debris): the tank passes.
  - Water, for a non-amphibious hull: 2/25/4 damage, and the tank passes.
  - Trees: 5/2/3 damage. With `rand(4) != 0` (3 in 4) the tank bounces
    back. Otherwise the square becomes `TR_STUMPS` (80) and the tank passes.
  - Class 5 (houses and the HQ): 3/2/2 damage, the same bounce roll, then
    `TR_CRATER` (79).
  - Walls: 9/7/6/3/3 damage (armour, internals, treads, scanner, weapon)
    and the move is cancelled.

### Combat

| Op | Target passed to `dofire(row, col)` |
|---|---|
| 3 FIRE AT CLOSEST OBJECT | `OBJY`, `OBJX` |
| 30 FIRE AT ENEMY TANK | `ENEMYY`, `ENEMYX` |
| 53 FIRE AT x y | operands x then y |
| 90 FIRE AT TANK DIRECTION | `TANKY + 4·simdrow[TANKDIR]`, `TANKX + 4·simdcol[TANKDIR]` |
| 91 FIRE AT SCANNER DIRECTION | the same with `SCANDIR` |
| 92 FIRE AT OBSTRUCTION | `OBSTACLEY`, `OBSTACLEX` |
| 99 FIRE AT ENEMY HQ | `ENEMYHQY`, `ENEMYHQX` |

`dofire()` works as follows:

1. It calls `usefuel()` twice.
2. It returns if any of these holds: `WEAPDAMAGE ≥ 100`, no weapon,
   `FUELLEVEL == 0` or the shield is up.
3. It resets the stall timer and sets the wait by weapon: 50 for piercing,
   explosive, HEAT and nuke, 30 for the lasers, 40 for gauss and plasma. A
   weapon number outside 1..8 leaves the wait unchanged.
4. It clips the target to the map and walks at most four `stpline()` steps.
   The walk stops on a tank bit or on terrain class ≥ `TT_DEBRIS` (3).
5. It hits the square where the walk ended:
   - A tank gets `hittnk()`: five `tnkhurt()` calls from `hitdmg[][]`, each
     shifted by `shldsft[]` if the target's shield is up.
   - Anything else gets `hitfld()`:
     - Walls and water are unchanged.
     - An HQ (83) becomes 84. If the HQ is on start square 0, team 1's live
       count drops to 0. Any other HQ square zeroes team 2's.
     - A bridge (90/91) becomes water (52).
     - Everything else, open ground included, becomes a crater (79).

### Scanning

`doscan(what, lastreg)` works as follows:

1. It sets `SCANMODE = what`.
2. It sets the wait: detects (`what` ≥ 4) wait 4. Scans wait 8 and also clear
   `SCANLOCK`.
3. It clears `lastreg` (except for the HQ scan) and the three registers below
   it.
4. It calls `usefuel()`.
5. Only for scans: it returns if the scanner is broken, missing, or out of
   fuel.
6. It rotates the displayed turret to the heading (`DRAWDIR`).
7. It walks the rays of `SCANTBL.DAT` and takes the first hit in walk order:
   - For scans, the heading is `SCANDIR`, the ray count is `SCANRANGE`
     (halved with the shield up, doubled on a diagonal) and the table row is
     `SCANANGLE`.
   - For detects, there are 3 rays of row 0. The heading is the operand, the
     hull or the scanner.
8. A hit stores the distance, row and column in `lastreg - 1`, `lastreg - 2`
   and `lastreg - 3`.

| Op | `what`, `lastreg` | Hit rule |
|---|---|---|
| 20 SCAN FOR CLOSEST OBJECT | 1, `OBJTYPE` | Another tank, not a team-mate. `OBJTYPE` = 0x80 + tank number. Or terrain class ≥ 3, and `OBJTYPE` = the class. No line-of-sight test. |
| 58 SCAN FOR ENEMY TANK | 2, `ENEMYTYPE` | An enemy tank (for a no-team scanner, any other tank) with `cansee()` from the scanner's square. `ENEMYTYPE` = 0x80 + n. Terrain is never reported. |
| 13 SCAN FOR ENEMY HQ | 3, `RANDOMNUM` | A square holding tile 83 with no tank on it. For a team tank it must be the other team's start square; a no-team tank accepts any HQ. Needs `cansee()`. Writes `ENEMYHQX/Y/DIST` only. `RANDOMNUM` is not touched. |
| 10 DETECT OBSTRUCTION AT dir | 4, `OBSTACLETYPE` | Any other tank, reported as `OB_TANK` (7), or terrain class ≥ 2 (water and up). No scanner or fuel gate. The heading is `operand & 7`. |
| 36 DETECT AT TANK DIRECTION | 5, `OBSTACLETYPE` | As 10, along `TANKDIR`. |
| 37 DETECT AT SCANNER DIRECTION | 6, `OBSTACLETYPE` | As 10, along `SCANDIR`. |

The other scanner opcodes:

| Op | Reads | Writes | Gate / notes |
|---|---|---|---|
| 21 / 22 ROTATE SCANNER LEFT / RIGHT n | `SCANDIR` | `SCANDIR`, `DRAWDIR` | `oprot(SCANDIR ∓ n)`: wait 16 always. Turns only with a working weapon and fuel. |
| 23 ROTATE SCANNER TO dir | - | same | `oprot(dir)`. |
| 56 ROTATE SCANNER TO x y | `TANKX/Y` | same | `oprot(dirto(...))`. |
| 57 ROTATE SCANNER TO FACE ENEMY TANK | `ENEMYX/Y` | same | Same as 56. |
| 80 ALIGN SCANNER WITH TANK | `TANKDIR` | same | `oprot(TANKDIR)`. |
| 24 LOCK SCANNER | `SCANMODE`, `OBJTYPE` / `ENEMYTYPE` | `SCANLOCK` (59), wait 5 | Calls `usefuel()` first. Needs the Scanner Lock item, `SCANDAMAGE != 100` and `WEAPDAMAGE != 100`. `SCANMODE` must be 1 (object) or 2 (enemy) with a non-zero type. A tank hit becomes `n \| 0x10` (object) or `n \| 0x20` (enemy). A terrain type becomes `type \| 0x80`. |
| 25 UNLOCK SCANNER | - | `SCANLOCK` = 0, wait 5 | Needs the Scanner Lock item. |
| 33 JAM SCANNER SIGNAL | every tank's `SCANLOCK` | those `SCANLOCK`s, own `SCANLOCK`, wait 8 | Calls `usefuel()`. Needs the Jammer. Clears every lock whose low nibble equals our number: dead tanks, ourselves and terrain locks included. |
| 35 LAUNCH REMOTE SCANNER | tanks' `TANKX/Y`, `ISDEAD`, teams | `REMOTESLEFT`, `SCANMODE` = 2, `ENEMYX/Y/DIST/TYPE`, wait 15 | Calls `usefuel()`. Needs the Launcher and `REMOTESLEFT != 0`. Picks a live enemy tank, but see the bugs. `ENEMYTYPE` = 0x80 + n, or 0 when the chosen distance is 0. |

**Lock tracking, `scnlock()`** (scnlock.c 0x1b8e8), runs on each acting turn.
A lock of the form `n | 0x10` or `n | 0x20` is followed while all of these
hold:

- the matching type register (`OBJTYPE` or `ENEMYTYPE`) is non-zero,
- tank n is not dead,
- `cansee()` succeeds.

While the lock is followed, it copies n's square into `OBJX/Y` or `ENEMYX/Y`
and turns `SCANDIR` to n with `calcdir()`. In every other case, including any
`0x80` lock, it calls `unlscn()`. That clears the lock and, for a tank with the
Scanner Lock item, sets the wait to 5.

### Conditionals

Unless noted otherwise, each of these computes a truth value and calls
`simthen()`.

| Op | True when | File |
|---|---|---|
| 14 / 15 TREADS (NOT) FUNCTIONAL | `TREADDAMAGE < 100` / `>= 100` | ifrange.c / ifnot.c |
| 16 / 17 FUEL REMAINING / EMPTY | **never branch** (see bugs) | simthen.c |
| 18 / 19 SHIELD UP / DOWN | `SHIELDUP != 0` / `== 0` | shlddwn.c |
| 26 SCANNER LOCKED | `SCANDAMAGE < 100` and a scanner is fitted and `SCANLOCK != 0` | ifobstr.c |
| 27 SCANNER UNLOCKED | the negation of 26 | ifscan.c |
| 28 / 29 SCANNER (NOT) FUNCTIONAL | `SCANDAMAGE < 100` and a scanner is fitted / the negation | ifscan.c / ifnot.c |
| 31 / 32 WEAPON (NOT) FUNCTIONAL | **never branch** (see bugs) | ifops.c / ifnot.c |
| 34 TANK IS BEING SCANNED | Listener item, and some tank's `SCANLOCK` is non-zero with low nibble = our number | ifscan.c |
| 9 TANK IS NOT BEING SCANNED | Listener item, and no such lock. **False without the Listener.** | simthen.c |
| 39 / 40 MOVEMENT (NOT) OBSTRUCTED | `OBSTACLEDIST == 1` / `!= 1` | ifobstr.c / simthen.c |
| 41 / 42 (NOT) ALIGNED WITH SCANNER | `SCANDIR == TANKDIR` / `!=` | simthen.c |
| 43 / 44 (NOT) FACING ENEMY TANK | `(dirto(TANKY, TANKX, ENEMYY, ENEMYX) & 7) == TANKDIR` / `!=` | simthen.c |
| 47 / 48 (NOT) FACING ENEMY HQ | the same with `ENEMYHQY/X` | simthen.c |
| 69 / 79 (NOT) FACING x y | the same with the operands (x first, then y) | simthen.c |
| 45 / 46 REMOTE (UN)AVAILABLE | `REMOTESLEFT != 0` / `== 0` | ifobstr.c / simthen.c |
| 75 / 76 REPAIR KIT (UN)AVAILABLE | `KITSLEFT != 0` / `== 0` | simthen.c |
| 59 / 60 ENEMY TANK (NOT) FOUND | `ENEMYTYPE != 0` / `== 0` | shlddwn.c / ifnot.c |
| 63 / 70 CLOSEST OBJECT (NOT) FOUND | `OBJTYPE != 0` / `== 0` | ifobj.c |
| 65 / 68 ENEMY HQ (NOT) FOUND | `ENEMYHQX != 0` / `== 0` (there is no "found" register) | simthen.c |
| 71 / 72 ENEMY TANK WITHIN / BEYOND RANGE | `1 ≤ ENEMYDIST ≤ 4` / `ENEMYDIST == 0 or > 4` | shlddwn.c / ifrange.c |
| 73 / 74 CLOSEST OBJECT WITHIN / BEYOND RANGE | the same with `OBJDIST` | ifobj.c |
| 100 / 101 ENEMY HQ WITHIN / BEYOND RANGE | the same with `ENEMYHQDIST` | simthen.c |
| 95 / 96 CLOSEST OBJECT IS ENEMY / ALLY HQ | `tkteams[simcur] != 0` and `(OBJY, OBJX) == (strty[k], strtx[k])`, with k = `2 - team` (enemy) or `team - 1` (ally). False for a no-team tank. | ifobj.c |
| 97 / 98 OBSTRUCTION IS ENEMY / ALLY HQ | the same with `OBSTACLEY/X` | ifobj.c |
| 64 `IF v rel v` | `oprel(v, rel, w)`: unsigned bytes | ifrange.c |
| 66 / 67 `IF v rel v ± v` | `oprel(v, rel, w ± u)`: the sum or difference wraps to a byte (5 - 10 compares as 251) | ifops.c |
| 93 LAST KEY PRESSED | `simkey != 0`. The key is not consumed. | ifkey.c |
| 94 LAST KEY PRESSED = k | `toupper(simkey) == toupper(k & 127)`. On a match `simkey` is cleared. A key byte of 0 matches "no key". | ifkey.c |
| 102 / 103 ALLY TANK n (IN)ACTIVE | inlined, **not** `simthen()` (see bugs) | simthen.c |

### CommLink (no wait)

| Op | Gate | Effect |
|---|---|---|
| 87 SWITCH COMMLINK ON | CommLink item | `COMMLINK` (64) = 1. Team tanks start with it on (batlset.c). |
| 61 SWITCH COMMLINK OFF | CommLink item | `COMMLINK` = 0 |
| 86 TRANSMIT CODE v TO TEAM | CommLink item, `COMMLINK` on, on a team | Reads v first, whatever the gate says. Every other tank of the same team whose CommLink is on, that is alive and has the item receives, all through `INVSet` (clamped to 0..100): `ALLYX/Y`, `ALLYDIR` (`calcdir` from the receiver to us), `ALLYENEMYX/Y` from our `ENEMYX/Y`, `ALLYENEMYDIR`, `ENEMYHQX/Y` if ours is non-zero, `ALLYCODE` = v, `ALLYNUM` = our place in the team. Then `tnkdist(receiver)`. |
| 62 COPY COMMLINK DATA | CommLink item | Copies reg 29..36 to 48..55, `COPYCODE` (56) = `ALLYCODE` (39) and `COPYNUM` (46) = `ALLYNUM` (47). |
| 88 CLEAR COMMLINK DATA | CommLink item | Zeroes reg 29..38: the eight ALLY registers **and `KITSLEFT`, `REMOTESLEFT`**. `ALLYCODE` stays. |

### Shield and repair

| Op | Effect |
|---|---|
| 77 RAISE SHIELD | Calls `usefuel()`. Then, with the Shield item and `FUELLEVEL != 0`: `SHIELDUP` = 1, wait 10. A raised shield costs one `usefuel()` on every acting turn (simexec.c). |
| 78 LOWER SHIELD | Calls `usefuel()`. Then, with the Shield item: `SHIELDUP` = 0, wait 5. |
| 81-85 REPAIR INTERNAL / ARMOR / TREADS / SCANNER / WEAPON | `repair(INTDAMAGE / ARMORDAMAGE / TREADDAMAGE / SCANDAMAGE / WEAPDAMAGE)`: if `KITSLEFT != 0`, decrement it. Then, if the register is non-zero, subtract `rand(16) + rand(16) + 5` (5..35), with a floor of 0, set the wait to 60 and call `usefuel()` twice. There is no item test: the kit count is the gate. |

## Original bugs

These are behaviours of the shipped game. The simulator keeps each of them on
purpose.

| # | Bug | C | Consequence |
|---|---|---|---|
| 1 | IF FUEL IS REMAINING / EMPTY have an empty body | simthen.c `hasfuel`, `nofuel` | `simthen()` is never called, so `simpc` stays on the two label bytes. The next turn executes them as opcodes. |
| 2 | IF WEAPON IS (NOT) FUNCTIONAL return a value that `optab[]` discards | ifops.c `wpnok`, ifnot.c `nwpnok` | Same as 1. |
| 3 | IF ALLY TANK n (IN)ACTIVE inline the branch | simthen.c `alyact`, `alyinac` | The guard `n != 0 \|\| n < 8 \|\| team` is always true. Every matching tank calls `branch()` (no `break`), and the tanks tested include the caller and, for a no-team caller, every no-team tank of place 0. A second match reads its "label" at the target. `simpc += 2` runs afterwards anyway, so a taken branch lands two bytes past its label. n is a *place* in the team (`PLACEOF`), not a roster number. |
| 4 | LAUNCH REMOTE measures the wrong tank | launscn.c | The distance is taken to `tank`, the tank chosen so far (starting with tank 0), not to `i`. The result lags one step behind. |
| 5 | CLEAR COMMLINK DATA clears 10 registers | fireops.c `comclr` | `KITSLEFT` and `REMOTESLEFT` are lost. |
| 6 | IF TANK IS NOT BEING SCANNED is false without the Listener | simthen.c `notscan` | It is not the negation of opcode 34. |
| 7 | BEYOND WEAPON RANGE is true with nothing sighted | ifrange.c `enmbeyd`, ifobj.c `objbeyd`, simthen.c `ehqbeyd` | A distance of 0 counts as beyond. |
| 8 | Crushing an HQ never ruins it | tnkmove.c | `if (t == TR_HQ)` tests `t` after it was replaced by the terrain class. Every class-5 square becomes crater 79, and no live count changes. |
| 9 | A shot on an HQ that is not on start square 0 always kills team 2 | usefuel.c `hitfld` | This only matters if a map has an HQ tile off the start squares. |
| 10 | GET RANDOM gives 1..99 | fireops.c `getrand` | `rand(99) + 1`. It never returns 100. |
| 11 | Relational IFs compare unsigned bytes | operand.c `oprel` | Negative registers compare as greater than 127, and sums and differences wrap. |
| 12 | A lost lock rewrites the wait | scnlock.c → trnface.c `unlscn` | After the opcode has run, a tank with the Scanner Lock item whose lock is dropped has its wait set to 5, replacing a 50-cycle shot, for example. |
| 13 | Jam, being-scanned and not-scanned compare only the low nibble of a lock | jamscan.c, ifscan.c, simthen.c | A terrain lock (`class \| 0x80`) "names" the tank whose number is that class. |
| 14 | `opset` masks the destination with 31 | operand.c | An assignment byte naming a system variable writes a user variable. The game's parser refuses such statements. |
| 15 | `dirto()` gives 8 for due north and -1 for the same square | rand.c | Masked, these become 0 and 7. A tank asked to face its own square faces north-west, and the facing tests treat it the same way. |
| 16 | The HQ tests index `strty[]` by team without checking it | ifobj.c | A no-team tank with a non-zero place nibble reads the neighbouring bytes of `struct simcpu`. `savesim.c` never writes such a byte. |

## Appendix: Ghidra names

Ghidra loads the text at 0x10000. The names below were read from the OMEGA.PRG Ghidra project at
`optab` offset + 0x10000, and all 108 addresses match. The names are descriptive labels only.
Ghidra's decompiled bodies for these functions are **not** reliable: they were the source of the errors
listed in `OPCODE_VERIFICATION.md`.

| Op | C handler | Ghidra address | Ghidra name |
|---:|---|---:|---|
| 0 | `opresum` | 0x2b1ba | `SIM_OPCODE_00_RESUME` |
| 1 | `movfwd` | 0x2af6e | `SIM_OPCODE_01_MOVE_FORWARD` |
| 2 | `movback` | 0x2af3e | `SIM_OPCODE_02_MOVE_BACKWARD` |
| 3 | `firobj` | 0x29876 | `SIM_OPCODE_03_FIRE_WEAPON_AT_CLOSEST_OBJECT` |
| 4 | `selfdst` | 0x2b33e | `SIM_OPCODE_04_SELF_DESTRUCT` |
| 5 | `turnlft` | 0x2b698 | `SIM_OPCODE_05_TURN_LEFT` |
| 6 | `turnrgt` | 0x2b6c4 | `SIM_OPCODE_06_TURN_RIGHT` |
| 7 | `turndir` | 0x2b6f0 | `SIM_OPCODE_07_TURN_TANK_TO_DIR` |
| 8 | `trntoxy` | 0x2b7b6 | `SIM_OPCODE_08_TURN_TANK_TO_XY` |
| 9 | `notscan` | 0x2a12c | `SIM_OPCODE_09_IF_NOT_BEING_SCANNED` |
| 10 | `detobs` | 0x297fa | `SIM_OPCODE_0A_DETECT_OBSTRUCTION_AT_ANGLE` |
| 11 | `trnehq` | 0x2b74e | `SIM_OPCODE_0B_TURN_TANK_TO_FACE_ENEMY_HQ` |
| 12 | `trnenm` | 0x2b782 | `SIM_OPCODE_0C_TURN_TANK_TO_FACE_ENEMY_TANK` |
| 13 | `scnehq` | 0x2b2f6 | `SIM_OPCODE_0D_SCAN_FOR_ENEMY_HQ` |
| 14 | `trdfunc` | 0x2a82c | `SIM_OPCODE_0E_IF_TREADS_FUNCTIONAL` |
| 15 | `ntrdfnc` | 0x2a20e | `SIM_OPCODE_0F_IF_TREADS_NOT_FUNCTIONAL` |
| 16 | `hasfuel` | 0x29f98 | `SIM_OPCODE_10_IF_FUEL_REMAINING` |
| 17 | `nofuel` | 0x2a098 | `SIM_OPCODE_11_IF_FUEL_EMPTY` |
| 18 | `shldup` | 0x2a766 | `SIM_OPCODE_12_IF_SHIELD_UP` |
| 19 | `shlddwn` | 0x2a740 | `SIM_OPCODE_13_IF_SHIELD_DOWN` |
| 20 | `scnobj` | 0x2b30e | `SIM_OPCODE_14_SCAN_FOR_OBJECT` |
| 21 | `rotlft` | 0x2b1e6 | `SIM_OPCODE_15_ROTATE_SCANNER_LEFT` |
| 22 | `rotrgt` | 0x2b212 | `SIM_OPCODE_16_ROTATE_SCANNER_RIGHT` |
| 23 | `rotdir` | 0x2b23e | `SIM_OPCODE_17_ROTATE_SCANNER_TO_ANGLE` |
| 24 | `lokscan` | 0x2ad14 | `SIM_OPCODE_18_LOCK` |
| 25 | `unlscn` | 0x2b7dc | `SIM_OPCODE_19_UNLOCK` |
| 26 | `scnlckd` | 0x2a5e0 | `SIM_OPCODE_1A_IF_SCANNER_LOCKED` |
| 27 | `scnunlk` | 0x2a6e8 | `SIM_OPCODE_1B_IF_SCANNER_UNLOCKED` |
| 28 | `scnfunc` | 0x2a6a8 | `SIM_OPCODE_1C_IF_SCANNER_FUNCTIONAL` |
| 29 | `nscnfnc` | 0x2a1a6 | `SIM_OPCODE_1D_IF_SCANNER_NOT_FUNCTIONAL` |
| 30 | `firetnk` | 0x29952 | `SIM_OPCODE_1E_FIRE_WEAPON_AT_ENEMY_TANK` |
| 31 | `wpnok` | 0x2a956 | `SIM_OPCODE_1F_IF_WEAPON_FUNCTIONAL` |
| 32 | `nwpnok` | 0x2a23a | `SIM_OPCODE_20_IF_WEAPON_NOT_FUNCTIONAL` |
| 33 | `jamscan` | 0x2a982 | `SIM_OPCODE_21_JAM_SCANNER_SIGNAL` |
| 34 | `scanned` | 0x2a634 | `SIM_OPCODE_22_IF_BEING_SCANNED` |
| 35 | `launscn` | 0x2aa02 | `SIM_OPCODE_23_LAUNCH_REMOTE_SCANNER` |
| 36 | `dettnk` | 0x2982a | `SIM_OPCODE_24_DETECT_OBSTRUCTION_AT_TANK_DIRECTION` |
| 37 | `detscn` | 0x29812 | `SIM_OPCODE_25_DETECT_OBSTRUCTION_AT_SCANNER_DIRECTION` |
| 38 | `algntnk` | 0x29682 | `SIM_OPCODE_26_ALIGN_TANK_WITH_SCANNER_DIRECTION` |
| 39 | `obstrct` | 0x2a592 | `SIM_OPCODE_27_IF_MOVEMENT_OBSTRUCTED` |
| 40 | `notobst` | 0x2a0da | `SIM_OPCODE_28_IF_MOVEMENT_NOT_OBSTRUCTED` |
| 41 | `alignsc` | 0x29cac | `SIM_OPCODE_29_IF_SCANNER_ALIGNED` |
| 42 | `nalign` | 0x29fd6 | `SIM_OPCODE_2A_IF_SCANNER_NOT_ALIGNED` |
| 43 | `facenm` | 0x29f3e | `SIM_OPCODE_2B_IF_TANK_FACING_ENEMY_TANK` |
| 44 | `nfacenm` | 0x2a03e | `SIM_OPCODE_2C_IF_TANK_NOT_FACING_ENEMY_TANK` |
| 45 | `remavl` | 0x2a5be | `SIM_OPCODE_2D_IF_REMOTE_AVAILABLE` |
| 46 | `remunav` | 0x2a106 | `SIM_OPCODE_2E_IF_REMOTE_UNAVAILABLE` |
| 47 | `facehq` | 0x29f0a | `SIM_OPCODE_2F_IF_TANK_FACING_ENEMY_HQ` |
| 48 | `nfacehq` | 0x2a00a | `SIM_OPCODE_30_IF_TANK_NOT_FACING_ENEMY_HQ` |
| 49 | `branch` | 0x29b88 | `SIM_OPCODE_31_GOTO` |
| 50 | `opdo` | 0x29b70 | `SIM_OPCODE_32_DO` |
| 51 | `opret` | 0x2b17c | `SIM_OPCODE_33_RETURN` |
| 52 | `opasgn` | 0x2ac64 | `SIM_OPCODE_34_VAR_ASSIGNMENT` |
| 53 | `firexy` | 0x299fa | `SIM_OPCODE_35_FIRE_WEAPON_AT_XY` |
| 54 | `opadd` | 0x2ac94 | `SIM_OPCODE_36_VAR_ASSIGN_PLUS` |
| 55 | `opsub` | 0x2acd2 | `SIM_OPCODE_37_VAR_ASSIGN_MINUS` |
| 56 | `rottoxy` | 0x2b2d0 | `SIM_OPCODE_38_ROTATE_SCANNER_TO_XY` |
| 57 | `rotenm` | 0x2b29c | `SIM_OPCODE_39_ROTATE_SCANNER_TO_FACE_ENEMY_TANK` |
| 58 | `scnenm` | 0x2b326 | `SIM_OPCODE_3A_SCAN_FOR_ENEMY_TANK` |
| 59 | `enmfnd` | 0x2a788 | `SIM_OPCODE_3B_IF_ENEMY_TANK_FOUND` |
| 60 | `nenmfnd` | 0x2a1e8 | `SIM_OPCODE_3C_IF_ENEMY_TANK_NOT_FOUND` |
| 61 | `comoff` | 0x2b366 | `SIM_OPCODE_3D_SWITCH_COMMLINK_OFF` |
| 62 | `comcpy` | 0x2976c | `SIM_OPCODE_3E_COPY_COMMLINK_DATA` |
| 63 | `objfnd` | 0x2a302 | `SIM_OPCODE_3F_IF_OBJECT_FOUND` |
| 64 | `ifrel` | 0x2a858 | `SIM_OPCODE_40_IF_A_CMP_B` |
| 65 | `ehqfnd` | 0x29e40 | `SIM_OPCODE_41_IF_ENEMY_HQ_FOUND` |
| 66 | `ifadd` | 0x2a8a2 | `SIM_OPCODE_42_IF_A_CMP_B_PLUS_C` |
| 67 | `ifsub` | 0x2a8fa | `SIM_OPCODE_43_IF_A_CMP_B_MINUS_C` |
| 68 | `ehqnfnd` | 0x29ea2 | `SIM_OPCODE_44_IF_ENEMY_HQ_NOT_FOUND` |
| 69 | `facexy` | 0x29f72 | `SIM_OPCODE_45_IF_TANK_FACING_XY` |
| 70 | `objnfnd` | 0x2a3fa | `SIM_OPCODE_46_IF_OBJECT_NOT_FOUND` |
| 71 | `enmnear` | 0x2a7aa | `SIM_OPCODE_47_IF_ENEMY_TANK_WITHIN_RANGE` |
| 72 | `enmbeyd` | 0x2a7ea | `SIM_OPCODE_48_IF_ENEMY_TANK_BEYOND_RANGE` |
| 73 | `objnear` | 0x2a3ba | `SIM_OPCODE_49_IF_OBJECT_WITHIN_RANGE` |
| 74 | `objbeyd` | 0x2a420 | `SIM_OPCODE_4A_IF_OBJECT_BEYOND_RANGE` |
| 75 | `haskit` | 0x29fb4 | `SIM_OPCODE_4B_IF_REPAIR_KIT_AVAILABLE` |
| 76 | `nokit` | 0x2a0b4 | `SIM_OPCODE_4C_IF_REPAIR_KIT_UNAVAILABLE` |
| 77 | `raishld` | 0x2af98 | `SIM_OPCODE_4D_RAISE_SHIELD` |
| 78 | `lowshld` | 0x2ae46 | `SIM_OPCODE_4E_LOWER_SHIELD` |
| 79 | `nfacexy` | 0x2a072 | `SIM_OPCODE_4F_IF_TANK_NOT_FACING_XY` |
| 80 | `algnscn` | 0x296a4 | `SIM_OPCODE_50_ALIGN_SCANNER_WITH_TANK` |
| 81 | `repintl` | 0x2b12c | `SIM_OPCODE_51_REPAIR_INTERNAL` |
| 82 | `reparmr` | 0x2b118 | `SIM_OPCODE_52_REPAIR_ARMOR` |
| 83 | `reptred` | 0x2b154 | `SIM_OPCODE_53_REPAIR_TREADS` |
| 84 | `repscan` | 0x2b140 | `SIM_OPCODE_54_REPAIR_SCANNER` |
| 85 | `repweap` | 0x2b168 | `SIM_OPCODE_55_REPAIR_WEAPON` |
| 86 | `transmit` | 0x2b3b4 | `SIM_OPCODE_56_TRANSMIT_CODE_TO_TEAM` |
| 87 | `comon` | 0x2b38c | `SIM_OPCODE_57_SWITCH_COMMLINK_ON` |
| 88 | `comclr` | 0x2972c | `SIM_OPCODE_58_CLEAR_COMMLINK_DATA` |
| 89 | `getdist` | 0x29a20 | `SIM_OPCODE_59_GET_DISTANCE_TO_XY` |
| 90 | `firetdr` | 0x29986 | `SIM_OPCODE_5A_FIRE_WEAPON_AT_TANK_DIRECTION` |
| 91 | `firscn` | 0x298de | `SIM_OPCODE_5B_FIRE_WEAPON_AT_SCANNER_DIRECTION` |
| 92 | `firobs` | 0x298aa | `SIM_OPCODE_5C_FIRE_WEAPON_AT_OBSTRUCTION` |
| 93 | `keypres` | 0x2afe2 | `SIM_OPCODE_5D_IF_LAST_KEY_PRESSED` |
| 94 | `keyeq` | 0x2affc | `SIM_OPCODE_5E_IF_KEY_EQUALS` |
| 95 | `objehq` | 0x2a268 | `SIM_OPCODE_5F_IF_OBJECT_IS_ENEMY_HQ` |
| 96 | `objally` | 0x2a324 | `SIM_OPCODE_60_IF_OBJECT_IS_ALLY_HQ` |
| 97 | `obsenhq` | 0x2a462 | `SIM_OPCODE_61_IF_OBSTRUCTION_IS_ENEMY_HQ` |
| 98 | `obsally` | 0x2a4fc | `SIM_OPCODE_62_IF_OBSTRUCTION_IS_ALLY_HQ` |
| 99 | `firehq` | 0x29842 | `SIM_OPCODE_63_FIRE_WEAPON_AT_ENEMY_HQ` |
| 100 | `ehqnear` | 0x29e62 | `SIM_OPCODE_64_IF_ENEMY_HQ_WITHIN_RANGE` |
| 101 | `ehqbeyd` | 0x29ec8 | `SIM_OPCODE_65_IF_ENEMY_HQ_BEYOND_RANGE` |
| 102 | `alyact` | 0x29ce0 | `SIM_OPCODE_66_IF_ALLY_TANK_ACTIVE` |
| 103 | `alyinac` | 0x29d90 | `SIM_OPCODE_67_IF_ALLY_TANK_INACTIVE` |
| 104 | `getrand` | 0x29a96 | `SIM_OPCODE_68_GET_RANDOM` |
| 105 | `getrndt` | 0x29aba | `SIM_OPCODE_69_GET_RANDOM_TO` |
| 106 | `opbeep` | 0x296c6 | `SIM_OPCODE_6A_BEEP` |
| 107 | `opbreak` | 0x296e6 | `SIM_OPCODE_6B_BREAK` |
