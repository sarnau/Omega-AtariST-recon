# Audit: `distnk` and the community CCL tables against the OMEGA reconstruction

**Subject** — the 1990s community tooling in `Additional Files/OMEGA Misc Tools/`:
`distnk/distnk.c`, `distnk/omega.p`, `distnk/omega.v`, `distnk/distnk`,
`misctools/omega.v`, `misctools/varenum.c`, `Other Files/OMEGA-CMDS.TXT`,
and the second table set inside `Other Files/text.zip`
(`omega.kw`, `if.kw`, `if.lst`, `omega.cmd`, `omega.par`, `omega.lng`,
`cycle.txt`, `vars.txt`, `fnames.txt`, `beeper.hsm`).

**Truth** — `recon/omega/*.c` and `*.h` (the reconstruction that rebuilds
OMEGA.PRG byte-for-byte), plus the game's own data files that the
reconstruction reads: `OMEGA/OMEGA.DSK/SYNTAX.DAT` (the parser's syntax trie,
loaded by `recon/omega/prserr.c:150` `rdsyntx`) and `OMEGA/OMEGA.DSK/NEW_SYN.DAT`
(the AI editor's statement table, rendered by `recon/tools/opcodes.py`).
No `.md` in the repo was used as evidence.

---

## 1. Summary

**234 individual claims checked: 192 AGREE, 35 DIFFER, 2 UNVERIFIABLE, 5 recorded
without a verdict.**

That is 126 verdicted claims in tables 1-7 and section 10 (84 AGREES, 33 DIFFERS,
2 part-agree/part-differ, 2 UNVERIFIABLE, 5 notes where the community source
simply has nothing to say), plus the 108 per-opcode rows of appendix A, which
agree 108 of 108. Table 8 adds 14 rows of corpus measurement rather than verdicts.

The headline result is that the community work is far more accurate than a
1990s black-box effort has any right to be, and the two decisive confirmations
come from places the project has never looked:

* **`omega.p` gets all 108 opcodes right.** Every slot 0x00-0x6B is present,
  none is invented, none is missing, and the operand-byte count is correct for
  **108 of 108**. Read as CCL, 18 of its statement texts are *identical* to the
  AI editor's own statement for that slot and the other 90 are each a shorter
  form the real parser accepts **for that same opcode** — so all 108 are right.
* **`text.zip/vars.txt` carries real bytecode** (`34 80 D7  a=AllyCode`) for 51
  system registers. All **51 of 51** confirm `operand byte = 0xB0 + register`,
  i.e. `128 | VAR_SYS` + register number, independently of anything in this repo.
* **`text.zip/cycle.txt` reproduces the damage table exactly.** All **40 of 40**
  entries of `hitdmg[][8]` (`recon/omega/operand.c:279`), in `hitreg[]` order,
  plus the shield divisors from `shldsft[]`, plus the weapon cycle costs
  50/40/30, plus `Repair: rnd(5..35)`.
* **Empirically**, a faithful Python re-implementation of `distnk.c` and a
  decoder built only from `recon/omega` walked all 370 well-formed `.TNK` files
  in `Tanks/tanks.zip` and produced **zero** disagreements over **62,419
  instructions** — same framing, same opcode boundaries, same operand values
  (modulo letter case), same label offsets.

What is wrong is narrower: `OMEGA-CMDS.TXT`'s flat "40 cycles" for FIRE (the
real cost is 50/40/30 by weapon class), its movement model, two of its object-type
rows, seven opcodes it omits; `omega.lng`'s `0x81+ascii` key encoding (off by
one; the author flagged it with a `?`) and its claim that a standalone `DO`
carries bit 15; and a handful of latent bugs in `distnk.c` itself.

**One correction to the brief.** The eight `.SRC` files in `Tanks/tanks.zip`
are **not** author listings — they are `distnk`'s own output. The re-implementation
reproduces six of them byte-for-byte and the other two to within the single
character `distnk.c:313` upper-cases. They are therefore excellent ground truth
for "is this re-implementation faithful to `distnk.c`", and no evidence at all
about what a human wrote. The tie-breaker role the brief assigns them does not
exist; the audit uses `SYNTAX.DAT` and the 379-file corpus instead.

### What `distnk` actually is

`distnk.c` is a two-pass table-driven disassembler. `distnk` (no extension) is
**not** a script: `file` reports *ELF 32-bit LSB executable, Intel 80386, SYSV,
dynamically linked, libc.so.5, GCC 2.7.2.3, not stripped* — a Linux a.out binary
of `distnk.c` itself (its `.strtab` still lists `distnk.c`, `printable`,
`swap16`, `releasept`, `SECONDPASS`). It was not run.
`misctools/omega.v` is **byte-identical** to `distnk/omega.v`
(md5 `0a5d69f929ec9d12ab2ab3f820ae9b51` both).

---

## 2. Claim table 1 — the opcode and statement table (`omega.p`)

Coverage first.

| # | claim | verdict | community evidence | recon evidence |
|---|---|---|---|---|
| 1.1 | `omega.p` defines exactly opcodes 0x00-0x6B (108 slots) | **AGREES** | omega.p:1-108 | `NOPCODE`/`optab[]` has 108 entries, recon/omega/operand.c:133-242; `simexec.c:148` errors on `op >= NOPCODE` |
| 1.2 | No opcode is invented (no slot above 0x6B) | **AGREES** | omega.p:108 is the last line; distnk.c:265-272 fills 0x6C-0xFF with `type = -1` | operand.c:133-242 |
| 1.3 | No opcode is missing | **AGREES** | all 108 present | operand.c:133-242 |
| 1.4 | Operand-byte count per opcode (column 5) | **AGREES, 108/108** | omega.p col 5, distnk.c:236/256 (`pargs` -> `parsetab[].type`) | derived from the parser trie in `SYNTAX.DAT` via `recon/omega/pstep.c:51-91` + `pargs.c:79-102` widths; slot 0 has no parser form and takes no operand (`rotscn.c:129` `opresum`) |
| 1.5 | Statement text parses to the same opcode | **AGREES, 108/108** (18 identical to the editor text, 90 legal shorter forms) | omega.p col 6 | the 254 accepted forms in `SYNTAX.DAT` walked through `pstep.c:51-91`; display text from `NEW_SYN.DAT` x `cmdtab` (`recon/omega/txtres.c:63-107`) |
| 1.6 | Cycle column (col 2) — see table 5 | mixed | omega.p col 2 | `recon/omega/tnkrec.h:170-183` |
| 1.7 | Columns 3 and 4 (`parmfact`, `equipfact`) | **UNVERIFIABLE** — `distnk.c:51-53` documents 0/1 for col 3 and 1=tankclass / 2=drive / 3=weapon for col 4, but the file uses 2 in col 3 for FIRE and never uses 3 in col 4 at all; the program reads them (distnk.c:258-259) and never uses them | omega.p cols 3-4, distnk.c:51-53 | the real modifiers are `mvcost[]` (chassis) and `cpuadj[]` (drive) at recon/omega/operand.c:116-121, and the weapon switch at dofire.c:91-108 |
| 1.8 | For MOVE specifically, col 3 = 1 ("cost x the parameter") and col 4 = 2 ("x drive system") | **AGREES** (the one checkable pair) | omega.p:2-3 | each square costs `CY_MOVE + mvcost[class] + cpuadj[drive]` and a `MOVE n` pays it per square: recon/omega/tnkmove.c:134, movshld.c:97-103 |
| 1.9 | Opcode 0 is named `Resume` | **AGREES** | omega.p:1 | editor statement `RESUME`; handler `opresum` at recon/omega/rotscn.c:129-135 (resumes a DO, else restarts the program) |
| 1.10 | `distnk` prints nothing at all for opcode 0 | **DIFFERS** from the editor, agrees with practice — `distnk.c:433` guards the whole print block with `if (instr != 0)`, so a real `RESUME` disappears from the listing | distnk.c:433 | recon/omega/rotscn.c:129; in the corpus 370 of 372 valid programs end in a zero-pad run and exactly one (`chas1.tnk`) has opcode 0 before its padding |
| 1.11 | Opcode 0x33 (51) is named `Return` | **AGREES** — `RETURN [FROM] DO` is a real accepted form, as is `RESUME` | omega.p:52 | `SYNTAX.DAT` forms for slot 51: `RESUME` and `RETURN [[FROM]] DO`; handler `opret` recon/omega/repops.c:161-167 |
| 1.12 | 0x31 is `Goto`, 0x32 is `Gosub` | **AGREES** — both are accepted synonyms, though the editor shows `BRANCH TO` and `DO` | omega.p:50-51 | `SYNTAX.DAT` slot 49 = `BRANCH TO <lab>` / `GOTO <lab>`; slot 50 = `DO <lab>` / `GOSUB <lab>`; recon/omega/branch.c:95-110 |

The per-opcode detail is in appendix A.

---

## 3. Claim table 2 — operand decoding

The real encoding is `recon/omega/operand.c:290-303` (`opval`), `:321-332`
(`oplab`), `:337-356` (`oprel`) on the run side, and `recon/omega/ptokstr.c:104-134`
(`pemit`), `pargs.c:56-71` (`pkey`), `plabref.c:38-77` on the compile side.
`VAR_SYS` is 48 and `R_USER` is 66 (`recon/omega/tnkrec.h:99,104`).

| # | claim (community) | verdict | community evidence | recon evidence |
|---|---|---|---|---|
| 2.1 | An operand byte with bit 7 clear is a literal | **AGREES** | distnk.c:462-466; omega.lng:4,7 `<num8>=(BYTE)num` | operand.c:294-302 |
| 2.2 | An operand byte with bit 7 set names a variable | **AGREES** | distnk.c:22, 442; omega.lng:8 `<var8>=0x80\|<(BYTE)varnum>` | operand.c:295-301; pemit sets bit 7 for both kinds, ptokstr.c:128,130 |
| 2.3 | Low 7 bits in 49..106 name a *system* register | **DIFFERS by one, harmlessly** — the real boundary is `VAR_SYS` = 48, so 48..106 are system registers (48 is register 0). `distnk` sends 48 down the user-variable path and would print `VAR48` | distnk.c:28-29 (`SYSVARSTART 49`, `SYSVAREND 106`), distnk.c:443-448 | `tnkrec.h:104` `VAR_SYS 48`; operand.c:297-298 `if (v >= VAR_SYS) tr_reg[v - VAR_SYS]`. Register 0 has no name (`varword[0] == 0`, txtres.c:112) so no program can emit byte 0xB0 — the off-by-one is unreachable |
| 2.4 | Upper end is 106 | **AGREES** | distnk.c:29 | 106 = `0xB0 + 58`, and 58 = `R_ALLYHQY`, the last named register; `NSYSVAR` is 59 (`tnkrec.h:91,101`) |
| 2.5 | Low 7 bits below the system range name user variable n | **AGREES** | distnk.c:456 `VAR%d` | operand.c:300 `tr_reg[R_USER + v]`; the parser numbers them 0..31 (`ptokstr.c:122-128`, `NUSERVAR` 32 at tnkrec.h:102) |
| 2.6 | A system register's byte is `0xB0 + register` | **AGREES** | `varenum.c:16,21` emits `#define <name> 0x%02X` starting at **0xB1** for `omega.v` line 1; `vars.txt` shows the bytes directly | `ptokstr.c:130` `code = memchr(varword, NSYSVAR, idx) + (128 \| VAR_SYS)` = register + 176. (`memchr` here is Origin's: `recon/omega/string.h` / `memchr.c`, length before value, returns an **index**.) |
| 2.7 | A label operand is two bytes, high byte first | **AGREES** | distnk.c:489 `ui=(ifbuf[i]<<8)\|ifbuf[i+1]`; omega.lng:3 `<lab16>` | operand.c:325-326 |
| 2.8 | Bit 15 of a label means "call this as a subroutine" | **AGREES** | distnk.c:498-499 prints `GOSUB `; omega.lng:5-6 `<sub16>=0x8000\|labnum`, `<tc16>={<lab16> + GOSUB <sub16>}` | `branch.c:104-110` (`if (ofs & 0x8000) opcall(ofs)`); set by `plabref.c:60-64` when `pifthen` passes flag -1 for `GOSUB`/`DO` after `THEN` (pstep.c:109-113) |
| 2.9 | The label's own value is masked with `0x7FFF` | **DIFFERS** — the real mask is 14 bits: `oplab` range-checks `lab & 0x3fff` and `opcall` uses `ofs & 0x7fff`; bit 14 is the compiler's "forward reference" marker (`plabref.c:61-62` `hi = 0x40`) | distnk.c:492 | operand.c:327, branch.c:90 |
| 2.10 | `distnk` *stores* label targets masked with `0x7FF` (11 bits) while *comparing* them with `0x7FFF` | **DIFFERS** in code but is **unreachable**: `recon/omega/prserr.c:126-129` caps a program at 2048 bytes, so every real offset is < 0x800 and the two masks coincide | distnk.c:492 vs :495 | prserr.c:126; confirmed empirically — 0 of 372 valid corpus files has an offset >= 0x800 (largest label word seen 0x87A4, offset 0x7A4) |
| 2.11 | A key operand is `0x81 + ascii` | **DIFFERS** — it is `0x80 \| ascii`. The author marked this claim with a literal `?` | omega.lng:2 | `plabelb.c:22` `*token = *inputStr \| 0x80`, consumed by `pargs.c:61-63` `pemit(tok & 0xff)` |
| 2.12 | `distnk` decodes a key as `byte - 0x80` | **AGREES** (so `distnk.c` is right where `omega.lng` is wrong) | distnk.c:470-477 | plabelb.c:22, pargs.c:61-63 |
| 2.13 | A key written as a one-character *command word* (`+ - < > =`) also reaches opcode 0x5E | **DIFFERS** — the second arm of `pkey` emits the **raw** ASCII with bit 7 clear (`pargs.c:64-69`), which `distnk` renders as `KEYCODE(2B)` rather than `'+'` | distnk.c:470-477 | pargs.c:64-69. Not exercised: all 23 distinct key bytes in the corpus are letters with bit 7 set |
| 2.14 | Comparison codes are `0 = `, `1 <>`, `2 <`, `3 >`, `4 >=`, `5 <=` | **AGREES** | distnk.c:111 `conds[]`; `omega.lng:1` `<?>={00(=) + 01(<>) + 02(<) + 03(>) + 04(>=) + 05(<=)}` | `operand.c:342-355` `oprel`, and the compile side `ptokstr.c:203-224` `pcond` |
| 2.15 | A code of 6 or more is invalid | **AGREES** | distnk.c:480-486 | `oprel` returns 0 for anything else, operand.c:356 |
| 2.16 | `omega.lng` lets operand 1 of 0x40/0x42/0x43 and operand 2 of 0x36/0x37 be a literal (`<val8>`) | **DIFFERS** — those slots are `SY_VAR` in the trie and `pvar` -> `pchkprm(tok, 0)` refuses a plain number (`pargs.c:46-54`, ptokstr.c:152-156). The byte count is still right | omega.lng:42-44,50 | pargs.c:46-54; confirmed empirically — 0 of 370 corpus files puts a bit-7-clear byte in a `SY_VAR` or `SY_ASSIGN` slot |
| 2.17 | `omega.lng`: standalone `32 <sub16>  DO <sub16>` carries bit 15 | **DIFFERS** — a standalone `DO`/`GOSUB` goes through `parg` case `SY_LABEL` -> `plabref(tok, 0)`, so `hi` is 0 and bit 15 is clear; only a `THEN GOSUB`/`THEN DO` sets it | omega.lng:40 | pargs.c:87-88, plabref.c:65-66, pstep.c:109-113. Confirmed empirically — 0 of 370 corpus files has opcode 0x32 or 0x31 with bit 15 set |
| 2.18 | `omega.lng`: `31 <lab16>  BRANCH TO <lab16>` (bit 15 clear) | **AGREES** | omega.lng:39 | plabref.c:65-66 |
| 2.19 | The number of system registers a program can name | **AGREES in substance** — `omega.v` covers 58 and the truth is 59 (registers 0..58); the 59th is register 0, which `varword` leaves nameless | omega.v (58 lines) | `tnkrec.h:101` `NSYSVAR 59`; txtres.c:112 `varword[0] == 0` |

---

## 4. Claim table 3 — the register table (`omega.v`)

The prior finding was **re-derived from scratch and is correct**, with one
clarification about the indexing.

| # | claim | verdict | community evidence | recon evidence |
|---|---|---|---|---|
| 3.1 | `omega.v` holds 58 entries | **AGREES** | `wc -l distnk/omega.v` = 58 | — |
| 3.2 | Entries are indexed by register number | **AGREES, with the offset stated precisely**: `omega.v` *line L* (1-based) is **system register L**, i.e. operand byte `0xB0 + L`. The C array is `sysvar[]`, indexed `(byte & 0x7F) - 49` = `register - 1`, so register **0 is not covered** | distnk.c:161-171 (load), :447 (lookup); `varenum.c:16` starts the numbering at 0xB1 | `tnkrec.h:33-91` `R_*`; operand.c:297-298 |
| 3.3 | 51 of 58 names match `tnkrec.h`'s `R_*` constants | **AGREES exactly, 51/51** (case-folded; `omega.v` uses mixed case, the game upper case) | omega.v lines 1,4-11,13-19,22-26,28-39,41-58 | `txtres.c:111-128` `varword[]` -> `cmdtab[]` (`txtres.c:63-107`); `tnkrec.h:34-91` |
| 3.4 | The other 7 are placeholders named `SV` + hex(register + 0xB0) | **AGREES, 7/7** — SVB2, SVB3, SVBC, SVC4, SVC5, SVCB, SVD8 | omega.v:2,3,12,20,21,27,40 | the formula is exact because `0xB0 + register` *is* the operand byte (`ptokstr.c:130`); `varenum.c:16` shows the author derived the hex that way |
| 3.5 | The placeholders sit at registers 2, 3, 12, 20, 21, 27, 40 | **AGREES** | omega.v lines 2,3,12,20,21,27,40 | `varword[]` is zero at exactly indices 0, 2, 3, 12, 20, 21, 27, 40 (txtres.c:111-128), matching `tnkrec.h:26-27` |
| 3.6 | What the 7 nameless registers actually are | **the community tool does not know; the reconstruction does** | — | `tnkrec.h:35,36,45,53,54,60,73`: 2 = scanner range, 3 = scanner angle code, 12 = enemy found (tank+128), 20/21 = the square a move is heading for, 27 = the weapon part, 40 = battles survived |
| 3.7 | `misctools/omega.v` is a second copy | **AGREES — byte-identical**, md5 `0a5d69f929ec9d12ab2ab3f820ae9b51` for both | distnk/omega.v, misctools/omega.v | — |
| 3.8 | `distnk` would print byte 0xB0 (register 0) as `VAR48` | **DIFFERS** from the truth (it is a system register), but unreachable: no program can name register 0 | distnk.c:443-456 | txtres.c:112, ptokstr.c:130 |
| 3.9 | `vars.txt` gives the byte for 51 registers as real bytecode | **AGREES, 51/51** | text/vars.txt:1-51 | every byte equals `0xB0 + register` for the register whose `varword` entry is that name: txtres.c:111-128 + ptokstr.c:130 |
| 3.10 | `vars.txt`'s destination operand `80` is user variable 0 | **AGREES** | text/vars.txt:1-51 (`34 80 xx`) | bit 7 set, n = 0 < `VAR_SYS` -> `tr_reg[R_USER + 0]` = `tr_reg[66]`: operand.c:299-300, tnkrec.h:99 |

---

## 5. Claim table 4 — the `.TNK` container

| # | claim | verdict | community evidence | recon evidence |
|---|---|---|---|---|
| 4.1 | The header is 128 bytes | **AGREES** | distnk.c:316 `read(infile, txtbuf, 0x80)` | `recon/omega/prserr.c:169` `BYTE hdr[128]`, `ldtnk.c:133` |
| 4.2 | Bytes 2..6 are the five chassis choices | **AGREES** | distnk.c:318-346 | prserr.c:171 writes `cybpart` to `hdr+2`; ldtnk.c:24-25 reads `hdr[2..6]` into `tr_part` |
| 4.3 | Bytes 7..15 are nine special-item flags | **AGREES** | distnk.c:348-351 | prserr.c:172 writes `cybspcl` to `hdr+7`; `tnkrec.h:154-162` `SI_*` |
| 4.4 | Bytes 16..17 are the total file length, little-endian; code length = that minus 128 | **AGREES** | distnk.c:355-356 | prserr.c:173-175 `hdr[16] = len; hdr[17] = len >> 8` with `len = pcend - pcbase + 128`; read back at ldtnk.c:146 |
| 4.5 | The chassis/fuel/drive/weapon/scanner name lists | **AGREES** — 11 classes, 8 fuel cells, 11 drives, 9 weapons, 11 scanners, 9 specials, all in the right order | distnk.c:112-131 | `tnkrec.h:120-128` `WP_*` matches the weapon order exactly; `tnkrec.h:154-162` `SI_*` matches the special-item order exactly (Energy Miser, Comm-Link, Repair Kit, Scanner Lock, Listener, Jammer, Launcher, Shield, Accelerator) |
| 4.6 | Byte 18 is a checksum and byte 19 a format version | **the community tool does not know this** — `distnk` reads neither | — | prserr.c:176,184 (`hdr[19] = 1`, `hdr[18] = -cksum`); verified at ldtnk.c:147,162-171: version must be 1, and the sum of the header (with `hdr[0]`,`hdr[1]` zeroed) plus the code must be 0 mod 256 |
| 4.7 | Consequence: `distnk` accepts files the game rejects | **DIFFERS** | distnk.c:296-375 | 10 of the 372 valid corpus files fail the `ldtnk.c:163-171` checksum: `arcturus, argotest, banshee, nedia, integra, inqust-2, ogreater, ironman, warlord, werewolf` |
| 4.8 | The `.SYM` sidecar: 1 byte vars, 1 byte labels, `labels+1` big-endian addresses, then 14-byte names | **AGREES** (with the community's own tooling) | distnk.c:282-293 reads `i <= labels` addresses then `vars` then `labels` names | `text/beeper.hsm:2-13` shows `Vars 3`, `Labels 3`, **four** addresses (0000/0006/0016/0024, the last being `.$` = end) then 3 variable names then 3 label names. This is the community assembler's own format, not Origin's; the reconstruction has no `.SYM` reader |

---

## 6. Claim table 5 — cycle costs

The interpreter charges a cost by loading `tr_wait`, then skipping the tank for
that many battle cycles (`recon/omega/simexec.c:136-142`). An opcode that never
touches `tr_wait` leaves it at 0 and so runs one opcode per cycle — which is
what both documents write as "1". The constants are `recon/omega/tnkrec.h:170-183`.

| # | command | OMEGA-CMDS.TXT | omega.p / omega.kw | truth | verdict | recon evidence |
|---|---|---|---|---|---|---|
| 5.1 | MOVE TANK FORWARD / BACKWARD | 40 (lines 7-8) | 40 (omega.p:2-3) | `CY_MOVE` 40 **plus** `mvcost[chassis]` (0/5/10) **plus** `cpuadj[drive]` (+8 .. -20), per square | **AGREES on the base, DIFFERS on the total** (real range 20-58) | tnkrec.h:176, tnkmove.c:134, operand.c:116-121 |
| 5.2 | TURN TANK LEFT/RIGHT/TO/TO x y | 16 (lines 9-12) | 16 | `CY_ROTATE` 16 | **AGREES** | tnkrec.h:175, oprot.c:139-142 |
| 5.3 | TURN TANK TO FACE ENEMY TANK / ENEMY HQ | 16 (lines 13-14) | 16 | 16 | **AGREES** | trnface.c:92-100 -> turntnk.c:133-137 -> oprot.c:142 |
| 5.4 | ALIGN TANK WITH SCANNER | 16 (line 15) | 16 (omega.p:39) | 16 | **AGREES** | fireops.c:198-201 -> oprot.c:142 |
| 5.5 | ALIGN SCANNER WITH TANK | — | 16 (omega.p:81) | 16 | **AGREES** | fireops.c:206-209 -> oprot.c:123 |
| 5.6 | ROTATE SCANNER (all five forms) | 16 (lines 38-42) | 16 | `CY_ROTATE` 16 | **AGREES** | tnkrec.h:175, oprot.c:120-123, rotface.c:90-96 |
| 5.7 | SCAN FOR (tank / object / HQ) | 8 (lines 43-45) | 8 | `CY_SCAN` 8 | **AGREES** | tnkrec.h:171, doscan.c:72 |
| 5.8 | DETECT OBSTRUCTION (all three forms) | 4 (lines 28-30) | 4 | `CY_DETECT` 4 | **AGREES** | tnkrec.h:170, doscan.c:69 |
| 5.9 | DETECT is independent of direction | 4 (lines 28-30) | 4 (omega.p:11,37,38) | `CY_DETECT` 4, charged before any direction is read | **AGREES** | `cycle.txt:15`; recon/omega/doscan.c:66-69, :81-85 |
| 5.10 | LOCK SCANNER | 5 (line 46) | 5 | `CY_LOCK` 5 | **AGREES** | tnkrec.h:172, lokscan.c:128 |
| 5.11 | UNLOCK SCANNER | 5 (line 47) | 5 | `CY_LOCK` 5 | **AGREES** | trnface.c:110-114 |
| 5.12 | JAM | 8 (line 48) | 8 | `CY_JAM` 8 | **AGREES** | tnkrec.h:173, jamscan.c:82 |
| 5.13 | LAUNCH REMOTE SCANNER | 15 (line 49) | 15 | `CY_REMOTE` 15 | **AGREES** | tnkrec.h:174, launscn.c:130 |
| 5.14 | RAISE SHIELD | 10 (line 99) | 10 | `CY_RAISE` 10 | **AGREES** | tnkrec.h:180, movshld.c:233 |
| 5.15 | LOWER SHIELD | 5 (line 100) | 5 | `CY_LOWER` 5 | **AGREES** | tnkrec.h:181, movshld.c:90 |
| 5.16 | REPAIR (all five) | 60 (lines 108-112) | 60 | `CY_REPAIR` 60 | **AGREES** | tnkrec.h:182, repair.c:110 |
| 5.17 | FIRE WEAPON (all seven forms) | **40 for every weapon** (lines 71-77) | 40 (omega.kw:50-56) | 50 shell/nuke, 30 laser, 40 gauss/plasma | **DIFFERS** | tnkrec.h:177-179, dofire.c:91-108 |

The remaining cost claims do not fit that shape; they are listed separately.

| # | claim | verdict | community evidence | recon evidence |
|---|---|---|---|---|
| 5.18 | Weapon speed is 50 / 40 / 30 by class | **AGREES — exact** | `cycle.txt:9-13` "Slow 50 / Avrage 40 / Fast 30" | `CY_SHELL` 50, `CY_GAUSS` 40, `CY_BEAM` 30 at recon/omega/tnkrec.h:177-179, loaded at dofire.c:95,100,105 |
| 5.19 | Every IF, branch, assignment, TRANSMIT, SWITCH, COPY, CLEAR, GET and BEEP costs "1" | **AGREES in substance** — those handlers never touch `tr_wait`, so the tank runs one of them per battle cycle | OMEGA-CMDS:16-27, 50-65, 78-85, 91-92, 113-114, 120-133, 141-151; omega.p col 2 = 1 | no `tr_wait` write anywhere in simthen.c, ifops.c, ifobj.c, ifrange.c, ifscan.c, ifnot.c, ifobstr.c, asgops.c, branch.c or comlink.c; recon/omega/simexec.c:140-142 |
| 5.20 | SELF DESTRUCT costs 1 | **AGREES** | OMEGA-CMDS:93, omega.p:5 | `selfdst` at recon/omega/scnfor.c:115 sets no `tr_wait`; simexec.c:140-142 |
| 5.21 | BREAK costs 0 | **DIFFERS from `omega.p`, which says 1** — and the truth is the same "no `tr_wait` write" as every other 1-cycle opcode, so 1 is the consistent figure | OMEGA-CMDS:135 vs omega.p:108 | `opbreak` (optab slot 107, recon/omega/operand.c:241) sets no `tr_wait`; simexec.c:140-142 |
| 5.22 | INCLUDE costs 0 | **AGREES** — it is a parser directive, not an opcode | OMEGA-CMDS:158 | `pstmt` dispatches `W_INCLUDE` to `pinclud` and emits no p-code: recon/omega/pline.c:57-60 |
| 5.23 | "Each step takes one extra cycle, even in multiple movement" | **AGREES** | cycle.txt:69 | `tr_wait` is reloaded once per square and the tank is skipped while it counts down: recon/omega/tnkmove.c:134, simexec.c:140-142 |
| 5.24 | Movement base `= (9 - drivespeed * 7)`, drive modifier +-3, tank modifier +-5 | **DIFFERS** — the real figure is `40 + mvcost[chassis] + cpuadj[drive]`; `mvcost` is 0/5/10 (not +-5) and `cpuadj` runs +8 to -20 (not +-3) | cycle.txt:65-67 | recon/omega/tnkmove.c:134, operand.c:116-121 |
| 5.25 | Repair takes `rnd(5..35)` off the damage | **AGREES — exact** | cycle.txt:92 | `max(0, n - rand(KIT_ROLL) - rand(KIT_ROLL) - KIT_BASE)` with `KIT_ROLL` 16 and `KIT_BASE` 5, and Origin's `rand(n)` returning 0..n-1, so the reduction is 5..35: recon/omega/repair.c:97-98, 105-112 |

### Damage, from `cycle.txt` — the single strongest corroboration

| # | claim | verdict | community evidence | recon evidence |
|---|---|---|---|---|
| 5.26 | The 5 x 8 damage table for weak armour | **AGREES — all 40 values, in order** | cycle.txt:73-78 | `hitdmg[][8]` at operand.c:279-285 is `{10,15,18,23,28,15,40,61}`, `{8,10,23,28,40,56,23,61}`, `{4,10,15,18,35,15,45,45}`, `{4,10,15,10,15,15,61,45}`, `{4,10,15,10,15,61,61,45}` |
| 5.27 | Its rows are I, A, T, W, S | **AGREES** | cycle.txt:74-78 | `hitreg[]` = `R_INTDAMAGE, R_ARMORDAMAGE, R_TREADDAMAGE, R_WEAPDAMAGE, R_SCANDAMAGE` at operand.c:247-249, looped in that order at usefuel.c:119-123 |
| 5.28 | Its columns are the 8 weapons in design order | **AGREES** | cycle.txt:73 | `wpn = tr_part[PART_WEAPON] - 1` at usefuel.c:118; `WP_PIERCING..WP_NUKE` = 1..8 at tnkrec.h:121-128 |
| 5.29 | A raised shield divides damage by 8 (piercing/expl/HEAT), 4 (lasers), 2 (gauss/plasma/nuke) | **AGREES** | cycle.txt:79-80 | `shldsft[] = {3,3,3,2,2,1,1,1}` at operand.c:252, applied as `dmg >>= shldsft[wpn]` at usefuel.c:120-122 |
| 5.30 | Armour grades halve again: `strong = weak/2`, `average = strong/2` | **AGREES on the mechanism** (a 0/1/2 right shift), the grade labels look transposed | cycle.txt:82-83 | `amt >>= clsred[tr_part[PART_CLASS] - 1]` at usefuel.c:95 with `clsred[] = {0,0,0,2,0,2,1,2,1,1}` at operand.c:122-124 |
| 5.31 | Wall-collision damage table (I/A/T/W/S by armour grade) | **UNVERIFIABLE here** — the collision path (`tnkmove.c:138-141`) charges a fixed 3/2/1 to armour/internals/treads through `tnkhurt`, then the same `clsred` shift; the community's 7/9/6/3/3 row does not line up with it and resolving it needs the Amiga build the note cites | cycle.txt:85-89 | tnkmove.c:138-141, usefuel.c:95 |
| 5.32 | The worked cycle traces (BEEP/RAISE/LOWER at t=1,2,3,14,15,21) | **AGREES** — consistent with `RAISE` 10, `LOWER` 5 and one cycle per no-wait opcode | cycle.txt:20-43 | tnkrec.h:180-181, simexec.c:136-142 |

---

## 7. Claim table 6 — `OMEGA-CMDS.TXT` syntax

The truth is the 254 accepted statement forms in `SYNTAX.DAT`, walked through
`recon/omega/pstep.c:51-91`; `SY_OPTIONAL` (0xab) makes the next word optional
on its own, `SY_OPTSKIP` (0xfa) makes a *pair* of words optional together
(`recon/omega/pargs.c:134-145`, `tokens.h:192,206`).

| # | claim | verdict | community evidence | recon evidence |
|---|---|---|---|---|
| 6.1 | `MOVE [TANK] FORWARD X` — TANK optional | **AGREES** | OMEGA-CMDS:7 | SYNTAX.DAT slot 1: `MOVE FORWARD <c64>` / `MOVE TANK FORWARD <c64>` |
| 6.2 | `ALIGN TANK [WITH SCANNER]` — the pair optional together | **AGREES** | OMEGA-CMDS:15 | slot 38 `ALIGN TANK [[WITH]] SCANNER`, pargs.c:139-145 |
| 6.3 | `IF [MOVEMENT IS] OBSTRUCTED THEN` — the pair optional together | **AGREES** | OMEGA-CMDS:18 | slot 39: `IF MOVEMENT IS OBSTRUCTED` / `IF OBSTRUCTED` |
| 6.4 | `IF [LAST] KEY [PRESSED] THEN` — each optional separately | **AGREES** | OMEGA-CMDS:141 | slot 93: all four combinations |
| 6.5 | `IF [ENEMY] TANK [IS] WITHIN [WEAPON] RANGE THEN` | **AGREES** — all three optional separately | OMEGA-CMDS:80 | slot 71: four forms, `[WEAPON]` optional in each |
| 6.6 | `GET DISTANCE [TO] X-COORD Y-COORD` | **AGREES** | OMEGA-CMDS:132 | slot 89 `GET DISTANCE [TO] <c64> <c64>` |
| 6.7 | `TRANSMIT [CODE] X [TO TEAM]` | **AGREES** | OMEGA-CMDS:120 | slot 86 `TRANSMIT [CODE] <varnum> [TO] [TEAM]` (TO and TEAM are separate optionals, so `TRANSMIT 1 TO` parses too) |
| 6.8 | `RAISE [SHIELD]`, `LOWER [SHIELD]` | **AGREES** | OMEGA-CMDS:99-100 | slots 77, 78 |
| 6.9 | `SCAN FOR [ENEMY] TANK`, `SCAN FOR [CLOSEST] OBJECT` | **AGREES** | OMEGA-CMDS:43-44 | slots 58, 20 |
| 6.10 | `FIRE [WEAPON] AT [ENEMY] TANK` etc. | **AGREES** | OMEGA-CMDS:71-77 | slots 30, 3, 92, 53, 90, 91, 99 |
| 6.11 | `LOCK SCANNER` / `UNLOCK SCANNER` with SCANNER **required** | **DIFFERS** — SCANNER is optional; `LOCK` alone is legal | OMEGA-CMDS:46-47 | slots 24, 25 `LOCK [SCANNER]` |
| 6.12 | `JAM [SCANNER SIGNAL]`, `LAUNCH [REMOTE SCANNER]` as single units | **DIFFERS (granularity)** — each word is optional on its own, so `JAM SCANNER` and `LAUNCH REMOTE` also parse | OMEGA-CMDS:48-49 | slots 33 `JAM [SCANNER] [SIGNAL]`, 35 `LAUNCH [REMOTE] [SCANNER]` |
| 6.13 | `IF [SCANNER IS] LOCKED THEN` as a single unit | **DIFFERS (granularity)** — SCANNER and IS are separate optionals, so `IF IS LOCKED THEN` parses | OMEGA-CMDS:60 | slot 26, four forms |
| 6.14 | `TURN [TANK] TO FACE [ENEMY] [TANK]` with the final TANK optional | **DIFFERS** — the final TANK is required | OMEGA-CMDS:13 | slot 12: `TURN TO FACE TANK` is the shortest form; dropping TANK gives slot 11's HQ form or no match |
| 6.15 | After THEN the branch may be `[BRANCH TO : DO] 'LABEL'` | **AGREES as far as it goes, DIFFERS by omission** — `pifthen` also accepts `GOTO <label>` and `GOSUB <label>` | OMEGA-CMDS:16-32 etc. | pstep.c:93-119 |
| 6.16 | Only *some* IFs take the `[BRANCH TO : DO]` prefix (lines 26-27, 54-57, 60-62 show a bare `'LABEL'`) | **DIFFERS** — every IF ends in `SY_THENLAB` and every one accepts all five branch forms | OMEGA-CMDS:26-27,54-55,60-61 | the trie gives `THEN<lab>` for every IF slot; pargs.c:127-133 |
| 6.17 | Seven opcodes are missing from the guide | **DIFFERS (omission)** — absent: 0 (`RESUME` as end-of-program), 64 / 66 / 67 (`IF <var> <rel> <value> THEN` and its `+`/`-` forms), 65 / 68 (`IF ENEMY HQ WAS [NOT] FOUND THEN`), 104 (`GET RANDOM` with no target) | OMEGA-CMDS, whole file | operand.c:134,198,200,201,199,202,238; SYNTAX.DAT slots 64-68, 104 |
| 6.18 | `VARIABLE = x`, `= VARIABLE + X`, `= VARIABLE - X` | **AGREES** | OMEGA-CMDS:164-166 | slots 52, 54, 55: `<asgvar> = <varnum>`, `<asgvar> = <var> + <varnum>`, `<asgvar> = <var> - <varnum>` |
| 6.19 | `RESUME`, `BRANCH TO`, `GOTO`, `DO`, `GOSUB` are all system commands | **AGREES** | OMEGA-CMDS:148-152 | slots 49, 50, 51 and their synonyms |
| 6.20 | `INCLUDE 'CAPSULE FILENAME'` is a real statement | **AGREES** | OMEGA-CMDS:158 | pline.c:57-60, `W_INCLUDE` at tokens.h |
| 6.21 | Object types 02-06 and ">06" | **AGREES, 6 rows of 8** — water 02, destroyed tanks/smashed trees 03, trees 04, houses/HQ 05, buildings/barriers 06, cybertanks >06 | OMEGA-CMDS:174-179 | `TT_WATER` 2, `TT_DEBRIS` 3, `TT_TREES` 4, `TT_HOUSE` 5, `TT_WALL` 6 at `recon/omega/tile.h:99-105`; `OB_TANK` 7 and `FT_TANK` 0x80 at `tnkrec.h:204-206` |
| 6.22 | Object types 00 = "No object" and 01 = "Roads, grass" | **DIFFERS** — 0 is `TT_ROAD` (open road) and 1 is `TT_GROUND` (grass, verges, rubble); the guide merges them into 01 and labels 00 "no object" because the scan registers are zeroed before the sweep, making "nothing found" indistinguishable from "road" | OMEGA-CMDS:172-173 | tile.h:99-100; doscan.c:73-76 clears the registers first |
| 6.23 | "Buildings, Barriers ... (Not destructable)" | **AGREES** | OMEGA-CMDS:178 | `tile.h:96-97`: from `TT_DEBRIS` up a square stops shots, from `TT_TREES` up it blocks sight; `TT_WALL` is walls and large buildings |

---

## 8. Claim table 7 — the second table set in `text.zip`

**These are not an independent check on `omega.p`.** `omega.kw` (57 opcodes) and
`if.kw` (51 opcodes) union to exactly 108 and are **byte-identical to `omega.p`
on all five columns** for every one — `omega.p` is simply the two files
concatenated. `if.lst` is `if.kw` re-sorted (same 51 lines). `omega.par` is
`omega.cmd` re-sorted (same 102 lines). So the genuinely independent sources in
the archive are `omega.cmd`/`omega.par`, `omega.lng`, `cycle.txt`, `vars.txt`,
`fnames.txt` and `beeper.hsm`.

| # | claim | verdict | community evidence | recon evidence |
|---|---|---|---|---|
| 7.1 | `omega.kw` + `if.kw` == `omega.p` | **AGREES** (0 cycle, 0 length, 0 text differences across 108 opcodes) | text/omega.kw, text/if.kw vs distnk/omega.p | — |
| 7.2 | `if.kw` == `if.lst`, `omega.cmd` == `omega.par` (same lines, re-sorted) | **AGREES** | text/if.kw, if.lst, omega.cmd, omega.par | — |
| 7.3 | `omega.cmd` covers 102 opcodes with operand counts | **AGREES, 101/102** | text/omega.cmd | the one error is `67 0 If Ally Tank # Is Inactive Then !` — slot 103 takes **2** operand bytes (`<varnum>` + `THEN<lab>`), as `omega.p:104` correctly says |
| 7.4 | `omega.cmd` omits 6 opcodes `omega.p` has | **DIFFERS (omission)** — 0x35, 0x3F, 0x44, 0x5F, 0x60, 0x68 | text/omega.cmd | operand.c:187,197,202,229,230,238 |
| 7.5 | Where `omega.cmd` and `omega.p` name the same opcode differently, `omega.cmd` is closer to the editor's own text in 4 of 7 cases | **noted** — `31 Branch To` and `32 Do` (vs `Goto`/`Gosub`) match `NEW_SYN.DAT` exactly, and `49`/`4A` keep the `CLOSEST` that `omega.p` drops; `omega.p` is closer for `0B`/`0C` (`Turn Tank To Face ...`) and `00` (`Resume` vs `Null`) | text/omega.cmd vs distnk/omega.p | NEW_SYN.DAT x cmdtab via recon/tools/opcodes.py |
| 7.6 | `omega.lng` is a partial grammar: 67 of 108 opcodes | **noted** | text/omega.lng:10-76 | operand.c:133-242 |
| 7.7 | `omega.lng`: `RETURN FROM DO` for 0x33 | **AGREES — exact**, and better than `omega.p`'s bare `Return` | text/omega.lng:41 | SYNTAX.DAT slot 51 `RETURN [[FROM]] DO` |
| 7.8 | `omega.lng`: `48  IF TANK BEYOND RANGE THEN` | **AGREES** — `ENEMY` is optional, so this exact form parses to slot 72 | text/omega.lng:55 | SYNTAX.DAT slot 72 |
| 7.9 | `omega.lng`'s comparison-code enumeration | **AGREES** (see 2.14) | text/omega.lng:1 | operand.c:342-355 |
| 7.10 | `omega.lng`'s `<keycode>` | **DIFFERS** (see 2.11) | text/omega.lng:2 | plabelb.c:22 |
| 7.11 | `omega.lng`'s standalone-`DO` bit 15 | **DIFFERS** (see 2.17) | text/omega.lng:40 | plabref.c:65-66 |
| 7.12 | `fnames.txt` as evidence about Origin's own naming | **DIFFERS / weak** — of 34 entries, exactly one (`optab`) is a real identifier in the original, and it is one the reconstruction adopted rather than coined (`recon/omega/operand.c:133`, noted at operand.c:16). The `f_<Verb>` grouping is one routine per CCL verb family; the original has **one handler per opcode** (108 of them) grouped into modules by family. `context`, `tank`, `int`, `struct` are generic | text/fnames.txt:1-34 | operand.c:133-242 |
| 7.13 | `beeper.hsm` header (`Vars`, `Labels`, address list) | **AGREES with `distnk.c`'s `.SYM` reader** (see 4.8) | text/beeper.hsm:2-13 | distnk.c:282-293; no counterpart in recon/omega |

---

## 9. Claim table 8 — empirical results

Method: a faithful Python re-implementation of `distnk.c` driven by its own
`omega.p`/`omega.v`, and a second decoder built only from `recon/omega` plus
`SYNTAX.DAT`/`NEW_SYN.DAT`. Both were run over the 379 `.TNK` files in
`Additional Files/OMEGA Misc Tools/Tanks/tanks.zip` (extracted outside the repo,
read as data only). Nothing was compiled or executed from the archive.

| # | measurement | result | reading |
|---|---|---|---|
| 8.1 | Re-implementation vs the 8 `.SRC` files in the archive | 6 byte-identical; 2 differ only in the first header line (`BLITZ7` vs `Blitz7`) | the `.SRC` files **are** `distnk` output. `distnk.c:313` upper-cases only the first character of the name, so a mixed-case original filename round-trips and an all-caps one does not. Confirms the re-implementation is faithful |
| 8.2 | Corpus files `distnk` decodes with no error at all | **370 of 379 (97.6%)** | — |
| 8.3 | Files `distnk` rejects with "unknown instruction" | **2** — `error/nedia.tnk` (byte 0x99 at code offset 0x0006) and `error/oldver/integra.tnk` (byte 0x84 at 0x010E) | **the data's fault, not the tool's.** The real VM calls `Error("Opcode %d tnk %d off 0x%x")` on exactly the same condition (`recon/omega/simexec.c:146-150`), and both files sit in the archive's own `error/` directory. Both are also CRLF-corrupted (`0d 0a` pairs inside the part bytes) and both fail the `ldtnk.c:163-171` checksum |
| 8.4 | Files with a header length field inconsistent with the file size | **7** — `chess_iv, inquest, blitz7, saurian, sword, torch5, warlord2`, all in `error/` | data damage (four have `hdr[16..17] == 0`, three were truncated). `distnk` emits the header comment block and stops, which is what `blitz7.src` shows |
| 8.5 | Files that fail the game's own checksum | **10** of 372 | `distnk` never checks it (claim 4.7) |
| 8.6 | Opcode 0 reached as an instruction **before** the trailing zero padding | **1** (`chas1.tnk`, at offset 0 — a 33-byte program whose first byte is 0) | the brief's "ten tanks contain opcode 0 mid-program" does not reproduce on this corpus under this definition. 370 of 372 valid files end in a zero-pad run to a 128-byte boundary, which is not a mid-program 0 |
| 8.7 | Label words with a real offset >= 0x800 (would trip `distnk`'s 0x7FF mask) | **0** of 372 | the mask bug is latent only; `prserr.c:126` caps a program at 2048 bytes (claim 2.10). Largest label word seen: 0x87A4 (bit 15 set, offset 0x7A4) |
| 8.8 | Label words with bit 14 set, or pointing past the program's end | **0** of 372 | the compiler's forward-reference marker never survives into a saved file |
| 8.9 | Standalone `BRANCH TO` / `DO` with bit 15 set | **0** of 372 | confirms claim 2.17 against `omega.lng:40` |
| 8.10 | A bit-7-clear byte in an `SY_VAR` or `SY_ASSIGN` slot | **0** of 372 | confirms claim 2.16 |
| 8.11 | A reference to one of the 8 nameless system registers | **0** of 372 | consistent with `varword`'s zeros making them unnameable |
| 8.12 | `distnk` vs the recon decoder, operand by operand | **370 files, 62,419 instructions, 0 disagreements** on framing, opcode boundaries, operand kind, operand value (case-folded) and label offset | the 108 operand-byte counts in `omega.p` being right makes the two walks identical by construction, and the 51 register names plus the literal, key, condition and label renderings then agree on every byte |
| 8.13 | Distinct key operands in the corpus (opcode 0x5E) | 23, all letters `'A'`..`'Z'` with bit 7 set | so claim 2.13's punctuation-key divergence is never exercised |
| 8.14 | `distnk` listings that contain a bogus `L-01` label | **2** — `nedia.tnk`, `integra.tnk`, the same two corrupted files | `distnk.c:508` prints `L%03d` with `found - 1` without checking `found != 0`, so an unresolvable target renders as `L-01`. A robustness bug, triggered only by corrupt input |

---

## 10. Bugs in `distnk.c` (all latent on this corpus unless noted)

| # | bug | verdict | distnk.c | recon evidence |
|---|---|---|---|---|
| 10.1 | Label targets stored masked to 11 bits (`ui & 0x7FF`) but looked up masked to 15 (`ui & 0x7FFF`) | **DIFFERS**, unreachable — programs are capped at 2048 bytes | :492 vs :495 | prserr.c:126; 0/372 corpus hits |
| 10.2 | `L%03d` printed with `found - 1` and no zero check -> `L-01` | **DIFFERS** | :508 | observed on 2 corrupted files |
| 10.3 | `<Unknown cond %02X>` is printed on **both** passes, not just pass 2 | **DIFFERS** | :486 (missing the `SECONDPASS` guard its neighbours have at :482) | never triggered: all condition bytes in the corpus are < 6 |
| 10.4 | With a `.SYM` present, `varnames[ifbuf[i] & 0x7F]` can index up to 47 into a `char[32][15]` | **DIFFERS** | :92, :454 | user variables are 0..31 (`NUSERVAR`, tnkrec.h:102) so a well-formed file is safe, but nothing bounds-checks it |
| 10.5 | `maxvar == (vars - 1)` compares an `unsigned char` against `-1` when no `.SYM` was read, so the symbolic-name branch is dead | **DIFFERS** (benign: it is why `VAR%d` is always printed) | :91, :453 | — |
| 10.6 | `fprintf(outfile, sysvar[...])` uses table data as a format string | **DIFFERS** (benign here; `omega.v` has no `%`) | :447 | — |
| 10.7 | `read(infile, txtbuf, 0x80)` into a `char txtbuf[128]` leaves no room, and the header is then re-used as a scratch buffer at :279/:296/:303 | **DIFFERS** (benign: the header fields are all read before the reuse) | :90, :316 | — |
| 10.8 | Neither the format byte `hdr[19]` nor the checksum `hdr[18]` is verified | **DIFFERS** | :316-356 | ldtnk.c:147, 162-171 |
| 10.9 | Opcode 0 produces no output line | **DIFFERS** | :433 | rotscn.c:129 |

---

## 11. What the community tooling knows that the reconstruction does not

Little, but not nothing:

1. **The `.SYM` sidecar format** (`distnk.c:282-293`, corroborated by
   `text/beeper.hsm:2-13`): one byte of variable count, one byte of label count,
   `labels + 1` big-endian word addresses (the extra one marks the end), then
   14-byte variable names, then 14-byte label names. This is the community
   assembler's own file, not something OMEGA writes, so the reconstruction has
   no reader for it — but the 14-byte name stride matches `symtab`'s
   (`recon/omega/ptokstr.c:75-78`, `* 14 + symtab`), which is suggestive.
2. **Wall-collision damage figures** (`cycle.txt:85-89`): a 5 x 3 table the
   reconstruction has no counterpart for — `tnkmove.c:138-141` charges fixed
   3/2/1 through `tnkhurt`, and reconciling the two is open work (claim 5.31).
3. **The human-readable chassis/scanner descriptions** (`distnk.c:112-131`):
   "20 Hm - 30 deg" through "50 Hm - 90 deg", "Dual-Turbo", "High Explosive
   Anti-Tank". The reconstruction has the indices (`tnkrec.h:120-128`) and reads
   the strings from `CHASSIS.TLB` at run time, so these are the same data, but
   the community list is a convenient flat transcription.
4. **A name for the 0x80-plus-register byte space.** `varenum.c` turns `omega.v`
   into `#define <NAME> 0x<byte>` directly (`varenum.c:16,21`) — a view of the
   encoding as a flat byte table rather than a register index, which is how a
   `.TNK` actually reads.

Everything else the community tooling asserts, the reconstruction either already
has or contradicts.

---

## Appendix A — per-opcode detail

`omega.p`'s statement text against the AI editor's own statement for the same
slot. In the editor column `*` marks an optional word (`SY_OPTIONAL`, 0xab) and
`?ab`-style tokens are operand classes (`?ac` a direction below 8, `?ad` a
coordinate below 64, `?af` a label, `?b0` a variable-or-number, `?b1` an
assignable variable, `?b2` a variable, `?b3` a comparison, `?b4` a key).
"a shorter form the parser accepts" means the `omega.p` text, read as CCL, is
literally one of the forms `SYNTAX.DAT` maps to that same opcode.

| opcode | hex | omega.p statement (omega.p line) | operand bytes omega.p / truth | AI-editor statement (NEW_SYN.DAT x cmdtab) | verdict |
|---|---|---|---|---|---|
| 0 | 00 | `Resume` (L1) | 0 / 0 | `RESUME` | **AGREES** - identical to the editor statement |
| 1 | 01 | `Move Tank Forward #` (L2) | 1 / 1 | `MOVE * TANK FORWARD ?ad` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 2 | 02 | `Move Tank Backward #` (L3) | 1 / 1 | `MOVE * TANK BACKWARD ?ad` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 3 | 03 | `Fire Weapon At Closest Object` (L4) | 0 / 0 | `FIRE * WEAPON AT * CLOSEST OBJECT` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 4 | 04 | `Self Destruct` (L5) | 0 / 0 | `SELF DESTRUCT` | **AGREES** - identical to the editor statement |
| 5 | 05 | `Turn Tank Left #` (L6) | 1 / 1 | `TURN * TANK LEFT ?ac` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 6 | 06 | `Turn Tank Right #` (L7) | 1 / 1 | `TURN * TANK RIGHT ?ac` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 7 | 07 | `Turn Tank To #` (L8) | 1 / 1 | `TURN * TANK TO ?ac` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 8 | 08 | `Turn Tank To # #` (L9) | 2 / 2 | `TURN * TANK TO ?ad ?ad` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 9 | 09 | `If Not Being Scanned Then !` (L10) | 2 / 2 | `IF TANK * IS NOT BEING SCANNED THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 10 | 0A | `Detect Obstruction At #` (L11) | 1 / 1 | `DETECT * OBSTRUCTION AT ?ac` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 11 | 0B | `Turn Tank To Face Enemy Hq` (L12) | 0 / 0 | `TURN * TANK TO FACE ENEMY HQ` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 12 | 0C | `Turn Tank To Face Enemy Tank` (L13) | 0 / 0 | `TURN * TANK TO FACE * ENEMY TANK` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 13 | 0D | `Scan For Enemy Hq` (L14) | 0 / 0 | `SCAN FOR ENEMY HQ` | **AGREES** - identical to the editor statement |
| 14 | 0E | `If Treads Functional Then !` (L15) | 2 / 2 | `IF * TANK TREADS * ARE FUNCTIONAL THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 15 | 0F | `If Treads Not Functional Then !` (L16) | 2 / 2 | `IF * TANK TREADS * ARE NOT FUNCTIONAL THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 16 | 10 | `If Fuel Remaining Then !` (L17) | 2 / 2 | `IF FUEL * IS REMAINING THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 17 | 11 | `If Fuel Empty Then !` (L18) | 2 / 2 | `IF FUEL * IS EMPTY THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 18 | 12 | `If Shield Up Then !` (L19) | 2 / 2 | `IF * SHIELD * IS UP THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 19 | 13 | `If Shield Down Then !` (L20) | 2 / 2 | `IF * SHIELD * IS DOWN THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 20 | 14 | `Scan For Closest Object` (L21) | 0 / 0 | `SCAN FOR * CLOSEST OBJECT` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 21 | 15 | `Rotate Scanner Left #` (L22) | 1 / 1 | `ROTATE * SCANNER LEFT ?ac` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 22 | 16 | `Rotate Scanner Right #` (L23) | 1 / 1 | `ROTATE * SCANNER RIGHT ?ac` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 23 | 17 | `Rotate Scanner To #` (L24) | 1 / 1 | `ROTATE * SCANNER TO ?ac` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 24 | 18 | `Lock Scanner` (L25) | 0 / 0 | `LOCK * SCANNER` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 25 | 19 | `Unlock Scanner` (L26) | 0 / 0 | `UNLOCK * SCANNER` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 26 | 1A | `If Scanner Is Locked Then !` (L27) | 2 / 2 | `IF * SCANNER * IS LOCKED THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 27 | 1B | `If Scanner Is Unlocked Then !` (L28) | 2 / 2 | `IF * SCANNER * IS UNLOCKED THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 28 | 1C | `If Scanner Functional Then !` (L29) | 2 / 2 | `IF SCANNER * IS FUNCTIONAL THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 29 | 1D | `If Scanner Not Functional Then !` (L30) | 2 / 2 | `IF SCANNER * IS NOT FUNCTIONAL THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 30 | 1E | `Fire Weapon At Enemy Tank` (L31) | 0 / 0 | `FIRE * WEAPON AT * ENEMY TANK` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 31 | 1F | `If Weapon Functional Then !` (L32) | 2 / 2 | `IF WEAPON * IS FUNCTIONAL THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 32 | 20 | `If Weapon Not Functional Then !` (L33) | 2 / 2 | `IF WEAPON * IS NOT FUNCTIONAL THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 33 | 21 | `Jam` (L34) | 0 / 0 | `JAM * SCANNER * SIGNAL` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 34 | 22 | `If Being Scanned Then !` (L35) | 2 / 2 | `IF TANK * IS BEING SCANNED THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 35 | 23 | `Launch Remote Scanner` (L36) | 0 / 0 | `LAUNCH * REMOTE * SCANNER` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 36 | 24 | `Detect Obstruction At Tank Direction` (L37) | 0 / 0 | `DETECT * OBSTRUCTION AT TANK DIRECTION` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 37 | 25 | `Detect Obstruction At Scanner Direction` (L38) | 0 / 0 | `DETECT * OBSTRUCTION AT SCANNER DIRECTION` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 38 | 26 | `Align Tank With Scanner` (L39) | 0 / 0 | `ALIGN TANK * WITH * SCANNER` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 39 | 27 | `If Movement Is Obstructed Then !` (L40) | 2 / 2 | `IF * MOVEMENT * IS OBSTRUCTED THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 40 | 28 | `If Movement Is Not Obstructed Then !` (L41) | 2 / 2 | `IF * MOVEMENT * IS NOT OBSTRUCTED THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 41 | 29 | `If Scanner Aligned Then !` (L42) | 2 / 2 | `IF TANK * IS ALIGNED * WITH * SCANNER THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 42 | 2A | `If Scanner Not Aligned Then !` (L43) | 2 / 2 | `IF TANK * IS NOT ALIGNED * WITH * SCANNER THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 43 | 2B | `If Tank Is Facing Enemy Tank Then !` (L44) | 2 / 2 | `IF TANK * IS FACING * ENEMY TANK THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 44 | 2C | `If Tank Is Not Facing Enemy Tank Then !` (L45) | 2 / 2 | `IF TANK * IS NOT FACING * ENEMY TANK THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 45 | 2D | `If Remote Available Then !` (L46) | 2 / 2 | `IF REMOTE * SCANNER * IS AVAILABLE THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 46 | 2E | `If Remote Unavailable Then !` (L47) | 2 / 2 | `IF REMOTE * SCANNER * IS UNAVAILABLE THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 47 | 2F | `If Tank Facing Enemy Hq Then !` (L48) | 2 / 2 | `IF TANK * IS FACING ENEMY HQ THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 48 | 30 | `If Tank Not Facing Enemy Hq Then !` (L49) | 2 / 2 | `IF TANK * IS NOT FACING ENEMY HQ THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 49 | 31 | `Goto !` (L50) | 2 / 2 | `BRANCH TO ?af` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 50 | 32 | `Gosub !` (L51) | 2 / 2 | `DO ?af` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 51 | 33 | `Return` (L52) | 0 / 0 | `RESUME` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 52 | 34 | `# = #` (L53) | 2 / 2 | `?b1 = ?b0` | **AGREES** - identical to the editor statement |
| 53 | 35 | `Fire Weapon At # #` (L54) | 2 / 2 | `FIRE * WEAPON AT ?ad ?ad` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 54 | 36 | `# = # + #` (L55) | 3 / 3 | `?b1 = ?b2 + ?b0` | **AGREES** - identical to the editor statement |
| 55 | 37 | `# = # - #` (L56) | 3 / 3 | `?b1 = ?b2 - ?b0` | **AGREES** - identical to the editor statement |
| 56 | 38 | `Rotate Scanner To # #` (L57) | 2 / 2 | `ROTATE * SCANNER TO ?ad ?ad` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 57 | 39 | `Rotate To Face Enemy Tank` (L58) | 0 / 0 | `ROTATE * SCANNER TO FACE * ENEMY TANK` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 58 | 3A | `Scan For Enemy Tank` (L59) | 0 / 0 | `SCAN FOR * ENEMY TANK` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 59 | 3B | `If Enemy Tank Was Found Then !` (L60) | 2 / 2 | `IF * ENEMY TANK * WAS FOUND THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 60 | 3C | `If Enemy Tank Was Not Found Then !` (L61) | 2 / 2 | `IF * ENEMY TANK * WAS NOT FOUND THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 61 | 3D | `Switch Off` (L62) | 0 / 0 | `SWITCH COMMLINK OFF` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 62 | 3E | `Copy Data` (L63) | 0 / 0 | `COPY COMMLINK DATA` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 63 | 3F | `If Object Found Then !` (L64) | 2 / 2 | `IF * CLOSEST OBJECT * WAS FOUND THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 64 | 40 | `If # ? # Then !` (L65) | 5 / 5 | `IF ?b2 ?b3 ?b0 THEN` | **AGREES** - identical to the editor statement |
| 65 | 41 | `If Enemy Hq Was Found Then !` (L66) | 2 / 2 | `IF ENEMY HQ * WAS FOUND THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 66 | 42 | `If # ? # + # Then !` (L67) | 6 / 6 | `IF ?b2 ?b3 ?b2 + ?b0 THEN` | **AGREES** - identical to the editor statement |
| 67 | 43 | `If # ? # - # Then !` (L68) | 6 / 6 | `IF ?b2 ?b3 ?b2 - ?b0 THEN` | **AGREES** - identical to the editor statement |
| 68 | 44 | `If Enemy Hq Was Not Found Then !` (L69) | 2 / 2 | `IF ENEMY HQ * WAS NOT FOUND THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 69 | 45 | `If Tank Is Facing # # Then !` (L70) | 4 / 4 | `IF TANK FACING ?ad ?ad THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 70 | 46 | `If Object Not Found Then !` (L71) | 2 / 2 | `IF * CLOSEST OBJECT * WAS NOT FOUND THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 71 | 47 | `If Enemy Tank Is Within Range Then !` (L72) | 2 / 2 | `IF * ENEMY TANK * IS WITHIN * WEAPON RANGE THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 72 | 48 | `If Enemy Tank Beyond Range Then !` (L73) | 2 / 2 | `IF * ENEMY TANK * IS BEYOND * WEAPON RANGE THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 73 | 49 | `If Object Is Within Range Then !` (L74) | 2 / 2 | `IF * CLOSEST OBJECT * IS WITHIN * WEAPON RANGE THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 74 | 4A | `If Object Is Beyond Range Then !` (L75) | 2 / 2 | `IF * CLOSEST OBJECT * IS BEYOND * WEAPON RANGE THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 75 | 4B | `If Repair Kit Is Available Then !` (L76) | 2 / 2 | `IF * REPAIR KIT * IS AVAILABLE THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 76 | 4C | `If Repair Kit Is Unavailable Then !` (L77) | 2 / 2 | `IF * REPAIR KIT * IS UNAVAILABLE THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 77 | 4D | `Raise` (L78) | 0 / 0 | `RAISE * SHIELD` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 78 | 4E | `Lower` (L79) | 0 / 0 | `LOWER * SHIELD` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 79 | 4F | `If Tank Is Not Facing # # then !` (L80) | 4 / 4 | `IF TANK NOT FACING ?ad ?ad THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 80 | 50 | `Align Scanner` (L81) | 0 / 0 | `ALIGN SCANNER * WITH * TANK` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 81 | 51 | `Repair Internal` (L82) | 0 / 0 | `REPAIR INTERNAL` | **AGREES** - identical to the editor statement |
| 82 | 52 | `Repair Armor` (L83) | 0 / 0 | `REPAIR ARMOR` | **AGREES** - identical to the editor statement |
| 83 | 53 | `Repair Treads` (L84) | 0 / 0 | `REPAIR TREADS` | **AGREES** - identical to the editor statement |
| 84 | 54 | `Repair Scanner` (L85) | 0 / 0 | `REPAIR SCANNER` | **AGREES** - identical to the editor statement |
| 85 | 55 | `Repair Weapon` (L86) | 0 / 0 | `REPAIR WEAPON` | **AGREES** - identical to the editor statement |
| 86 | 56 | `Transmit Code # To Team` (L87) | 1 / 1 | `TRANSMIT * CODE ?b0 * TO * TEAM` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 87 | 57 | `Switch On` (L88) | 0 / 0 | `SWITCH * COMMLINK ON` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 88 | 58 | `Clear Data` (L89) | 0 / 0 | `CLEAR * COMMLINK DATA` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 89 | 59 | `Get Distance To # #` (L90) | 2 / 2 | `GET DISTANCE * TO ?ad ?ad` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 90 | 5A | `Fire Weapon At Tank Direction` (L91) | 0 / 0 | `FIRE * WEAPON AT TANK DIRECTION` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 91 | 5B | `Fire Weapon At Scanner Direction` (L92) | 0 / 0 | `FIRE * WEAPON AT SCANNER DIRECTION` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 92 | 5C | `Fire Weapon At Obstruction` (L93) | 0 / 0 | `FIRE * WEAPON AT OBSTRUCTION` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 93 | 5D | `If Last Key Pressed Then !` (L94) | 2 / 2 | `IF * LAST KEY * PRESSED THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 94 | 5E | `If Key = % Then !` (L95) | 3 / 3 | `IF * LAST KEY * PRESSED = ?b4 THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 95 | 5F | `If Object is Enemy Hq then !` (L96) | 2 / 2 | `IF * CLOSEST OBJECT * IS ENEMY HQ THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 96 | 60 | `If Object is Ally Hq then !` (L97) | 2 / 2 | `IF * CLOSEST OBJECT * IS ALLY HQ THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 97 | 61 | `If Obstruction Is Enemy Hq Then !` (L98) | 2 / 2 | `IF OBSTRUCTION * IS ENEMY HQ THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 98 | 62 | `If Obstruction Is Ally Hq Then !` (L99) | 2 / 2 | `IF OBSTRUCTION * IS ALLY HQ THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 99 | 63 | `Fire Weapon At Enemy Hq` (L100) | 0 / 0 | `FIRE * WEAPON AT ENEMY HQ` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 100 | 64 | `If Enemy Hq Is Within Range Then !` (L101) | 2 / 2 | `IF ENEMY HQ * IS WITHIN * WEAPON RANGE THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 101 | 65 | `If Enemy Hq Is Beyond Range Then !` (L102) | 2 / 2 | `IF ENEMY HQ * IS BEYOND * WEAPON RANGE THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 102 | 66 | `If Ally Tank # Is Active Then !` (L103) | 3 / 3 | `IF ALLY TANK ?b0 * IS ACTIVE THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 103 | 67 | `If Ally Tank # Is Inactive Then !` (L104) | 3 / 3 | `IF ALLY TANK ?b0 * IS INACTIVE THEN` | **AGREES** - a shorter form the parser accepts for this same opcode |
| 104 | 68 | `Get Random` (L105) | 0 / 0 | `GET RANDOM` | **AGREES** - identical to the editor statement |
| 105 | 69 | `Get Random To #` (L106) | 1 / 1 | `GET RANDOM TO ?b0` | **AGREES** - identical to the editor statement |
| 106 | 6A | `Beep` (L107) | 0 / 0 | `BEEP` | **AGREES** - identical to the editor statement |
| 107 | 6B | `Break` (L108) | 0 / 0 | `BREAK` | **AGREES** - identical to the editor statement |


---

## Method and reproducibility

* Opcode slots and handler addresses: `python3 recon/tools/opcodes.py` from the
  repo root (108 lines).
* Accepted statement forms (254 of them, covering 107 opcodes; slot 0 has none):
  the trie in `OMEGA/OMEGA.DSK/SYNTAX.DAT` — 952 syntax bytes then 206 word
  offsets, as `recon/omega/prserr.c:150-161` reads it — walked exactly as
  `recon/omega/pstep.c:51-91` (`psynfnd`) and `recon/omega/pargs.c:104-162`
  (`pmatch`) do, with operand widths from `recon/omega/pargs.c:79-102`.
* Editor statement text: `OMEGA/OMEGA.DSK/NEW_SYN.DAT` (109 word offsets then one
  run of `cmdtab` indices per opcode) rendered through `cmdtab[]`
  (`recon/omega/txtres.c:63-107`).
* Register names: `varword[]` (`recon/omega/txtres.c:111-128`) through `cmdtab[]`.
* The `.TNK` corpus and the `text.zip` tables were extracted outside the repo and
  read as data only; nothing from either archive was compiled or executed, and
  the ELF binary `distnk/distnk` was identified with `file` and not run.
* Origin's library semantics were taken from `recon/omega` rather than from C:
  `rand(n)` returns 0..n-1, `memchr(p, len, value)` returns an index with the
  length first, `memset(p, len, value)` puts the length first, and
  `stricmp(a, b)` (`recon/omega/stricmp.c`) is a predicate that is true when the
  strings are equal. Claims 2.6 and 5.25 depend on the first two.
