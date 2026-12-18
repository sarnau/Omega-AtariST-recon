# Audit: `OMEGA Misc Tools/sim/sim.c` against the reconstruction

Source audited: `Additional Files/OMEGA Misc Tools/sim/sim.c` (1534 lines) and
`Additional Files/OMEGA Misc Tools/sim/defs.h` (171 lines) — a community-written
command-line battle simulator from the 1990s, read-only, not truth.

Truth: `recon/omega/*.c` and `*.h` (the reconstruction that rebuilds OMEGA.PRG
byte-for-byte) and `python3 recon/tools/opcodes.py` for the 108 opcode slots.
No `.md` in the repo was used as evidence.

## Summary

The community simulator is a **front half without a back half**. Everything that
*reads* a tank — the opcode table, the operand encoding, the register numbering,
the part tables, the terrain classification, the damage matrix — is strikingly
accurate, in several cases byte-for-byte identical to tables this project only
recovered from the binary decades later. Everything that *changes the world* is
either missing or wrong: `f_Move` never moves a tank, `f_Scan` and `f_Detect`
abort the program, `f_Fire` fires nothing, and `damage()` and `scanner()` are
dead code with no caller anywhere in the file. A battle in `sim.c` can only end
by `SELF DESTRUCT` or by running out of fuel.

Its best results, and they are real independent corroborations:

* `Object_Types[]` (sim.c:153-156) is **byte-identical in all 96 entries** to
  `terrtyp[]` (operand.c:253-278).
* `Weapon_Damage[][5]` (sim.c:120-122) is the **exact transpose** of `hitdmg[][8]`
  (operand.c:279-285), with the damage registers in the same I/A/T/W/S order as
  `hitreg[]` (operand.c:247-249).
* `move_cycles()` (sim.c:707-715) is an **algebraically exact** restatement of
  `CY_MOVE + mvcost[hull] + cpuadj[drive]` (tnkmove.c:134-135) — different
  formula, identical value for all 10×10 combinations.
* `WallBang_Damage[] = {7,9,6,3,3}` (sim.c:128) is exactly tnkmove.c's `TT_WALL`
  arm, 9/7/6/3/3 on armour/internals/treads/scanner/weapon (tnkmove.c:191-195).
* The register map behind `SYSVARSTART 49` resolves to recon system register
  `n - 48`, and all 58 slots — including the 7 unnamed ones — agree with
  `tnkrec.h:33-91` and `varword[]` (txtres.c:111-121).

Its worst results:

* `damage()` and `f_Repair()` both write `Max(...)` where the original takes a
  **minimum** — in `damage()` that makes the first hit on any tank instantly
  fatal; in `f_Repair()` it underflows the damage byte.
* `fire_cycles()` has the **shell and laser costs swapped**.
* `getdir()` measures a real angle with `atan2()`; the original compares signs
  only, so the two disagree for any target that is not on an exact octant.
* Assignment writes the *named* register; the original always writes a user
  variable, so `TANKX = 5` cannot move a tank in the real game but can here.

Claim counts, 100 claims in all (AGREES / DIFFERS / UNVERIFIABLE; the two rows
marked PARTIAL are counted as DIFFERS):

| Area | AGREES | DIFFERS | UNVERIFIABLE |
|---|---|---|---|
| 1 Opcode dispatch table | 7 | 5 | 0 |
| 2 System-register numbering | 7 | 5 | 0 |
| 3 Movement | 5 | 7 | 0 |
| 4 Firing | 7 | 5 | 0 |
| 5 Scanning | 5 | 11 | 0 |
| 6 Damage and death | 8 | 5 | 0 |
| 7 Execution model | 9 | 6 | 1 |
| 8 RNG | 2 | 5 | 0 |
| **Total** | **50** | **49** | **1** |

---

## 1. The opcode dispatch table (`functab[]`)

`functab[]` is at sim.c:1409-1422; the truth is `optab[]` at operand.c:133-242,
rendered by `python3 recon/tools/opcodes.py`.

| # | Claim | Verdict | sim.c | recon |
|---|---|---|---|---|
| 1.1 | The table has exactly 108 entries | AGREES | sim.c:1409-1422 (counted: 108) | `NOPCODE` bound checked in simexec.c:151; operand.c:133 `optab[NOPCODE]` |
| 1.2 | Every one of the 108 slots is routed to a handler for the *correct* statement — slot 0 RESUME, 1/2 MOVE FWD/BACK, 3 FIRE OBJ, 4 SELF DESTRUCT, … 49 BRANCH, 50 DO, 51 RESUME, 86 TRANSMIT, 104/105 GET RANDOM, 106 BEEP, 107 BREAK | AGREES | sim.c:1409-1422 | operand.c:134-242; `opcodes.py` slots 0-107 |
| 1.3 | `instrs[]`, the 108 disassembly templates, are in the same order and name the same statements | AGREES | sim.c:25-68 (counted: 108) | `opcodes.py` output; e.g. 33 "Jam" = `JAM ?ab SCANNER ?ab SIGNAL`, 61 "Switch Off" = `SWITCH COMMLINK OFF`, 57 "Rotate To Face Enemy Tank" = slot 57 |
| 1.4 | `conds[] = {"=","<>","<",">",">=","<="}` are the six relational codes 0..5 | AGREES | sim.c:70; used sim.c:1108-1117 | `oprel()` cases 0..5 → `==, !=, <, >, >=, <=`, operand.c:337-357 |
| 1.5 | Operand sigils: `#` = literal, or variable when bit 7 is set; `!` = 2-byte label, bit 15 means GOSUB; `%` = key as 0x80+ASCII; `?` = relational code | AGREES | sim.c:291-296, 299-312; `val()` sim.c:343-362 | `opval()` operand.c:290-303; `oplab()` operand.c:321-332; `branch()` branch.c:104-113; `keyeq()` masks `& 127`, ifkey.c:13-23 |
| 1.6 | Every statement's byte length is correct (MOVE 2, TURN TO x y 3, `v = a + b` 4, IF `a rel b` 6, IF `a rel b±c` 7, IF ALLY TANK n 4, IF KEY = k 4, FIRE AT x y 3, GET DISTANCE 3) | AGREES | sim.c:801-803, 875-891, 949/1063/1088/1094/1118/1140/1162 | operand fetch counts in asgops.c:78-107, ifops.c:125-148, ifrange.c:182-190, fireops.c:333-351, simthen.c:228, ifkey.c |
| 1.7 | 22 of the 108 slots are hard stubs that call `fail()` and `exit(1)` — 10, 13, 20, 35, 36, 37, 58, 61, 62, 65, 68, 86, 87, 88, 93, 94, 95, 96, 97, 98, 102, 103 | DIFFERS | `f_Detect` 863-867, `f_Scan` 1341-1347, `f_Launch` 1201-1206, `f_Switch` 1355-1360, `f_Copy` 857-861, `f_Transmit` 1362-1367, `f_Clear` 851-855; `f_If` cases 1028-1090 | All 22 are implemented: doscan.c:48-197, fireops.c:259-278, launscn.c:100, comlink.c:10-53 (`comoff`/`comon`/`transmit`), fireops.c:235-254, simthen.c:228-270 (`alyact`/`alyinac`), simthen.c:271-299 (`ehqfnd`/`ehqnfnd`), ifobj.c:121-215, ifkey.c:8-23 (`keypres`/`keyeq`) |
| 1.8 | Slot 51 (`RESUME`) restarts the program at offset 0 when the return stack is empty | DIFFERS | `f_Return` sim.c:1290-1298 sets `PC=0` | Slot 51 is `opret`, repops.c:161-167: `if (tr_depth) { tr_depth--; simpc = tr_seg[tr_depth]; }` — on an empty stack it does **nothing** and execution falls through to the next byte. Only slot 0 (`opresum`, rotscn.c:129-135) restarts at `tr_mem` |
| 1.9 | Slot 49 (`BRANCH TO`) treats the label as a plain jump | DIFFERS | `f_Goto` sim.c:939-944: `t->PC = get2(t)` with no bit-15 test | `branch()` branch.c:104-113: `if (ofs & 0x8000) opcall(ofs); else simpc = &tr_mem[ofs]` — bit 15 turns a BRANCH into a subroutine call. (sim.c does honour bit 15 inside `f_If`, sim.c:1171-1177, so this is an omission in slot 49 alone) |
| 1.10 | Slots 16/17 (`IF FUEL IS REMAINING` / `IS EMPTY`) are working conditionals on `FuelLevel > 0` | DIFFERS | sim.c:969-972 | **The shipped game's are broken.** `hasfuel()` simthen.c:333-337 and `nofuel()` simthen.c:388-392 have empty bodies and never call `simthen()`, so `simpc` is never stepped past the 2-byte branch target and the statement always falls into its THEN body |
| 1.11 | Slots 31/32 (`IF WEAPON IS FUNCTIONAL` / `IS NOT`) are working conditionals on `WeapDamage < 100` | DIFFERS | sim.c:964-967 | **Also broken in the shipped game.** `wpnok()` ifops.c:154-159 and `nwpnok()` ifnot.c:167-170 return `tr_part[PART_WEAPON]` and never call `simthen()`; slots 31 and 32 compute the *same* thing and neither branches (ifops.c:75-89 documents the bytes) |
| 1.12 | No opcode is invented: there is no handler for a slot the game does not have, and `f_If` covers all 51 IF slots with no gaps | AGREES | sim.c:952-1164 (51 cases, verified against the 51 IF slots in `functab[]`) | operand.c:133-242 |

---

## 2. System-register numbering (`SYSVARSTART 49`, `sysvars[]`)

**The mapping, precisely.** `sim.c` keeps one flat 0x80-byte array `t->mem[]` and
addresses it with the *raw operand number*: `val()` returns `t->mem[v & 0x7F]`
(sim.c:356). `defs.h` defines each system variable as `0xNN & 0x7F`
(defs.h:120-171), so `SV_ScanDir = 0xB1 & 0x7F = 0x31 = 49`.

The original's register file is `tr_reg[NREG]` with `NREG 98` and `VAR_SYS 48`
(tnkrec.h:103-104); `opval()` (operand.c:290-303) decodes an operand with bit 7
set as

```
v &= 0x7f;  if (v >= VAR_SYS) reg = v - VAR_SYS;   /* system register */
            else              reg = R_USER + v;    /* user variable n  */
```

So:

> **sim.c register index `n` (49..106)  ==  recon system register `n - 48`
> (1..58)  ==  `tr_reg[n - 48]`.**

`SYSVARSTART 49` is therefore recon register 1 (`R_SCANDIR`) and `SYSVAREND 106`
is recon register 58 (`R_ALLYHQY`). `sysvars[]` is indexed `vnum - SYSVARSTART`
(sim.c:198-199), i.e. `sysvars[k]` is recon register `k + 1`.

| # | Claim | Verdict | sim.c | recon |
|---|---|---|---|---|
| 2.1 | `SYSVARSTART 49` is the first system register | AGREES | sim.c:11; `SV_ScanDir 0xB1&0x7F` defs.h:120 | `VAR_SYS 48` + `R_SCANDIR 1` = operand 0xB1; tnkrec.h:34, 104 |
| 2.2 | `SYSVAREND 106` is the last, and it is `AllyHQY` | AGREES | sim.c:12, 23; `SV_AllyHQY 0xEA&0x7F = 106` defs.h:171 | `R_ALLYHQY 58` = operand 0xEA; tnkrec.h:91 |
| 2.3 | `sysvars[]` has 58 entries covering registers 1..58 and omits register 0 | AGREES | sim.c:14-23 (counted: 58); the table starts at 0xB1, not 0xB0 | `R_UNUSED0 0` "never read or written by name", tnkrec.h:33; `varword[0] == 0`, txtres.c:112 |
| 2.4 | The 51 *named* slots agree with the program-visible names one for one | AGREES | sim.c:15-23 | tnkrec.h:34-91; `varword[]` txtres.c:111-121 (`W_SCANDIR … W_ALLYHQY`) |
| 2.5 | The 7 *unnamed* placeholders fall at exactly the right slots — `SVB2`,`SVB3` (regs 2,3), `SVBC` (12), `SVC4`,`SVC5` (20,21), `SVCB` (27), `SVD8` (40) | AGREES | sim.c:15-20 | `varword[]` has 0 at exactly 0, 2, 3, 12, 20, 21, 27, 40 (txtres.c:111-121) |
| 2.6 | Registers 59..65 (`R_SCANLOCK` … `R_UNUSED65`) are *not* program-visible and are absent from `sysvars[]` | AGREES | sim.c:12 stops at 106 | `NSYSVAR 59` ("system registers a program can name"), tnkrec.h:101; 59..65 are simulator state, tnkrec.h:92-98 |
| 2.7 | Values are stored clamped to 0..100 | AGREES | sim.c:806-809 | `opset()` operand.c:311-314 |
| 2.8 | Registers 2 and 3 hold the scanner's **range** (20/35/50) and **angle code** (1..4) | DIFFERS | sim.c keeps these outside the register file, in `Tank.scannerclass` (defs.h:87) indexed into `Scanner_Range[]`/`Scanner_Angle[]` (sim.c:137-138); registers 2 and 3 are blank `SVB2`/`SVB3` | `R_SCANRANGE 2`, `R_SCANANGLE 3`, tnkrec.h:35-36; set in batlset.c:94-99 (`n == 10 ? 4 : (n-1)%3+1`, and `n<4?20:n<7?35:50`) and read by `doscan()` at doscan.c:96-97. **Truth: the two registers sim leaves blank are the scanner's working parameters.** |
| 2.9 | Register 12 is `ENEMYTYPE` (tank number + 128, or 0 for none), 20/21 are the move destination row/column, 27 is the weapon part, 40 is battles-survived | DIFFERS | all four are blank placeholders, sim.c:15-20; sim keeps the equivalents in `Tank.enemyfound`, and has no destination at all | tnkrec.h:45, 53-54, 60, 73; destination used by simexec.c:145-146 and tnkmove.c:120-122; `R_ENEMYTYPE` is what `enmfnd()` tests (shlddwn.c:141-144) |
| 2.10 | User variables: operand `0x80\|n`, `n < 48`, is user variable `n` | DIFFERS (layout only) | stored at `t->mem[n]`, sim.c:356 — a flat array shared with the system slots at 49..106 | stored at `tr_reg[R_USER + n]` = `tr_reg[66 + n]`, operand.c:300; `NUSERVAR 32`, tnkrec.h:102. Semantically equivalent for the 32 variables the parser allows; the two layouts are not interchangeable in a save file |
| 2.11 | An assignment's destination is the register the operand names | DIFFERS | `f_assign` sim.c:810-821 refuses a non-variable destination and otherwise writes `t->mem[d & 0x7F]` — so `TANKX = 5` moves the tank | `opset()` operand.c:315: `curtnk->tr_reg[R_USER + (reg & 31)] = val;` — the destination is **always** a user variable. **Truth: `TANKX = 5` writes user variable `(0xD6 & 31) = 22` and leaves `TANKX` untouched.** A program cannot assign to a system register at all |
| 2.12 | `vardmp`/`varprint` can print any variable number | DIFFERS | sim.c:202-205 indexes `t->vars[vnum]` with the raw number, which overruns `char vars[32][14]` (defs.h:101) for `vnum` 32..48 | n/a — debug path only, no battle effect |

---

## 3. Movement

| # | Claim | Verdict | sim.c | recon |
|---|---|---|---|---|
| 3.1 | A move costs `7*(9-Drive_Speed[d]) + 5*Hull_Weight[h] + 3*Drive_Weight[d]` cycles | AGREES (exactly) | `move_cycles()` sim.c:707-715; tables sim.c:81, 105, 107 | `tr_wait = CY_MOVE + mvcost[tr_part[0]] + cpuadj[tr_part[2]]`, tnkmove.c:134-135; `CY_MOVE 40` tnkrec.h:176; `mvcost[] = {0,5,10,0,5,5,0,10,5,5,0}` and `cpuadj[] = {0,8,4,0,-3,-6,-7,-10,-13,-17,-20}`, operand.c:116-121. Verified for all 100 hull×drive pairs: `7*(9-speed)+3*dw == 45+cpuadj[d]` and `5*hw == mvcost[h]-5`, so the two sums are identical |
| 3.2 | `Hull_Amph_P[] = {no,no,yes,no,no,yes,no,no,yes,yes,yes}` decides who may cross water | AGREES | sim.c:85 | `amphib[] = {0,0,1,0,0,1,0,0,1,1,1}`, operand.c:125-127; used tnkmove.c:154 |
| 3.3 | `Object_Types[]` maps a terrain code 0..95 to a class 0..6 | AGREES (all 96 bytes) | sim.c:153-156; classes named in defs.h:53-63 | `terrtyp[]` operand.c:253-278; `TT_ROAD 0 … TT_WALL 6`, tile.h:99-105. Diffed entry by entry: 0 mismatches |
| 3.4 | A `MOVE` opcode moves the tank | DIFFERS | `f_Move` sim.c:1230-1247 never writes `SV_TankX`/`SV_TankY`. Its only loop body copies the **uninitialised** locals `newx`/`newy` (declared sim.c:1232) into other tanks' `lastscanned`/`EnemyX`/`EnemyY`. The opcode burns 2 fuel, clears `obstruction`, charges the cycles, and advances the PC | `movfwd()`/`movback()` (movshld.c:212-223) call `setdest(opval(), dir)`, which writes the destination pair `R_TANKDESTY`/`R_TANKDESTX` (movshld.c:97-116); `tnkmove()` (tnkmove.c:110-203) then steps the tank one square per pass and writes `R_TANKY`/`R_TANKX` at tnkmove.c:200-201 |
| 3.5 | `MOVE BACKWARD` uses the opposite heading | DIFFERS | sim.c:1411 routes both slots to the same `f_Move`, which reads no heading at all | `movback()` uses `(R_TANKDIR + DIR_BACK) & DIR_MASK`, i.e. +4 mod 8 (movshld.c:214; `DIR_BACK 4`, `DIR_MASK 7`, commons.h:62-64) |
| 3.6 | The destination is `position + heading_delta * distance`, clamped to 0..63 | DIFFERS (absent) | — | movshld.c:103-115, with `simdrow[] = {-1,-1,0,1,1,1,0,-1}` and `simdcol[] = {0,1,1,1,0,-1,-1,-1}` (operand.c:250-251), clamped to `MAPLAST` = 63 (commons.h:80-81) |
| 3.7 | A move draws 2 units of the fuel clock | AGREES | `drawfuel(t,2)` sim.c:1233 | two `usefuel()` calls, tnkmove.c:131-132 |
| 3.8 | What blocks a move: treads at 100 or no drive part abandon it; another tank on the square costs the mover 3/2/1 and the occupant 7/4/2 and abandons it; water costs a non-amphibious hull 2 armour / 25 internals / 4 treads; trees (class 4) and houses (class 5) cost 5/2/3 and 3/2/2 and are crushed only when `rand(4)` rolls 0 (1 time in 4), otherwise the tank stops; a wall (class 6) costs 9/7/6/3/3 and stops it | DIFFERS (absent) | sim.c has no terrain interaction in `f_Move` at all; `t->obstruction` is only ever *cleared* (sim.c:1244) and never set | tnkmove.c:124-198 |
| 3.9 | A tank still between squares does not fetch an opcode | DIFFERS (absent) | `dosim()` sim.c:1439-1470 has no such gate | simexec.c:145-146: the opcode fetch runs only when `R_TANKY == R_TANKDESTY && R_TANKX == R_TANKDESTX` |
| 3.10 | `IF MOVEMENT IS OBSTRUCTED` | DIFFERS | sim.c:994-997 tests `t->obstruction > 0`, which is never non-zero — the test is always false and its negation always true | `obstrct()` ifobstr.c:143-146 tests `R_OBSTACLEDIST == 1`; `notobst()` simthen.c:406-409 tests `!= 1`. The obstruction register is filled by `DETECT OBSTRUCTION`, doscan.c:159-167 |
| 3.11 | Turning the hull: LEFT is `dir - n`, RIGHT is `dir + n`, TURN TO is `n`, all mod 8, all 16 cycles | AGREES for `n` 0..8 | `f_Turn` sim.c:1369-1400: `(dir+8-n)%8`, `(dir+n)%8`, `n%8`, `next(16,...)` | `turnlft`/`turnrgt`/`turndir` turntnk.c call `opturn()`, oprot.c:139-151: `dir &= DIR_MASK`, `tr_wait = CY_ROTATE` (16, tnkrec.h:175). For `n > 8` sim's `(dir+8-n)%8` goes negative (C89 `%` on a negative left operand) where the original's `& 7` does not |
| 3.12 | Turning requires fuel *and* working treads *and* a drive part, and the 16 cycles are charged whether or not the turn happens | DIFFERS | sim.c:1373 checks fuel only; the 16 cycles are charged only on success (sim.c:1397 is inside the `if`) | `opturn()` oprot.c:142-150: `tr_wait = CY_ROTATE` first, *then* `if (R_TREADDAMAGE < DMG_MAX && tr_part[PART_DRIVE] && R_FUELLEVEL)` |

---

## 4. Firing

| # | Claim | Verdict | sim.c | recon |
|---|---|---|---|---|
| 4.1 | Firing costs `40 + 10*Weapon_Speed[w]` cycles: 30 for weapons 1-3 and 8, 50 for 4-5, 40 for 6-7 | **DIFFERS** | `fire_cycles()` sim.c:717-720; `Weapon_Speed[] = {0,-1,-1,-1,1,1,0,0,-1}` sim.c:118 | dofire.c:90-109: Piercing/Explosive/HEAT/**Nuke** → `CY_SHELL` = **50**; Laser/Turbo Laser → `CY_BEAM` = **30**; Gauss/Plasma → `CY_GAUSS` = 40 (tnkrec.h:177-179). **Truth: the shell and beam costs are the other way round — shells 50, lasers 30 — and the Nuke is a 50-cycle shell, not a 30-cycle one.** Only Gauss and Plasma (40) agree |
| 4.2 | A shot draws 2 units of the fuel clock | AGREES | `drawfuel(t,2)` sim.c:872 | two `usefuel()` calls, dofire.c:82-83 |
| 4.3 | A raised shield prevents firing | DIFFERS | `can_fire()` sim.c:699-705 states the rule correctly (`shield_up \|\| WeapDamage == 100`) but **has no caller anywhere in the file**; `f_Fire` (sim.c:869-894) never checks | dofire.c:84-88 refuses when `R_WEAPDAMAGE >= DMG_MAX`, `!tr_part[PART_WEAPON]`, `!R_FUELLEVEL` or `R_SHIELDUP` |
| 4.4 | Weapon range is 4 squares | AGREES | `calc_dist(...) <= 4` at sim.c:1040-1041, 1046-1047, 1057-1058 | enforced by the 4-step walk in dofire.c:113-119 ("a FIRE at a square ten away lands four squares along the line"); tested against 4 in ifrange.c:168, ifobj.c:160/175, shlddwn.c:151, simthen.c:281/298 |
| 4.5 | The weapon damage matrix (`Weapon_Damage[weapon][row]`, 8 weapons × 5 rows: 10/8/4/4/4, 15/10/10/10/10, 18/23/15/15/15, 23/28/18/10/10, 28/40/35/15/15, 15/56/15/15/61, 40/23/45/61/61, 61/61/45/45/45) | AGREES (all 40 values) | sim.c:120-122, with the comment `/* (IATWS) */` | `hitdmg[5][8]` operand.c:279-285 — the same matrix transposed; row order Internals/Armour/Treads/Weapon/Scanner |
| 4.6 | Damage lands on Internals, Armour, Treads, Weapon, Scanner in that order | AGREES | the `dvar` switch, sim.c:744-751 | `hitreg[] = {R_INTDAMAGE, R_ARMORDAMAGE, R_TREADDAMAGE, R_WEAPDAMAGE, R_SCANDAMAGE}`, operand.c:247-249; used hittnk(), usefuel.c:119-124 |
| 4.7 | A raised target's shield divides damage by `Weapon_Shield_Response[w]` = 8/8/8/4/4/2/2/2 for weapons 1..8 | AGREES | sim.c:124, applied sim.c:738-742 | `shldsft[] = {3,3,3,2,2,1,1,1}`, a right shift, operand.c:252; applied `dmg >>= shldsft[wpn]`, usefuel.c:121-122. `>>3 == /8`, `>>2 == /4`, `>>1 == /2` — identical |
| 4.8 | A shot's path stops at the first tank or at terrain of class 3 or more, four squares maximum, and resolves on whatever it stopped at | DIFFERS (absent) | nothing in `f_Fire` touches the field | dofire.c:110-124, using `stpline()` (cansee.c:114-158), then `hittnk()` or `hitfld()` (usefuel.c:104-154) |
| 4.9 | `damage()` applies a hit | DIFFERS | sim.c:722-762 — **dead code, no caller**; and `d = Max((rand()%d)+1, 100 - t2->mem[dvar])` (sim.c:752) takes a **maximum** where the original takes a minimum, so with the register at 0 it always yields 100 and `t2->mem[SV_IntDamage]` reaches 100 on the first hit: every hit would be instantly fatal | `tnkhurt()` usefuel.c:90-102: `amt >>= clsred[...]; amt = rand(amt) + 1; amt = min(DMG_MAX, amt + INVGet(tank, reg));` — a **minimum**, and the random roll is *added* to the register, not compared against the headroom |
| 4.10 | `WallBang_Damage[] = {7,9,6,3,3}` is the damage a wall deals, in I/A/T/W/S order | AGREES | sim.c:128 | tnkmove.c:191-195, `TT_WALL`: armour 9, internals 7, treads 6, scanner 3, weapon 3 — the same five numbers. (In sim it is reachable only through the dead `damage(NULL, t)` path; in the original it is a *movement* effect, not a weapon effect) |
| 4.11 | `FIRE AT TANK DIRECTION` / `AT SCANNER DIRECTION` aim 4 squares along that heading | DIFFERS (absent) | `f_Fire` cases 0x5A/0x5B, sim.c:881-884, only set the instruction length | `firetdr()` fireops.c:324-328 and `firscn()` fireops.c:307-311: `simdrow[dir]*4 + R_TANKY`, `simdcol[dir]*4 + R_TANKX` |
| 4.12 | `FIRE AT <x> <y>` reads X first, then Y | AGREES | `f_Fire` case 0x35 takes 2 operands (`l=3`), sim.c:879-880; the sibling `f_Get`/`f_Rotate`/`f_Turn` all read X then Y (sim.c:902-903, 1322-1323, 1377) | `firexy()` fireops.c:333-339: `x = opval(); dofire(opval(), x);` — first operand is the column |

---

## 5. Scanning

Scanning is the largest hole. `f_Scan` (sim.c:1341-1347) and `f_Detect`
(sim.c:863-867) both call `fail()`, which prints "Unimplemented Instruction"
and `exit(1)` (sim.c:669-678). `scanner()` (sim.c:764-766) is an **empty
function with no caller**. So no scan ever fills a result register, and the six
"was found" and four "within/beyond range" statements can never see anything.

| # | Claim | Verdict | sim.c | recon |
|---|---|---|---|---|
| 5.1 | Scanner range by class: 20 Hm for classes 1-3, 35 for 4-6, 50 for 7-10 | AGREES | `Scanner_Range[] = {0,20,20,20,35,35,35,50,50,50,50}` sim.c:137 | `R_SCANRANGE = n < 4 ? 20 : n < 7 ? 35 : 50`, batlset.c:99 |
| 5.2 | Scanner angle by class: 30/45/60 repeating, 90 for class 10 | AGREES | `Scanner_Angle[] = {0,30,45,60,30,45,60,30,45,60,90}` sim.c:138 | `R_SCANANGLE = (n == 10) ? 4 : (n-1)%3+1`, batlset.c:94-98 — the same cycle, stored as a code 1..4 instead of degrees; the ray tables in `scantbl.dat` are indexed by that code (doscan.c:105) |
| 5.3 | `SCAN FOR` costs 8 cycles and `DETECT OBSTRUCTION` costs 4 | DIFFERS | `f_Scan` charges 16 (sim.c:1345); `f_Detect` charges nothing (sim.c:863-867) | `CY_SCAN 8`, `CY_DETECT 4`, tnkrec.h:170-171; charged doscan.c:68-73 |
| 5.4 | `LOCK SCANNER` and `UNLOCK SCANNER` each cost 5 cycles | AGREES | `f_Lock` sim.c:1208-1213, `f_Unlock` sim.c:1402-1407, both `next(5,1,t)` | `CY_LOCK 5` tnkrec.h:172; `lokscan()` lokscan.c:128, `unlscn()` trnface.c:110-116 |
| 5.5 | `JAM` costs 8 cycles | AGREES | `f_Jam` sim.c:1197 | `CY_JAM 8` tnkrec.h:173; `jamscan()` jamscan.c:82 |
| 5.6 | `LAUNCH REMOTE SCANNER` costs 15 cycles | AGREES (constant only) | `f_Launch` sim.c:1204 `next(15,1,0)` — but `fail()` runs first, and the `0` third argument makes `next()` return immediately (sim.c:682-683) | `CY_REMOTE 15` tnkrec.h:174; `launscn()` launscn.c:100-140 |
| 5.7 | `LOCK` requires the Scanner Lock item, a scanner under 100% damage and a weapon under 100% damage, and only after a `SCAN FOR OBJECT` or `SCAN FOR ENEMY` | DIFFERS | `f_Lock` sim.c:1210 sets `t->locked = TRUE` unconditionally | `lokscan()` lokscan.c:98-130: `tr_spcl[SI_LOCK] && R_SCANDAMAGE != DMG_MAX && R_WEAPDAMAGE != DMG_MAX`, then a switch on `R_SCANMODE` that returns unless it is `SK_OBJECT` or `SK_ENEMY` and the matching type register is non-zero |
| 5.8 | `JAM` clears the locks that name this tank | DIFFERS (approximation) | `f_Jam` sim.c:1189-1199 clears any tank whose `lastscannedx/y` equals this tank's square; no Jammer item test, no fuel, and it does not clear its own lock | `jamscan()` jamscan.c:72-84: requires `tr_spcl[SI_JAMMER]`, burns fuel, clears every tank whose `(R_SCANLOCK & FT_WHO) == simcur` — by tank *number*, not by square — and clears its own `R_SCANLOCK` |
| 5.9 | `IF TANK IS (NOT) BEING SCANNED` | DIFFERS | sim.c:984-992 scans the roster for an active tank with `locked` set whose `lastscanned` square is ours; both polarities derive from the same test | `scanned()` ifscan.c:131-146 and `notscan()` simthen.c:426-444: **the Listener item (`tr_spcl[SI_LISTENER]`) is required**, and without it `IF IS BEING SCANNED` and `IF IS NOT BEING SCANNED` are *both* false. The match is on `(INVGet(i, R_SCANLOCK) & FT_WHO) == simcur` |
| 5.10 | `IF SCANNER IS LOCKED / UNLOCKED` | DIFFERS | sim.c:979-982 tests the `t->locked` flag only | `scnlckd()` ifobstr.c:161-166: `R_SCANDAMAGE < DMG_MAX && tr_part[PART_SCANNER] && R_SCANLOCK`; `scnunlk()` ifscan.c:162-167 is the complement — a dead or absent scanner reads as *unlocked* |
| 5.11 | A raised shield halves the scan's reach and a diagonal heading doubles it | DIFFERS (absent) | — | doscan.c:98-101: `if (R_SHIELDUP) n >>= 1; if (dir & DIR_DIAG) n <<= 1;` |
| 5.12 | `SCAN FOR ENEMY` and `SCAN FOR ENEMY HQ` require line of sight; `SCAN FOR OBJECT` does not | DIFFERS (absent) | — | doscan.c:131-133 (`what != SK_ENEMY \|\| cansee(...)`) and doscan.c:153; `cansee()` cansee.c:160-182 stops at a tank or at terrain class ≥ `TT_TREES` |
| 5.13 | A scan clears its four answer registers first (type, distance, row, column at `lastreg`..`lastreg-3`), and an HQ scan keeps the type register | DIFFERS (absent) | — | doscan.c:74-78; `scnobj`→`R_OBJTYPE`, `scnenm`→`R_ENEMYTYPE`, `scnehq`→`R_RANDOMNUM` (scnfor.c:100-113), `detobs`/`detscn`/`dettnk`→`R_OBSTACLETYPE` (fireops.c:259-278) |
| 5.14 | A held lock is re-tracked every pass: the target's square is re-read, line of sight re-checked (the lock drops if it is lost), and the scanner heading swung to follow | DIFFERS (absent) | — | `scnlock()` scnlock.c:126-173, called from simexec.c:162-165; distances recomputed by `tnkdist()` (tnkdist.c:41-55) over `distreg[]` (operand.c:128-131) |
| 5.15 | `ROTATE SCANNER TO <n>` masks the heading to 0..7 | DIFFERS | `f_Rotate` case 0x17, sim.c:1314, stores `val(...)` with **no mask** — unlike `f_Turn`'s `%8` at sim.c:1382 | `oprot()` oprot.c:146: `dir &= DIR_MASK` |
| 5.16 | Rotating the scanner is gated by the **weapon**, not the scanner | DIFFERS | `f_Rotate` sim.c:1304 tests fuel only | `oprot()` oprot.c:121-131: `R_WEAPDAMAGE < DMG_MAX && tr_part[PART_WEAPON] && R_FUELLEVEL`. **Truth: a wrecked weapon freezes the scanner, because both ride the turret** — a rule sim.c does not model |

---

## 6. Damage and death

| # | Claim | Verdict | sim.c | recon |
|---|---|---|---|---|
| 6.1 | There are five damage registers, each running 0..100, and 100 means that system is destroyed | AGREES | sim.c:744-751; tests against 100 at sim.c:956, 961, 966, 701, 755 | `DMG_MAX 100`, tnkrec.h:139; `hitreg[]` operand.c:247-249 |
| 6.2 | Hull class reduces incoming damage by a right shift: classes 4, 6, 8 shift 2; classes 7, 9, 10 shift 1; classes 1, 2, 3, 5 shift 0 | AGREES | `Hull_Armor[] = {0,-1,-1,-1,0,-1,0,1,0,1,1}` sim.c:83 with the fall-through switch sim.c:733-737 (`Hull_Armor == 1` → /2, `== 0` → /4, `== -1` → none), and the comment "Yes, Strong is half as good as Average!" | `clsred[] = {0,0,0,2,0,2,1,2,1,1}` operand.c:122-124, applied `amt >>= clsred[tr_part[PART_CLASS] - 1]`, usefuel.c:95. Checked hull by hull: identical for all ten |
| 6.3 | The damage actually applied is a random roll in 1..amount | AGREES (in shape) | `(rand()%d)+1` sim.c:752 | `rand(amt) + 1`, usefuel.c:96, with `rand(n)` = 0..n-1 (rand.c:114-125) |
| 6.4 | A hit is added to the register and capped at 100 | **DIFFERS** | `d = Max((rand()%d)+1, 100 - t2->mem[dvar]); t2->mem[dvar] += d;` sim.c:752-753 — `Max` where the truth has `min`, and the second argument is headroom rather than a total | `amt = min(DMG_MAX, amt + INVGet(tank, reg)); INVSet(tank, reg, amt);` usefuel.c:97-98. **Truth: `min(100, roll + current)`.** sim's form drives the register straight to 100 on the first hit |
| 6.5 | A tank dies when internals reach 100 | PARTIAL / DIFFERS | sim.c:755-759 tests `SV_IntDamage == 100` only | `tnkhurt()` usefuel.c:99-101 sets `R_ISDEAD` when the register reaching 100 is `R_INTDAMAGE` **or `R_ARMORDAMAGE`**; tnkrec.h:135-139 states both. **Truth: armour at 100 kills too** |
| 6.6 | Death is immediate | DIFFERS | `lose()` sim.c:586-597 marks the tank inactive and writes the map square on the spot | Two phases: `R_ISDEAD = DEAD_HIT` (tnkrec.h:147-149) at the moment of the hit, then `simkill()` (simkill.c:91-105) at the end of the pass sets `DEAD_GONE`, explodes the tank and does the bookkeeping. `simexec()` calls it once per acting pass (simexec.c:175-176) |
| 6.7 | A destroyed tank leaves terrain code 0x51 on its square | AGREES | `DESTROYEDTANK 0x51` defs.h:52, written sim.c:594 | `TR_BLAST 81` = 0x51, tile.h:90; `explode()` explode.c:64-92 writes it unless the square is water |
| 6.8 | `SELF DESTRUCT` kills the tank | AGREES | `f_SelfDestruct` sim.c:1349-1353 | `selfdst()` scnfor.c:115-119: `if (!R_ISDEAD) R_ISDEAD = DEAD_HIT;` |
| 6.9 | Running out of fuel removes the tank from the battle | DIFFERS | `drawfuel()` sim.c:605-609 calls `lose()` — the tank is marked `inactive` and stops executing | `usefuel()` usefuel.c:78-85 drops the shield, decrements `tmlive[]`, appends to `killist[]` and decrements `numlive` — but **does not set `R_ISDEAD`**, so the tank keeps being dispatched by `simexec()`; only its move/lock step is gated off (`if (curtnk->tr_reg[R_FUELLEVEL])`, simexec.c:161) |
| 6.10 | A repair takes 5..35 off the damage register and costs 60 cycles | AGREES (range and cost) | `(rand()%31)+5` → 5..35, sim.c:1278; `next(60,1,t)` sim.c:1280 | `max(0, n - rand(16) - rand(16) - KIT_BASE)` with `KIT_ROLL 16`, `KIT_BASE 5` → subtracts 5..35; `CY_REPAIR 60`. repair.c:97-113, tnkrec.h:182. (The *distribution* differs: uniform in sim, triangular in the original) |
| 6.11 | A repair consumes one kit and needs one to be available, and burns 2 fuel | DIFFERS | `f_Repair` sim.c:1264-1288 never reads or writes `SV_KitsLeft` and burns no fuel; also `Max((rand()%31)+5, t->mem[dvar])` subtracted from the register underflows the byte whenever the roll exceeds the current damage | repair.c:105-112: `if (n = R_KITSLEFT) { R_KITSLEFT = n - 1; if (n = tr_reg[reg]) { ...; usefuel(); usefuel(); } }` |
| 6.12 | The five `REPAIR` opcodes map 81→Internal, 82→Armor, 83→Treads, 84→Scanner, 85→Weapon | AGREES | sim.c:1269-1273 | repops.c:121-159 (`repintl`, `reparmr`, `reptred`, `repscan`, `repweap`) against operand.c:215-219 |
| 6.13 | Finishing places are handed out in reverse order of death | AGREES (in spirit) | `t->place = place--` sim.c:596 with `place = number_of_tanks` sim.c:1529 | `killist[simcpu.numtank - simstat.numlive] = simcur`, usefuel.c:82 and simkill.c:100 — the dead in order of death |

---

## 7. The execution model

| # | Claim | Verdict | sim.c | recon |
|---|---|---|---|---|
| 7.1 | Each pass walks the roster in index order, 0..n-1 | AGREES | `for (i=0; i<number_of_tanks; i++)` sim.c:1439 | `for (simcur = 0; simcur < simcpu.numtank; simcur++)` simexec.c:135 |
| 7.2 | A tank with cycles owed has the counter decremented by 1 and does nothing else; a tank at 0 executes exactly one opcode | AGREES | sim.c:1441-1449 vs 1450-1464 | simexec.c:141-142 vs 143-158. `tr_wait` is the byte at offset 68, tnkrec.h:220-222 |
| 7.3 | An opcode's cost is loaded into the counter as a whole, so an opcode costing *N* is followed by *N* idle passes | AGREES | `next(waittime, instrlen, t)` sim.c:680-687 | each handler writes `curtnk->tr_wait = CY_*` (e.g. movshld.c:103, dofire.c:95, oprot.c:142) |
| 7.4 | A tank with its shield up burns a unit of fuel on every pass on which it acts, and not while it is counting down | AGREES | sim.c:1461-1462 (and again in the accelerator pass, sim.c:1487-1488) | simexec.c:159-160, inside the acting `else` arm |
| 7.5 | Assignments, comparisons, branches, `GET RANDOM`, `GET DISTANCE` and the IF statements cost 0 cycles | AGREES | `next(0, l, t)` at sim.c:822, 905, 921, 935, 942, 1176/1181/1185 | none of asgops.c:78-107, ifrange.c:182-190, ifops.c:125-148, branch.c:81-113, repops.c:161-167, fireops.c:344-367 touches `tr_wait` |
| 7.6 | The Accelerator roughly doubles a tank's speed | DIFFERS (different mechanism) | sim.c:1467-1469 subtracts 5 from `waitcnt` after every opcode, **and** sim.c:1471-1496 gives the tank a whole second opcode in the same cycle whenever `waitcnt` is 0 | simexec.c:137-139: every *other* pass (`simstat.simflip`) skips every tank except one that carries `tr_spcl[SI_ACCEL]` **and** owes no more than `CY_FASTPASS` = 10 cycles (tnkrec.h:183). The flag flips at simexec.c:177. So the accelerator buys a second *pass*, capped at a 10-cycle debt — it does not shorten long opcodes, where sim's `-5` does |
| 7.7 | The fuel clock burns one unit of fuel every 53 `drawfuel` ticks | PARTIAL | sim.c:604, 617-618 — a fixed 53 for every tank | `usefuel()` takes `CLK_STEP` = 3 off `tkclock[simcur]` and refills from `cpuspd[tr_part[PART_DRIVE]]` when it goes non-positive (usefuel.c:67-87); `cpuspd[] = {0,159,116,95,116,159,95,116,159,116,159}` (operand.c:244-246). So the real period is `ceil(cpuspd/3)` = **53** for drives 1, 5, 8, 10 (cpuspd 159), **39** for drives 2, 4, 7, 9 (116) and **32** for drives 3, 6 (95). **Truth: the burn rate depends on the drive; sim's 53 is right for four of the ten drives** |
| 7.8 | The Energy Miser halves the fuel burn rate | AGREES | sim.c:611-615 fires only when `fuelcounter % 53 == 0 && (fuelcounter - 53) % 106 == 0`, i.e. every 106 ticks | `if (tr_spcl[SI_MISER]) tkclock[simcur] <<= 1`, usefuel.c:76-77 |
| 7.9 | The starting fuel register is the fuel class × 10 | AGREES | `Fuel_Amount[fuelclass]/10` = `fuelclass*100/10`, sim.c:557 with sim.c:95 | `R_FUELLEVEL = tr_part[PART_FUEL] * 10`, batlset.c:100 |
| 7.10 | Four repair kits and four remote scanners at the start, when the item is fitted | AGREES | sim.c:573-576 | batlset.c:105-108 |
| 7.11 | `DO`/`GOSUB` pushes a return address and `RESUME` pops it | AGREES (in shape) | `f_Gosub` sim.c:931-937 pushes `PC+3`; `f_Return` sim.c:1290-1298 pops | `opcall()` branch.c:81-90 pushes `simpc` (already past the 2-byte label); `opret()` repops.c:161-167 pops |
| 7.12 | The return stack is 256 deep | DIFFERS | `TankStackSize 256`, defs.h:65, `word System_Stack[256]`, defs.h:108 | `LONG tr_seg[8]` with `BYTE tr_depth`, tnkrec.h:219, 223. **Truth: 8 deep, and on overflow the oldest entry is dropped by a `memmove` rather than the call being refused** — branch.c:84-88 |
| 7.13 | The battle runs until one tank is left | UNVERIFIABLE | `while (actives > 1)` sim.c:1428 | `simexec()` has no end condition of its own — it returns as soon as any tank acts (simexec.c:133, 175). The termination test lives in the battle driver at 0x04a62, outside the reconstructed modules; the only related number visible here is the stall counter `simstat.stalltm`, bumped once per pass (simexec.c:134) and tested against 5120 by the driver (simexec.c:9-11). sim.c has no stall limit |
| 7.14 | Up to 8 tanks in a battle | DIFFERS | `Tank tanklist[8]`, sim.c:162 | `NTANK 15`, commons.h:33; the roster arrays in `struct simcpu` are all `[NTANK]`, commons.h:152-157 |
| 7.15 | An unknown opcode is a fatal error | DIFFERS | sim.c:1463 indexes `functab[]` with the byte and no bound check at all — an opcode ≥ 108 jumps through garbage | simexec.c:151-155: `if (op < 0 \|\| op >= NOPCODE) Error("Opcode %d tnk %d off 0x%x", ...)` and nothing is executed; the tank carries on at the next byte |
| 7.16 | `BREAK` | DIFFERS | `f_Break` sim.c:833-849 prints a banner and then **recursively dispatches the next instruction in the same cycle**, charging shield fuel a second time | `opbreak()` fireops.c:225-232 only drops the running battle into single-step mode, and only for the tank the display is following and only in test mode |

---

## 8. The RNG

| # | Claim | Verdict | sim.c | recon |
|---|---|---|---|---|
| 8.1 | The generator is the host C library's, seeded from the clock | DIFFERS | `Init_Rand()` sim.c:169-172: `srand(time(NULL))`; `rand()` used at sim.c:579-580, 752, 920, 1278 | `rand(n)` rand.c:114-125 is a 30-bit LCG of the original's own: `rseed = rseed * 27941 + 1; return (rseed & 0x3fffffff) / ((0x3fffffff + n) / n);` seeded once by `rndinit()` from the Atari XBIOS `Random()` (rand.c:105-108). **Truth: no battle in sim.c can reproduce an original battle's rolls** |
| 8.2 | `rand(n)` yields 0..n-1 | AGREES (range) | `rand()%n` throughout | rand.c:119-124, `n <= 1` returns 0 |
| 8.3 | `GET RANDOM` yields 0..100 | DIFFERS | `t->mem[SV_RandomNum] = rand()%(100+1)` sim.c:912, 920 | `getrand()` fireops.c:356-359: `R_RANDOMNUM = rand(99) + 1` → **1..99**. sim can produce 0 and 100; the original cannot |
| 8.4 | `GET RANDOM TO <n>` yields 0..n | DIFFERS | `randmax = val(...)`, then `rand()%(randmax+1)` sim.c:917-920 | `getrndt()` fireops.c:364-367: `R_RANDOMNUM = rand(opval()) + 1` → **1..n** (and 1 when `n <= 1`, since `rand(n<=1)` is 0) |
| 8.5 | A damage roll is `rand(amt)+1` | AGREES (shape) / unsafe | sim.c:752 `(rand()%d)+1` — but `d` can be 0 after the armour shift, and `% 0` is undefined (dead code, so never reached) | usefuel.c:96 `rand(amt) + 1`, and `rand(0)` is defined to return 0 (rand.c:119-120), so the result is 1 |
| 8.6 | A crushable obstacle is driven through one time in four | DIFFERS (absent) | sim.c has no terrain roll | `if (rand(4)) { clrdest(); return (0); }` for `TT_TREES` and `TT_HOUSE`, tnkmove.c:165-168, 176-179 |
| 8.7 | Random start placement avoids the outer wall ring | DIFFERS | `rand()%64` for both axes, sim.c:579-580 — rows and columns 0 and 63 are allowed, and are only rejected because the ring's terrain happens to be class 6 (`Object_Types[...] >= 6`, sim.c:581-582). Water, trees and houses are all accepted | `fldrnd()` fldrnd.c:54-58: `rand(62) + 1` for both axes — 1..62, never the ring — with up to 500 tries against `fldok()` (fldok.c:64-87, which also rejects squares already holding a tank, the two team start squares and the `noenter`/`nostart` terrain lists) and a full sweep as a fallback |

---

## Appendix: static data `sim.c` gets exactly right

Beyond the tables already credited above, every part table in `sim.c:76-149`
matches `parts[]` in `recon/omega/dsgscr.c:84-115` entry for entry — the ten
hull names and costs (200…2000), the seven fuel sizes and costs, the ten drive
names and costs, the eight weapon names and costs, the ten scanner descriptions
and costs, and the nine special-item costs (250, 325, 375, 450, 500, 750, 800,
1450, 1975). The special-item bit order in `defs.h:68-76`
(EnergyMiser, CommLink, RepairKit, ScannerLock, Listener, Jammer, Launcher,
Shield, Accelerator) matches `SI_MISER`..`SI_ACCEL` in `tnkrec.h:154-162`, and
the `.TN` header byte offsets it reads them from (`tnkbuf[2..6]` for the five
chassis choices and `tnkbuf[7..15]` for the nine items, sim.c:432-480) match
`tr_part`/`tr_spcl` in `tnkrec.h:213-216`.

## Appendix: what `sim.c` models that the reconstruction does not

Nothing of substance. `sim.c` is a strict subset: every rule it implements, the
reconstruction implements too, and usually more completely. Two small things are
worth recording as *independent corroboration* rather than new knowledge:

* `sim.c`'s comment on the armour table — "Yes, Strong is half as good as
  Average!" (sim.c:735-736) — is an independent 1990s observation of the same
  non-monotonic `clsred[]` ordering the reconstruction recovered from
  `0x32d0a`.
* `WallBang_Damage[]` and the five-row `(IATWS)` ordering were evidently derived
  from play or from the binary long before this project reconstructed
  `usefuel.c` and `tnkmove.c`, and they are exactly right.

The reverse list is long: the destination/stepping move model, terrain damage
and crushing, the shot walk, the ray-table scanner with `scantbl.dat`, lock
tracking and line of sight, the Listener/Jammer/Launcher/Scanner-Lock item
gates, the Comm-Link and ally registers, the HQ rules, the per-drive fuel clock,
the 8-deep return stack, the always-write-a-user-variable assignment rule, and
the three statements that are simply broken in the shipped game
(`IF FUEL IS REMAINING`, `IF FUEL IS EMPTY`, `IF WEAPON IS (NOT) FUNCTIONAL`)
are all known only from the reconstruction.
