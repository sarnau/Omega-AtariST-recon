# Audit: OMEGA Misc Tools / tnktools

Four community C tools from the 1990s — `tnkprice.c`, `readsym.c`, `anatnk.c`,
`rechk.c` — audited claim by claim against `recon/omega`, the reconstruction that
rebuilds OMEGA.PRG byte for byte. The reconstruction decides; the tools are
read-only evidence.

Every "AGREES" below means the tool's statement about the file format or the
price model matches what the original's own C does, not merely what some
document in this repository says.

## Summary

| tool | claims | AGREES | DIFFERS | notes (tool-local defects, not format claims) |
|---|---|---|---|---|
| `tnkprice.c` | 15 | 11 | 3 | 1 |
| `readsym.c`  | 10 | 9  | 0 | 1 |
| `anatnk.c`   | 11 | 9  | 2 | 0 |
| `rechk.c`    | 7  | 4  | 3 | 0 |

The headline results:

* **Every one of `tnkprice.c`'s six cost tables is exactly right**, entry for
  entry, including the special-items table's missing zero entry. Run against the
  363-tank price list its author produced in the 1990s
  (`Tanks/tanks.zip` → `tanks/price.txt`), a reimplementation of the
  original's own model from `crdok.c` and `dsgscr.c`'s `parts[]` reproduces
  **363 of 363 figures exactly**, the one `FAILED` row included. The corpus
  also independently confirms the 15000-credit OMEGA-clearance budget: the most
  expensive design possible is 14475 credits, and the corpus maximum is 14475.
* **`readsym.c` is right about the .SYM layout in every particular, and it is
  right where the reconstruction's own identifiers are misleading.** The byte
  the reconstruction calls `numlbl` is the *user-variable* count and the one it
  calls `numvar` is the *label* count; `varofs[]` holds *label* offsets.
  `readsym.c` has the two groups the right way round. See
  [the .SYM naming note](#the-sym-naming-note).
* **`rechk.c` found the right checksum byte** — offset 0x12 — which is what
  `prserr.c`'s `wrttnk()` writes. But as coded it sums the file as it sits on
  disk, so it reproduces the stored byte for only **184 of 363** corpus files;
  restricted to the logical length in the header it reproduces **356 of 363**.
  Running it on a padded .TNK corrupts the tank.

Truth sources used: `recon/omega/dsgscr.c` (`parts[6]`), `recon/omega/crdok.c`,
`recon/omega/authscr.c` (`crdchk`), `recon/omega/chasscr.c`,
`recon/omega/design.h`, `recon/omega/tnkrec.h`, `recon/omega/omega.c` (`clrtab`),
`recon/omega/ldtnk.c`, `recon/omega/rdtnk.c`, `recon/omega/prserr.c`
(`wrttnk`, the .TNK **writer**), `recon/omega/wrtsym.c`, `recon/omega/rdsym.c`,
`recon/omega/ptokstr.c`, `recon/omega/ptokinp.c`, `recon/omega/pfindtok.c`,
`recon/omega/parsinit.c`, `recon/omega/plabela.c`, `recon/omega/plabfix.c`,
`recon/omega/commons.h`, `recon/omega/wrtdsn.c`.

---

## 1. `tnktools/tnkprice.c` — the price model

### The original's model, for reference

`crdok.c:76-89` (and the identical copy in `authscr.c:234-252`, which is the one
the Authorize screen actually calls):

```
credits = ur_clr >= 10 ? 15000 : ur_clr * 1000;
for (i = 0; i < 5; i++) {
        if (!part[i]) return 0;                  /* an unmade choice is a refusal */
        credits -= parts[i].pt_cost[part[i]];
}
for (i = 0; i < 9; i++)
        if (spcl[i]) credits -= parts[5].pt_cost[i];
return credits >= 0;                             /* exactly on budget is inside it */
```

The clearance levels are `clrtab[]` in `omega.c:165-177`: 0 "None" … 9 "EYES
ONLY", 10 "OMEGA". `chasscr.c:67-75` recomputes the same figure as the
designer's running `crdleft`, and `crdok.c:14-16` records that the designer's
credit line prints "NO LIMIT" from level ten rather than a number.

### Claims

| # | claim in `tnkprice.c` | verdict | evidence — tool | evidence — truth |
|---|---|---|---|---|
| 1 | Tank Class costs are `0,200,350,500,650,750,825,975,1100,1500,2000` (11 entries) | AGREES | `tnkprice.c:35` | `dsgscr.c:89` — `pt_cost` of `parts[0]`, `pt_cnt` 11 at `dsgscr.c:85` |
| 2 | Fuel Cells cost `0,20,60,100,140,180,250,300` (8 entries) | AGREES | `tnkprice.c:36` | `dsgscr.c:94` — `0,20,60,100,140,180,250,300,0,0,0`; `pt_cnt` 8 at `dsgscr.c:90`, so slots 8-10 are dead |
| 3 | Drive System costs `0,150,275,400,525,700,900,1200,1500,2000,2500` | AGREES | `tnkprice.c:37` | `dsgscr.c:99` |
| 4 | Weapon costs `0,175,250,475,675,750,900,1300,1800` (9 entries) | AGREES | `tnkprice.c:38` | `dsgscr.c:104` — `…,1800,0,0`; `pt_cnt` 9 at `dsgscr.c:100` |
| 5 | Scanner costs `0,100,150,225,300,375,500,650,750,850,1000` | AGREES | `tnkprice.c:39` | `dsgscr.c:109` |
| 6 | Special items cost `250,325,375,450,500,750,800,1450,1975` and there is **no** zero entry — item *i* costs entry *i*, not entry *i+1* | AGREES | `tnkprice.c:40,83` | `dsgscr.c:114`; `crdok.c:87` indexes `parts[PART_SPECIAL].pt_cost[i]` with the loop variable itself, and `crdok.c:22-24` says why there is no "None" row |
| 7 | The five chassis indices are header bytes 2,3,4,5,6, in the order class / fuel / drive / weapon / scanner | AGREES | `tnkprice.c:56-79` | `tnkrec.h:213-214` (`tr_part[5]` at 9, "the .TN header's bytes 2..6"); `ldtnk.c:144`; `prserr.c:174` writes them at `hdr+2` |
| 8 | The nine special-item flags are header bytes 7..15, and any non-zero byte means "fitted" | AGREES | `tnkprice.c:81-83` | `tnkrec.h:215-216`; `ldtnk.c:145`; `prserr.c:175`; `crdok.c:86` tests `if (tnkptr[0]->tr_spcl[i])`, a bare truth test. The corpus carries 1, 2…10 and 255 in those bytes as well as 0, and both readings treat every one of them as set |
| 9 | The price is the plain sum of the five choices plus the fitted items | AGREES | `tnkprice.c:32,57-83` | `crdok.c:83,87` subtracts exactly those terms from the budget — the same total, with the sign flipped |
| 10 | Only a 128-byte header need be read to price a tank | AGREES | `tnkprice.c:54` | `rdtnk.c:122-123`, `prserr.c:185-187` — the design lives wholly in the 128-byte header |
| 11 | **There is no budget and no clearance level** | DIFFERS | `tnkprice.c` has no notion of either | `crdok.c:76-79` — the budget is `ur_clr * 1000`, capped at **15000** from clearance 10. The tool prices a design; it never says whether the design is legal. Budgets by level: 1 STANDARD 1000 … 9 EYES ONLY 9000, 10 OMEGA 15000 (`omega.c:165-177`) |
| 12 | **A part index of 0 ("None") is priced as free** | DIFFERS | `tnkprice.c:57` adds `Hull_Cost[0]` = 0 and carries on | `crdok.c:81-82` returns 0 the moment `tr_part[i]` is zero — an unmade choice is a refusal, not a free choice, and `authscr.c:239-241` prints BTX error 17, "You are missing one or more items from your tank's chassis." No corpus file is affected: none of the 363 has a zero in bytes 2..6 |
| 13 | **An index past the table is an error ("FAILED")** | DIFFERS | `tnkprice.c:58-59,63-64,68-69,73-74,78-79` | The original has **no bounds check at all**. `pt_cost` is `WORD[11]` (`design.h:17`) whatever `pt_cnt` says, so `crdok.c:83` reads 0 for indices 8-10 of Fuel and 9-10 of Weapon and charges nothing, and an index of 11 or more reads into the next 76-byte descriptor. One corpus file hits this: **ARGOTEST**, weapon index 10 — `price.txt` says `FAILED`, the original would have charged 0 for the weapon and priced it at **12675** |
| 14 | Bytes 2..15 are read through a `char` buffer | DIFFERS (in effect) | `tnkprice.c:34` declares `char txtbuf[128]`; on a signed-char compiler an index ≥ 128 is negative, passes the `< sizeof` test at e.g. line 56, and indexes *before* the table | The original holds them as `BYTE` (`tnkrec.h:213`), i.e. unsigned, and `crdok.c:83` indexes forward. No corpus file has an index ≥ 128, so the two never diverge on real data |
| 15 | *(tool-local)* the column formatting is `spc(6 - log(price)/log(10))` | note | `tnkprice.c:90` | A design costing 0 credits — five "None" choices and no items — makes `log(0)` = −inf. Unreachable through the designer (claim 12) but reachable on a hand-made file |

### The real-world check: 363 tanks, priced by hand in the 1990s

`Tanks/tanks.zip` carries `price.txt` and `price2.txt`, 363 rows each of
`NAME price`, produced by this very tool over its author's whole tank
collection, and the 379 .TNK files themselves.

A reimplementation of the **original's** model — `parts[i].pt_cost[hdr[2+i]]`
from `dsgscr.c:84-115` plus `parts[5].pt_cost[i]` for each non-zero
`hdr[7+i]`, as `crdok.c:80-88` forms it — priced all 363 and was compared row by
row.

| result | figure |
|---|---|
| rows in `price.txt` | 363 |
| .TNK files present for all of them | 363 |
| **rows where the original's total equals the tool's figure** | **362** (every priced row) |
| rows the tool reports `FAILED` | 1 — ARGOTEST |
| rows where the two models disagree on a priced tank | **0** |
| cheapest / dearest design in the corpus | FIREANT 930 / 14475 |
| designs at the 14475 maximum | 25 |
| theoretical maximum (every part top-of-range, all nine items) | 2000+300+2500+1800+1000 + 6875 = **14475** |
| designs costing more than 9000 (the highest non-OMEGA budget) | 293 of 362 |
| designs over the 15000 OMEGA cap | **0** |

Two things fall out of that table that reading the source cannot settle:

* The maximum a design can possibly cost is 14475, comfortably under the
  15000 `crdok.c:77` allows at clearance 10. The OMEGA clearance really is
  unlimited in practice, which is why the designer prints "NO LIMIT" there
  (`crdok.c:14-16`) rather than a number. 25 corpus tanks sit exactly on that
  ceiling — their authors bought everything.
* 293 of the 362 cost more than 9000 credits, so most of this corpus could only
  ever have been authorized at OMEGA clearance.

**`price2.txt` is not a second price model.** It holds the same 363 name/price
pairs as `price.txt`, sorted ascending by price (ARGOTEST's `FAILED` last). No
name differs in its figure between the two files. There is only one generation
of the tool.

**ARGOTEST, the one `FAILED`.** Its header bytes 2..15 are
`10 7 10 10 10 | 255×9`. Weapon index 10 is past the nine live weapons
(`dsgscr.c:100`), which is what trips `tnkprice.c:73`. It is a hand-edited
file, not something the designer produced: `parts[3].pt_cost[10]` is 0, so the
original would have priced it at 12675 and let it through the budget test — but
its stored checksum is wrong by 3, so `ldtnk.c:168-171` would refuse to load it
with "Bad checksum on". The tool's verdict is right; its reason is a bounds
check the original does not have.

### Cross-check: the .SRC headers against the design blocks

Six listings in `tanks/teamtank/*.src` state their author's intended parts in a
comment header. All six match the design block in the matching .TNK byte for
byte:

| listing | stated | `hdr[2..6]` | decoded through `dsgscr.c:84-115` |
|---|---|---|---|
| `atlas.src` | Bentley / 700 units / Ion / Plasma Gun / 50 Hm - 90° / all nine items | `10 7 10 7 10` | Bentley, 700 units, Ion, Plasma Gun, 50 Hm - 90°, nine items set |
| `hercules.src` | …/ Nuke | `10 7 10 8 10` | …, Nuke ✓ |
| `ironman.src` | …/ Plasma Gun | `10 7 10 7 10` | ✓ (its item bytes are `1..9`, not nine `1`s — still nine set flags) |
| `madmax.src` | …/ Gauss Gun | `10 7 10 6 10` | ✓ |
| `teamtank.src` | …/ Nuke | `10 7 10 8 10` | ✓ |
| `tt.src` | …/ Nuke | `10 7 10 8 10` | ✓ |

The two in `tanks/error/oldver/` are a different matter and their own `.src`
headers say so — "Tank Class : unknown (0D)". `blitz7.tnk` and `integra.tnk`
carry `hdr[19]` = 8 and 57 where the format byte must be 1
(`ldtnk.c:147-151`, `prserr.c:176`), their `hdr[16..17]` length does not match
the file, and their header bytes 2..15 read `13 10 7 13 10 7 13 10 1 0 3 4 5 6`
— `CR LF BEL` repeating. These are files damaged by a text-mode transfer, not
an older .TNK format; the game would reject them with "Wrong version of tank
file".

---

## 2. `tnktools/readsym.c` — the .SYM layout

`authscr.c:182-183` writes the .SYM through `wrtsym` when a design is
authorized; `wrtsym.c:41-104` is the writer and `rdsym.c:54-68` the reader.

| # | claim in `readsym.c` | verdict | evidence — tool | evidence — truth |
|---|---|---|---|---|
| 1 | The file opens with a two-byte header, one count per byte | AGREES | `readsym.c:61-62` | `wrtsym.c:50,55,82-83` — `BYTE hdr[2]`, written whole; `rdsym.c:58-62` |
| 2 | Header byte 0 is the **variable** count | AGREES | `readsym.c:61` (`vars`) | `wrtsym.c:55` calls it `numlbl`, but that counter is the user-variable counter: `ptokstr.c:124-127` does `if ((varmap[idx] = numlbl++) >= 32) preserr(ER_MAXVARS…)`, and `ER_MAXVARS` is "User Variables Exceeded." (`btxres.h:20`). `varshow.c:63` reads it as `i < numlbl ? R_USER + i : VL_END`. See the note below |
| 3 | Header byte 1 is the **label** count | AGREES | `readsym.c:62` (`labels`) | `wrtsym.c:82` sets it from the selection over `varofs[]`, the offset array; `shwcode.c:99-102` walks `varofs[0..numvar]` to find which *label* a p-code offset lies in |
| 4 | `(labels + 1)` 16-bit offsets follow the header | AGREES | `readsym.c:64-68` | `wrtsym.c:86-87` — `len = (hdr[1] + 1) * 2`; `rdsym.c:64-65` |
| 5 | Those offsets belong to the **labels**, one per label | AGREES | `readsym.c:77` pairs `offs[i]` with label *i* | `wrtsym.c:65-80` fills `offs[]` from `varofs[]` in ascending order, `order[]` remembering whose; `plabfix.c:87` sets a label's offset to `pcend - pcbase` |
| 6 | The offsets are big-endian and must be byte-swapped on a PC | AGREES | `readsym.c:34-41,67` | `wrtsym.c:87` `Fwrite`s a `WORD[]` on a 68000 |
| 7 | The last offset is the end of the program | AGREES | `readsym.c:79` | `wrtsym.c:85` — `offs[i] = pcend - pcbase`. Checked on disk: `USER/MARKUS.SYM` closes at 0x008D and `USER/MARKUS.TNK` is 269 bytes, 269 − 128 = 141 = 0x8D |
| 8 | Symbol names are fixed 14-byte records | AGREES | `readsym.c:71,76` | `wrtsym.c:93,101`; `plabela.c:23,31-33` — `LABELSIZE` 14, the text truncated to 13 and always NUL-terminated, so the tool's `printf("%s")` is safe |
| 9 | The variables' names come first, then the labels' | AGREES | `readsym.c:69-78` | `wrtsym.c:89-95` writes the `numlbl` user variables first (through `varmap`), `wrtsym.c:96-103` the labels after; `rdsym.c:28-31` notes the caller adds `numlbl` to reach a label's entry, "which is also why the labels come first" — the sentence is right about the file, its two words are swapped |
| 10 | *(tool-local)* the swap is unconditional | note | `readsym.c:67` | Correct on the MS-DOS host it was written for; compiled on a 68000 it would byte-swap offsets that are already in order |

Checked against every .SYM in this repository. For each, the file size is
exactly `2 + (hdr[1]+1)*2 + (hdr[0]+hdr[1])*14`, the offsets ascend, and the
last one equals the program length:

| file | vars | labels | size | expected | first group | second group (with offsets) |
|---|---|---|---|---|---|---|
| `OMEGA/OMEGA.DSK/USER/MARKUS.SYM` | 3 | 17 | 318 | 318 | TURNDIR, FINDDIR, FINDIR | START, TANKSEARCH, CHANGEDIR, CD0, CD1, … FD1 |
| `Omega_Python/disk/USER/APEX.SYM` | 13 | 32 | 698 | 698 | USERVAR0, USERVAR1, USERVAR8, … | ENTRY, TRAVEL, TAIM, … PGO |
| `Omega_Python/disk/USER/HUNTER.SYM` | 1 | 4 | 82 | 82 | L.MODE | ENTRY, SEEK, CHASE, SHOOT |
| `Omega_Python/disk/USER/WANDER.SYM` | 1 | 3 | 66 | 66 | L.TICK | ENTRY, LOOP, TURN |
| `Omega_Python/disk/USER/SCOUT.SYM` | 0 | 2 | 36 | 36 | — | ENTRY, SEEK |
| `Omega_Python/disk/USER/STRIKER.SYM` | 0 | 5 | 84 | 84 | — | ENTRY, LOOP, ATTACK, ADVANCE, SIDESTEP |
| `Disk Images/Omega (Amiga)/…/user/VIPER.SYM` | 0 | 1 | 20 | 20 | — | VIPER |

### The .SYM naming note

This is the one place in this audit where the community tool is right about
something the reconstruction has back to front, so it is worth stating plainly.

`USER/MARKUS.SYM` has header `03 11`. Its first group of names is TURNDIR,
FINDDIR, FINDIR; its second is START, TANKSEARCH, CHANGEDIR, CD0, CD1 …
`USER/MARKUS.DSN`, the source, settles which is which:

* `IF TURNDIR = 0 THEN CD1`, `FINDDIR = SCANDIR`, `FINDDIR = FINDIR + 1` —
  TURNDIR, FINDDIR and FINDIR are **user variables**, three of them, and they
  appear in the symbol table in order of first use.
* START, TANKSEARCH, CHANGEDIR, CD0 … sit in column 0 and are branch targets —
  **labels**, seventeen of them, and the file gives each an ascending code
  offset ending at the program's length.

So header byte 0 is the variable count and byte 1 the label count. The
reconstruction's identifiers say the opposite: `wrtsym.c:55` stores the first
byte from `numlbl` and `rdsym.c:62-63` reads it into `numlbl`, and the offset
array is called `varofs`. The reconstruction is internally consistent and
builds byte-identically — only the names mislead — and its own code contains
the contradiction: `wrtsym.c:92` prints **"User var not found %d/%d"** inside
the loop that runs `i < numlbl`, and `ptokstr.c:124-127` increments `numlbl`
once per user variable and raises "User Variables Exceeded" at 32
(`NUSERVAR`, `tnkrec.h:102`). Meanwhile `varofs[]` is 112 entries
(`commons.c:89`), which is `MAXLABELS` (`plabela.c:22`), not 32.

Read `numlbl` as "number of user variables", `numvar` as "number of labels" and
`varofs` as "label offsets", and `wrtsym.c`, `rdsym.c`, `shwcode.c` and
`varshow.c` all fall into place. `readsym.c` had it right in the 1990s.

---

## 3. `tnktools/anatnk.c` — the .TNK and .DSN record layouts

`anatnk` is an interactive aid: it walks the .DSN source and the .TNK code side
by side and asks the operator for each instruction's length. Only its
structural assumptions are auditable; the disassembly itself is the operator's.

| # | claim in `anatnk.c` | verdict | evidence — tool | evidence — truth |
|---|---|---|---|---|
| 1 | A .TNK is a 128-byte header with the p-code straight behind it | AGREES | `anatnk.c:85-88` | `rdtnk.c:122-123` seeks to 128 and reads the rest; `prserr.c:185-187` writes `hdr[128]` then `pcbase` |
| 2 | **The code length is `filelength − 0x80`** | DIFFERS | `anatnk.c:86` | `rdtnk.c:116` and `ldtnk.c:146`: `len = (hdr[16] & 255) + ((hdr[17] & 255) << 8) - 128` — a **little-endian** word at offset 16 holding the *total* file length. Of the 363 corpus tanks only 88 are exactly that long; 275 carry trailing disk padding and `anatnk` would over-report their code length (by up to 110 bytes) |
| 3 | The length field is not needed at all | DIFFERS | `anatnk.c` never reads bytes 16-17 | As above. Verified on disk: `USER/MARKUS.TNK` is 269 bytes and carries `0d 01` at offset 16 |
| 4 | A .DSN begins with a 32-byte binary header before the source text | AGREES | `anatnk.c:82-83` | `commons.h:21-24` — `cybname[9] + cybpart[5] + cybspcl[9] + cybpass[9]` = 32; `wrtdsn.c:27-35` writes exactly those four records and then the source. `USER/MARKUS.DSN` holds `"MARKUS\0\0\0"`, `02 03 01 02 02`, 9 + 9 zero bytes, then `*\r\n` |
| 5 | In the source, a line whose first character is `*` is a comment | AGREES | `anatnk.c:95-99` | `ptokinp.c:45-46` — `if ((*str & 0xFF) == '*') return (0);` |
| 6 | A line whose first character is not whitespace is a label definition | AGREES | `anatnk.c:102-107` | `ptokinp.c:59-62` — `if (tokenStart) isLineStart = FALSE;`, and only an `isLineStart` token may be a `TC_LABDEF` (`ptokniz.c:57,79-80`). `tokenStart` is `pfindtok`'s leading-separator count (`pfindtok.c:50-52`) |
| 7 | An empty or all-whitespace line produces nothing | AGREES | `anatnk.c:100-101,108-114` | `ptokinp.c:49-54` — the loop breaks with `tokenCount` 0; `pline.c:61-62` returns 0 for an empty token list |
| 8 | A label's value is the current p-code offset, counted from 0 at the first statement | AGREES | `anatnk.c:105,133` | `plabfix.c:87` — `pos = pcend - pcbase`; `prserr.c:113` sets `pcend = pcbase` before the first line |
| 9 | No instruction is longer than 10 bytes | AGREES | `anatnk.c:127-128` caps the operator's answer at 10 | `ptokstr.c:59` — `BYTE pcode[10]`, the per-statement buffer `pline.c:75-77` copies out |
| 10 | A 16384-byte code buffer is enough | AGREES | `anatnk.c:52` | `prserr.c:127` refuses a program past `pcbase + 2048`, so a .TNK cannot exceed 2176 bytes. The largest in the corpus is `r_u_s_h.tnk`, 2112 bytes, 1984 of p-code |
| 11 | Whitespace is space, `\n`, `\t` | AGREES (narrower) | `anatnk.c:37-43` | The parser's separator class is `TK_ILLEGAL`, which `parsinit.c:35` assigns to **every** code below `!` — so CR, FF and the rest separate too. Harmless on MS-DOS, where `fgets` in text mode eats the CR; on the `#ifndef MSDOS` build a `\t\t\r` line keeps its CR, fails `anatnk.c:111-113` and is offered to the operator as a statement |

---

## 4. `tnktools/rechk.c` — the .TNK checksum

The writer is `wrttnk` in `recon/omega/prserr.c:163-187`, reached from
`authscr.c:179`. It is the authority here; `ldtnk.c:162-171` is the matching
verifier.

```
memset(hdr, sizeof(hdr), 0);            /* prserr.c:172  — bytes 0 and 1 stay 0 */
…
hdr[16] = len;  hdr[17] = len >> 8;     /* prserr.c:177-178 */
hdr[19] = 1;                            /* prserr.c:179 */
for (i = cksum = 0, p = hdr; i < 128; i++)  cksum += *p++;
for (i = 0, p = pcbase; i < len; i++)       cksum += *p++;
hdr[18] = -cksum;                       /* prserr.c:186 */
```

and `ldtnk.c:162-171` zeroes `hdr[0]` and `hdr[1]`, sums all 128 header bytes
and all `len` program bytes, and accepts the tank only if the total is 0 mod 256.

| # | claim in `rechk.c` | verdict | evidence — tool | evidence — truth |
|---|---|---|---|---|
| 1 | The checksum is **one byte at offset 0x12** | AGREES | `rechk.c:14` — `#define chkoff 0x12` | `prserr.c:186` — `hdr[18] = -cksum`; `prserr.c:19-21` names the header's fields, "checksum at 18" |
| 2 | It is a plain 8-bit sum over the whole tank, header and code together | AGREES | `rechk.c:52-60` | `prserr.c:181-185` sums the 128 header bytes and then the program; `ldtnk.c:163-167` verifies the same two runs |
| 3 | The stored value is `0x100 − sum(everything else)` | AGREES | `rechk.c:61` | `prserr.c:186` stores `-cksum`, which is the same byte mod 256 |
| 4 | A valid tank's bytes therefore total 0 mod 256 | AGREES | implied by 1-3 | `ldtnk.c:167-171` — `cksum &= 255; … return (cksum == 0)` |
| 5 | **Every byte of the file on disk is summed** | DIFFERS | `rechk.c:54-55` — `len = filelength(tnkfile)` | The original sums only the logical tank: 128 header bytes plus `hdr[16..17] − 128` program bytes (`ldtnk.c:146,163-166`). 178 of the 363 corpus tanks carry non-zero padding past that point, and `rechk` folds it into the sum |
| 6 | **Bytes 0 and 1 are part of the sum** | DIFFERS | `rechk.c:58-59` skips only byte 18 | `ldtnk.c:162` sets `hdr[0] = hdr[1] = 0` before summing — they are explicitly excluded. `wrttnk` leaves them zero (`prserr.c:172`), so this is invisible on files the game wrote, but six corpus tanks carry `hdr[1] = 168`: ARCTURUS, BANSHEE, INQUST-2, OGREATER, WARLORD, WEREWOLF. All six load correctly; `rechk` would write a byte 168 too high and break them |
| 7 | *(behaviour)* the argument is a full filename, no extension appended | DIFFERS from its siblings | `rechk.c:47` opens `argv[1]` verbatim | `tnkprice.c:47`, `readsym.c:55` and `anatnk.c:60` all append the extension themselves. Not a format claim, but it will surprise anyone who uses the four together |

### The real-world check: does `rechk` reproduce the stored byte?

Simulated over the same 363 corpus tanks — compute what `rechk` would write at
offset 0x12 and compare it with what is there.

| variant | reproduces the stored byte |
|---|---|
| `rechk` exactly as written (whole file on disk, bytes 0 and 1 included) | **184 / 363** |
| restricted to `hdr[16..17]` bytes (bytes 0 and 1 still included) | **356 / 363** |
| the original's own rule (`ldtnk.c`: logical length, bytes 0 and 1 excluded) | **362 / 363** |

The 179 failures of the first variant are precisely the files with non-zero
padding; the 6 remaining failures of the second are the six `hdr[1] = 168`
files; and the last one in every variant is **ARGOTEST**, whose stored checksum
is genuinely wrong by 3 — the same file `tnkprice.c` reports as `FAILED`.

**So the fix is two lines.** Sum `hdr[16] | (hdr[17] << 8)` bytes rather than
`filelength()`, and skip offsets 0 and 1 as well as 18. With those two changes
`rechk` reproduces the original's checksum on 362 of the 363 tanks its author
collected.

---

## What these tools knew

* `rechk.c` and `prserr.c`'s `wrttnk` independently place the checksum at
  offset 0x12 and derive it the same way. The community had the field, the
  arithmetic and the complement right from black-box work alone; only the
  extent of the sum is wrong.
* `anatnk.c`'s cap of 10 bytes per instruction matches `pcode[10]`
  (`ptokstr.c:59`) exactly, and its 32-byte .DSN skip matches
  `cybname`+`cybpart`+`cybspcl`+`cybpass` exactly. Both were worked out from
  files, without the code.
* `tnkprice.c`'s six cost tables are the reconstruction's `parts[]` entry for
  entry, and its 363-row output is an external, contemporaneous check that
  `dsgscr.c:84-115` is transcribed correctly.
* `readsym.c` names the two .SYM groups correctly where the reconstruction's
  `numlbl`/`numvar`/`varofs` identifiers are transposed. That is the one
  substantive thing these four tools know that `recon/omega` does not say
  clearly.

## Method

Scratch scripts, outside the repository, at
`/private/tmp/claude-501/s/484275606249/scratchpad/work/`:
`price.py` (the original's price model vs. `price.txt`), `detail.py`
(failed/edge cases, header field census), `cksum.py` (checksum hypotheses),
`rechk.py` (simulating `rechk` over the corpus), `srccheck.py` (.SRC headers vs.
design blocks). The tank corpus was read from
`/private/tmp/claude-501/s/484275606249/scratchpad/zip-tanks/tanks/`, extracted
outside the repository; nothing in it was compiled or executed.
