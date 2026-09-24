# OMEGA.PRG — how the program is built

One GEMDOS executable holds all of it: the screens, the text editor, the
in-game compiler, the battle engine, the dialog and menu toolkit, the tile
renderer, the sound driver and the file layer.

Everything below is read out of the byte-identical C reconstruction in
[`../recon/omega/`](../recon/omega/) (`make -C recon omega-prg` rebuilds
the original executable from it). An address in a C file's header is a
text-segment offset; add 0x10000 for the same address in Ghidra.

## The image

| Field | Value |
|---|---|
| magic | `0x601A` |
| text | `0x30B90` (199,568 bytes) |
| data | `0x058F8` (22,776) |
| bss | `0x04B68` (19,304) |
| symbol table | 0 (stripped) |
| file | 233,651 bytes |

The text segment holds about 1,040 functions (it has 1,037 `link a6`
prologues); the reconstruction carves them into 417 C files and a handful
of assembler modules. There is no AES and
no VDI: the only OS calls are GEMDOS (trap 1), BIOS (trap 13) and XBIOS
(trap 14), through `osbind.h`. The startup glue is Origin's own
(`crunts1.s`, `startup.c`), not the Alcyon kit's `apstart.s`.

The toolchain was Alcyon C (Digital Research's Atari ST developer kit)
with the `optimize` peephole pass on, assembled with `as68`. The
consequences that show in the source: `int` is 16 bits, external names are
significant to 8 characters, the declarations are K&R, and a function that
returns a truth value leaves it in the condition codes. The evidence and
the exact flag sets are in [`../recon/FINDINGS.md`](../recon/FINDINGS.md)
and in each C file's header comment.

## The screen loop

`main()` in `omega.c` brings the subsystems up, runs one loop, and takes
them down:

```c
prev = cur = SCR_LOGIN;
while (cur != SCR_QUIT) {
        switch (cur) { ... nxt = <screen>(prev); ... }
        prev = cur;
        cur = nxt;
}
```

Each screen function takes the number of the screen before it and returns
the number of the next one. The switch is a compiler-generated jump table
whose default is `mainscr`, so an unknown code lands on the operations
screen. `SCR_QUIT` (20) leaves the loop and the program ends in `Pterm(0)`.

The screen numbers are `commons.h`:

| # | Constant | Function | Libraries it loads |
|---|---|---|---|
| 1 | `SCR_LOGIN` | `login.c` | START |
| 2 | `SCR_MAIN` | `mainscr.c` | MAINSCR |
| 3 | `SCR_EVAL` | `runsim(prev, SM_EVAL)` | DEBUG, COMBAT, TERRAIN, TANKS |
| 4 | `SCR_SIMSET` | `simset.c` | SIMULAT |
| 5 | `SCR_POSITION` | `posset.c` | DEBUG, TERRAIN, POSIT |
| 6 | `SCR_TEAMS` | `teamsel.c` | TEAM |
| 7 | `SCR_DESIGN` | `dsgscr.c` | MAINSCR |
| 8 | `SCR_CHASSIS` | `chasscr.c` | CHASSIS |
| 9 | `SCR_EDITOR` | `editscr.c` | MAINSCR, EDIT |
| 10 | `SCR_AUTH` | `authscr.c` `authvfy(n, -1)` | MAINSCR, EDIT |
| 11 | `SCR_TEST` | `runsim(prev, SM_TEST)` | DEBUG, MAINSCR, TERRAIN, TANKS |
| 12 | `SCR_TERRAIN` | `terscr.c` | DEBUG, TERRAIN, TEREDIT |
| 13 | `SCR_SIM` | `runsim(prev, SM_SIM)` | DEBUG, COMBAT, TERRAIN, TANKS |
| 14 | `SCR_BATTLE` | `btlscr.c` | DEBUG, TERRAIN, POSIT, TANKS |
| 15 | `SCR_DUP` | `dupscr.c` | DUP |
| 16 | `SCR_VERIFY` | `authscr.c` `authvfy(n, 0)` | MAINSCR, EDIT |
| 17 | `SCR_PROMO` | `promo.c` | PROMO |

ALWAYS.TLB and IOBOX.TLB are loaded once in `main()` and stay for the
whole run; everything else is loaded and freed by the screen that uses it.

### How a screen ends

A screen never returns directly from its event handler. It sets the global
`nxtscr` (`commons.h`) and the loops unwind:

| Value | Meaning |
|---|---|
| `NX_REDIALOG` (−2) | build this screen's dialog again |
| `NX_REPAINT` (−1) | paint this screen again from the top |
| `NX_STAY` (0) | keep running |
| 1…17 | the next screen |
| `SCR_QUIT` (20) | leave the game |

The shape every screen uses, from `dsgscr.c`:

```c
do {                                    /* repaint */
        ... draw the backdrop, menus and static text ...
        do {                            /* re-dialog */
                dlgnew(); dlgadd(...);
                nxtscr = NX_STAY;
                while (!nxtscr) { dlgrun(0L, 0L); menucmd(SCR_DESIGN); }
                dlgend();
        } while (nxtscr < NX_REPAINT);
} while (nxtscr < 0);
```

A screen without the inner loop repaints on `NX_REDIALOG` as well.

## Dialogs

`dialog.h` defines one 32-byte item, and a screen's dialog is an array of
at most `NDLGITEM` = 24 of them (`dlgitems[24]` in `dlglist.c`, pointed at
by `dlgbase`). There is no resource file: a dialog is built at run time
from a variadic argument list.

- `dlgnew()` starts a fresh list.
- `dlgadd(tag, ...)` walks its arguments. Tags 1–8 open a new item
  (`DI_BUTTON`, `DI_RADIOGRP`, `DI_RADIO`, `DI_CHECK`, `DI_AREA`,
  `DI_TEXT`, `DI_KEY`, `DI_PROC`), 16–22 (`DS_*`) set a flag bit, 24–30
  (`DC_*`) clear one, 32–44 (`DA_*`) store one field. `DA_END` ends the
  list.
- `dlgdraw()` draws every item once; `dlgend()` sends `DM_END` to all of
  them.
- `dlgrun(arg, idle)` is the event loop. It calls `dlgpoll()` over and
  over, and the optional `idle` callback between polls; it returns the
  index of the item that was chosen, or whatever the idle callback returns.

Every item is a function pointer, `di_proc`, called as
`(*di_proc)(item, msg, ...)`. `dlgproc()` is the default; `dlgtype[]`
holds the procedure per item type. The messages (`dialog.h`):

| Message | Meaning |
|---|---|
| `DM_INIT` | sync the item with its variable, before drawing |
| `DM_DRAW` | draw it |
| `DM_HIT` | (y, x) — is the point on it? |
| `DM_PRESS` | track a press; true if released on it |
| `DM_RUN` | it was chosen — call `di_call` |
| `DM_KEY` | (key) — is this the item's key? |
| `DM_END` | the dialog is closing |
| `DM_HOLD` | still held; a repeating button fires |

`dlgpoll()` (`dlgpoll.c`) polls the mouse, finds the first item that
answers `DM_HIT`, tracks the press, runs the item, and sets the mouse
pointer from the item's `di_cursor` (or `PTR_ITEM`, or `PTR_IDLE` over
nothing). It then takes one key and offers it to every item as `DM_KEY`. A
click or a key that no item claims rings the bell. An item with `DF_EXIT`
makes `dlgrun()` return; `DF_CLOSE` ends the dialog as well.

Sliders (`slider.h`), lists (`dlglist`, `lstdraw.c`) and pop-up menus
(`mnuproc.c`) are all views of the same 32 bytes.

## Menus

The menu bar is the game's own, not GEM's (`menu.h`, `mnu*.c`). A `MENU`
is 20 bytes — title, item array, drop-down position, count, flags, border
tile pair, cached width — and a `MITEM` is 8: a printf format taking one
`WORD` argument, a keyboard equivalent and flag bits (`MI_DISABLED`,
`MI_HIDDEN`, `MI_CHECKED`, `MI_RULE`).

A screen calls `mnubar(n, ...)` to hang its menus on the bar, then
`mnuitem()`/`mnuitms()` to enable, disable, check or retitle single lines.
`mnusel()` returns the chosen line as `(menu << 8) | item`, which the
screen's handler picks apart:

```c
switch ((sel = mnusel()) >> 8) {
case MB_EMPLOYEE:
        switch (sel & 0xff) { ... }
```

There are fifteen menus in `mnutab[]` (`mnubar.c`), indexed by the `MNU_*`
constants in `menu.h`: Omega (the desk menu), Employee, Simulate, Design,
Evaluation, the simulation setup's Design, Cybertank, the capsule editor's
Edit, Capsule, Debugger, Battlefield, Block, the battlefield editor's
Edit, Simulation and Duplication.

`mainmnu.c` is the operations screen's handler and `menucmd.c` the one the
design screens share; the battle screens use `batmenu.c`, which switches
on `RS_KEY(simmode, item)` so that one handler serves the simulation, the
evaluation and the test run.

## The text editor

Four buffers carved out of the memory pool by `edbinit()`
(`editor.h`, `edbswap.c`, `dupmode.c`):

| Buffer | Size | Use |
|---|---|---|
| `EB_TEXT` | 5120 | the program or capsule being edited |
| `EB_CLIP` | 5120 | the clipboard; `INCLUDE` loads here too |
| `EB_UNDO`/`EB_LIST`/`EB_ALTFIELD` | 5120 | the undo copy, the file pane's list, or a dialog's second field |
| `EB_FIELD` | 15 | the one-line entry field |

Each buffer carries six marks (`MK_START`, `MK_END`, `MK_POINT`,
`MK_TOP`, `MK_ANCHOR`, `MK_TEMP`), each a byte position and a line number.
Two windows show them: `WIN_PANE` (the text, the file list, or a field)
and `WIN_LINE` (a one-line field). `edfmt(filter, length)` limits what may
be typed — `EF_TEXT` for program text, `EF_NAME` for a name with no spaces
or punctuation, `EF_FIELD` for any printable character.

`edcmd` (`commons.h`) holds the last edit command, and `undomnu()`
(`dsgscr.c`) retitles the Undo menu line from it: "Can't Undo", "Undo
Cut", "Undo Paste", "Undo Typing", "Undo Clear", "Undo Select", "Redo" or
"Undo Insert".

## The battle engine's place

The three battle screens are one function, `runsim(prev, mode)`
(`runsim.c`), with `mode` in the global `simmode`:

| Mode | Screen | What it is |
|---|---|---|
| `SM_SIM` | `SCR_SIM` | a simulation the player set up |
| `SM_EVAL` | `SCR_EVAL` | the clearance evaluation, always 10 battles |
| `SM_TEST` | `SCR_TEST` | the test run, with the variable pane and single-step |

`runsim()` reads `SCANTBL.DAT`, loads the tile libraries, sets the battle
up (`batlset()`, or `rstbatl()` when coming back from the position
editor), paints the panel, and then runs an ordinary dialog loop whose
idle callback is `simidle`. The engine itself is not the loop: `simexec()`
advances the battle by at least one opcode per call, `simover()` says when
the battle is finished, `endbatl()` scores it, and `batlcur` counts up to
`batltot`. All of that is in [SIM.md](SIM.md).

The test run adds Next/Prev buttons and a variable page over the same
machinery; `simstep` and the trace flag are the debugger's, and `shwcode()`
disassembles the next statement through `NEW_SYN.DAT`.

## Memory

There is no general heap. `main()` takes one block and everything
transient is carved out of it:

```c
if ((mempool = alloc(15376)) == 0)
        Error("Out of memory for BigBuff");
grpinit(79);
```

| User | What it holds |
|---|---|
| edit buffers | 5120 + 5120 + 5120 + 15 bytes laid end to end, 15,375 of the 15,376 (`edbinit`, `editscr.c`) |
| a battle | `scantbl` is the pool's first 1024 bytes (`rdscan.c`); the tank records start at `mempool + 1024` (`rdbatl.c`), one `struct tnkrec` of 170 bytes per tank followed by that tank's program. `tnkptr[t]` points at tank *t*'s record and `tnkptr[t+1]` just past its program; `ldtnk.c` refuses a tank that would run past `mempool + 15360 + 16` |
| a test run | the tested tank's symbol table at `mempool + 0x2800` (`pvarset.c`) |
| the terrain editor | the block buffer and the two undo blocks, 1000 bytes apart (`terscr.c`) |
| the duplicator | one file at a time, up to 10,240 bytes (`dupmode.c`) |

The uses never overlap in time — the editor's buffers are the battle's
tank records.

Everything loaded from disk as a numbered resource goes through the group
system (`grpmem.c`, `tlib.c`): at most `NGROUPS` = 30 groups, each with an
offset table of up to 97 elements (`toffset[][97]`, `commons.h`), an LRU
list, and `grppurg()` to drop an unreferenced group when the table is
full. `TLoad(disk, name, group)` loads a `.TLB` into one of the six tile
slots (`tile.h` `TG_ALWAYS`…`TG_IOBOX`) and `Tfree(group)` releases it.
Sound effects (`sndload.c`) and the `.BTX` texts (`btxres.c`) use the same
loader.

Other fixed state lives in bss and is declared in `commons.h`: the
prototype design (`cybdsgn`, 32 bytes), the simulation image (`simcpu`,
272 bytes), the simulation status (`simstat`, 48 bytes, `status.h`), the
64×64 battlefield (`fldmap`), the tile library headers, and the parser's
tables.

## Files and disks

All file work goes through two functions in `fileact.c`:

- `fileact(disk, name, mode, proc, retry)` opens the file, calls
  `proc(handle)`, and closes it. `mode` is `FA_READ`, `FA_RECREATE`,
  `FA_UPDATE`, `FA_DELETE` or `FA_CREATE`. With `retry` set, a file that
  will not open puts up "The file … was not found. / Any stroke to retry.
  / ESC or ` to cancel."
- `fileproc(disk, name, mode, proc)` is the walker that finds the file in
  the first place, asking for the right disk to be inserted.

`disk` is which disk the file is expected on (`fileact.h`):
`DISK_SYSTEM` (0), `DISK_OPS` (1, the Operations disk) and `DISK_USER`
(2, the player's ID disk). In hard-drive mode — `hdmode`, set from the
one byte of `DISK.CFG` — nothing is ever asked for.

So a reader is a small callback: `rdfld` for a battlefield, `rdtnk` for a
tank, `rdsim`/`wrtsim` for a line-up, `rdbatl`/`rstbatl` for a battle in
progress, `rdscan` for `SCANTBL.DAT`, `wrttnk`/`wrtsym` for the compiler's
output, `wrtuid` for the user record. The formats are in
[FILEFORMATS.md](FILEFORMATS.md).

The file selector is the game's own dialog (`filesel.c`, `fs*.c`,
`disk.h`): a `DSK` block of a component count, a 79-byte path and ten
13-byte path components, with drive selection, directory stepping and an
extension filter. Open, Save and Delete are the same dialog in three
modes.

## Sound

`sndload.c` loads the `.IBM` effects through the group system; `sndfx.c`,
`sndplay.c`, `sndfrq.c` and `sndnote.c` drive the ST's YM2149 directly
(`ym.h`). The simulation asks for an effect by name — `simsfx(SFX_MOVE)`,
`simsfx(SFX_CRASH)` — and `promo.c` plays a sixteen-entry fanfare out of
`WIN_LOOP` on a promotion.

## Printing

`prnopen.c`, `prnt.c`, `prtline.c`, `skip.c`, `ctrline.c` and `prncovr.c`
put chassis specifications, program listings, simulation results and the
employee evaluation on a printer, through the same custom `printf` the
screen uses (`doprint.c`), whose extra directives pad and centre columns
(`%27 `, `%(_%)`).
