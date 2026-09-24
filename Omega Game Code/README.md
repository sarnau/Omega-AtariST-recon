# OMEGA — the Atari ST game

OMEGA is a cybertank design game published by ORIGIN Systems in 1989. The
player is an engineer at the Organization of Strategic Intelligence
(O.S.I.), designs a robot tank out of a catalogue of parts, writes the
program that drives it, and then watches it fight other people's tanks
without touching the controls.

This folder documents `OMEGA.PRG`, the Atari ST executable. Every claim
here comes from the byte-identical C reconstruction in
[`../recon/omega/`](../recon/omega/), which `make -C recon omega-prg`
compiles back into the original executable byte for byte; file names such
as `crdok.c` refer to it. The address in a C file's header is an offset
into the text segment; the same function in Ghidra sits 0x10000 higher.

A playable reimplementation of the battle engine, written from the same C
and tested against it, is in [`../Omega_Python/`](../Omega_Python/).

## The loop

1. **Log in.** The player's name, password and clearance level live in a
   20-byte record on the ID disk (`user.h` `USRREC`, `iddisk.c`,
   `imprint.c`). A new employee enters a name and password of at most
   eight characters, sits through the retina-scanner animation, and starts
   at clearance 1 (`idinfo.c`). Returning players are asked for the
   password, which is compared without regard to case (`retscan.c`
   `chkpass`).

2. **Design a chassis.** Six choices, made on the chassis screen
   (`chasscr.c`, `dsnpage.c`, `dsnpick.c`): tank class, fuel cells, drive
   system, weapon type, scanner, and any of nine special items. The
   catalogue and its prices are `parts[6]` in `dsgscr.c`; the running
   total is `crdleft`, computed at the top of `chasscr()`.

3. **Write the program.** A full text editor (`editscr.c`, `ed*.c`) holds
   up to 5120 characters (`editor.h` `EDLEN_TEXT`). Statements can be
   typed, or assembled by clicking through the button panel driven by
   `BUTTONS.DAT` (`butpanl.c`, `buttons.h`). Reusable fragments are saved
   as capsules and pulled back in with `INCLUDE` (`EDLEN_CAPSULE`, 4096
   characters).

4. **Authorize.** The AUTHORIZE screen compiles the program to p-code and
   writes `<name>.TNK` and `<name>.SYM` (`authscr.c` `authvfy`). VERIFY is
   the same screen with the writing switched off. Authorizing first checks
   the design against the budget (`authscr.c` `crdchk`); an over-budget or
   incomplete design is refused with a message from `ERRORS.BTX`.

5. **Build a battlefield** (optional). The terrain editor paints a 64×64
   map of terrain codes and saves it as `.FLD` (`terscr.c`, `te*.c`). The
   game ships with SMALL, HOUSTON and AUSTIN.

6. **Set up a simulation.** Up to 15 tanks (`NTANK`, `commons.h`), teams,
   HQ start squares and the map name go into a 272-byte `.SIM` file
   (`simset.c`, `teamsel.c`, `posset.c`, `struct simcpu`).

7. **Fight.** The battle screen runs every tank's p-code round-robin and
   draws the result (`runsim.c`, `simexec.c`). See [SIM.md](SIM.md).

8. **Be evaluated.** A clearance evaluation is ten battles against one
   O.S.I. tank; seven wins out of ten earn a promotion (`promo.c`).

## Clearance and budget

The clearance level is the single byte `usrrec.ur_clr`, 1 to 10, and
`clrtab[]` in `omega.c` names them:

| Level | Name | Design budget |
|---|---|---|
| 1 | STANDARD | 1,000 |
| 2 | CONFIDENTIAL | 2,000 |
| 3 | SENSITIVE | 3,000 |
| 4 | RESTRICTED | 4,000 |
| 5 | CLASSIFIED | 5,000 |
| 6 | PRIVILEGED | 6,000 |
| 7 | SECRET | 7,000 |
| 8 | TOP SECRET | 8,000 |
| 9 | EYES ONLY | 9,000 |
| 10 | OMEGA | 15,000 |

The rule is the same in all three places that apply it — `crdok.c`,
`authscr.c` `crdchk` and `chasscr.c`:

```c
if (usrrec.ur_clr >= 10)
        credits = 15000;
else
        credits = usrrec.ur_clr * 1000;
```

The chassis screen prints "NO LIMIT" instead of a figure from level 10 up,
so the 15,000 is never shown to the player; a design that spends the
budget exactly is still inside it (`crdok()` returns `credits >= 0`). All
five of the first choices must be made: `crdok()` returns 0 on the first
`tr_part[i]` that is still zero, and `crdchk()` says so with the BTX
message.

The shipped binary has `usrrec = {10, "Fred"}` (`omega.c`) — the defaults
before an ID disk is read.

## The catalogue

`parts[6]` in `dsgscr.c`, with the prices as the C has them. Entry 0 of
each of the first five rows is "None" and costs nothing; the special items
are nine independent switches, so that row has no "None".

| Tank class | Cost | | Fuel cells | Cost | | Drive system | Cost |
|---|---:|---|---|---:|---|---|---:|
| Cougar X | 200 | | 100 units | 20 | | Light | 150 |
| Sherman M7 | 350 | | 200 units | 60 | | Standard | 275 |
| Olympia | 500 | | 300 units | 100 | | Heavy | 400 |
| Bradley M4 | 650 | | 400 units | 140 | | Turbo | 525 |
| Mercury | 750 | | 500 units | 180 | | Dual-Turbo | 700 |
| Centaur | 825 | | 600 units | 250 | | Gyro | 900 |
| Challenger | 975 | | 700 units | 300 | | Flux | 1200 |
| M5 Turtle | 1100 | | | | | Fission | 1500 |
| Britannia | 1500 | | | | | Fusion | 2000 |
| Bentley | 2000 | | | | | Ion | 2500 |

| Weapon type | Cost | | Scanner | Cost | | Special item | Cost |
|---|---:|---|---|---:|---|---|---:|
| Piercing | 175 | | 20 Hm – 30° | 100 | | Energy Miser | 250 |
| Explosive | 250 | | 20 Hm – 45° | 150 | | Comm-Link | 325 |
| HEAT | 475 | | 20 Hm – 60° | 225 | | Repair Kit | 375 |
| Laser | 675 | | 35 Hm – 30° | 300 | | Scanner Lock | 450 |
| Turbo Laser | 750 | | 35 Hm – 45° | 375 | | Listener | 500 |
| Gauss Gun | 900 | | 35 Hm – 60° | 500 | | Jammer | 750 |
| Plasma Gun | 1300 | | 50 Hm – 30° | 650 | | Launcher | 800 |
| Nuke | 1800 | | 50 Hm – 45° | 750 | | Shield | 1450 |
| | | | 50 Hm – 60° | 850 | | Accelerator | 1975 |
| | | | 50 Hm – 90° | 1000 | | | |

Two names carry font glyphs rather than plain ASCII: the class is
`"Olympia \026\027"` and each scanner ends in `\036`, the degree sign (see
[GRAPHICS.md](GRAPHICS.md) on the font's high characters).

What each choice does in a battle — movement cost, fuel clock, armour
shift, scanner range and arc, weapon damage — is in [SIM.md](SIM.md). The
catalogue price and the battle effect are separate tables in the binary
and do not always run in the same order.

## The clearance evaluation

`neweval.c` sets the evaluation up. It is refused outright at clearance 10
(there is nothing left to be promoted to). The player's tank is loaded
from a `.TNK` file, a second roster slot is filled with an O.S.I. tank,
both are put on no team, the two HQ squares are cleared, and `crdok()`
must pass — "Not a user designed tank." otherwise. The opponent and the
map depend on the current level:

| Clearance | Opponent | Battlefield |
|---|---|---|
| 1 | DINKY | SMALL |
| 2 | DINKY | HOUSTON |
| 3 | BUSTER | HOUSTON |
| 4 | DUCKY | HOUSTON |
| 5 | INTREPID | HOUSTON |
| 6 | EIDOLON | AUSTIN |
| 7 | PANDA | HOUSTON |
| 8 | MIRAGE | AUSTIN |
| 9 | OGRE | AUSTIN |

The run is `RS_NEVAL` = 10 battles (`runsim.h`, `runsim.c`). Afterwards
`promo.c` reads the player tank's win count out of register `R_WINS` and
prints the EMPLOYEE EVALUATION form: 0–2 wins "POOR", 3–5 "FAIR", 6–8
"GOOD", 9–10 "EXCELLENT". At seven or more `usrrec.ur_clr` goes up by one,
a stamp is drawn, a fanfare plays and the ID disk record is rewritten.

## The game disk

The files the program opens, as they appear on the disk
(`../Omega_Python/disk/`):

| Kind | Files |
|---|---|
| Executable | `OMEGA.PRG` (233,651 bytes), `AUTO/COMMAND.PRG` (Origin's loader) |
| Tile libraries (19 `.TLB`) | ALWAYS, TERRAIN, TANKS, OMEGA, SPLASH, START, CREDITS, PROMO, CHASSIS, MAINSCR, EDIT, COMBAT, SIMULAT, DEBUG, POSIT, TEAM, TEREDIT, DUP, IOBOX |
| O.S.I. tanks (8 `.TN`) | BUSTER, DINKY, DUCKY, EIDOLON, INTREPID, MIRAGE, OGRE, PANDA |
| Battlefields (3 `.FL`) | AUSTIN, HOUSTON, SMALL |
| Data tables (4 `.DAT`) | SYNTAX, NEW_SYN, BUTTONS, SCANTBL |
| Text (2 `.BTX`) | MESSAGES, ERRORS |
| Sound (7 `.IBM`) | COLLIDE, ENGINE, EXPL_2, LASER1, LASER2, TERMINA, WIN_LOOP |
| Font | `OMEGA.FON` (2,048 bytes) |
| Other | `DISK.CFG` (1 byte), `USER.UID` |

Formats are in [FILEFORMATS.md](FILEFORMATS.md).

## Platform

`OMEGA.PRG` is a GEMDOS executable for the Motorola 68000: magic `0x601A`,
199,568 bytes of text, 22,776 of data, 19,304 of bss, symbol table
stripped. File I/O is GEMDOS (`Fopen`/`Fread`/`Fwrite`/`Fcreate`), the
keyboard and mouse come through BIOS and XBIOS, and everything drawn on
screen is the game's own code — the menus, the dialogs, the text and the
tiles are all drawn by hand, with no AES or VDI. See
[GRAPHICS.md](GRAPHICS.md).

## The documents

- [ARCHITECTURE.md](ARCHITECTURE.md) — the screens, the dialog system, the
  editor, memory and the file layer.
- [SIM.md](SIM.md) — the battle engine: passes, fuel, damage, movement,
  scanning, firing, scoring.
- [COMPILER.md](COMPILER.md) — the in-game compiler: tokenizer, syntax
  tables, the 108 opcodes, the output files.
- [FILEFORMATS.md](FILEFORMATS.md) — every file the game reads or writes.
- [GRAPHICS.md](GRAPHICS.md) — tiles, the battlefield view, coordinates,
  text and the palette.
