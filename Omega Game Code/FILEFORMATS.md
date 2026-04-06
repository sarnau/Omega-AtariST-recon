# OMEGA File Formats

## Overview

OMEGA uses several custom binary file formats stored on the player's ID Disk (personal save disk) and the game's program disk. All multi-byte values are stored in Motorola 68000 big-endian byte order unless otherwise noted. File operations use Atari ST GEMDOS calls (`Fopen`, `Fread`, `Fwrite`, `Fclose`).

## File Extensions

| Extension | Type | Description |
|-----------|------|-------------|
| `.DSN` | Binary | Cybertank design (chassis + AI source code) |
| `.TN` / `.TNK` | Binary | Authorized (compiled) cybertank with p-code |
| `.SYM` | Binary | Symbol table for an authorized cybertank |
| `.CAP` | Text | AI capsule (reusable AI code snippet) |
| `.SIM` | Binary | Simulation configuration (tank lineup, teams, battlefield) |
| `.FL` / `.FLD` | Binary | Battlefield terrain map (64×64 grid) |
| `.BLK` | Binary | Block configuration (tile blocks for battlefield editor) |
| `.TLB` | Binary | Tile Library (graphics: tiles, sprites, UI panels) |
| `.BTX` | Binary | Text message database |
| `.FON` | Binary | Bitmap font (128 characters, 8×16 mono) |
| `.DAT` | Binary | Various data tables (syntax, scanner, buttons) |
| `.IBM` | Binary | Sound effect data |
| `.UID` | Binary | User identification data |
| `DISK.CFG` | Binary | Disk configuration (1 byte) |

## .DSN — Cybertank Design File

A cybertank design file contains the chassis specification and AI source code text. Written/read by `fileio_write_cybertank_design` / `fileio_read_cybertank_design`.

### Structure

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 9 | `gCybertankName` | Cybertank name, null-terminated, padded to 9 bytes |
| 0x09 | 5 | `gTankInfo` | Chassis configuration (see below) |
| 0x0E | 9 | `gSpecialItems` | Special items flags (see below) |
| 0x17 | 9 | `sFilenameTank` | Authorization filename reference, null-terminated |
| 0x20 | var | source text | AI source code (CCL text) |

### gTankInfo (5 bytes)

| Offset | Size | Field | Values |
|--------|------|-------|--------|
| 0x00 | 1 | `tankClass` | 0=None, 1=Cougar X, 2=Sherman M7, 3=Olympia, 4=Bradley M4, 5=Mercury, 6=Centaur, 7=Challenger, 8=M5 Turtle, 9=Britannia, 10=Bentley |
| 0x01 | 1 | `fuelCells` | 0=None, 1=100u, 2=200u, 3=300u, 4=400u, 5=500u, 6=600u, 7=700u |
| 0x02 | 1 | `driveSystem` | 0=None, 1=Light, 2=Standard, 3=Heavy, 4=Turbo, 5=Dual-Turbo, 6=Gyro, 7=Flux, 8=Fission, 9=Fusion, 10=Ion |
| 0x03 | 1 | `weapon` | 0=None, 1=Piercing, 2=Explosive, 3=HEAT, 4=Laser, 5=Turbo Laser, 6=Gauss Gun, 7=Plasma Gun, 8=Nuke |
| 0x04 | 1 | `scanner` | 0=None, 1=20Hm-30°, 2=20Hm-45°, 3=20Hm-60°, 4=35Hm-30°, 5=35Hm-45°, 6=35Hm-60°, 7=50Hm-30°, 8=50Hm-45°, 9=50Hm-60°, 10=50Hm-90° |

### gSpecialItems (9 bytes)

| Offset | Size | Field | Cost | Description |
|--------|------|-------|------|-------------|
| 0x00 | 1 | `EnergyMiser` | 250 | Reduces fuel consumption ~50% |
| 0x01 | 1 | `CommLink` | 325 | Team communication |
| 0x02 | 1 | `RepairKit` | 375 | 4 repair charges |
| 0x03 | 1 | `ScannerLock` | 450 | Lock scanner onto enemy |
| 0x04 | 1 | `Listener` | 500 | Detect scanner locks |
| 0x05 | 1 | `Jammer` | 750 | Jam enemy scanners |
| 0x06 | 1 | `RemoteLauncher` | 800 | 4 remote scanner charges |
| 0x07 | 1 | `DefenseShield` | 1450 | Electromagnetic damage shield |
| 0x08 | 1 | `Accelerator` | 1975 | Double CPU processing speed |

## .TN / .TNK — Authorized Cybertank File

An authorized (compiled) cybertank file created by the authorization process, which compiles CCL source code into p-code bytecode.

### Structure

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 2 | password hash | Authorization hash (zeroed for checksum calculation) |
| 0x02 | 1 | `tankClass` | Tank class index |
| 0x03 | 1 | `fuelCells` | Fuel cell index |
| 0x04 | 1 | `driveSystem` | Drive system index |
| 0x05 | 1 | `weapon` | Weapon type index |
| 0x06 | 1 | `scanner` | Scanner index |
| 0x07 | 9 | `specialItems` | Special items (9 bytes, non-zero = equipped) |
| 0x10 | 2 | `fileSize` | Total file size in bytes (**little-endian**) |
| 0x12 | 1 | `checksum` | Checksum byte (sum of all bytes with [0:2] zeroed = 0 mod 256) |
| 0x13 | 1 | `version` | File version (must be 1) |
| 0x14 | 108 | (padding) | Reserved, all zeros |
| 0x80 | var | `pcode` | Compiled CCL p-code bytecode (108 opcodes, 0x00–0x6B) |

Note: The file size at offset 0x10 is stored in **little-endian** byte order — the only known exception to the game's big-endian convention.

## .SIM — Simulation Configuration File

Read/written by `fileio_read_sim_config` / `fileio_write_sim_config` as a single 0x110 (272) byte block.

### Structure (272 bytes)

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 2 | `numberOfTanks` | Number of cybertanks (1–15) |
| 0x02 | 2 | `numberOfBattles` | Number of battles to run |
| 0x04 | 135 | `tankNames` | Filenames for each tank (9 bytes × 15) |
| 0x89 | 15 | `tankTeams` | Team assignments: low nibble = team (1 or 2), high nibble = order |
| 0x98 | 9 | `battlefield_name` | Battlefield filename (without extension) |
| 0xA7 | 105 | `tankRankings` | Cumulative ranking data: 15 tanks × 7 columns |

## .FL / .FLD — Battlefield Terrain Map

64×64 grid of terrain tiles. Read as a 4,096-byte block into `gBattlefield`.

Each byte is a terrain tile index (0–95) into the TERRAIN.TLB tile library. Row-major order: byte at offset `x + y × 64` is the tile at grid position (x, y).

## .TLB — Tile Library Files

### TLB File Header

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 4 | magic | `TLBR` (0x544C4252) |
| 0x04 | 4 | fileSize | Total file size in bytes (must match actual file size) |
| 0x08 | 2 | entryCount | Number of tile entries. Bit 15 set = Huffman compressed (requires TABLE.DEC). |
| 0x0A | (entryCount+1)×4 | offsets | Big-endian 32-bit offset table. Only the lower 16 bits are used. Offsets are relative to the end of the offset table. |
| var | var | elements | Tile element data |

### TLB Element Header (8 bytes)

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 2 | height | Height in pixels (signed short) |
| 0x02 | 2 | yOffset | Vertical rendering offset (signed short) |
| 0x04 | 2 | xOffset | Horizontal rendering offset (signed short) |
| 0x06 | 1 | widthInBytes | Width of pixel data in bytes (×8 for pixel width) |
| 0x07 | 1 | version | Rendering format version (see below) |

### Tile Rendering Versions

| Version | Name | Description |
|---------|------|-------------|
| 0, 1 | Direct planar 4-bit | 4 bitplanes stored contiguously: `plane0[height × widthInBytes]`, `plane1[...]`, etc. MSB = leftmost pixel. |
| 2, 3 | Masked planar 5-bit | 5 planes: 4 color planes + 1 transparency mask. Mask bit set = transparent. |
| 5 | RLE packed 4-bit | RLE-compressed nibble-packed data. 2 pixels per byte (high nibble = left). |
| 7 | RLE per-plane alpha | Control stream + per-plane data with alpha. Sub-header: `imgOffset` (2) + `planeSize` (2). |
| 9 | Multi-element composite | Sub-element references. `yOffset` high byte = element count. Each sub-element: `subIndex` (1), `yOffs` (1), `xOffs` (2). |
| 10 | Color palette | Not a tile — palette data. 4 bytes per entry: `index`, `R`, `G`, `B`. |

### RLE Compression (Version 5)

- Byte with bit 7 set: repeat next byte `(256 - byte) + 1` times
- Byte with bit 7 clear: copy next `byte + 1` literal bytes

### RLE Per-Plane Alpha (Version 7) Control Opcodes

| Opcode Range | Meaning |
|-------------|---------|
| 0x00 | End of scanline |
| 0x01–0x3F | Zero-fill N bytes |
| 0x40–0x7F | Copy N literal bytes from plane data, with mask bytes from control stream |
| 0x80–0xBF | Repeat single plane byte N times (opaque) |
| 0xC0–0xFF | Copy N literal bytes from plane data (opaque) |

### Default Color Palette

Stored at binary address `0x0352e0` in Atari ST 0x0RGB format (3 bits per channel):

| Index | ST Value | RGB | Color |
|-------|----------|-----|-------|
| 0 | 0x777 | (255, 255, 255) | White |
| 1 | 0x131 | (36, 109, 36) | Dark green |
| 2 | 0x053 | (0, 182, 109) | Teal |
| 3 | 0x361 | (109, 218, 36) | Bright green |
| 4 | 0x006 | (0, 0, 218) | Blue |
| 5 | 0x347 | (109, 145, 255) | Light blue |
| 6 | 0x700 | (255, 0, 0) | Red |
| 7 | 0x740 | (255, 145, 0) | Orange |
| 8 | 0x761 | (255, 218, 36) | Yellow |
| 9 | 0x333 | (109, 109, 109) | Dark grey |
| 10 | 0x555 | (182, 182, 182) | Light grey |
| 11 | 0x321 | (109, 72, 36) | Dark brown |
| 12 | 0x532 | (182, 109, 72) | Light brown |
| 13 | 0x505 | (182, 0, 182) | Purple |
| 14 | 0x643 | (218, 145, 109) | Tan/sand |
| 15 | 0x000 | (0, 0, 0) | Black |

TLB files with version 10 palette entries (SPLASH.TLB, CREDITS.TLB) override this default with screen-specific palettes.

### TLB Files on the Game Disk

| File | Entries | Contents |
|------|---------|----------|
| ALWAYS.TLB | 63 | Common UI elements |
| TERRAIN.TLB | 96 | 16×16 battlefield tiles |
| TANKS.TLB | 45 | Cybertank sprites and effects |
| OMEGA.TLB | 9 | OMEGA logo pieces |
| SPLASH.TLB | 79 | Title screen artwork |
| START.TLB | 4 | Login screen |
| CREDITS.TLB | 1 | Credits screen |
| PROMO.TLB | 2 | Promotion screen |
| CHASSIS.TLB | 1 | CDM panel |
| MAINSCR.TLB | 1 | Main screen |
| EDIT.TLB | 4 | AI editor UI |
| COMBAT.TLB | 3 | Combat UI |
| SIMULAT.TLB | 1 | Simulation UI |
| DEBUG.TLB | 2 | Debugger UI |
| POSIT.TLB | 13 | Positioning UI |
| TEAM.TLB | 1 | Team setup UI |
| TEREDIT.TLB | 7 | Terrain editor UI |
| DUP.TLB | 1 | Duplication UI |
| IOBOX.TLB | 2 | File selector UI |

## .BTX — Text Message Database

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 4 | magic | `TEXT` (0x54455854) |
| 0x04 | 4 | fileSize | Total file size in bytes |
| 0x08 | 4 | entryCount | Number of text entries |
| 0x0C | entryCount×4 | offsets | Big-endian 32-bit absolute file offsets to each string |
| var | var | strings | Text strings |

Files: MESSAGES.BTX (87 entries — UI messages) and ERRORS.BTX (24 entries — compiler errors with `%s` placeholders).

## .FON — Bitmap Font

OMEGA.FON: 2,048 bytes = 128 characters × 16 bytes per character. Each byte is one 8-pixel scanline (MSB = leftmost, 1 = foreground). Characters 0–95 map to ASCII 0x20–0x7F; characters 96–127 map to special symbols (ASCII 0x00–0x1F). On color screens, every other scanline is used (8×8 effective); on mono, all 16 lines are used (8×16).

## .DAT — Data Table Files

**SYNTAX.DAT** (1,364 bytes): CCL syntax parser rules. 952-byte data table + 412-byte offset table (206 entries).

**NEW_SYN.DAT** (1,024 bytes): P-code opcode descriptions. 218-byte offset table (109 entries: 108 opcodes + sentinel) + data table with token sequences.

**BUTTONS.DAT** (2,048 bytes): CCL Construction Panel button definitions. 904-byte offset table (226 entries with hierarchical menu levels) + button data.

**SCANTBL.DAT** (1,024 bytes): Scanner sweep lookup table. 80-byte offset table (5 angles × 8 directions) + signed-byte scan data (4 bytes per distance step: leftDY, leftDX, rightDY, rightDX).

## .IBM — Sound Effects

Sound data loaded via the group system. Files: COLLIDE.IBM, WIN_LOOP.IBM, LASER1.IBM, LASER2.IBM, ENGINE.IBM, EXPL_2.IBM, TERMINA.IBM.

## DISK.CFG — Disk Configuration

Single byte: 0 = floppy mode, non-zero = hard drive mode.

## USER.UID — User Identification

22 bytes of employee identification data (name, password hash, clearance level, retina pattern).
