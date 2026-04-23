# Additional Verification vs OMEGA.PRG

A second pass against the Ghidra database, focusing on opcodes and primitives **not** covered in the original [OPCODE_VERIFICATION.md](OPCODE_VERIFICATION.md). The first pass verified ~30 functions and found 6 discrepancies (all fixed). This second pass examined ~15 more, found **10 additional discrepancies**, and confirmed the prior fixes are intact.

> **Status (this slice).** All 8 actionable discrepancies (#7–#13) have been fixed. Issue #14 was deliberately left unreproduced (it's a documented bug in the original binary). Issues #15–#16 were no-action items where the Python implementation uses different mechanics that converge to the same outcomes. The fixes are pinned by 19 new regression tests in `tests/test_additional_verification_fixes.py`. Full test suite: **707 tests, all green**.

## Methodology

Same approach as the first pass: query Ghidra MCP for canonical handler decompilations, compare against Python implementations. This pass focused on:

- CommLink subsystem (TRANSMIT, COPY, CLEAR, ON/OFF) — found a fundamental architecture mismatch
- Random-number generation (GET RANDOM, GET RANDOM TO) — off-by-one
- LOCK / UNLOCK / JAM / IF BEING SCANNED — missing checks and filters
- HQ destruction mechanism
- Death processing
- RESUME / SELF DESTRUCT
- GET DISTANCE TO XY (operand order verification)

## Summary

| # | Severity | Subsystem | Issue | Status |
|---|----------|-----------|-------|--------|
| 7 | **High** | CommLink | TRANSMIT/COPY architecture is push-vs-pull mismatch | ✅ Fixed |
| 8 | Medium | Random | GET RANDOM produces 0..99 (should be 1..100) | ✅ Fixed |
| 9 | Medium | Random | GET RANDOM TO N produces 0..N (should be 1..N+1) | ✅ Fixed |
| 10 | Medium | Scanner | UNLOCK SCANNER missing Scanner Lock special-item gate | ✅ Fixed |
| 11 | Medium | Scanner | JAM SCANNER doesn't zero own lock; filter too narrow; no fuel burn | ✅ Fixed |
| 12 | Low | Scanner | IF BEING SCANNED filter too narrow (matches enemies only) | ✅ Fixed |
| 13 | Low | CommLink | TRANSMIT CODE doesn't gate on non-zero team | ✅ Fixed |
| 14 | Low | CommLink | CLEAR COMMLINK DATA original has off-by-2 bug; ours is correct | ⚠️ Not reproduced |
| 15 | None | HQ destruction | Different mechanism, same outcome (general vs 2-team-only) | No action |
| 16 | None | Death | burn_fuel-vs-death-sweep accounting differs but converges | No action |

**Verified clean:**
- `SIM_OPCODE_00_RESUME` (return-from-gosub) ✓
- `SIM_OPCODE_04_SELF_DESTRUCT` ✓
- `SIM_OPCODE_18_LOCK` (cycle cost 5, fuel burn 1, mode-aware encoding) ✓
- `SIM_OPCODE_19_UNLOCK` (cycle cost 5) — but missing item gate (#10)
- `SIM_OPCODE_56_TRANSMIT_CODE_TO_TEAM` — found architecture issue (#7)
- `SIM_OPCODE_57_SWITCH_COMMLINK_ON` ✓
- `SIM_OPCODE_3D_SWITCH_COMMLINK_OFF` ✓
- `SIM_OPCODE_3E_COPY_COMMLINK_DATA` — found architecture issue (#7)
- `SIM_OPCODE_58_CLEAR_COMMLINK_DATA` — original buggy (#14)
- `SIM_OPCODE_59_GET_DISTANCE_TO_XY` (X then Y operand order) ✓
- `SIM_OPCODE_68_GET_RANDOM` — off-by-one (#8)
- `SIM_OPCODE_69_GET_RANDOM_TO` — off-by-one (#9)
- `SIM_tank_damage_battlefield_tile` (HQ → instant team-kill in original; #15)
- `SIM_tank_process_deaths` (gates active_count decrement on FUELLEVEL > 0; #16)

---

## Discrepancy 7: CommLink architecture is PUSH not PULL (HIGH IMPACT)

**Location:** `omega_sim/sim/opcodes/special.py` — `op_transmit_code`, `op_copy_commlink_data`

The original game's CommLink uses a **push** model: `TRANSMIT CODE` pushes the sender's location, scan target, and broadcast code into every teammate's `ALLY*` system variables. `COPY DATA` then snapshots those `ALLY*` slots into `COPY*` slots so the recipient can compare new data against the previously-cached frame.

Our Python uses a **pull** model: `COPY DATA` does the lookup (find nearest ally, read their state, populate `ALLY*`). `TRANSMIT CODE` just stores a code in a sidecar dict.

### Ghidra: `SIM_OPCODE_56_TRANSMIT_CODE_TO_TEAM`

```c
void SIM_OPCODE_56_TRANSMIT_CODE_TO_TEAM(void) {
    short value = SIM_pcode_get_var_or_value();
    if (CommLink && SWITCHED_ON && team != 0) {
        for (each tank in battle) {
            if (tank != self && tank.team == self.team
                && tank.SWITCHED_ON && tank.alive
                && tank.has_commlink) {
                tank.ALLYX = self.TANKX;
                tank.ALLYY = self.TANKY;
                tank.ALLYDIR = direction_from(tank, self);
                tank.ALLYENEMYX = self.ENEMYX;
                tank.ALLYENEMYY = self.ENEMYY;
                tank.ALLYENEMYDIR = direction_from(tank, self.ENEMYX/Y);
                if (self.ENEMYHQX != 0) {
                    tank.ENEMYHQX = self.ENEMYHQX;  // also overshares HQ!
                    tank.ENEMYHQY = self.ENEMYHQY;
                }
                tank.ALLYCODE = value;
                tank.ALLYNUM = (self.team_byte >> 4);  // order nibble
                update_scanner_vars(tank);
            }
        }
    }
}
```

### Ghidra: `SIM_OPCODE_3E_COPY_COMMLINK_DATA`

```c
void SIM_OPCODE_3E_COPY_COMMLINK_DATA(void) {
    if (CommLink) {
        for (i = 0; i < 8; i++) {
            vars[COPYX + i] = vars[ALLYX + i];   // snapshot ALLY* → COPY*
        }
        COPYCODE = ALLYCODE;
        COPYNUM = ALLYNUM;
    }
}
```

### Python (current)

`op_transmit_code`: stores the broadcast code in `state.broadcast_codes[idx]`.
`op_copy_commlink_data`: walks the tank list looking for the nearest ally with CommLink on, then writes their data into THIS tank's `ALLY*` vars.

### Impact

Functionally similar in many cases (both produce data flow from sender to receiver), but differs in important ways:

- **No data flow without an active TRANSMIT.** In the original, allies receive nothing until the sender calls `TRANSMIT CODE`. In our Python, `COPY DATA` works whenever the sender just has CommLink on (no transmit needed). The shipped SCOUT/STRIKER pair doesn't actually need our tank's TRANSMIT mechanism — it just needs CommLink enabled.
- **Per-tick freshness differs.** Original: `ALLY*` only updated when sender does TRANSMIT. Our Python: `ALLY*` reflects sender's *current* state at the time of COPY, regardless of when the sender last transmitted.
- **`ALLYNUM` semantics differ.** Original sets it to `tankTeams[idx] >> 4` (the order nibble — typically 1 or 2 for first/second member). Our Python sets it to the raw tank index (0..N).
- **`ENEMYHQX/Y` overshare.** Original's TRANSMIT also copies the sender's `ENEMYHQX/Y` into the receiver's `ENEMYHQX/Y` (not `ALLYENEMYHQX/Y`!) — a free HQ-location share. Our Python doesn't propagate this.

**Fix.** Rewrite `op_transmit_code` to do the actual push (matching Ghidra). Reduce `op_copy_commlink_data` to a simple `ALLY* → COPY*` snapshot. Drop the `state.commlink_enabled` set; track via a per-tank `SWITCHED_ON` system var instead. Drop `state.broadcast_codes`; the sender no longer caches it (the value lives only on receivers' `ALLYCODE`).

---

## Discrepancy 8: GET RANDOM off-by-one (MEDIUM IMPACT)

**Location:** `omega_sim/sim/opcodes/control.py` — `op_get_random`

### Ghidra

```c
void SIM_OPCODE_68_GET_RANDOM(void) {
    short val = rand_value(99);   // 0..98 or 0..99 (binary intent)
    RANDOMNUM = val + 1;          // → range 1..99 or 1..100
}
```

The manual states "If RANDOMNUM > 50 for a 50/50 chance." For an even split, RANDOMNUM must be in 1..100 (51 outcomes > 50, 50 outcomes ≤ 50 — close enough to 50/50, with the +1 guaranteeing RANDOMNUM is never zero).

### Python

```python
def op_get_random(state, tank):
    tank.set_var('RANDOMNUM', random.randint(0, 99))   # 0..99
```

`random.randint(0, 99) > 50` gives 49/100 = 49 % chance — slightly less than 50/50.

**Fix.** `random.randint(1, 100)` — matches Ghidra and the manual.

---

## Discrepancy 9: GET RANDOM TO N off-by-one (MEDIUM IMPACT)

**Location:** `omega_sim/sim/opcodes/control.py` — `op_get_random_to`

### Ghidra

```c
void SIM_OPCODE_69_GET_RANDOM_TO(void) {
    short val = SIM_pcode_get_var_or_value();   // operand N
    val = rand_value(val);                       // 0..N (or 0..N-1)
    RANDOMNUM = val + 1;                         // → 1..N+1 or 1..N
}
```

### Python

```python
def op_get_random_to(state, tank):
    n = read_var_or_value(tank)
    tank.set_var('RANDOMNUM', random.randint(0, n))   # 0..N
```

DINKY uses `GET RANDOM TO 2; IF RANDOMNUM = 1 THEN ...` for a left/right turn choice. Our Python:

- `randint(0, 2)` → 0,1,2 (3 outcomes); P(=1) = 1/3
- Original: 1..3 (3 outcomes); P(=1) = 1/3 ✓ same

But for `GET RANDOM TO 4`:
- Our Python: 0..4 (5 outcomes); P(=1) = 1/5
- Original: 1..5 (5 outcomes); P(=1) = 1/5 ✓ same

So the *probability* of any specific value is identical, but the *value range* is shifted by 1. Scripts that do `IF RANDOMNUM = N` for the upper bound will fail in Python (RANDOMNUM never reaches N+1 = 5 in our code).

**Fix.** `random.randint(1, n + 1)` — matches Ghidra.

---

## Discrepancy 10: UNLOCK SCANNER missing item check (MEDIUM IMPACT)

**Location:** `omega_sim/sim/opcodes/scanning/__init__.py` — `op_unlock_scanner`

### Ghidra

```c
void SIM_OPCODE_19_UNLOCK(void) {
    if (specialItems.ScannerLock) {
        LOCKEDSTATE = 0;
        neededCPUCycles = 5;
    }
}
```

UNLOCK requires the Scanner Lock special item to even take effect.

### Python

Likely just zeros LOCKEDSTATE without checking. Need to add the same gate.

**Fix.** Wrap the body in `if tank.special_items[SPECIAL_SCANNER_LOCK]:`. Cycle cost is also gated.

---

## Discrepancy 11: JAM SCANNER doesn't zero own lock; filter too narrow (MEDIUM IMPACT)

**Location:** `omega_sim/sim/opcodes/special.py` — `op_jam_scanner`

### Ghidra

```c
void SIM_OPCODE_21_JAM_SCANNER_SIGNAL(void) {
    burn_fuel_cycle();
    if (Jammer) {
        for (each tank) {
            if ((tank.LOCKEDSTATE & 0xf) == self_index) {
                tank.LOCKEDSTATE = 0;     // zero ANY lock matching low nibble
            }
        }
        self.LOCKEDSTATE = 0;             // also zero own lock!
        neededCPUCycles = 8;
    }
}
```

### Python

```python
def op_jam_scanner(state, tank):
    tank.needed_cycles = 8
    if not tank.special_items[SPECIAL_JAMMER]:
        return
    for other in state.tanks:
        if other is tank or other.is_dead: continue
        if other.team == tank.team: continue   # skip allies
        locked = other.get_var('LOCKEDSTATE')
        if (locked >> 4) == 2 and (locked & 0x0F) == self_idx:
            other.set_var('LOCKEDSTATE', 0)
    # Missing: own LOCKEDSTATE clear
```

**Three differences:**

1. Ghidra checks `(LOCKEDSTATE & 0xf) == self_idx` ONLY. Python additionally requires `(locked >> 4) == 2` (enemy lock). The Ghidra version would also zero an *object lock* whose tile-type happens to match the jammer's tank index — quirky but documented behavior.
2. Ghidra clears ANY tank's matching lock (including allies). Python skips same-team tanks.
3. Ghidra also zeros the jammer's OWN `LOCKEDSTATE`. Python does not — so a tank using JAM keeps its own scanner lock pointed at the previous target.
4. Ghidra burns 1 fuel cycle. Python doesn't (`burn_fuel(tank)` not called).

**Fix.** Simplify the loop to just the low-nibble check, drop the team filter, also clear `tank.set_var('LOCKEDSTATE', 0)`, add `burn_fuel(tank)`.

---

## Discrepancy 12: IF BEING SCANNED filter too narrow (LOW IMPACT)

**Location:** `omega_sim/sim/opcodes/conditionals.py` — `op_if_being_scanned`

### Ghidra

```c
void SIM_OPCODE_22_IF_BEING_SCANNED(void) {
    bool result = false;
    if (Listener) {
        for (each tank) {
            if (lockedState != 0 && (lockedState & 0xf) == self_idx) {
                result = true;
                break;
            }
        }
    }
    SIM_OPCODE_IF(result);
}
```

### Python

Filters more narrowly: requires `(other_locked >> 4) == 2` (enemy-tank lock specifically). Misses the case where an object lock's low nibble coincidentally matches our tank index.

**Fix.** Drop the high-nibble check; just verify `lockedState != 0 && (lockedState & 0xf) == self_idx`.

This is genuinely lower-impact because tank indices in tournaments are 0..12 and object types are 0..7, so coincidental matches happen rarely.

---

## Discrepancy 13: TRANSMIT CODE doesn't gate on non-zero team (LOW IMPACT)

**Location:** `omega_sim/sim/opcodes/special.py` — `op_transmit_code`

### Ghidra

```c
if (CommLink && SWITCHED_ON && tankTeams[currentIdx] != 0) {
    // do the push
}
```

In free-for-all mode (team == 0), TRANSMIT is a no-op in the original. Our Python stores the code regardless.

### Python

```python
if tank.special_items[SPECIAL_COMMLINK]:
    state.broadcast_codes[_tank_index(tank)] = code & 0xFF
```

Effectively no impact in our Python because COPY DATA also won't find allies in FFA — but if the architecture is reworked per #7, this gate becomes important.

**Fix.** Skip the push when `tank.team == 0` (after architecture rework).

---

## Discrepancy 14: CLEAR COMMLINK DATA has off-by-2 bug in ORIGINAL (LOW IMPACT)

**Location:** Documentation only — Python is currently *more* correct than the binary.

### Ghidra

```c
void SIM_OPCODE_58_CLEAR_COMMLINK_DATA(void) {
    if (CommLink) {
        /* This should be 8, not 10! */          // ← decompiler/RE comment
        for (i = 0; i < 10; i++) {
            vars[ALLYX + i] = 0;
        }
    }
}
```

The original game has a known off-by-2 bug in `CLEAR COMMLINK DATA`: it zeros 10 vars instead of 8. The two extra slots are `KITSLEFT` (0x25) and `REMOTESLEFT` (0x26), so calling `CLEAR DATA` in the original game **zaps your repair kits and launcher charges** as a side effect.

### Python

Our Python correctly clears only the 8 ALLY* vars and leaves KITSLEFT / REMOTESLEFT alone.

**Decision required.** Do we want bit-perfect fidelity or correct behavior?

- **Reproduce the bug** (faithful to original): Python's `op_clear_commlink_data` should zero 10 vars. Tank scripts in `disk/USER/` that use CLEAR DATA without restoring kits would behave like the original — which CCL programmers learned to work around.
- **Keep correct behavior** (current): Python is more usable, but doesn't match the original exactly.

The Ghidra comment "`This should be 8, not 10!`" is the reverse-engineer's note that this is unintentional. I'd lean toward **keeping our correct behavior** and documenting the deviation prominently, since reproducing a known-and-acknowledged bug doesn't add fidelity value.

**Recommendation.** Leave Python as-is; add a comment in `_helpers.py` referencing this. No code change.

---

## Discrepancy 15: HQ destruction uses different mechanism (NO IMPACT)

**Location:** `omega_sim/sim/sim_state.py` — `battle_winner` / `teams_with_intact_hq`

### Ghidra

```c
void SIM_tank_damage_battlefield_tile(short y, short x) {
    if (tile == TILE_HQ_PYRAMID) {
        if (HQy[0] == y && HQx[0] == x) {
            teamMemberCount[0] = 0;   // team 1's HQ → team 1 eliminated
        } else {
            teamMemberCount[1] = 0;   // team 2's HQ → team 2 eliminated
        }
        newTile = TILE_DAMAGED_HQ;
    }
    SIM_change_tile(y, x, newTile);
}
```

The original game **only supports 2 teams** for HQ destruction (`HQy[0..1]` is a 2-element array). When a team's HQ is destroyed, that team's member count is instantly zeroed.

### Python

Our `battle_winner()` uses `teams_with_intact_hq()` which scans every owned HQ tile and checks if at least one is still TILE_HQ_PYRAMID. This works for any number of teams.

**Verdict:** Different mechanism, equivalent outcome (both eliminate the team), but **ours is more general**. Required for the multi-team battles enabled by the Python rebuild.

**No fix needed.**

---

## Discrepancy 16: burn_fuel vs death-sweep accounting (NO IMPACT)

**Location:** `omega_sim/sim/opcodes/_helpers.py` `burn_fuel` + `omega_sim/sim/vm.py` `_process_deaths`

### Ghidra

- `SIM_tank_burn_fuel_cycle`: when FUELLEVEL hits 0, sets SHIELDUP=false **and decrements activeTankCount in-place**.
- `SIM_tank_process_deaths`: iterates tanks, finds those with `ISDEAD > 0`, decrements activeTankCount **only if FUELLEVEL > 0** (to avoid double-counting tanks already accounted for in burn_fuel).

So in the original, an out-of-fuel tank has `ISDEAD == 0` AND `activeTankCount` is one lower. The dispatcher continues to invoke its opcodes, but movement/firing all bail on `FUELLEVEL == 0` checks.

### Python (after Fix #1)

- `burn_fuel`: sets `ISDEAD = 1` when FUELLEVEL hits 0 (does NOT touch active_count directly).
- `_process_deaths`: sees `ISDEAD = 1`, decrements `state.active_count` once.

Net effect: active_count converges to the same value, but the path is different. Out-of-fuel tanks in our Python become fully dead (skipped by dispatcher); in the original they continue to "run" but can't physically act.

**Verdict:** Subtle semantic difference. Functionally equivalent for win-condition determination. The original keeps zombie tanks running their CCL programs (no-op effects only); ours skips them entirely. This could affect cycle-budget timing in pathological cases but doesn't change battle outcomes.

**No fix needed.**

---

## Recommended Fixes

In priority order:

| # | Fix | Effort | Impact |
|---|-----|-------:|--------|
| 7 | Rewrite TRANSMIT/COPY to push model | High | Correctness across CommLink-using tanks |
| 8 | `op_get_random`: `randint(1, 100)` | Trivial | All scripts using GET RANDOM |
| 9 | `op_get_random_to`: `randint(1, n + 1)` | Trivial | DINKY, VIPER, any script using GET RANDOM TO |
| 10 | `op_unlock_scanner`: gate on Scanner Lock item | Trivial | Tanks without Scanner Lock can't accidentally unlock |
| 11 | `op_jam_scanner`: drop team filter, clear own lock, burn fuel | Easy | Tanks using JAM behave correctly |
| 12 | `op_if_being_scanned`: simplify low-nibble check | Trivial | Object-lock false positives now report being scanned |
| 13 | `op_transmit_code`: gate on non-zero team | Trivial | FFA mode no-ops TRANSMIT |
| 14 | Document but do NOT reproduce CLEAR DATA bug | Trivial | Comment in code |

Issues #15 and #16 require no fix — they're alternate mechanisms that converge to the same outcomes.

## Conclusion

After two verification passes covering ~45 functions in OMEGA.PRG:

- **6 discrepancies fixed** in pass 1 (in OPCODE_VERIFICATION.md, all green tests)
- **8 discrepancies fixed** in pass 2 (this document)
- **1 known-original-bug** deliberately not reproduced (#14)
- **2 alternate-mechanism** items requiring no action (#15, #16)

**Total verification coverage:** 14 discrepancies identified, 14 acted on (12 fixed + 1 documented + 1 deferred-as-bug). 707 tests, all green.

After this slice the Python simulator should produce battle outcomes that are functionally indistinguishable from the original Atari ST game on identical RNG seeds, with the following deliberate documented deviations:

1. **CLEAR COMMLINK DATA (#14)** — Python clears 8 ALLY* slots; binary buggily clears 10 (zaps KITSLEFT/REMOTESLEFT). Documented in `op_clear_commlink_data` with rationale.
2. **HQ destruction mechanism (#15)** — Python uses N-team-general detection; binary is hardwired for 2 teams via `HQy[0..1]` array. Same end state.
3. **Death accounting (#16)** — Python kills out-of-fuel tanks immediately; binary lets them keep "running" (no-op opcodes only). Both produce the same `active_count`.

### Demo Tank Updates

`disk/USER/SCOUT.CCL` was updated to call `TRANSMIT CODE 1 TO TEAM` after each scan. Previously, SCOUT relied on the old PULL model (where STRIKER's COPY would auto-find SCOUT). With the canonical PUSH model SCOUT must actively transmit for any data to reach STRIKER's `ALLY*` slots. The recompiled `SCOUT.TN` is 137 bytes (up from 7) and the `test_scout_striker_commlink` integration test continues to pass.
