# Opcode Verification against the C Reconstruction

This file records how the simulator's 108 opcode handlers (`omega_sim`) were
checked against the original game, `OMEGA.PRG`. For what each opcode does,
see `OPCODE_DISASSEMBLY.md`.

## Reference

The reference is the C reconstruction in `recon/omega/`. `make omega-prg`
builds it into a program that is byte-identical to the shipped `OMEGA.PRG`.
Every statement about the game below cites that source. Ghidra's
decompilation is **not** used as evidence. The earlier version of this file
was, and it was wrong in several places (see
[How the Ghidra-era errors were found](#how-the-ghidra-era-errors-were-found)).

## Method

1. **Line-by-line ports.** The simulator was rewritten in four phases, one
   commit each (`git log`):

   | Phase | Commit | What was ported |
   |---|---|---|
   | 1 | 17839ac | The RNG, `tnkhurt`, directions and deaths |
   | 2 | 0a16c91 | The battle loop, setup, the end of a battle and series |
   | 3 | b5970fc | Movement and combat |
   | 4 | 7df02f9 | Scanning and the remaining opcodes |

   Before each phase, an audit compared `omega_sim` with the C files
   function by function. Each Python handler's docstring names the C
   function it follows. `table.py` maps each opcode number to the handler in
   the same `optab[]` slot (`recon/omega/operand.c`).

2. **Brute-force comparison with an independent C model.**
   `verification/cfull.py` is written directly from `recon/omega/*.c` and
   does not use `omega_sim`. It models:
   - signed BYTE registers,
   - the raw table bytes, including what lies past `terrtyp[]`,
   - the fuel clock, the call stack, `simpc`, `tmlive`, `numlive`,
     `killist`, `simkey` and the map.

   The comparison scripts work as follows:
   - `verification/brute4.py` builds random battles: 1 to 8 tanks, random
     teams, places, parts, items, registers (including negative values),
     locks, map terrain and operand bytes. For each one it runs a handler in
     both models and compares the complete state afterwards.
   - `verification/brute_lock.py` does the same for the per-turn lock
     tracker, `scnlock()`.

   Results on this tree:

   ```
   $ python3 verification/brute4.py 5000 3
   ok 5000 bad 0 {}

   $ python3 verification/brute_lock.py 3000
   {'ok': 2926, 'tracked': 1005, 'C error': 74}
   ```

   - `brute4`: all 5000 cases matched, spread over the 54 opcodes in
     `cfull.OPS`.
   - `brute_lock`:
     - 2926 of 3000 cases matched, with no mismatches, and 1005 of them
       followed a live lock.
     - The other 74 cases are "C error" skips: the random lock named a tank
       that is not in the battle. The C reports that through `INVGet`'s
       error path, and no program can produce such a lock.

3. **Unit and regression tests.** `python3 -m unittest discover` passes with
   **978 tests** (pytest counts 397 of their subtests separately). The tests that cite the C directly:

   | File | Tests | Covers |
   |---|---:|---|
   | `tests/test_c_foundations.py` | 22 | rand, tnkhurt, dirto/calcdir, deaths |
   | `tests/test_c_battle_loop.py` | 33 | simexec, OP_END/RESUME/DO, setup, end, placings |
   | `tests/test_c_move_combat.py` | 27 | tnkmove per terrain class, turns and rotations, dofire, hitfld |
   | `tests/test_c_scan_cond.py` | 43 | doscan, lock, conditionals |
   | `tests/test_cycle_costs.py` | 52 | `tr_wait` and `usefuel` per opcode |
   | `tests/test_opcode_table_consistency.py` | 2 | operand lengths from `NEW_SYN.DAT`; campaign tanks run without invalid opcodes |

   `test_opcode_behavior.py`, `test_special_items.py` and the other files
   exercise every handler.

4. **Tests against game files.**
   - `tests/test_ccl_game_corpus.py`: compiling the disk's `.DSN` sources
     gives the shipped `.TNK` files byte for byte. `CONTROLL.TNK` is the one
     documented exception, and it is not reconcilable with its own `.DSN`:
     it numbers its only user variable 31 (`pemit` numbers from 0) and
     assigns to `ENEMYHQDIST` six times (`pasgvar` refuses a system
     register), so this parser cannot have written it. The same 406 bytes
     ship on the ST, Amiga and Macintosh disks.
   - `tests/test_ccl_game_corpus.py`: listing the tanks and compiling the
     listings again gives the original programs, with the exceptions named
     in the test.
   - `tests/test_ccl_game_corpus.py` `NotGameOutputTest`: the three things
     the game's authorize path guarantees, checked over all 404 tanks --
     `SYNTAX.DAT` never emits opcode 0 (its 117 `SY_PCODE` entries are
     exactly 1..107), every program ends in four zero bytes that the
     stored length counts, and a program's user variables are numbered
     0..n−1 with nothing but a user variable in an assignment slot. The
     twelve `moretanks/` files that break one of these are pinned to the
     rule they break: seven whose stored length stops two bytes inside the
     pad, three that are one tank hex-edited (weapon byte +1 against
     length byte −1, so the checksum never had to be redone), `chas1.tnk`
     with a zero byte where its first statement was, and `controll.tnk`.
   - `tests/test_disasm_golden.py`: the disassembler consumes every campaign
     program exactly, which checks the operand lengths.
   - `tests/test_golden_battles.py`: the golden battles pin the outcome of
     ten fixed-seed battles: seven 1v1 battles (winner and tick count) and
     three multi-tank battles, which also pin placings. These are **regression
     pins** that were regenerated after each phase. The original game did not
     produce them.

## Status per opcode group

"Brute" means the handler is in `cfull.OPS` and matched in every
`brute4.py` case. "Ported" means it was checked line by line against the C
and is covered by the unit tests named above.

| Group | Opcodes | C | Check |
|---|---|---|---|
| Scan and detect | 10, 13, 20, 36, 37, 58 | doscan.c, scnfor.c, fireops.c | brute |
| Lock, unlock, jam, launch | 24, 25, 33, 35 | lokscan.c, trnface.c, jamscan.c, launscn.c | brute; `scnlock()` also by `brute_lock.py` |
| Scanner and lock conditionals | 9, 26-29, 34 | simthen.c, ifobstr.c, ifscan.c, ifnot.c | brute |
| State conditionals | 16, 17, 31, 32, 39, 40, 45, 46, 59, 60, 63, 65, 68, 70-76, 100, 101 | simthen.c, ifrange.c, ifnot.c, ifops.c, ifobj.c, shlddwn.c, ifobstr.c | brute |
| Relational IFs | 64, 66, 67 | ifrange.c, ifops.c, operand.c `oprel` | brute |
| HQ identity, key, ally | 93-98, 102, 103 | ifobj.c, ifkey.c, simthen.c | brute |
| CommLink | 61, 62, 86-88 | comlink.c, fireops.c | brute |
| Other conditionals | 14, 15, 18, 19, 41-44, 47, 48, 69, 79 | ifrange.c, ifnot.c, shlddwn.c, simthen.c | ported |
| Program flow and variables | 0, 49-52, 54, 55, 89, 104, 105 | rotscn.c, branch.c, repops.c, asgops.c, fireops.c, operand.c | ported |
| Movement and turning | 1, 2, 5-8, 11, 12, 38 | movshld.c, turntnk.c, trnface.c, fireops.c, oprot.c, tnkmove.c | ported |
| Scanner rotation | 21-23, 56, 57, 80 | rotscn.c, rotface.c, fireops.c, oprot.c | ported |
| Combat | 3, 30, 53, 90-92, 99 | fireops.c, dofire.c, usefuel.c | ported |
| Shield, repair, self-destruct | 4, 77, 78, 81-85 | movshld.c, repops.c, repair.c, scnfor.c | ported |
| BEEP, BREAK | 106, 107 | fireops.c | no-ops by design (see below) |

That makes 54 handlers brute-forced. The other 54 were ported and tested, with BEEP and BREAK as no-ops, which covers all 108.
`brute4.py` does not model `dofire`, `tnkmove`, `oprot`/`opturn` or the flow
opcodes. Those rely on the port and the tests.

## Original bugs the simulator keeps on purpose

These are behaviours of the shipped game, reproduced as the C has them.

| Bug | C |
|---|---|
| IF FUEL IS REMAINING / EMPTY never call `simthen()`. The two label bytes then run as opcodes. | simthen.c `hasfuel`, `nofuel` |
| IF WEAPON IS (NOT) FUNCTIONAL behave the same way: they return a value that `optab[]` discards. | ifops.c `wpnok`, ifnot.c `nwpnok` |
| IF ALLY TANK n (IN)ACTIVE: the guard is always true, and every matching tank calls `branch()` (the caller and no-team tanks included). The unconditional `simpc += 2` lands a taken branch two bytes past its label. n is a team place. | simthen.c `alyact`, `alyinac` |
| IF TANK IS NOT BEING SCANNED is false without the Listener. | simthen.c `notscan` |
| The ENEMY, OBJECT and ENEMY HQ BEYOND WEAPON RANGE tests are true at distance 0. | ifrange.c `enmbeyd`, ifobj.c `objbeyd`, simthen.c `ehqbeyd` |
| Relational IFs compare unsigned bytes. Sums and differences wrap. | operand.c `oprel` |
| IF LAST KEY PRESSED = k matches a key byte of 0 when no key is waiting. | ifkey.c `keyeq` |
| LAUNCH REMOTE SCANNER measures the distance to the tank chosen so far, not to the candidate. | launscn.c |
| JAM and both BEING SCANNED tests compare only a lock's low nibble, so terrain locks count. They also check dead tanks and the tank itself. | jamscan.c, ifscan.c `scanned`, simthen.c `notscan` |
| CLEAR COMMLINK DATA zeroes 10 registers, `KITSLEFT` and `REMOTESLEFT` included. | fireops.c `comclr` |
| The CommLink opcodes set no wait. | comlink.c, fireops.c |
| TRANSMIT stores every value through `INVSet` (clamped to 0..100). `ALLYNUM` is the sender's team place. | comlink.c `transmit` |
| GET RANDOM gives 1..99. | fireops.c `getrand` |
| A REPAIR uses up a kit even when the part is undamaged. There is no Repair Kit item test. | repair.c |
| ROTATE SCANNER needs a working weapon, not a working scanner. A refused turn still costs 16. | oprot.c |
| DETECT OBSTRUCTION has no scanner and no fuel gate. | doscan.c |
| SCAN FOR CLOSEST OBJECT has no line-of-sight test, and a team tank's object scan skips its allies. | doscan.c |
| SCAN FOR ENEMY HQ does not see an HQ with a tank on it, and it leaves `RANDOMNUM` alone. | doscan.c |
| Crushing an HQ with the hull never ruins it: the square becomes crater 79 and no live count changes. | tnkmove.c (`t == TR_HQ` after `t` became the class) |
| A shot that hits no tank always changes the square it ends on: open ground becomes a crater and a bridge falls. An HQ that is not on start square 0 zeroes team 2's live count. | dofire.c, usefuel.c `hitfld` |
| A dropped lock sets the wait to 5 after the opcode has run. | scnlock.c → trnface.c `unlscn` |
| Running out of fuel removes the tank from the live counts but does not kill it. | usefuel.c |
| `dirto()` returns 8 for due north and -1 for the tank's own square. Masked, these give 0 and 7. | rand.c |
| An assignment always writes user variable `reg & 31`. | operand.c `opset` |
| A user-variable operand from 32 to 47 reads past `tr_reg[]` into the program. | operand.c `opval`, tank.py `reg()` |
| The ninth nested DO drops the oldest return address. | branch.c `opcall` |
| The HQ tests read the bytes next to `strty[]`/`strtx[]` for a no-team tank with a place nibble. | ifobj.c |

## Known remaining differences

| Difference | C | Python |
|---|---|---|
| Invalid opcode (108-255) | `Error()` shows the message, beeps and waits for a key. `q` quits the program. Execution then continues at the next byte. | `state.report_error()` counts the error, prints the first few, and continues at the next byte without waiting. |
| Label past the program end | `oplab()` reports `Lab ...` through `Error()` and still jumps. | Jumps without a report. The compiler never emits such a label. |
| Reading past the program | `simpc` runs on into the memory after the tank's program. | `read_byte()` wraps to offset 0. Compiled programs end in `OP_END` and never get there. |
| BEEP (106), BREAK (107) | Beep, or single-step in Test mode, for the followed tank. | No-ops. The headless simulator has no speaker and no debugger. |
| Display state | `simstat.delrow/delcol`, sounds, turret and hull animation, shot drawing | Not modelled. `R_DRAWDIR` is kept. Shots and explosions are visual events for the renderer only. |
| Tank memory pool | `rdbatl.c`/`ldtnk.c` load all tank records and programs into one 15376-byte pool (tnkrec.h). | No pool is modelled, so a roster too large for the pool is not detected. |
| Unreachable C paths | `INVGet` with a bad tank number (a lock naming a missing tank); `hittnk` with no tank on the square; a weapon number outside 1..8 (the shot kind is uninitialised); map codes 96..127 | Handled defensively: a bad lock is dropped, a missing tank is skipped, and the other cases do not fault. None of these can arise from compiled programs and shipped maps. |
| Python exceptions | - | `_run_tank_step` catches an exception raised by a handler, prints `VM error` and continues. The game has no such path. The brute-force runs raised none. |

## How the Ghidra-era errors were found

The first two versions of this file compared the handlers with Ghidra's
decompiled C. They reported nine fixed discrepancies and full agreement for
all 108 opcodes. They also explained the decompiler's errors as a general
"boolean-return inversion". That explanation is withdrawn. It was never
checked against the source, and the two cases it was built on are simply
what the C does:

- a tree or house bounces back on `rand(4) != 0` (tnkmove.c);
- the enemy and HQ scans need `cansee()` (doscan.c).

Once the reconstruction was byte-identical, the audits compared each Python
handler with the C and found that the Ghidra-based version was wrong in many
places. The four phases above fixed all of these:

- **IF FUEL, IF WEAPON.** These opcodes were read as real tests, with an
  "inverted" pair. In fact none of the four branches at all.
- **IF ALLY TANK.** Read as "branch once if the ally is alive". The actual
  behaviour has no `break`, lands two bytes past the label, and n is a team
  place.
- **IF NOT BEING SCANNED.** Read as the negation of IF BEING SCANNED.
- **BEYOND WEAPON RANGE.** Read as false at distance 0.
- **CLEAR COMMLINK DATA.** Said to clear `ENEMYHQX/Y`. It clears `KITSLEFT`
  and `REMOTESLEFT`.
- **Running out of fuel.** Said to set `ISDEAD`. It only changes the live
  counts.
- **OP_END.** Said to leave the tank idle. It restarts the program.
- **Waits.** The variable opcodes were said to cost 4, UNLOCK 0 and ALIGN
  SCANNER 0. The C gives none, 5 and 16.
- **Accelerator.** Said to run "every tick". It runs on the flip pass only
  while the tank owes no more than 10 cycles.
- **Relational operators.** The order of operators 4 and 5 was wrong: they
  are `>=` and `<=`. The unsigned compare was missing.
- **Scans.** The scans used a simplified cone. The C walks `SCANTBL.DAT`,
  takes the first hit in walk order, records tanks as `0x80 + n` and uses
  its own lock encoding.
- **LAUNCH REMOTE SCANNER.** Said to pick the nearest tank. It uses the
  lagged choice described above.
- **Shots.** A shot that hit no tank changed a square only when an obstacle
  stopped it. `hitfld()`
  always changes the square.
- **Crushed squares.** The C gives stumps (80) and craters (79), and never an
  HQ ruin from a crushed HQ.
- **Invalid opcodes.** Said to reset the program counter. The game continues
  at the next byte.

Some Ghidra-era results were right and are unchanged: the water damage, the
turn and rotation gates with their fuel use, the shield costs, the repair
formula and the GET RANDOM range. The Ghidra function names are kept only as
the appendix of `OPCODE_DISASSEMBLY.md`. All 108 names there sit at their
`optab[]` offset + 0x10000.
