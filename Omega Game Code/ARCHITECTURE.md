# OMEGA.PRG — Technical Architecture

## Overview

OMEGA.PRG is a single monolithic Atari ST executable (Motorola 68000, big-endian) that implements all game modules, the CCL compiler, the simulation VM, a custom GUI toolkit, a tile-based renderer, a text editor, and file I/O — all in approximately 234 KB of code and data.

## Memory Layout

The binary uses a standard Atari ST TOS executable layout:

- **TEXT segment** — Code, starting after the TOS header
- **DATA segment** — Initialized data (string constants, menu structures, unit description tables, tile lookup tables, color palette)
- **BSS segment** — Uninitialized globals (simulation state, editor buffers, file selector state, rendering buffers)

Key global data regions:

| Address Range | Contents |
|---|---|
| 0x000000–0x000800 | Atari ST system variables (flock, nvbls, etc.) |
| 0x040000–0x045000 | String constants, menu item arrays, unit description tables |
| 0x045000–0x046000 | Clearance level strings, format strings |
| 0x046000–0x049000 | BSS: global state variables, file selector, editor, simulation |

## Module Architecture

The game is organized into functional modules, each identified by a 2–3 letter prefix in function names. The main loop at `main()` uses an 18-entry state machine (computed jump table at `0x3c7c2`) to transition between modules.

### External Control Module (ECM)

The top-level hub. Manages employee login, retina scanning, clearance evaluation, and dispatches to all other modules.

- **Functions**: `ECM_menu_handler`, `Run_State_*` (login, main loop, etc.)
- **Menus**: System (About, Keyboard/Mouse/Joystick), Employee, Simulate, Design

### Design Control Module (DCM)

The cybertank design workspace, containing both the Chassis Design Module (CDM) and the AI Editor.

- **CDM**: `CDM_unit_value`, `CDM_print_tank_budget`, `print_chassis` — chassis component selection within budget constraints. 6 component categories (Tank Class, Fuel Cells, Drive System, Weapon Type, Scanner, Special Items) with costs stored in tables at `0x031392`–`0x03151e`.
- **AI Editor**: `AIEditor_draw_title_text`, `AIEditor_find_next`, `Ed_*` functions — full-featured text editor with undo/redo, cut/copy/paste, search/replace, and the CCL Construction Panel (driven by BUTTONS.DAT).
- **Authorization**: Compiles CCL source to p-code, generates `.TN` file with checksum, chassis info at offset 0x00–0x13, and p-code at offset 0x80.
- **Menus**: Cybertank (New/Load/Save/Chassis/AI/Authorize/Print/Delete), Edit (Undo/Cut/Copy/Paste/Clear/Select All), Capsule (New/Load/Include/Save/Verify/Delete/Print)

### Battlefield Design Module (BDM)

Tile-based terrain editor for creating 64×64 battlefield maps using the 96 tiles from TERRAIN.TLB.

- **Functions**: `BDM_select_tile_block_mode`, `BDM_select_pen_or_plop_mode`, `menu_cmd_*_battlefield_*`
- **Features**: Tile and block placement modes, pen-down (continuous paint) vs. plop (stamp), fill map/screen, satellite view
- **Menus**: Battlefield/Simulation (Load/Save/Delete/Fill Map/Fill Screen/Clear Map), Edit (Undo/Tiles/Blocks/Pen/Plop/Copy), Block (Load/Save/Delete/Clear)

### Simulation Design Module (SDM)

Configures battle parameters before a simulation runs.

- **Functions**: `SDM_save_simulation_config`, `SDM_fileio_read_config`, `setup_simulation_evaluation`
- **Features**: Select up to 15 cybertanks, assign to 2 teams, position headquarters, load/save .SIM configuration files (272 bytes)

### Combat Simulation Module (CSM)

The real-time battle simulator where cybertanks fight.

- **Functions**: `CSM_menu_handler`, `CSM_toggle_graphics_display`, `CSM_battle_count_dialog`, `SIM_opcode_processing` (the p-code execution loop)
- **Features**: Real-time rendering, satellite view, tank tracking, sound toggle, battle counter, save/load in-progress simulations

### Clearance Evaluation Module (CEM)

Automated evaluation to determine promotions.

- **Functions**: `setup_simulation_evaluation`, `get_sim_tank_clearance`
- **Clearance Levels**: STANDARD → CONFIDENTIAL → SENSITIVE_RESTRICTED → CLASSIFIED → PRIVILEGED → SECRET → TOP_SECRET → EYES_ONLY → OMEGA (enum `CLEARANCE_LEVEL`, 9 levels, budget = (level + 1) × 1000, OMEGA level = unlimited)

### Cybertank Test Module (CTM)

Single-step debugger for testing cybertank AI.

- **Functions**: `SIM_Disassemble_code` (CCL disassembler using NEW_SYN.DAT opcode descriptions), trace mode, single-step mode
- **Menus**: Debugger (Restart/Satellite/Sound/Trace Mode/Single Step/Exit)

### Data Duplication Module (DDM)

File copy utility for backing up cybertank designs between disks.

- **Functions**: `Dupl_toggle_source_dest_mode`, `Duplication_select_toggle_idle`

## Core Subsystems

### Dialog System (`Dlg_`)

A general-purpose GUI toolkit that manages interactive UI elements.

- **DIALOG_ITEM**: Each UI element (button, text field, scrollbar, custom callback) has hit-testing, trigger actions, keyboard shortcuts, and draw callbacks
- **Event Loop**: `Dlg_run_event_loop` polls mouse/keyboard, dispatches to item callbacks via `Dlg_poll_input`
- **Actions**: `DIALOG_ACTION` enum covers set/clear enable/hidden/selected, trigger, hit-test, keyboard check, and more

### Menu System (`menu_`, `menutitle_`)

Custom dropdown menu bar implementation (not GEM menus).

- **MENU_TITLE** (20 bytes): Title string, item array pointer, row/column position, flags, number of items, border tile reference, dropdown origin and width
- **MENU_ITEM** (8 bytes): Title string pointer, value, keyboard shortcut, flags
- **MENU_BAR_ITEMS** (8 bytes): Pointer to MENU_TITLE, column position, title width
- **MENU_FLAGS**: DISABLED (0x01), HIDDEN (0x02), CHECKED (0x04), HAS_OFFSET (0x08), WIDE_BORDER (0x10), SEPARATOR (0x80)
- **gMenuPointers**: Array of 15 MENU_TITLE pointers indexed by `MENU_TITLE_INDEX` enum

### Text Editor (`Ed_`, `EdDisplay_`)

Full-featured text editor used for CCL AI code editing and capsule management.

- **TEXT_STRUCT** (30 bytes): Buffer pointer, capacity, and 6 text markers (buffer end, selection end, cursor, saved, selection start, aux) — each marker stores byte offset and line number
- **4 text buffers**: Source code, error output, clipboard, search/replace
- **WINDOW_STRUCT** (22 bytes): Display window with cursor position, scroll state, dirty flags, blink state
- **Features**: Undo/redo with command deduplication (`Ed_save_undo_checkpoint`), word wrap, search/replace, block selection, capsule include, printing

### Tile Renderer (`blt_`, `render_`)

Custom tile rendering engine for the Atari ST. Supports 7 tile data versions (direct planar, masked, RLE packed, RLE per-plane with alpha, multi-element composite, and palette entries). See [GRAPHICS.md](GRAPHICS.md) for full details.

- **TLB Files**: 19 tile libraries containing 332 tiles total — terrain, tank sprites, UI panels, logos, full-screen images
- **Group System** (`group_`): LRU-cached tile group loader with randomized eviction, chunked memory allocation
- **Tile data**: Non-interleaved planar format (planes stored contiguously), converted to screen's interleaved format during blitting
- **Palette**: 16-color default palette at `0x0352e0`; some TLB files contain custom palette entries (version 10)

### File System (`fs_`, `FileSelector_`, `FileList_`)

Custom file selector dialog with drive selection, directory navigation, and filename filtering.

- **FileSelector_open_dialog**: Supports Open, Save, and Delete modes
- **FileList_STRUCT**: Manages file/directory listing with path manipulation
- **Save mode**: Includes filename edit field with idle callback (`FileSelector_save_mode_idle`) that enables/disables the Save button

### Sound (`snd_`)

Sound system using Atari ST PSG (YM2149) chip. Sound effects loaded as `.IBM` files via the group system: COLLIDE.IBM, WIN_LOOP.IBM, LASER1.IBM, LASER2.IBM, ENGINE.IBM, EXPL_2.IBM, TERMINA.IBM.

### Printer (`printer_`)

Line-by-line printer output for chassis specifications, simulation statistics, AI source code listings, and battlefield maps. Uses the custom `printer_printf` format system with space-padding directives.

### Text Messages (`BTX`)

Localized UI strings loaded from `.BTX` files: MESSAGES.BTX (87 entries) and ERRORS.BTX (24 entries with format placeholders). Header: "TEXT" magic + file size + entry count + offset table.

## Coordinate System

The game uses a "virtual coordinate" system where screen positions are encoded as 4-digit values with zone codes. Values 8000–9000 are half-scale from top (the most common zone for UI layout). `Screen_scale_coordinates` converts to pixels, handling all three ST resolutions transparently.

## State Machine

The `main()` function uses an 18-entry computed jump table to manage game state transitions. Key states include: login/registration, retina scan, main ECM loop, chassis design (CDM), AI editor, authorization, simulation design (SDM), combat simulation (CSM), battlefield design (BDM), clearance evaluation (CEM), data duplication (DDM). Transitions are driven by setting `gNextState` from menu handlers.
