# OMEGA (Macintosh) — Phase 2 Extraction Report

## Disk Image

- **Source**: `omega.dsk` — 800KB Macintosh HFS floppy
- **Volume name**: Omega
- **Creator code**: `MAG%` (MicroMagic — the Mac port developer)
- **Application**: `OMEGA` (type `APPL`) — 0 bytes data fork, 227,673 bytes resource fork

## Application Structure

The entire executable lives in the **resource fork** (227KB). There is no data fork. The application uses the classic Mac segmented code model with 10 CODE resources containing 628 functions total.

### CODE Segments (192KB executable)

| Seg | Size | JT Entries | Likely Subsystem |
|-----|------|------------|------------------|
| 0 | 5,038 | 628 | Jump table / segment loader |
| 1 | 1,126 | 10 | Startup / initialization |
| 2 | 30,228 | 139 | Main UI / External Control Module |
| 3 | 23,370 | 99 | Chassis Design / Design Control Module |
| 4 | 32,678 | 121 | AI Editor / CCL Parser |
| 5 | 27,104 | 32 | Battlefield Design Module |
| 6 | 30,134 | 39 | Simulation Design Module |
| 7 | 30,430 | 139 | Combat Simulation / Engine |
| 8 | 14,622 | 46 | Test Module / Debug |
| 9 | 2,214 | 3 | Utility / Misc |

**Segment assignment rationale**: CODE 4 (largest, 121 entries) is the most complex module and maps to the AI editor + CCL parser, which must handle tokenization, syntax validation, the construction panel, and the full text editor. CODE 7 (139 entries, 30KB) maps to the combat simulation engine — the tick loop, damage model, collision, and rendering. CODE 2 (139 entries) is the main UI / ECM with email, menus, and module dispatch.

### Other Resources (30KB)

| Type | Count | Purpose |
|------|-------|---------|
| STRS | 1 | String table (13KB) — all UI text, email messages, quotes |
| DATA | 1 | Application data (4.7KB) |
| ZERO | 1 | Zero-initialized globals (1.4KB) |
| DREL | 1 | Data relocation table |
| CREL | 8 | Code relocation tables (one per segment) |
| SIZE | 1 | Memory size requirements |
| DITL | 4 | Dialog item lists (About, Disk Error, Quit, Shutdown) |
| DLOG | 3 | Dialog templates |
| ALRT | 1 | Alert template (disk error) |
| MENU | 2 | Apple menu + "Organization of Strategic Intelligence" menu |
| clut | 1 | 16-color lookup table |
| pltt | 1 | Palette (272 bytes) |
| WIND | 2 | Window templates (480×300 main window) |
| ICN# | 2 | Application icons |
| NFNT | 2 | Bitmap fonts |
| FOND | 1 | "Moebius" font family |
| FREF/BNDL | 7 | File type associations and bundle |

### Color Palette (clut 128)

16 colors — a CGA-like palette used for the tile rendering:

| Index | Color | RGB |
|-------|-------|-----|
| 0 | Black | (0, 0, 0) |
| 1 | White | (255, 255, 255) |
| 2 | Green | (0, 170, 0) |
| 3 | Cyan | (0, 170, 170) |
| 4 | Bright Green | (85, 255, 85) |
| 5 | Blue | (0, 0, 170) |
| 6 | Bright Blue | (85, 85, 255) |
| 7 | Red | (170, 0, 0) |
| 8 | Bright Red | (255, 85, 85) |
| 9 | Yellow | (255, 255, 85) |
| 10 | Dark Gray | (85, 85, 85) |
| 11 | Light Gray | (170, 170, 170) |
| 12 | Magenta | (255, 85, 255) |
| 13 | Brown/Orange | (170, 136, 0) |
| 14 | Purple | (170, 0, 170) |
| 15 | Bright Cyan | (85, 255, 255) |

## Data Files (OMEGA_DATA folder)

### Module UI Definitions (CTL/TLB pairs)

Each game module has a `.CTL` (control definitions) and `.TLB` (tile/bitmap library) file:

| Module | CTL Size | TLB Size | Purpose |
|--------|----------|----------|---------|
| OMEGA | 24,936 | 21,114 | Main application UI |
| SPLASH | 24,886 | 16,930 | Splash/title screen |
| START | 15,112 | 9,988 | Security entrance console |
| CREDITS | 11,564 | 9,588 | Credits screen |
| TERRAIN | 13,454 | 8,078 | Battlefield terrain renderer |
| TEREDIT | 7,304 | 6,322 | Terrain editor |
| TANKS | 7,834 | 4,470 | Tank selection UI |
| PROMO | 7,850 | 6,376 | Clearance promotion screen |
| POSIT | 5,562 | 4,370 | Position cybertanks screen |
| COMBAT | 3,984 | 4,148 | Combat simulation HUD |
| CHASSIS | 2,886 | 3,048 | Chassis design module |
| DUP | 2,640 | 2,960 | Data duplication module |
| TEAM | 2,712 | 3,232 | Team selection |
| DEBUG | 2,560 | 2,234 | Cybertank test module |
| SIMULAT | 2,114 | 2,516 | Simulation design |
| EDIT | 2,154 | 1,798 | AI editor |
| IOBOX | 2,294 | 2,488 | File I/O panels (FRP/FSP/FTP) |
| MAINSCR | 1,694 | 1,784 | Main screen layout |
| ALWAYS | 8,556 | 6,938 | Always-loaded common UI |

### Game Engine Data

| File | Size | Purpose |
|------|------|---------|
| ENGINE.IBM | 345 | Engine/explosion animation frames (4-bit packed pixel data) |
| COLLIDE.IBM | 2,086 | Collision data tables |
| EXPLODE.IBM | 5,006 | Explosion animation frames |
| EXPL_2.IBM | 8,670 | Additional explosion frames |
| LASER1.IBM | 952 | Laser weapon animation |
| LASER2.IBM | 1,511 | Laser weapon animation (larger) |
| WIN_LOOP.IBM | 20,422 | Victory animation loop |
| TERMINA.IBM | 248 | Termination/death animation |
| SCANTBL.DAT | 1,024 | Scanner lookup table |
| SYNTAX.DAT | 1,364 | CCL syntax/keyword table (packed binary) |
| NEW_SYN.DAT | 1,024 | Updated syntax table |
| BUTTONS.DAT | 2,048 | Button graphics data |

### Text Resources

| File | Size | Contents |
|------|------|---------|
| MESSAGES.BTX | 8,034 | All email messages, OSI memos, fortune quotes |
| ERRORS.BTX | 1,222 | CCL authorization error messages with printf format strings |

## File Format Discoveries

### DSN (Design) Format — 32-byte header + CCL source text

```
Offset  Size  Field
0x00    6     Tank name (null-terminated ASCII)
0x06    2     Security level / flags
0x08    2     Tank class index (0x02 = Sherman M1, 0x05-0x0A = heavier)
0x0A    1     Drive system (0x03 = Light, 0x07 = Heavy)
0x0B    1     Fuel cells (0x01 = 300 units, 0x05-0x0A = more)
0x0C    1     Weapon type (0x02 = Explosive, 0x04-0x08 = others)
0x0D    1     Scanner type (0x02 = basic, 0x05-0x0A = advanced)
0x0E    8+    Special items flags (1 byte per slot)
0x20    ...   CCL source code (CR+LF delimited ASCII text)
```

### TNK (Authorized Tank) Format — compiled CCL bytecode

The TNK files contain the compiled/bytecoded version of the CCL AI. The first 128 bytes appear to be a chassis data header (matching DSN bytes 8-13), followed by compiled AI bytecode. The bytecode is a stack-based instruction format with opcodes visible in the hex dump.

### CAP (Capsule) Format — plain ASCII CCL source

Capsule files are plain text CCL source code, directly readable. They contain standard AI routines like SEARCH, DESTROY, KILLTANK, etc.

## Key Findings for Decompilation

1. **Architecture**: 68000 (Motorola 68k), segmented code model, Mac Toolbox UI
2. **628 functions** across 10 code segments — this is a medium-sized application
3. **Creator "MAG%" = MicroMagic** — the Mac port house (also did the IBM conversion)
4. **The CCL bytecodes in .TNK files** will be the key to understanding the CCL compiler — we can cross-reference compiled output against known CCL source from the .CAP and .DSN files
5. **SYNTAX.DAT** is the binary keyword table for the CCL parser — likely a packed trie or token table
6. **CTL/TLB pairs** define the entire UI — these are a custom UI toolkit, not standard Mac dialogs
7. **"Moebius" custom font** — the distinctive OMEGA terminal look

## Next Steps (Phase 3)

1. Load CODE segments 1-9 into Ghidra as 68000/Mac
2. Install m68k_mac_reversing_tools for Toolbox trap identification
3. Use ERRORS.BTX printf strings as search anchors to locate the CCL parser in CODE 4
4. Cross-reference VIPER.DSN source against VIPER.TNK bytecode to reverse the CCL compiler
5. Use CTL/TLB file loading code as anchors to identify module entry points
