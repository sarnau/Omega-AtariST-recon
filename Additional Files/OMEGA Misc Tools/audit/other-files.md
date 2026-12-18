# Audit: the archives in `Maps/`, `Tanks/` and `Other Files/`

Scope: the ZIP archives shipped alongside the community C tools, which no earlier
pass had opened.  The tool *sources* are audited in the sibling files
(`distnk.md`, `tnktools.md`, `misctools.md`, `fldtools.md`, `sim.md`); this file
covers only the archives' *contents*.

Everything here was checked by reading bytes.  Where a conclusion rests on the
Amiga filesystem reader written for this audit, that is said so explicitly; the
reader was validated by confirming that every OFS data block on both disk images
carries a correct checksum (clean 1082 blocks, repo 1051, zero bad on either).

---

## 1. `Other Files/omega_amiga.zip` — an uninfected copy of the Amiga disc

The archive holds one file, `omegaorg.adf`, 901,120 bytes: a standard 880 KiB
Amiga floppy image of OMEGA.  It is **not** the image already in this repository.

| Claim | Verdict | Evidence |
|---|---|---|
| `omegaorg.adf` is a different image from `Disk Images/Omega (Amiga)/Omega - OMEGA.adf` | CONFIRMED | Same size; SHA-1 `bddeb84a…` vs `8870adb1…`; 13,778 bytes differ |
| The repository's Amiga image carries a boot-block virus; the archived one does not | CONFIRMED | Repo boot block has 909 non-zero bytes and branches at offset 0x0C (`6100 0024`); the archived one has 42 non-zero bytes and the stock AmigaDOS loader (`43fa 0018 / 4eae ffa0`) at the same place |
| Both images hold the same release | CONFIRMED | 109 files shared, identical names and sizes but for the three noted below |
| The repository's image has one extra file | CONFIRMED | `VIPER.SYM`, absent from the archived image |

### 1.1 The 488 bytes of `CREDITS.TLB` are recoverable

This project had recorded the Amiga's damaged `CREDITS.TLB` as settled and its
488 lost bytes as unrecoverable.  They are not.

| Claim | Verdict | Evidence |
|---|---|---|
| The repository's current `CREDITS.TLB` still contains the virus's text | CONFIRMED | `Disk Images/Omega (Amiga)/Omega - OMEGA/.../CREDITS.TLB`, bytes 0x2438–0x261F, read directly off disk: `LAMER!` repeated for all 488 bytes |
| The damage is exactly one OFS data-block payload | CONFIRMED | The differing bytes form a single contiguous run of 488 — the payload size of one OFS data block |
| The archived image holds real tile data in that window | CONFIRMED | Same offsets: `67 02 76 9f 10 ec 00 01 …`; 111 zero bytes and 32 distinct byte values across the window, consistent with bitplane data, not text |
| The two files are otherwise identical | CONFIRMED | Outside 0x2438–0x261F every byte agrees, so the archived copy is the same file of the same revision |
| The archived file parses as a tile library | CONFIRMED | `Scripts/Tile_reader.py --root <dir>` reads it: a 16-colour palette and one 320×200 tile |

**The recovery is a 488-byte splice at offset 0x2438.**  The audit itself changed
no project data; the splice was applied afterwards, in its own commit, by teaching
`Disk Images/Omega (Amiga)/repair_lamer.py` to take those bytes from the archived
image, so the extracted tree stays reproducible from material in this repository.

One qualification the audit did not establish, found when applying it: the
recovered 488 bytes are **identical to the ST's**, so the completed 11,564-byte
`CREDITS.TLB` is the ST's file unchanged.  Splicing in the ST bytes would have
reached the same result.  What the second floppy adds is that this is now
measured rather than assumed.

### 1.2 The earlier repair is independently validated

Comparing the archived clean image against the repository's *repaired* Amiga file
tree: **78 of 109 files are byte-identical.**  That is independent confirmation of
the repair for every file it touched except `CREDITS.TLB`.

Of the 31 that still differ:

| Group | Count | What it is |
|---|---|---|
| `.CAP` capsule files | 27 | Not a difference between the discs at all — see section 2 |
| `CREDITS.TLB` | 1 | The 488 bytes, unrepaired at the time of the audit; section 1.1 |
| `USER.UID`, `VIPER.DSN`, `VIPER.TNK`, `ORIENTAT.SIM` | 4 | Genuine content differences — section 1.3 |
| `Disk-Validator` | 1 | 1,802 of 1,892 bytes differ; a classic Amiga virus vector |

A further pattern is recorded but **not** explained: comparing the two *images*
directly, 24 files differ in exactly 244 bytes each, confined to the first 488
bytes of the file and falling on two bytes of every four.  Those same 24 files are
byte-identical between the clean image and the repository's repaired tree, so the
earlier repair evidently corrected them.  What wrote that pattern is unresolved.

### 1.3 The played-disc finding is independently confirmed

`AMIGA.md` records that the repository's Amiga disc was played on.  The archived
image is the control that claim never had.

| Claim | Verdict | Evidence |
|---|---|---|
| `ORIENTAT.SIM` is factory-fresh on the archived disc | CONFIRMED | Zeros at offsets 2, 170, 175, 183 and 188 — the same five the repository's disc has set to 1, and no other byte differs |
| The archived disc was never authorized | CONFIRMED | No `VIPER.SYM`; `authscr.c` writes one only on authorization |
| Its registered employee differs | CONFIRMED | `USER.UID`, 19 bytes, 16 of them differ |
| Its `VIPER` design is a different state | CONFIRMED | `VIPER.DSN` 1,704 bytes against the repository's 93; `VIPER.TNK` 269 against 136 |

The five offsets matching exactly, with zeros where the played disc has ones, is
as clean a confirmation as that finding could get.

---

## 2. The repository's extracted text files are not faithful copies

Found while checking the above, and **not** a property of the archives.

| Claim | Verdict | Evidence |
|---|---|---|
| `.CAP` files extracted under `Disk Images/` have had CRLF converted to LF | CONFIRMED | `AVOIDWAT.CAP` is 23 bytes inside both disk images and 21 on disk — exactly its two CRLF pairs; `PANIC.CAP` 111 against 104, exactly its seven |
| The two disk images agree on these files byte for byte | CONFIRMED | `AVOIDWAT.CAP` and `PANIC.CAP` are identical in both images; the difference is only against the extracted tree |
| It affects the Atari ST tree as well | CONFIRMED | The same sizes appear against `omega.zip`'s copies: `AVOIDOBS.CAP`, `CLEAROBS.CAP` and `AVOIDWAT.CAP` are 23 in the archive and 21 on the ST tree |

Roughly 27 files per platform.  The disk images are unaffected, so nothing is lost
— but a reader pointed at the extracted tree is not seeing the bytes the game shipped.

---

## 3. `Other Files/omega.zip` — the MS-DOS release

101 files.  52 are byte-identical to the Atari ST disc, and it contains
**`OMEGA.EXE` (70,592 bytes) and `INIT.OVL` (23,888)**, which exist on no disc in
this repository.

| Claim | Verdict | Evidence |
|---|---|---|
| This is the MS-DOS release's data directory | CONFIRMED | `OMEGA.EXE` and `INIT.OVL` present; no ST, Amiga or Macintosh executable |
| It is a fourth platform, undocumented here | CONFIRMED | The repository covers ST (reconstructed), Amiga and Macintosh (archived) only |
| Half its data files match the ST byte for byte | CONFIRMED | 52 of 101 identical; 45 differ; 4 absent from the ST disc |
| It is not simply a copy of the Amiga data | CONFIRMED | Against the clean Amiga image: 77 identical, 21 differing, 3 only in the archive |

This is also very likely the data set the tools' author actually had: every tool
carries `#ifdef MSDOS` and `O_BINARY`.  An ST-specific mismatch found elsewhere in
this audit may be explained by the author having worked from these files.

---

## 4. `Other Files/text.zip` — 1990s reverse-engineering notes

Fourteen working files from an independent effort, auditable against the
reconstruction.  Routed into `distnk.md`, which owns the bytecode claims.

| File | Bytes | What it holds |
|---|---|---|
| `omega.kw`, `if.kw`, `if.lst` | 1,763 / 2,124 / 2,124 | Hex opcode, numeric fields, statement template with `#` for operands |
| `omega.cmd`, `omega.par` | 2,985 each | Hex opcode, operand count, statement text |
| `omega.lng` | 4,290 | The grammar, including a comparison-operator encoding: `00(=) 01(<>) 02(<) 03(>) 04(>=) 05(<=)` |
| `cycle.txt` | 1,812 | A cycle-cost table |
| `vars.txt` | 1,698 | Register names beside real bytecode, e.g. `34 80 D7  a=AllyCode` |
| `fnames.txt` | 297 | Internal routine names: `Context`, `f_Align`, `f_Beep`, `f_Break`, `f_Clear`, `f_Copy`, … |
| `beeper.hsm` | 459 | A disassembly listing with Vars and Labels counts |
| `cour12.hex`, `ofon.org`, `ofon.txt`, `omega.fon.new` | — | Font work |

---

## 5. `Tanks/` and `Maps/`

| Claim | Verdict | Evidence |
|---|---|---|
| `Tanks/tanks.zip` is the origin of `Omega_Python/moretanks` | CONFIRMED | 379 `.TNK` in the archive, 372 `.tnk` in the tree |
| It carries a priced corpus | CONFIRMED | `price.txt` and `price2.txt`, 363 lines each, `NAME` then price, with some rows reading `FAILED` |
| It carries eight CCL listings paired with their compiled tanks | CONFIRMED | `teamtank/{atlas,hercules,ironman,madmax,teamtank,tt}.src` and `error/oldver/{blitz7,integra}.src`, each with a matching `.TNK` |
| The listings state their design's parts | CONFIRMED | `tt.src` opens with Tank Class Bentley, Fuel Cells 700, Drive Ion, Weapon Nuke, Scanner 50 Hm 90 deg, and six special items |
| `Maps/` holds twelve user battlefields | CONFIRMED | `omfields.zip`: ANNOY, TST, TMP, TGST, STADIUM, NUORLINS, MAZE, LAWN, FOREST2, FOREST, UGLY; `CAVE.ZIP`: Cave.fld |

The priced corpus and the paired listings are ground truth the other audits use:
`tnkprice.c` can be checked against 363 real prices, and `distnk.c` against eight
listings whose author wrote the source.

`Other Files/SUPERGLUE.ZIP` is 9,643 bytes of deflate data with no central
directory: a truncated or split archive, and not readable.  Its name suggests the
SuperGlue text utility rather than anything to do with OMEGA.
