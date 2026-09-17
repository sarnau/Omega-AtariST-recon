# Additional Verification

This file originally recorded a second audit pass against the Ghidra
decompilation of OMEGA.PRG, numbered "Discrepancy 7" to "Discrepancy 16".
Every claim in it has now been checked against the byte-identical C
reconstruction in `recon/omega/`, which is the only reference. File:line
references are to `recon/omega/`, and Python references are to `omega_sim/sim/`.

The file mixed two kinds of claims:

- claims about the game, most of which were right;
- claims about the Python code of that time and what to do about it, most of
  which are now obsolete or were wrong.

Two claims about the game were wrong: the ranges of GET RANDOM (#8) and GET
RANDOM TO (#9).

## Summary

| # | Topic | Old claim about the game | Python now |
|---|---|---|---|
| 7 | CommLink TRANSMIT / COPY | Right: TRANSMIT pushes, COPY snapshots | Push model, matches the C |
| 8 | GET RANDOM | **Wrong**: said 1..100 | 1..99, the game's RNG |
| 9 | GET RANDOM TO N | **Wrong**: said 1..N+1 | 1..N (1 for N ≤ 1) |
| 10 | UNLOCK needs Scanner Lock | Right | Matches |
| 11 | JAM | Right (low nibble only, every tank, own lock, one `usefuel()`) | Matches |
| 12 | IF BEING SCANNED | Right (non-zero lock, low nibble only) | Matches |
| 13 | TRANSMIT needs a team | Right | Matches |
| 14 | CLEAR DATA clears 10 registers | Right about the game. **Wrong** to keep clearing 8 | Clears 10, as the game does |
| 15 | HQ destruction | Right about the game. **Wrong** that a different Python mechanism was equivalent | Uses the game's mechanism |
| 16 | Running out of fuel | Right about the game. **Wrong** that killing a dry tank "converges" | Dry tank stays on the map and keeps running |

The "verified clean" handlers of the old list are covered under
[Other handlers](#other-handlers). Test suite at the time of writing:
925 passed.

---

## 7. CommLink: TRANSMIT pushes, COPY snapshots

**C.** `transmit()` (comlink.c:22-53) reads its operand first, then writes
into each qualifying teammate. The sender needs the CommLink item,
`R_COMMLINK` set and a non-zero `tkteams` byte (comlink.c:28-29). A
receiver `i` qualifies if it is another tank, is on the same team
(`TEAMOF`), has `R_COMMLINK` set, has `R_ISDEAD` clear and has the CommLink
item (comlink.c:31-34). Each receiver gets these values through `INVSet`,
which clamps every value to 0..100:

- `ALLYX` and `ALLYY` are the sender's square.
- `ALLYDIR` is `calcdir(receiver → sender)`.
- `ALLYENEMYX` and `ALLYENEMYY` are the sender's `ENEMYX` and `ENEMYY`.
- `ALLYENEMYDIR` is `calcdir(receiver → sender's enemy)`.
- If the sender's `ENEMYHQX` is non-zero, the sender's `ENEMYHQX` and
  `ENEMYHQY` go into the receiver's own `ENEMYHQX` and `ENEMYHQY`.
- `ALLYCODE` is the transmitted code, clamped.
- `ALLYNUM` is `PLACEOF(simcur)`, the high nibble of the sender's `tkteams`.

Then `tnkdist(i)` recomputes the receiver's distance registers.

`comcpy()` (fireops.c:236-246) needs the CommLink item. It copies registers
29..36 to 48..55 and `ALLYCODE` to `COPYCODE`, and it copies `ALLYNUM` to
`COPYNUM`. It looks up nothing.

`comon()` and `comoff()` (comlink.c:10-20) set and clear `R_COMMLINK`
(register 64) when the tank has the item. `batlset.c:114` switches it on
for every team tank. None of the five CommLink opcodes sets `tr_wait` or
calls `usefuel()`.

**Old claims.** The description of the game was right: push, the
`ALLYNUM` place nibble, the `ENEMYHQ` sharing and the team gate. The
"Python (current)" section described an old pull model, in which COPY
found the nearest ally and TRANSMIT only cached a code. That model is
gone. Two details the old pseudo-code left out: all values are clamped to
0..100, and a receiver that has run out of fuel still receives, because
only `R_ISDEAD` is tested.

**Python.** `special.op_transmit_code`, `op_copy_commlink_data`,
`op_commlink_on` and `op_commlink_off` follow the C line by line. The
switch is `TankState.commlink`, and `SimState.commlink_enabled` is a view of
it. `SimState.broadcast_codes` and `SimState.nearest_ally_with_commlink()`
are leftovers of the pull model. No handler uses them.

Tests: `test_regressions_random_lock_commlink.py::CommLinkPushModelTest`,
`test_commlink_hq.py::CommLinkTest`, `test_scout_striker_commlink.py`.
`disk/USER/SCOUT.CCL` sends `TRANSMIT CODE 1 TO TEAM` after its scans,
which the push model requires.

## 8. GET RANDOM gives 1..99

**C.** `getrand()` stores `rand(99) + 1` into `R_RANDOMNUM`
(fireops.c:348-351). `rand(n)` (rand.c:114-125) returns 0 for `n <= 1`
without advancing the seed. Otherwise it advances the LCG
(`rseed = rseed * 27941 + 1`) and returns
`(rseed & 0x3fffffff) / ((0x3fffffff + n) / n)`, which is in 0..n-1.
For n = 99 the divisor is 10845878, and the largest result is 98.

**Old claim: wrong.** The old file said the result was "1..99 or 1..100"
and settled on `randint(1, 100)`. The game never produces 100.
`RANDOMNUM > 50` is true for 49 of the 99 values.

**Python.** `control.op_get_random`: `rng.rand(99) + 1`. `rng.rand` is the
game's LCG and `rand()` (`sim/rng.py`). Tests:
`test_regressions_random_lock_commlink.py::test_get_random_range_is_1_to_99`
and `test_get_random_50_50_split_is_balanced`, `test_c_foundations.py::RandTest`.

## 9. GET RANDOM TO N gives 1..N

**C.** `getrndt()` stores `rand(opval()) + 1` (fireops.c:356-359), which
gives 1..N for N ≥ 2. For N ≤ 1, including 0 and a register that reads
negative, the result is always 1 and the seed does not move. `opval()`
(operand.c:290-303) gives a literal in 0..127, or a register read as a
signed byte.

**Old claim: wrong.** The old file said the range was 1..N+1 and applied
`randint(1, n + 1)`. It also said the chance of any one value was
unchanged, but 0..N and 1..N have different numbers of outcomes.

**Python.** `control.op_get_random_to`: `rng.rand(n) + 1`, where `rng.rand`
takes `n` as a signed C WORD. Tests:
`test_regressions_random_lock_commlink.py::test_get_random_to_range_is_1_to_n`,
`test_c_battle_loop.py::test_random_to_a_negative_register_is_one`.

## 10. UNLOCK needs the Scanner Lock

**C.** `unlscn()` (trnface.c:106-112) clears `R_SCANLOCK` and sets
`tr_wait = CY_LOCK` (5), both only when `tr_spcl[SI_LOCK]` is set. It
makes no `usefuel()` call. `scnlock()` calls the same function when a lock
is lost (scnlock.c:157-165).

**Old claim: right.** **Python:** `scanning.op_unlock_scanner` and
`vm.unlock_scanner`. Tests: `UnlockScannerGateTest`,
`test_fuel_burn_audit.py::test_unlock_scanner_no_fuel`.

## 11. JAM

**C.** `jamscan()` (jamscan.c:72-84) works as follows:

- It calls `usefuel()` first, unconditionally.
- With the Jammer, it clears `R_SCANLOCK` on every roster slot `i` whose
  `(lock & FT_WHO) == simcur`. It checks every slot: allies, dead tanks and
  itself included. It compares only the low nibble, so a non-tank lock
  (`class | FT_TANK`) whose class equals our number is cleared too.
- Also only with the Jammer, it clears its own `R_SCANLOCK` and sets
  `tr_wait = CY_JAM` (8).

**Old claim: right** on all four points. **Python:** `special.op_jam_scanner`.
Tests: `JamScannerFixTest`, `test_listener_jammer.py::JammerTest`.

## 12. IF BEING SCANNED

**C.** `scanned()` (ifscan.c:131-146) is true only with the Listener, and
only if some roster slot has a non-zero `R_SCANLOCK` whose low nibble is
`simcur`. The tank itself and dead tanks count. `notscan()`
(simthen.c:426-444) is the inverse **only with the Listener**. Without the
Listener it is also false.

**Old claim: right.** A non-tank lock that matches by accident is rarer
than the old file suggested. `scnlock()` drops any lock with `FT_TANK` set
in the same turn it was made (scnlock.c:136, 165). That drop only happens
when the tank has fuel, `SCANDAMAGE < 100` and a scanner angle
(simexec.c:161-164). `lokscan()` has no fuel test, so in practice only a
tank that has run out of fuel can keep such a lock.

**Python.** `conditionals._is_being_scanned`, `op_if_being_scanned` and
`op_if_not_being_scanned`. Tests: `IfBeingScannedFixTest`,
`test_listener_jammer.py::ListenerTest` and `ListenerOpcodeBranchTest`.

## 13. TRANSMIT needs a team

**C.** The sender's `simcpu.tkteams[simcur]` must be non-zero
(comlink.c:29, repeated at :31), so TRANSMIT does nothing for a tank with
no team. **Old claim: right.** **Python:** the
`tank.tkteams` test in `op_transmit_code`. Test: `test_transmit_in_ffa_is_noop`.

## 14. CLEAR DATA clears ten registers

**C.** `comclr()` (fireops.c:227-234), with the CommLink item, zeroes
`tr_reg[R_ALLYX + i]` for i = 0..9, which is registers 29..38. Those are
the eight ALLY registers plus `KITSLEFT` (37) and `REMOTESLEFT` (38).
`ALLYCODE` (39) is not cleared. There is no `usefuel()` call and no wait.

**Old claim.** The description of the game was right. The "This should be
8, not 10!" comment was a Ghidra annotation and is not in the game. The
decision to keep clearing only 8 was **wrong** for a simulator that must
match the game. **Python:** `special.op_clear_commlink_data` clears all ten.
Tests: `test_clear_also_zeroes_kits_and_remotes`,
`test_commlink_hq.py::test_clear_commlink_data_zeros_ally_vars`,
`test_fuel_burn_audit.py::test_clear_commlink_data_no_fuel`.

## 15. HQ destruction

**C.** A shot that lands on terrain calls `hitfld()` (usefuel.c:127-154).
Terrain of class 6 (`TT_WALL`) or 2 (`TT_WATER`) is left alone. An HQ square
(code 83) becomes 84. If the square is start square 0
(`strty[0]`/`strtx[0]`), `tmlive[TEAM_1]` is set to 0. Any other HQ square
sets `tmlive[TEAM_2]` to 0. Bridges (90, 91) become 52, and anything else
becomes 79. The matching HQ lines in `tnkmove()` (tnkmove.c:179-185) never
run, because `t` already holds the terrain class there. `simover()`
(simctl.c:51-57) ends the battle when `numlive <= 1`, when the stall limit
is reached, or when `tmlive[TEAM_NONE] <= 0` and either team count is ≤ 0.
`endbatl()` (endbatl.c:78-82) awards a win only while the tank's team count
is non-zero.

**Old claim.** The description of the game was essentially right, though
its `teamMemberCount[0]` and `[1]` are `tmlive[1]` and `[2]`. The Python
it described (`teams_with_intact_hq`, an N-team generalisation) no longer
exists, and "no fix needed" was **wrong**. The game has two teams only.

**Python.** `SimState.hitfld`, `simover` and `winners`. Tests:
`test_hq_victory.py` (`HitfldTest`, `HqEndTest`).

## 16. Running out of fuel

**C.** `usefuel()` (usefuel.c:69-88) drops the shield when fuel reaches 0
and books the tank out: `tmlive`, `killist` and `numlive`. It does **not**
set `R_ISDEAD`. `simkill()` (simkill.c:91-105) books out a destroyed tank
only if `FUELLEVEL` is non-zero, so a dry tank is never counted twice.

**Old claim.** The description of the game was right. The Python it
described set `ISDEAD` on a dry tank, and the claim that this "converges"
was **wrong**. In the game a dry tank:

- stays on its square, so it blocks, can be scanned and can be shot;
- keeps running its program (REPAIR, LOCK, JAM, LAUNCH, CommLink and the
  other opcodes that do not check fuel);
- freezes its program if it has a pending move;
- keeps its place in the `killist` order used for rankings;
- cannot win.

See [FUEL_AUDIT.md](FUEL_AUDIT.md).

**Python.** `burn_fuel` never writes `ISDEAD`. `vm._process_deaths` has the
`FUELLEVEL` gate. Tests:
`test_regressions_fuel_move_repair.py::test_fuel_drain_to_zero_does_not_set_isdead`,
`test_c_foundations.py::test_killed_later_is_not_booked_twice`,
`test_c_battle_loop.py::test_out_of_fuel_tank_is_out_but_not_destroyed`.

## Other handlers

| Opcode | C | Python | Notes |
|---|---|---|---|
| 0 END | `opresum` (rotscn.c:129-135): return from a DO if nested, else restart at `tr_mem` | `control.op_end` | The old file called this "RESUME". Tests: `test_c_battle_loop.py::test_end_restarts_at_depth_zero`, `test_end_returns_when_nested` |
| 51 RESUME | `opret` (repops.c:159-165): pops one DO level, does nothing at depth 0 | `control.op_resume` | — |
| 4 SELF DESTRUCT | `selfdst` (scnfor.c:115-119): `R_ISDEAD = DEAD_HIT` if it is clear; `simkill()` does the rest at the end of the pass | `control.op_self_destruct` | Tests: `test_c_foundations.py::test_self_destruct_is_only_dead_hit`, `test_self_destruct_is_swept_at_end_of_pass` |
| 24 LOCK | `lokscan` (lokscan.c:98-130): one `usefuel()` first; needs the item, `SCANDAMAGE != 100` and `WEAPDAMAGE != 100` (no fuel test); the lock value depends on `R_SCANMODE`; wait 5 only when a lock is set | `scanning.op_lock_scanner` | — |
| 89 GET DISTANCE | `getdist` (fireops.c:336-343): the X operand is read first, then Y; `XYDIST = max(abs(TANKY-y), abs(TANKX-x))`, stored without clamping | `control.op_get_distance` | Order checked with an asymmetric case. `test_opcode_behavior.py::test_get_distance` is symmetric and does not pin the order. |
| 87 / 61 COMMLINK ON / OFF | see #7 | see #7 | The old hex numbers 0x57 and 0x3D are right |

## Not verified

- The old file said DINKY uses `GET RANDOM TO 2`. Its source was not
  checked; this does not affect the game behaviour described above.
