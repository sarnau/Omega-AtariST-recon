# Omega-AtariST-recon

**OMEGA: Neural Cybertank Design & Simulation** — Stuart B. Marks, Origin
Systems, 1989. You design a cybertank (chassis, fuel cells, drive, weapon,
scanner and special items) and program its AI in CCL, the Cybertank Command
Language; the compiled program is then on its own in battle.

This repository is a reverse-engineering and preservation project for that
game. The Atari ST release is the reconstructed one: its source here rebuilds
the original program byte for byte. The Amiga and Macintosh releases are
archived — disk images and extracted files — and only the Macintosh one is
partly reconstructed, 20 of its 108 opcodes. Both ports were established to
be the same C program as the ST one, compiled by different compilers; see
[`Disk Images/Omega (Amiga)/AMIGA.md`](Disk%20Images/Omega%20%28Amiga%29/AMIGA.md),
which also records the boot-block virus that damaged 32 blocks of the Amiga
floppy. Three pieces of work sit in it:

- **[`recon/`](recon/)** — reconstructed C and assembly source that rebuilds
  the original `OMEGA.PRG` **byte for byte**.
- **[`Omega_Python/`](Omega_Python/)** — a Python reimplementation of the
  battle engine, matched rule by rule to that C.
- **[`Scripts/`](Scripts/)** — nine standalone readers for the game's data
  files.

## The repository

| Directory | What is in it |
|---|---|
| `recon/` | The reconstructed source of `OMEGA.PRG` and of the `AUTO/` loader `COMMAND.PRG`, plus the Alcyon C toolchain (Digital Research / Atari Developer's Kit) that compiles them, the verification scripts, and the notes `OMEGA.md`, `FINDINGS.md` and `MISMATCHES.md` |
| `Omega Game Code/` | The original `OMEGA.PRG` and `AUTO/`, the Ghidra project (`OMEGA.rep`), the extracted tile sets (`tiles_final/`), and documents on the program: `README.md`, `ARCHITECTURE.md`, `SIM.md`, `GRAPHICS.md`, `FILEFORMATS.md`, `COMPILER.md` |
| `Omega_Python/` | The `omega_sim` package: the battle engine, a CCL compiler and disassembler, an SDL2 and a browser front end, the test suite and the verification models |
| `Scripts/` | One reader per game data file: tanks, battlefields, tile libraries, font, texts, the two syntax tables, the button panels and the scanner table |
| `Disk Images/` | Floppy images of the Atari ST, Amiga and Macintosh releases in several formats (`.a2r`, `.st`, `.stx`, `.adf`, `.hfe`, `.dc42`, `.moof`, `.mfi`, `.dsk`), surface scans of both sides, and the extracted file trees that the tools here read |
| `Omega Macintosh/` | The Macintosh release on its own: disk images (`.dc42`, `.moof`, `.mfi`, `.dsk`) and its reverse-engineering material — a Ghidra project, a symbol dump, a reference for all 108 opcodes, an extraction report, and `reconstruction/`, a partial C reconstruction of the p-code engine (control flow, movement and fuel; 20 of the 108 opcodes) with its own tests against the Atari ST source |
| `Manual/` | Scans of the manual, the Reference Guide (in its Atari and its IBM edition), the New Personnel Orientation Guide and the Cybertank Tournament booklet, plus a text transcript of the manual |
| `Additional Files/` | Period community material: archives of user tanks, maps and team tanks, and `OMEGA Misc Tools`, era C utilities (`distnk`, `tnktools`, `fldtools`, `misctools` and a standalone `sim`) |
| `OMEGA/` | An early macOS viewer in Objective-C for the tile libraries and battlefields, with its own copy of the game disk (`OMEGA.DSK`) |

## Byte-identical rebuild of OMEGA.PRG

`recon/` holds reconstructed C and assembly source for the Atari ST program `OMEGA.PRG`. It also holds the Alcyon C toolchain (Digital Research / Atari Developer's Kit) that compiles it. Compiled and linked, the source reproduces the original executable byte for byte:

| | size | differing bytes |
|---|---:|---:|
| header | 28 | 0 |
| text | 199568 | 0 |
| data | 22776 | 0 |
| bss (not stored in the file) | 19304 | laid out at the original addresses |
| relocation table | 11279 | 0 |
| **whole file** | **233651** | **0** |

SHA-1 of both the original and the rebuilt file: `d3a44538e58815c0b227460d4a4753b08e64491b`.

### Building and checking

```bash
make -C recon all
```

`make all` does the following:

- rebuilds `COMMAND.PRG` (the loader in `AUTO/`) and checks it function by function;
- compiles every module of `OMEGA.PRG`;
- runs the name check;
- links the program and compares it with `Omega Game Code/OMEGA.PRG`.

It fails unless the linked file is identical. The comparison reports each region separately (header, text, data, relocations), so it shows where a difference sits. A successful run ends with `OMEGA.PRG IS BYTE-IDENTICAL`.

Other targets in `recon/Makefile`:

| target | what it does |
|---|---|
| `make omega` | locates every compiled module in the original's text; coverage must stay at 100% |
| `make names` | checks link-level names: 8-character truncation clashes, and one address with two names or one name with two addresses |
| `make omega-prg` | the full link and byte comparison; the linked file is `recon/build/omega.prg` |
| `make corpus`, `make compare` | regression checks for the toolchain itself (`corpus` needs the Alcyon kit's archives and library sources, which are not in this repository; point `ALCYON_KIT` and `ALCYON_LIBSRC` at them, otherwise it reports SKIPPED) |
| `make tools` | rebuilds the native Alcyon tools from `recon/toolchain/src` |

### Layout

- `recon/omega/`: 417 C modules and 9 assembly modules, with a header for each one (`M.h` declares what `M.c` exports; only the three `ctype` library modules share `ctype.h` instead) beside the shared headers listed below. Each file's header comment gives its address in the original, the evidence for its boundaries and names, and the compiler flags it needs.
- `recon/command/`: the reconstructed `COMMAND.PRG`. Its startup (`crunts1.s`) and `cmd2.c` are linked into `OMEGA.PRG` as well.
- `recon/toolchain/`: the Alcyon tools. `cp68`, `c068`, `c168`, `optimize`, `as68`, `link68` and `relmod` are native builds of the DRI sources; the original Atari binaries are kept for emulation under Hatari.
- `recon/tools/`: the verification scripts (`verify_obj.py`, `omega_verify.py`, `omega_data.py`, `omega_link.py`, `omega_prg.py`, `namecheck.py`, …) and the briefs used to split the work across agents.
- `recon/OMEGA.md`, `recon/FINDINGS.md`, `recon/MISMATCHES.md`: notes on the program and on the compiler.

### How it matches

- **Compiler.** Origin built OMEGA with an earlier Alcyon revision than the one that survives. The differences are modelled as extra, per-module code-generator options (`c168 -@…`, `c068 -G/-P/…`). Each option is off by default and measured against every other module before it is used. A module's options are listed in its header and in `recon/Makefile`.
- **Text.** All 1037 functions (427 modules with code) are rebuilt from source. The link order is the order of the modules in the original text.
- **Data.** Each module's initialised data is laid out in link order: its definitions where they stand in the file, then its pooled string literals. Where the original data order shows that two of today's modules were one source file, they are merged (`posedit.c` into `btlscr.c`, `pcvar.c` into `shwcode.c`).
- **Bss.** The original bss has two parts:
  - **Each source file's own variables, in link order.** c068 `-G` lays a file's globals out in its own bss section.
  - **The commons.** link68 ordered these by hashing their original names, which are lost, so `commons.c` defines them explicitly and is linked last. Three of them are records: `cybdsgn` (the prototype design), `simcpu` (the simulation image) and `simstat` (the status record, `status.h`). Several of their fields sit at odd addresses.
- **Records and constant folding.** In the original, every field of the three commons records was a symbol of its own, so `tkteams[i]` is `lea _tkteams,a0`. Written as a record field, `simcpu.tkteams[i]` compiles to `lea _simcpu,a0` / `adda #139,a0`, because the project-wide `c168 -p` keeps a variable's address and a constant apart. Four options fold the constant back in, each only where the original shows it. `-@memofs` and `-9` already existed for other modules; `-@memchr` and `-@argofs` are new.

  | option | what it folds | used for the records by |
  |---|---|---|
  | `c168 -@memofs` | a struct member's offset into the variable's address (`lea _simcpu+139`) | the users of `simcpu` and `simstat` (except `lstdraw`, which takes `-9`), and `dsnpage`, `prserr` and `wrtdsn` for `cybdsgn` |
  | `c168 -@memchr` | the same, but only for a member that is a char array. The other records' offsets (`parts[k].pt_cost`, `parts[k].pt_name`) stay apart. Under `-@fold1`, a symbol that has absorbed only such an offset still counts as bare, so `cybpart[1]` folds its index as well. | `authscr`, `chasscr`, `dsnpick`, `dsnprnt` |
  | `c168 -9` | a constant into a variable's address when the sum is the base of an index: `(&tnkptr[1])[t]` is `lea _tnkptr+4` | the users of `(&tnkptr[1])[t]`, `(&varofs[1])[v]` and the tank list `(&simcpu.tanknam[1])[i]` |
  | `c168 -@argofs` | a constant into a variable's address when the sum is passed as an argument: `strcpy(simcpu.tanknam[1], …)` pushes `pea _simcpu+13` | `neweval` |

  For `-@memchr`, c068 writes a char-array member's offset with its own tag (type `ARRAY|TYPELESS`), and c168 reads it back as an ordinary integer. Like every option, these are off by default: the `corpus` and `compare` checks are unchanged, and adding them changed no other code in the modules that use them.
- **Names.** `OMEGA.PRG` has no symbol table, so almost every name in the source is reconstructed. The exceptions come from `COMMAND.PRG`'s symbol table (the startup's `_trap`, `_trap13`, `_trap14` and `__main`), the Alcyon library, and the game's own strings. The name check guarantees that every module refers to each address by a single name.

`COMMAND.PRG` itself rebuilds with identical code, data and relocations, but not identical symbol-table bytes: the surviving compiler emits a different set of local symbols. See `recon/MISMATCHES.md` and `recon/toolchain/README`.

## Omega_Python — the battle engine in Python

[`Omega_Python/`](Omega_Python/) is a Python reimplementation of OMEGA's battle
simulator, the package `omega_sim`. It runs compiled cybertank programs against
each other — in an SDL2 window, in a browser or headless — and it also compiles
and disassembles CCL.

It began as a reading of a Ghidra decompilation of `OMEGA.PRG`, and that reading
got many rules wrong. It has since been matched to the C in `recon/omega/`,
phase by phase: the game's random number generator, damage and deaths, then the
battle loop, setup, end and series, then movement and combat, then scanning and
the remaining statements, and finally the CCL compiler and the disassembler. The
C is now the only reference, and the simulator keeps the original's bugs,
because they change how tanks behave. Its documents were rewritten from the C as
well.

```bash
cd Omega_Python
python3 main.py --headless --tank1 OGRE --tank2 EIDOLON --seed 42
python3 main.py --tank1 OGRE --tank2 EIDOLON --battlefield AUSTIN   # SDL2 window
python3 -m omega_sim.tools.disasm_cli OGRE                          # listing of a compiled tank
python3 -m omega_sim.tools.inspect_cli OGRE --histogram             # parts and opcode counts
```

What holds it to the C:

- `python3 -m unittest discover` — 978 tests, standard library only. The
  `tests/test_c_*.py` files check the battle loop, setup, movement, combat,
  scanning and the conditionals against the C. `python3 -m pytest -q` runs the
  same suite where pytest is installed, and reports its 397 subtests
  separately.
- The **CCL compiler** rebuilds nine of the ten `.DSN` designs on the disk into
  byte-identical `.TNK` files. The tenth, `CONTROLL`, stores two variable bytes
  that a clean compile cannot produce; every other byte matches
  (`tests/test_ccl_game_corpus.py`).
- [`verification/`](Omega_Python/verification/) holds `cfull.py`, a C-style
  model of all 108 opcodes and of the battle steps that are not opcodes
  (movement, deaths, distances, `fldok`), written straight from `recon/omega/`
  and independent of `omega_sim`. `python3 verification/brute4.py 5000 3` runs
  random battle steps through both and compares every register, the call stack,
  the clock, the map and the RNG seed after each one; it prints `ok 5000 bad 0`.
  `verification/brute_lock.py` does the same for the per-pass scanner lock.

`APEX` is a tank written for this project, not an Origin design. In the
54,600-battle round robin of `TANK_COMPARE.md` it wins all 7,800 of its battles
and comes first on all three maps.

The deeper documents live beside the code: `README.md` (running it and every
option), `ARCHITECTURE.md` (the code, the file formats and the rules),
`OPCODE_DISASSEMBLY.md` (what each of the 108 opcodes does),
`OPCODE_VERIFICATION.md` (how each was checked), `FUEL_AUDIT.md`,
`PLAYFIELD_RENDERING.md`, `TANK_COMPARE.md` and `verification/README.md`.

## Scripts — readers for the game's data files

[`Scripts/`](Scripts/) holds nine standalone Python readers, one per file
format. Each was audited against `recon/omega/` and now decodes its file the way
the game does; the fixes are cited in the scripts' comments (`rdfld.c`,
`drwchar.c`, `tile.h`, `doscan.c`, …). Each writes to standard output, or into
the current directory for the three that produce images, and each reads the
extracted Atari ST disk at `Disk Images/Omega (Atari ST)/Omega - Omega/` unless
told otherwise:

```bash
python3 Tile_reader.py --platform amiga      # or mac, or st (the default)
python3 Map_reader.py --root "/a/tree/of/your/own"
```

The three releases ship most of the same files, so the readers mostly give the
same answers: 68 of the Amiga's 110 files are byte-identical to the ST's, and
its maps render pixel for pixel the same. Where they differ they differ for a
reason, and the readers say so rather than guess:

- **The Amiga font** is 1024 bytes against the ST's 2048 — exactly the odd
  bytes of it, the same 128 glyphs at 8 rows instead of 16 — so there is one
  form to draw rather than two. `ldfont.c` would refuse the file on the ST.
- **The Macintosh has no `OMEGA.FON`:** its font lives in the application's
  resources, and the font reader says so and stops.
- **The Macintosh draws the battlefield in one plane at 24×24**, where the ST
  and Amiga use four planes at 16×16; the map reader takes the square's size
  from the art and renders one-plane tiles as ink on paper.
- **The Amiga `CREDITS.TLB` is damaged** — the LAMER Exterminator virus
  destroyed 488 bytes of it on the original floppy (see
  [`Disk Images/Omega (Amiga)/AMIGA.md`](Disk%20Images/Omega%20%28Amiga%29/AMIGA.md))
  — so the tile reader reports the tile whose body runs off the end instead of
  failing.

| Script | Reads |
|---|---|
| `Tank_reader.py` | Every `.TN`/`.TNK` on the disk: parts and their costs, the project code, and a disassembly of the p-code |
| `Map_reader.py` | The `.FL` and `.FLD` battlefields, drawn with the tiles of `TERRAIN.TLB` into `MAPS/*.png` |
| `Tile_reader.py` | The 19 `.TLB` tile libraries, one PNG per tile under `TILES/<library>/` |
| `FON_Font_reader.py` | `OMEGA.FON`, as the colour screen draws it and as the mono screen does (`OMEGA.png`, `OMEGA_mono.png`) |
| `BTX_Text_reader.py` | `MESSAGES.BTX` and `ERRORS.BTX` |
| `SYNTAX_DAT_reader.py` | `SYNTAX.DAT`, the parser's table of statements |
| `NEW_SYN_DAT_reader.py` | `NEW_SYN.DAT`, the text the game prints for each opcode |
| `BUTTONS_DAT_reader.py` | `BUTTONS.DAT`, the editor's button panels, with the statement texts read from `NEW_SYN.DAT` |
| `SCANTBL_DAT_reader.py` | `SCANTBL.DAT`, the rays each scanner angle sweeps |

`Tile_reader.py`, `Map_reader.py` and `FON_Font_reader.py` need
[Pillow](https://pypi.org/project/pillow/); the rest need nothing but Python 3.

```bash
cd Scripts
python3 Tank_reader.py | less
python3 Tile_reader.py            # writes TILES/
```

## Names in the reconstructed source

The rest of this file is the record of how `recon/omega/` was made readable. The
source replaces bare numbers with names wherever the meaning is established.
None of these changes alters an object's code, data or relocations — `make
omega-prg` still reproduces the original byte for byte.

- **Per-module headers.** Each module has `M.h`, which declares what `M.c` exports, with the address and a short description. Consumers include the header instead of repeating `EXTERN` declarations. Where a caller was compiled against a different return type than the definition (a `BYTE` function called as `WORD`), a `NAME_WORD` macro keeps the header's declaration out of that one file.
- **Shared types.** Records that several modules use have one definition each: `tnkrec.h` (a tank), `menu.h`, `dialog.h`, `design.h`, `editor.h`, `user.h`, `status.h` and others.
- **Atari Developer's Kit.** `osbind.h` provides the GEMDOS, BIOS and XBIOS bindings under the kit's names (`gemdos`, `bios`, `xbios`, `Fsfirst`, `Setcolor`, …), and `tosdefs.h` provides its file modes, attributes and error codes. The trap numbers the code passes to `gemdos()` and `xbios()` by hand are named in `osbind.h` (`G_FOPEN`, `G_FSEEK`, …, `X_RANDOM`, `X_CURSCONF`), along with `Fseek()`'s modes (`SEEK_SET`, `SEEK_CUR`, `SEEK_END`). `gemdos.c`, which implements the file calls as functions, uses them. `menu.h` names the menu attributes and flags (`MA_…`, `MN_…`, `MI_…`).
- **Tank registers (`tnkrec.h`).** A tank's register file `tr_reg[]` has 98 entries:
  - 0–58 are the system variables of the tank language. The parser encodes one by its position in `txtres.c`'s `varword[]`, so the names follow the language: `R_SCANDIR`, `R_TANKX`, `R_ENEMYDIST`, … . The slots the language does not name are named from their use (`R_SCANRANGE`, `R_ENEMYTYPE`, `R_TANKDESTX`, `R_WINS`, …).
  - 59–65 are the simulator's own state: `R_SCANLOCK`, `R_SHIELDUP`, `R_ISDEAD`, `R_DRAWDIR`, `R_SCANMODE`, `R_COMMLINK`, and 65, which nothing reads or writes by name (`R_UNUSED65`, like `R_UNUSED0`).
  - 66–97 are a program's 32 user variables, `R_USER + n`. The parser refuses a 33rd.
  - A p-code operand with bit 7 set names a variable: below `VAR_SYS` (48) a user variable, from 48 up system register `n - 48`. The 112 entries of `varofs[]` belong to the parser's table of label and variable names, not to the tank.

  A damage register runs up to `DMG_MAX`, where the part is destroyed; `tnkhurt()` caps it there, and every "is this part working" test compares against it. The special items are `tr_spcl[]` flags in the order of `parts[]`'s special row: `SI_MISER`, `SI_COMMLINK`, `SI_REPAIR`, `SI_LOCK`, `SI_LISTENER`, `SI_JAMMER`, `SI_LAUNCHER`, `SI_SHIELD` and `SI_ACCEL`. `R_ISDEAD` is `DEAD_NO` while a tank lives, `DEAD_HIT` once its armour or internals are destroyed or it self-destructs, and `DEAD_GONE` after `simkill()` has blown it up. What each opcode costs, in the battle cycles it loads into `tr_wait`, is named `CY_…` (`CY_SCAN`, `CY_ROTATE`, `CY_MOVE`, `CY_SHELL`, `CY_REPAIR`, …); a move adds the chassis's and the drive's shares to `CY_MOVE`, and `CY_FASTPASS` bounds what an accelerated tank may owe on the fast pass. A repair kit takes `KIT_BASE` and two rolls of `rand(KIT_ROLL)` off the damage (`repair.c`), and `usefuel()` steps each tank's clock by `CLK_STEP`. `killist[]` holds `NTANK + 1` entries. `doscan(what, …)` takes one of six scan kinds, which it also keeps in `R_SCANMODE`: `SK_OBJECT`, `SK_ENEMY` and `SK_HQ` for SCAN FOR, and `SK_OBSDIR`, `SK_OBSTANK` and `SK_OBSSCAN` for DETECT OBSTRUCTION (at a given heading, the hull's, or the scanner's). A scan's type register holds `FT_TANK` plus the tank's number (`FT_WHO`) when it finds a tank, and an obstruction scan reports a tank as `OB_TANK`. The lock, `R_SCANLOCK`, keeps the tank in `FT_WHO` and the scan it came from in the high nibble (`LK_OBJECT`, `LK_ENEMY`, shifted by `LK_SHIFT`), or `FT_TANK` when what it locked was not a tank. A battle ends after `STALL_MAX` passes without action (`status.h`).

  Every constant register index uses these names, including the register arguments of `INVGet`, `INVSet`, `doscan`, `repair` and `tnkhurt`, and the register tables.
- **P-code opcodes (`opcodes.h`).** The 108 opcodes, the index into `operand.c`'s `optab[]`, are named after the statement each one compiles, as `NEW_SYN.DAT` lists them: `OP_MOVEFWD`, `OP_IFENEMYFOUND`, `OP_BRANCH`, `OP_SET`, … up to `OP_BREAK`. `OP_END` is the zero byte ending a program (it resumes or restarts). `optab[NOPCODE]` lists one handler per line with its opcode.
- **Parser tokens (`tokens.h`).** A program word is its index into `txtres.c`'s sorted `cmdtab[]`: `W_BRANCH`, `W_THEN`, `W_EQ`, … (`NTOKEN` of them). The syntax files' marker bytes above the words are `SY_…` (`SY_OPTIONAL`, `SY_VAR`, `SY_LABEL`, `SY_PCODE`, …), and a token's high byte is its class, `TC_WORD`, `TC_SYSVAR`, `TC_LABDEF`, `TC_NAME` or `TC_VALUE`. The word tables `gcmdlst[]`, `varword[]` and `relword[]` (the comparison words, formerly `sysvar`) are written with the names.
- **Button panel and syntax files (`buttons.h`, `syntax.h`).** `BUTTONS.DAT`'s layout (`BT_SIZE`, `BT_NINDEX`, `BT_TEXT`), its record types (`BT_CMD`, `BT_VARLIST`, `BT_TEMPLATE`, otherwise a rows-by-columns panel), the bytes of its label runs (`BT_PHRASE`, `BT_TITLEEND`, `BT_LASTDIGIT`, `BT_LASTARG`) and the fields of `butword`, the instruction the panel builds (`BW_LEVEL1` … `BW_LEVEL4`, `BW_FIELD`, `BW_NONE`, `BW_ADDLO`/`BW_ADDHI`). The field counter's values say which pad is shown (`BM_NUMBER`, `BM_DIR`, `BM_VAR`), and the button values have names too (`BN_NUMVAR` and `BN_DIRVAR` for the pads' VAR buttons, `BN_CONST`, `BN_SEARCH`, `BN_TITLE`, …). `syntax.h` gives `NEW_SYN.DAT`'s size and text offset (`NS_SIZE`, `NS_TEXT`).
- **Dialogs (`dialog.h`).** A screen builds its dialog with `dlgadd()`, a zero-terminated list of tags and their values, runs it with `dlgrun()`, and changes an item later with `DLItem(item, tag, value)`. Items are numbered from 0 in the order they are added, and `dlgrun()` returns the number of the item that ended the dialog. Every tag is also a message: `DLItem()` and `dlgeach()` hand it to the item's procedure, and `dlgproc()`, the procedure every item type falls back on, carries it out. The names:
  - **Item types** open a new item: `DI_BUTTON`, `DI_RADIOGRP` (heads the radio buttons after it), `DI_RADIO`, `DI_CHECK`, `DI_AREA` (a click area), `DI_TEXT`, `DI_KEY` (keys for a callback) and `DI_PROC` (an item with its own procedure).
  - **Messages** to an item procedure: `DM_INIT`, `DM_DRAW`, `DM_HIT`, `DM_PRESS`, `DM_RUN` (call the item's callback), `DM_KEY`, `DM_END` and `DM_HOLD` (a held button repeats). An area item with `DS_ALT` passes the hit test and the press to its callback as the negated messages `AM_HIT`, `AM_MARK` (flip a part's highlight) and `AM_RUN`; `butproc()` and `varproc()` are such callbacks.
  - **Flags** in `di_flag`: `DF_DISABLED`, `DF_HIDDEN`, `DF_ON` (ticked, chosen or repeating), `DF_HILITE`, `DF_EXIT` (choosing it returns from `dlgrun()`), `DF_CLOSE` (and ends the dialog), `DF_ALT` (a per-type variant) and `DF_DRAWN`. The `DS_…` tags set a flag and the `DC_…` tags clear it.
  - **Fields**: `DA_POS`, `DA_H`, `DA_W`, `DA_TEXT`, `DA_IMG`, `DA_COLOR`, `DA_CALL`, `DA_VAR`, `DA_KEY`/`DA_KEY2`, `DA_CURSOR`, `DA_TYPE` and `DA_PROC`, and `DA_END` ends the list. An item type may read a field its own way. Such a tag has a name for each use: tag 32 is a button's key (`DA_KEY`) but a list's position (`DA_VALUE`), and tag 42 an area's height or a list's length (`DA_H`), a button's disabled colour (`DA_CHOSEN`), a pop-up's least width (`DA_MINW`) or a radio button's extra hit width (`DA_PAD`). `DA_W` is an area's width, a list's range or a pop-up's choice.
  - **Values** of those fields have names wherever the number is a code rather than a size or a position:
    - **Tiles** (`DA_IMG`). A tile is `IMG(set, n)`, tile `n` of the tile library loaded as `set`; `IMG_SET()` and `IMG_NUM()` take it apart, and 0 means the item type's own tile. In `ALWAYS.TLB`, set 0: `IMG_BUTTON` (14) is the 128-pixel button, `IMG_SHORT` (42) the 64-pixel one every dialog asks for, and `IMG_RADIO` (16) and `IMG_CHECK` (21) the radio button and the check box. `dlgbox()` draws the tile plus a state: `IMG_ON` (on, or pressed), `IMG_DIM` (disabled) or `IMG_LIT` (highlighted, plus `IMG_ON` when on). A scroll bar (`tmlist`, `sldhit`, `slddraw`) is drawn from the same set: the arrows `IMG_UP`, `IMG_DOWN`, `IMG_RIGHT` and `IMG_LEFT` (pressed: `+ IMG_ON`), and the thumb and trough of a bar that runs down (`IMG_VTHUMB`, `IMG_VTROUGH`) or across (`IMG_HTHUMB` and `IMG_HTROUGH`). The thumb that runs across comes in `IMG_NPHASE` (8) tiles, one per phase, so it can sit on any column: `IMG_HTHUMB + IMG_PHASE(column)`, where `IMG_PHASE()` keeps the column's low three bits. When the thumb moves, `slddraw.c` repaints the trough where it was, lined up with the trough's tiles: `SNAPX(p, w)` is the tile column that pixel `p` falls in for tiles `w` wide (`TROUGHW`, or `WIDE * TROUGHW` on a display 600 or more pixels wide), and `ROWS_400`, `ROWS_300` and `ROWS_LOW` give the vertical tile heights on each screen height. A scroll bar tells its callback how far to move (`slider.h`): `SL_BACK` or `SL_FWD` for an arrow (one line), `SL_PAGEBACK` or `SL_PAGEFWD` for a click in the trough (one page, which each callback sizes itself: the rows shown, `BS_NROWS`, `SS_NROWS`, `TS_POOLROWS` or `fsrows - 1`; the editor window's `ED_ROWS - 1`; `SB_PAGE` battles; and in the terrain editor's `tectstp[]` the map view's `MAPVIEW` squares, the palette's `TE_PALVIEW` rows or `TE_BLKVIEW` block), and `SL_NOSTEP` after a drag, which has already stored the value. `sldhit()` takes `SL_NOTILE` for a trough click, which has no arrow tile. The position and battle screens' compass buttons (`posset.c`'s `gridflg[]`) reuse the four arrows for the straight directions and take the diagonals and the centre from `POSIT.TLB`, loaded as set `POSIT_SET`: `PT_NE`, `PT_SE`, `PT_SW`, `PT_NW` and `PT_CENTRE`. A tile's `th_type` byte (`tile.h`) holds its format, `TY_…`, in the low nibble (`TY_KIND`): the plain and masked bodies `TY_COPY`, `TY_COPYB`, `TY_MASK` and `TY_MASKB`, the packed `TY_RLE` and `TY_PACKED`, the composites `TY_COMP` and `TY_COMP6`, and the split bodies `TY_TALL` and `TY_SPLIT`, whose halves `Trender()` draws with `TY_MONO` for one plane.
    - **Colours** (`DA_COLOR`). A label colour is `INK(fg, bg)`, the foreground plus the background shifted by four, as `txtcolr()` takes it. In `ALWAYS.TLB`'s palette, `INK_LABEL` (colour 1 on 13) is every button's label, white on the teal face. A button keeps the colour for its disabled state (`DA_CHOSEN`), and the screens disable the button of the current choice (the designer's page, the Duplicator's category, the position screen's team), so `INK_CHOSEN` (2 on 13, dark red) marks the selected button, drawn pressed. A label without a colour falls back to `TX_INVERSE`, or `INK_DIMMED` when disabled (`txtprnt.h` names `txtcolr()`'s codes `TX_NORMAL`, `TX_INVERSE`, `TX_GREY`). The palette is named in `colours.h`, `CLR_BLACK` … `CLR_CYAN`, and `fillrec()` takes those names too, with `CLR_XOR` (and `CLR_INVERT`, the XOR highlight) for exclusive-or. Text drawn with `prntat()` or `ctrtext()` uses `INK_TEXT` (black on white), `INK_HEADING` (blue on white) and `INK_DIMMED`.
    - **Keys** (`DA_KEY`, `DA_KEY2`), as `keymatch()` reads them: a character matches that key in either case (`'y'`, `'['`, `' '`), `DK_RETURN` matches Return or Enter, `DK_ESC` Esc or the backquote, `DK_ANY` any key, `DK_F(n)` the function key Fn, and `DK_NONE` nothing.

    - **Sizes** (`DA_H`, `DA_W`) are named in the screen's header beside its item numbers: a scroll bar's length and range (`ED_LISTLEN`, `SB_BARLEN` and `SB_NBATTLE`, `TE_NMAPPOS`, `TE_NTILEROW`, `TE_NBLOCK`, …), an entry field's height and width (`ED_TEXTH`/`ED_TEXTW`, `OD_FIELDH`/`OD_FIELDW`, `LG_FIELDH`/`LG_FIELDW`, `FL_NAMEH`/`FL_NAMEW`, …) a pop-up's least width, set with `DA_MINW` (`FP_PATHW`, `FP_DRIVEW`, `FL_DRIVEW`), and a click area's height and width, in half cells like the positions (`BS_TANKSH`/`BS_TANKSW`, `ED_PANELH`/`ED_PANELW`, `OD_BRANCHH`/`OD_BRANCHW`, `SS_FIELDH`/`SS_FIELDW`, `TS_POOLH`, `TS_TEAMH` and `TS_LISTW`, `TE_MAPH`/`TE_MAPW`, `RS_VARSH`/`RS_VARSW`, `FP_FILESW`, …). Sizes computed at run time stay expressions: a title's width, `TITLEW(strlen(titlbuf))` (the text and a character either side), and the file list's height, `rows * CHR`. A list's range is computed as entries − rows shown + 1, and the rows shown are named too: `BS_NROWS` (the battle screen's tank list, rows `BS_ROWH` half cells high), `SS_NROWS` (the other tanks), and `TS_POOLROWS` and `TS_TEAMROWS` (the team screen's panels, which also fill `lists[]`). `commons.h`'s `NTANK` is the roster's size, 15 tanks, which `simcpu`'s arrays, `tkclock[]` and the roster loops use. Each tank's `tkteams[]` byte holds its team in the low nibble (`TEAMOF(i)`: `TEAM_NONE`, `TEAM_1` or `TEAM_2`, which also index `simstat.tmlive[]`) and its place within the team in the high one (`PLACEOF(i)`, shifted by `TM_PLACE`). Headings run clockwise from `DIR_N` to `DIR_NW`; `DIR_MASK` wraps them, `DIR_BACK` turns one round, `DIR_DIAG` marks a diagonal, and `dirto()` reports north as `DIR_COUNT`.

    - **Positions** (`DA_POS`, and the corner that opens a button, area or label) use the anchors in `coords.h`; see *Screen coordinates* below. The Save-changes question (`savechg.c`):

    ```c
    dlgadd(DI_PROC, tnkinfo,
           DI_BUTTON, AT_MID(8), AT_MID(20), "Cancel", DA_IMG, IMG_SHORT,
           DA_COLOR, INK_LABEL, DS_CLOSE, DA_KEY, DK_ESC,
           DI_BUTTON, AT_MID(-12), AT_MID(20), "Yes", DA_IMG, IMG_SHORT,
           DA_COLOR, INK_LABEL, DS_CLOSE, DA_KEY, 'y', DA_KEY2, DK_RETURN,
           DI_BUTTON, AT_MID(-2), AT_MID(20), "No", DA_IMG, IMG_SHORT,
           DA_COLOR, INK_LABEL, DS_CLOSE, DA_KEY, 'n', DA_END);
    ```

  Item numbers have names too, in the header of the module that builds the dialog, because other modules address its items: `tnkpane.h` (the file pane's items, `fsitem + FP_SCROLL`, …), `filesel.h`, `dupscr.h`, `simset.h`, `teamsel.h`, `chasscr.h`, `authscr.h`, `btlscr.h`, `posset.h`, `logdlg.h`, `edtloop.h`, `srchdlg.h`, `runsim.h`, `terscr.h`, `savechg.h`, `prnask.h` and `setbatl.h`. They cover `DLItem()`, `DLGet()` and `dlgeach()`, `dlgrun()`'s result and the callbacks that switch on their own item number. The simulation setup's `curlist` and `curfld` hold item numbers as well (`SS_FILES`, `SS_TANKS`, `SS_PRIMARY` … `SS_FIELD`).

  Each `dlgadd()` call lists one item per line. The editor screen (`edtloop.c`):

  ```c
  dlgadd(DI_PROC, dlgnul, DS_EXIT,
         DI_PROC, tnkinfo,
         DI_PROC, tmlist, DA_POS, AT(18), AT_FAR(-12),
         DA_H, ED_LISTLEN, DA_W, edtopln(), DA_VAR, &edscrl,
         DA_CALL, edvscrl,
         DI_PROC, edarea, DA_POS, AT(13), AT(8), DA_H, ED_TEXTH,
         DA_W, ED_TEXTW,
         DI_AREA, AT_FAR(-27), AT(0), 27, 160, DA_CALL, butproc,
         DS_ALT, DA_END);
  ```
- **Screen coordinates (`coords.h`).** Every drawing and dialog call takes its corner as a logical coordinate, which `scalexy()` in `keyget.c` converts to pixels. That way one layout fits all three resolutions. A value up to 1000 is pixels. Anything larger counts cells from an anchor, and a cell is 8 pixels (4 in low resolution). The screens almost always count half cells:
  - `AT(n)` counts from the top or left edge (8000 + n).
  - `AT_FAR(n)` counts back from the bottom or right edge (10000 + n, with n ≤ 0).
  - `AT_MID(n)` counts from the centre (12000 + n).

  The whole-cell forms are `CELL(n)`, `CELL_FAR(n)` and `CELL_MID(n)`; the status line in `prntat.c` is the only user. An extent added to a corner by `scalrel()` or `scrlrec()` is `HALVES(n)` (4000 + n). The names replace the literals in `dlgadd()` and `DLItem(…, DA_POS, …)`, in the drawing calls (`Tdraw`, `fillrec`, `prntat`, `pnltitl`, `ctrtext`, `hilite`, `winset`, `tnkpane`, `unscale`, …), and in the variables and tables that hold a position (`lists[]`, `drvmenu`, the scanner's and the map's corners). Where a position is computed, only the constant is named: `AT(57) + (cursel - othtop) * CHR`. `CHR` is a character's width and a text line's height, 4 half cells, and text rows and columns scale by it (`CHRSH` where the code shifts). In pixels a glyph is `GLYPH_W` wide (`GLYPH_W_LOW` in low resolution) and `GLYPH_H` high (`GLYPH_H_MONO` in high resolution), as `drwchar()` draws it (`drwchar.h`). The anchors' bases are named too (`CO_CELL`, `CO_CELLFAR`, `CO_CELLMID`, `CO_HALF`, `CO_HALFFAR`, `CO_HALFMID`, and `EX_CELL`/`EX_HALF` for extents), and so is the `CO_SPAN` either side of a base that the decoders `scalexy()`, `scalrel()` and `unscale()` accept, and the cell's size in pixels, `CELLPX` or `CELLPX_LOW`.
- **Tile groups (`tile.h`).** `TLoad(disk, name, group)` loads a tile library into one of six slots, and `Tfree(group)` releases it. Every screen fills the slots the same way: `TG_ALWAYS` (ALWAYS.TLB, the dialogs' tiles), `TG_SCREEN` (the screen's own library), `TG_PANEL` (its panels: MAINSCR, COMBAT, POSIT or TEREDIT; `posset.h`'s `POSIT_SET` is this group), `TG_TERRAIN`, `TG_TANKS` and `TG_IOBOX`. The `TLoad` and `Tfree` calls use the names, and so do the group arguments of `Tdraw`, `Trect`, `Tmouse` and `TPallette`. The mouse pointers `Tmouse` sets from ALWAYS.TLB are `PTR_ITEM` (over a dialog item or menu entry), `PTR_IDLE` (over nothing; on the ST the same hand), `PTR_BUSY` (the hourglass during disk work) and `PTR_BLANK` (while a message box is up). A dialog item can set its own pointer in `di_cursor`, the field `DA_CURSOR` sets. `mouhide()` and `moudraw()` pair around anything that draws: the cursor is lifted when it overlaps the rectangle, and otherwise only the VBL's redraw is held off. `moufreeze()` (`mouhide.h`) asks for that second case with an empty rectangle, which is what `scrcopy()` and `scrflip()` need while they move whole screens. The tiles drawn from them have names too:
  - **Backdrops:** tile 0 of every screen and panel library is its backdrop, `TL_BACKDROP`.
  - **ALWAYS.TLB:** the plate under every screen (`AL_BACKDROP`), the message box (`AL_BOX`), text fields (`AL_FIELD`, `AL_SHORTFIELD`), title-bar ends (`AL_TITLEL`, `AL_TITLER`) and `AL_PLATE`.
  - **TANKS.TLB:** hulls, turrets and scanner arcs in eight directions (`TNK_BODY`, `TNK_TURRET`, `TNK_SCAN`), plus `TNK_SHOT` and `TNK_BLAST`.
  - **TERRAIN.TLB:** its squares are also `fldmap` codes. The ones the simulation writes are `TR_CRATER`, `TR_STUMPS`, `TR_BLAST`, `TR_EDGE`, `TR_HQ` and `TR_HQRUIN`. `terrtyp[]` sorts every code into a class, `TT_ROAD`, `TT_GROUND`, `TT_WATER`, `TT_DEBRIS`, `TT_TREES`, `TT_HOUSE` or `TT_WALL`. From `TT_DEBRIS` up a square stops shots; from `TT_TREES` up it also blocks sight.
  - **Screen libraries:** named in their screens' headers, e.g. `EDT_PANEL`, `DBG_RULE`, `CB_NUMBOX`, `PRO_STAMP`, `PT_PANEL`, `TED_TILES`/`TED_BLOCKS`, `IO_BOX`/`IO_SAVEBOX` and the retina scanner's `ST_EYE`, `ST_FOCUS`, `ST_RETINA`.
- **Splash screen (`splanim.h`).** SPLASH.TLB's tiles are the backdrop `SPL_BACKDROP` and the bases of the animated pieces `splanim()` draws over it: the operator (`SPL_OPERATOR`), the beam (`SPL_BEAM`), and the lamps, bars and strips on the ceiling and console (`SPL_CEILING`, `SPL_BLUELAMP`, `SPL_CYANLAMP`, `SPL_CROSSES`, `SPL_YELLOW`, `SPL_REDBAR`, `SPL_GREENBAR`, `SPL_BUTTON`, `SPL_CONSOLE`, `SPL_RAINBOW`, …). A frame is its base plus a phase, and the wave tables in `sndload.c` list their frames the same way. The four phase counters wrap at `NPHASEA`, `NPHASEB`, `NPHASEC` and `NPHASED` (`sndload.h`), which also size the wave tables (`wavea` is `WAVE_LEAD` longer, because the blue lamp column reads it ahead). A slower piece shifts its counter right by `PH_HALF` (a frame every two phases) or `PH_QUARTER` (every four). How each piece follows its counter is named as well: frame counts (`SPL_NBEAM`, `SPL_NGREEN`, `SPL_NCONSOLE`, `SPL_NBLUE`), the phase where the red glow is longest (`SPL_REDPEAK`) and where all the cyan lamps are lit (`SPL_CYANTOP`), the second console row's delay (`SPL_CONLAG`), and each blue lamp row's lead on the wave (`SPL_BLUEAHEAD(r)`). OMEGA.TLB, which the title sequence loads into `TG_ALWAYS`, holds a wire-frame tank seen from `OM_NVIEW` (8) angles as it turns (`OM_TANK + n`) and the logo `OM_LOGO`; The title sequence holds `OM_FRONT` and `OM_PROFILE` for `OM_HOLD` frames between turns, and the logo for `OM_LOGOHOLD`. `splchar(n)` shows view `n`, or the logo for `OM_SHOWLOGO` (with the tone, page flip and pause a view gets) or `OM_DRAWLOGO` (drawn only).
- **Sound (`sndfrq.h`).** `sndfrq(voice, period, volume)` programs one YM2149 voice: `SV_A`, `SV_B`, `SV_C` or `SV_NOISE`, a volume from `SND_OFF` to `SND_FULL`, and a tone period, which on the ST's 2 MHz clock is 125000 / Hz. The title sequence's ticks are `NOTE_A5` (880 Hz), played when the view repeats or the logo shows, and `NOTE_A3` (220 Hz), played for a new view. `beep()` plays `NOTE_A4` (440 Hz); `dtone()`, the retina-scan box's waiting tone, sweeps up from `NOTE_A4` to `NOTE_A6` (1760 Hz), the period falling `DT_STEP` a tick, and starts again; and `bonk()`, the refusal tone, plays `NOTE_E5` (661 Hz) on `SV_C`. The digitised effects are sample groups `SG_TERMINAL` … `SG_WINLOOP` (`sndload.h`), which `play_sound_effect()` takes as (group, offset, duration, voices) entries ending in `SND_END`. `sndfx()`'s effects are `SFX_TURRET`, `SFX_TURN`, `SFX_MOVE`, `SFX_CRASH`, `SFX_BLAST`, `SFX_SHOT + kind` and `SFX_BEAM`. `ym.h` names the YM2149's registers (`YM_TONE`, `YM_NOISE`, `YM_MIXER`, `YM_VOLUME`, written as `YM_WR(r)`) and the mixer settings `MIX_TONES`, `MIX_NOISE` and `MIX_OFF`.
- **Screens (`commons.h`).** `main()` is a state machine over the screens: each screen function takes the number of the screen before it and returns the next, and `SCR_QUIT` (20) ends the game. The screens are `SCR_LOGIN`, `SCR_MAIN` (also the default), `SCR_EVAL`, `SCR_SIMSET`, `SCR_POSITION`, `SCR_TEAMS`, `SCR_DESIGN`, `SCR_CHASSIS`, `SCR_EDITOR`, `SCR_AUTH`, `SCR_TEST`, `SCR_TERRAIN`, `SCR_SIM`, `SCR_BATTLE`, `SCR_DUP`, `SCR_VERIFY` and `SCR_PROMO`. While a screen runs, `nxtscr` is `NX_STAY`. A menu or button sets it to the next screen, to `NX_REPAINT` to paint the screen again, or to `NX_REDIALOG` to set up only its dialog again. The three simulation screens share `runsim(scr, mode)`, and `simmode` keeps the mode: `SM_SIM`, `SM_EVAL` or `SM_TEST`. An evaluation always runs `RS_NEVAL` (10) battles; a simulation runs `nbattle`, the count set on the battle screen. Each mode puts its own menu on the bar at `RS_MENU` (`MNU_SIM`, `MNU_EVAL` or `MNU_DEBUG`; `menu.h` names all fifteen of `mnutab[]`'s menus, which every `mnubar()` call now uses). The items are `SN_…` (Simulation), `EV_…` (Evaluation) and `DB_…` (Debugger), and `batmenu()` switches on `RS_KEY(simmode, item)`. The other screens' menus are named in `menu.h` too:
  - **Bar positions** (`MB_…`): what `mnusel() >> 8` returns and what `mnuitem()` takes first. They depend on the bar. The main screen has `MB_EMPLOYEE`, `MB_SIMULATE` and `MB_DESIGN`. The design screens have `MB_CYBERTANK`, `MB_CAPEDIT` and `MB_CAPSULE`. The setup screens have `MB_SETUP`, the duplicator `MB_DUP`, and the battlefield editor `MB_FIELD`, `MB_BLOCK` and `MB_FIELDEDIT`. `MB_DESK` always comes first.
  - **Items**, one prefix per menu: `DSK_`, `EMP_`, `SMT_`, `DGN_`, `STP_`, `CYB_`, `CED_`, `CAP_`, `BFD_`, `BLK_`, `BED_` and `DPL_`. Every menu handler and every `mnuitem`/`mnuitms`/`mnuqry` call uses them.
- **Options and documents.** `optword`'s bits are named in `options.h`, which `optchk.h` and `optset.h` include: `OPT_NOGRAPH`, `OPT_SATVIEW` and `OPT_NUMBERS` for the battle display, which `dspmode()` sums up as `DV_CLOSE`, `DV_FIGURES` or `DV_SATELLITE`; `OPT_TERRED`, `OPT_BLOCKS` and `OPT_PLOP` for the battlefield editor. `optinit()` also sets `OPT_B5` and `OPT_B6`, which nothing reads. `prtkind` holds the kind of document open, `PK_NONE`, `PK_DESIGN`, `PK_CAPSULE`, `PK_FIELD`, `PK_SIM`, `PK_EVAL`, `PK_SAVEDSIM` or `PK_SAVEDEVAL` (`commons.h`); `chksave()` saves by it and `prncovr()` titles by it.
- **Files (`fileact.h`).** A file's disk is `DISK_SYSTEM`, `DISK_OPS` or `DISK_USER` (`fileproc`, `TLoad`, `grpload`), and `fileact()` opens it `FA_READ`, `FA_UPDATE`, `FA_CREATE`, `FA_RECREATE` or `FA_DELETE`. Record and copy lengths are written as `sizeof` of the object read, written or cleared, except in `rdbatl.c` and `rstbatl.c`, where `sizeof` changes the code.
- **Messages (`btxres.h`).** The screens load a BTX text file into group `BTX_TEXT`: ERRORS.BTX while authorizing, MESSAGES.BTX on the main screen. The error texts are `ER_…`, each with its message beside it, and the parser's `preserr()` calls use them; a message with a verify and an authorize form is written `ER_NOAI + save`. MESSAGES.BTX is the login banner and greeting (`MS_BANNER`, `MS_HELLO`, …) and three runs the main screen draws from at random, `MS_NEWS`, `MS_MEMO` and `MS_MOTTO`, each with its count (`MS_NNEWS`, …).
- **Tank parts and weapons (`tnkrec.h`).** The chassis choices index `parts[]`, a design's `cybpart[]` and a tank's `tr_part[]` as `PART_CLASS`, `PART_FUEL`, `PART_DRIVE`, `PART_WEAPON`, `PART_SCANNER` (and `PART_SPECIAL` for `parts[]`'s special items). The weapons are `WP_NONE` … `WP_NUKE`. `dofire()` turns a weapon into a shot kind, `SH_SHELL`, `SH_GAUSS`, `SH_PLASMA` or `SH_BEAM`, which picks its sound and picture.
- **Battlefield (`commons.h`).** `fldmap` is `MAPSIZE` squares each way, and its outer ring (row or column 0 or `MAPLAST`) is the wall. A square's byte is its terrain code (`FM_CODE`), with `FM_TANK` set while a tank stands on it; in the editor, the same bit marks the square. `POS_NONE` is a team with no start square, and `LV_UNSET` a `lastval[]` entry not yet drawn. `lastval[]` caches the status panel's `NLASTVAL` fields (`statdrw.c`): the first `NGAUGE` are the gauges and `LV_TANK` the tank's name, which the register page skips (`varshow.c`). The panel's direction lamps show heading 0 as lamp `DIR_COUNT` (north), and its battle and win counters have two digits (`CNT_TWODIG`).
- **Map view (`commons.h`).** The tactical map shows `MAPVIEW` (9) squares each way, centred on `currow`, `curcol`. `vwtop()` and `vwleft()` are the centre less `MAPVIEW / 2`. `inview()`, `drwfld()`, `fldrc()`, the terrain editor's fill and its page step use the name.
- **Syntax button panel (`butpanl.c`).** The grid shares out `PN_AREAH` by `PN_AREAW` half cells between buttons `PN_BTNH` high and a `PN_TITLEH` title band; a grid wider than `PN_WIDE` loses its outer gaps.
- **Retina scan (`retscan.h`).** `retscan()` takes `RET_VERIFY` after a login's password check and `RET_RECORD` when a new identification disk is made; Cancel on its dialogs is `LG_BUTTON2`.
- **Register pages (`shwcode.h`).** Each page's item list, `varlist[page]`, holds register numbers and the special rows `VL_END`, `VL_GAP`, `VL_SHLD`, `VL_LOCK`, `VL_LSTN` (the Listener's state), `VL_NAME` and `VL_PROC` (the program variable the pc is in); `varshow()` draws them and `varproc()` walks them.
- **Terrain editor modes (`terscr.h`).** `temode` is `TEM_TILES` or `TEM_BLOCKS` (the Terrain menu's choice), and `teplop` is the Edit menu's tool, `TEP_COPY` or `TEP_PLOP`; `tesetmd()` and `tepen()` set them.
- **Terrain editor undo (`terscr.h`).** `teuop` is the last undoable operation, named after the Edit menu's labels: `UO_FILLMAP`, `UO_CLEARMAP`, `UO_FILLSCR`, `UO_TILEPLOP`, `UO_PEN`, `UO_BLOCKPLOP`, `UO_CLEARBLK` and `UO_COPYBLK`, or `UO_NONE`. Undoing one adds `UO_UNDONE`, and the menu then offers "Redo …" instead; `teundmn()` switches on both forms.
- **Keys (`keyget.h`).** `keyget()` returns a key's ASCII code, or a code from 256 up for a key that has none. The numeric keypad's digits read as `K_SPECIAL` (256) plus a compass direction, clockwise from `K_KP9` (north-east) to `K_UP` (north, keypad 8). Keypad 5 is `K_KP5`, keypad 0 is `K_KP0`, and each arrow key gives the same code as the keypad digit that points its way: `K_UP`, `K_RIGHT`, `K_DOWN`, `K_LEFT`. Delete is `K_DELETE`, and F1–F10 are `K_F(1)`–`K_F(10)`. `keyget.c` names the scan codes it tests (`SC_UP`, `SC_DOWN`, `SC_LEFT`, `SC_RIGHT`, `SC_F1`–`SC_F10`); a digit whose scan code is above `SC_DOWN` counts as a keypad digit. The editor, the list and file panes, the battle and simulation screens, and `posset.c`'s direction grid use the names.
- **Editor buffers (`editor.h`).** `edbinit()` carves `mempool` into four buffers, `EB_TEXTSIZE` bytes each for the first three and `EB_FIELDSIZE` for the last:
  - `EB_TEXT` is the text being edited, `EB_CLIP` the clipboard, and `EB_FIELD` the one-line entry field.
  - Buffer 2 has three owners, so it has three names: `EB_UNDO` (the undo copy), `EB_LIST` (the file pane's list) and `EB_ALTFIELD` (the ID dialog's second field).
  - The two windows are `WIN_PANE` and `WIN_LINE`, and a window showing nothing is `EB_NONE`.
  - A buffer's six marks are `MK_START`, `MK_END`, `MK_POINT`, `MK_TOP`, `MK_ANCHOR` and `MK_TEMP`.
  - `edfmt(filter, length)` takes `EF_TEXT`, `EF_FIELD` or `EF_NAME` and a limit, `EDLEN_TEXT`, `EDLEN_CAPSULE`, `EDLEN_FIELD` or `EDLEN_NAME`.
  - A re-wrapped line breaks with a newline and two `ED_WRAP` bytes.
- **Editor commands (`edcmds.h`).** `edcmd`, `undocmd` and `redocmd` hold the Undo menu's command codes, `EC_NONE`, `EC_CUT`, `EC_PASTE`, `EC_TYPING`, `EC_CLEAR`, `EC_SELECT`, `EC_REDO`, `EC_INSERT` and `EC_REPLACE`. They are byte variables, so the codes are `#define`s rather than an enum.
- **System variables and hardware.** `sysvars.h` names the TOS variables the C code reads or writes directly (`NVBLS`, `VBLQUEUE`, `CONTERM`, `NFLOPS`, `HZ_200`). The assembly names its hardware with `equ` symbols under Atari's names: the floppy controller's DMA registers (`diskctl`, `dmamode`, `dmahigh`, `dmamid`, `dmalow`), the YM2149 (`giselect`, `giwrite`), the MFP (`gpip`) and `flock`.
