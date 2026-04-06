# OMEGA File Formats

## Overview

OMEGA uses several custom binary file formats stored on the player's ID Disk (personal save disk). All data is stored in Motorola 68000 big-endian byte order. File operations use Atari ST GEMDOS calls (`Fopen`, `Fread`, `Fwrite`, `Fclose`).

## File Extensions

| Extension | Type | Description |
|-----------|------|-------------|
| `.DSN` | Binary | Cybertank design (chassis + AI source code) |
| `.CAP` | Text | AI capsule (reusable AI code snippet) |
| `.SIM` | Binary | Simulation configuration (tank lineup, teams, battlefield) |
| `.FLD` | Binary | Battlefield terrain map |
| `.BLK` | Binary | Block configuration (tile blocks for battlefield editor) |
| `.TLB` | Binary | Tile Library (compressed graphics data) |
| `DISK.CFG` | Binary | Disk configuration (1 byte) |

## .DSN — Cybertank Design File

A cybertank design file contains the complete chassis specification and AI source code. The file is written and read by `fileio_write_cybertank_design` / `fileio_read_cybertank_design`.

### Structure

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 9 | `gCybertankName` | Cybertank name, null-terminated, padded to 9 bytes |
| 0x09 | 5 | `gTankInfo` | Chassis configuration (see below) |
| 0x0E | 9 | `gSpecialItems` | Special items bitmask/quantities (see below) |
| 0x17 | 9 | `sFilenameTank` | Filename reference (authorization link), null-terminated |
| 0x20 | var | source text | AI source code (CCL text), read/written by `fileio_read_source_text` / `fileio_write_source_text` |

### gTankInfo (5 bytes)

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 1 | `tankClass` | Tank class index (`TANK_TYPE` enum) |
| 0x01 | 1 | `fuelCells` | Fuel cell selection index |
| 0x02 | 1 | `driveSystem` | Drive system selection index |
| 0x03 | 1 | `weapon` | Weapon type selection index |
| 0x04 | 1 | `scanner` | Scanner selection index |

### gSpecialItems (9 bytes)

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 1 | `EnergyMiser` | Energy Miser equipped (0/1) |
| 0x01 | 1 | `CommLink` | CommLink equipped (0/1) |
| 0x02 | 1 | `RepairKit` | Repair Kit equipped (0/1) |
| 0x03 | 1 | `ScannerLock` | Scanner Lock equipped (0/1) |
| 0x04 | 1 | `ListeningDevice` | Listening Device equipped (0/1) |
| 0x05 | 1 | `Jammer` | Jammer equipped (0/1) |
| 0x06 | 1 | `RemoteLauncher` | Remote Scanner Launcher equipped (0/1) |
| 0x07 | 1 | `DefenseShield` | Defense Shield equipped (0/1) |
| 0x08 | 1 | `Accelerator` | Accelerator equipped (0/1) |

## .CAP — AI Capsule File

Capsule files contain reusable AI code snippets (text). They are loaded into the editor's clipboard buffer and pasted into the current AI source via the Capsule menu's Include command. The file format is plain CCL source text, read/written by the same `fileio_read_source_text` / `fileio_write_source_text` routines used for the AI portion of `.DSN` files.

## .SIM — Simulation Configuration File

Simulation configuration files define the battle setup. Read/written by `fileio_read_sim_config` / `fileio_write_sim_config` as a single 0x110 (272) byte block into `gSIMCPU_File`.

### Structure (272 bytes)

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 2 | `numberOfTanks` | Number of cybertanks (1–15) |
| 0x02 | 2 | `numberOfBattles` | Number of battles to run |
| 0x04 | 9×15 | `tankNames` | Filenames for each tank (9 bytes each, 135 bytes total) |
| 0x89 | 15 | `tankTeams` | Team assignments: low nibble = team (1 or 2), high nibble = order within team |
| 0x98 | 9 | `battlefield_name` | Battlefield filename (without extension) |
| 0xA1 | 6 | (padding/reserved) | |
| 0xA7 | 105 | `tankRankings` | Cumulative ranking data: 15 tanks × 7 columns (bytes), tracks placement finishes across battles |
| 0x110 | — | (end) | Total: 272 bytes |

Note: When saving, `SDM_save_simulation_config` encodes the team order into the high nibble of `tankTeams` and clears the rankings and battle count for fresh simulations.

## .FLD — Battlefield Terrain Map

Battlefield files contain a 64×64 grid of terrain tiles. Read by `SIM_load_FLD_sub` as a single 0x1000 (4,096) byte block into `gBattlefield`.

### Structure

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x0000 | 4096 | terrain grid | 64×64 bytes, one byte per tile. Row-major order (row 0 at offset 0, row 63 at offset 0xFC0). Each byte is a terrain type index. |

### Terrain Types

Terrain types are identified by the `OBJECT_TYPE` enum. Key types include:
- Open ground (passable, no damage)
- Trees (passable with damage, destructible by weapons)
- Small buildings (destructible)
- Large buildings (indestructible, blocks movement and fire)
- Brick walls (indestructible)
- Water (damages non-amphibious tanks)
- Headquarters (team objective in HQ Termination mode)

The `ObstacleType` and `ObjType` system variables report these types to the CCL program.

## .BLK — Block Configuration File

Block files store pre-defined tile arrangements for the Battlefield Design Module's block editing mode. Read by `fileio_read_block_config` as a 1,000-byte block into `gBlockConfigurationPtr`.

### Structure

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x0000 | 1000 | block data | Block tile patterns for the BDM block editor |

## .TLB — Tile Library Files

Tile libraries contain compressed graphics data for rendering game elements (terrain tiles, UI elements, cybertank sprites, explosions, etc.). Multiple TLB files are loaded via the group system (`group_alloc_chunked`, `group_load_file`, `group_evict_unused_slot`).

### Group System

The group system manages an LRU cache of loaded TLB files. Up to 30 groups can be indexed. When memory is tight, unused groups are evicted using a randomized strategy (50% chance of LRU vs. reverse-order eviction).

### Tile Rendering Formats

The `blt_render_by_format` dispatcher handles multiple compressed tile formats:

| Format | Description |
|--------|-------------|
| Format 7 | RLE compressed with alpha/mask (per-plane rendering) |
| RLE | RLE compressed (decompresses to buffer first) |
| Format 14/15 | Split rendering (large elements rendered in two halves) |
| 4BIT_A/B | Direct 4-bit pixel data (word/byte aligned variants) |
| 4BIT_MASK_A/B | 4-bit with transparency mask |

Tiles are referenced by a (groupIndex, tileIndex) pair. In `MENU_TITLE.borderTileRef`, this is encoded as `(groupIndex << 7) | tileIndex`.

## DISK.CFG — Disk Configuration

A single-byte configuration file read by `fileio_read_disk_config` into `gHardDriveMode`. Determines whether the game uses the file selector for disk access (hard drive mode) or direct floppy disk access.

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 1 | `gHardDriveMode` | 0 = floppy mode, non-zero = hard drive mode |

## Saved Simulation State

In-progress simulations can be saved and resumed. The simulation state is written as the `gSimCPU_STATE` structure (0x30 / 48 bytes), read by `SIM_load_simulator_state`. This captures the global simulation state (idle counters, round-robin toggle flags, etc.) needed to resume a paused battle. Per-tank state (program counters, variables, damage) is saved separately alongside this header.

## User ID Disk

The User ID Disk is the player's personal save disk. It stores:
- Employee identification data (name, password, retina pattern)
- Security clearance level
- All `.DSN`, `.CAP`, `.SIM`, `.FLD`, and `.BLK` files created by the player
- The `DISK.CFG` configuration file

The disk is initialized via the `MAKEUSER` utility (floppy) or `INSTALL` process (hard drive). Employee identity is verified at login via retina scan and password comparison.
