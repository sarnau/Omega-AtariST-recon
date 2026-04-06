# OMEGA — Neural Cybertank Design and Simulation

## About the Game

OMEGA is a cybertank design and simulation game created by Stuart B. Marks and published by ORIGIN Systems in 1989. The Atari ST version was converted by MicroMagic. Players take the role of engineers employed by the Organization for Strategic Intelligence (OSI), tasked with designing autonomous robotic tanks ("cybertanks") and pitting them against each other in simulated combat.

The game is unique for its era: rather than directly controlling units, players design a cybertank's physical chassis and then program its artificial intelligence using the Cybertank Command Language (CCL), a high-level scripting language compiled into p-code and executed by an onboard virtual machine during battle simulations.

## Core Gameplay Loop

1. **Design a Chassis** — Select tank class, fuel cells, drive system, weapon type, scanner, and special items within a budget determined by the player's security clearance level (STANDARD through OMEGA, with budgets from 1,000 to 10,000 credits).

2. **Program the AI** — Write CCL code that controls the cybertank's behavior: scanning for enemies, navigating obstacles, firing weapons, repairing damage, coordinating with teammates via CommLink, and responding to keyboard input for manual control.

3. **Build a Battlefield** — Design terrain maps with trees, buildings, walls, water, and other obstacles using a tile-based editor with block-copy tools.

4. **Run Simulations** — Configure battles with up to 15 cybertanks, assign teams, position headquarters, and watch the AI fight in real-time. The simulator runs all cybertank programs concurrently in round-robin, consuming CPU cycles per instruction.

5. **Earn Promotions** — Win at least 7 out of 10 battles in clearance evaluations to unlock higher security clearance levels, larger budgets, and more powerful chassis components.

## Platform

This binary (`OMEGA.PRG`) targets the **Atari ST** with a **Motorola 68000** CPU. It uses GEM/TOS for file I/O, BIOS for keyboard/mouse input, and a custom tile-based rendering engine supporting all three ST resolutions (320×200 low, 640×200 medium, 640×400 mono).

## Game Disk Contents

The game ships on a single 720 KB floppy containing 47 files:

- `OMEGA.PRG` — Main executable (234 KB)
- 19 `.TLB` files — Tile libraries (332 tiles total: terrain, tanks, UI panels, logos, screens)
- 8 `.TN` files — Pre-built cybertank designs (Buster, Dinky, Ducky, Eidolon, Mirage, Intrepid, Ogre, Panda)
- 3 `.FL` files — Battlefield maps (Austin, Houston, Small)
- 5 `.DAT` files — Data tables (syntax rules, scanner tables, button definitions, font)
- 2 `.BTX` files — Text databases (87 UI messages + 24 compiler errors)
- 5 `.IBM` files — Sound effects (collisions, lasers, engine, explosions, victory)
- `OMEGA.FON` — 128-character bitmap font (8×16 mono)
- `DISK.CFG`, `USER.UID` — Configuration and user identity

## About This Project

This repository documents the systematic reverse engineering of `OMEGA.PRG` using Ghidra. The goal is a comprehensive cleanup of the binary's annotations: function names, global variable names, struct definitions, enum types, flow overrides, and plate comments.

### Project Status

- ~1,014 functions identified and named
- ~250+ global variables named with module prefixes
- ~20 custom enums (CLEARANCE_LEVEL, MENU_FLAGS, MENU_TITLE_INDEX, TANK_TYPE, EDIT_COMMAND, etc.)
- ~15 structs defined (MENU_TITLE, MENU_ITEM, MENU_BAR_ITEMS, TEXT_STRUCT, DIALOG_ITEM, TANK_SIMULATOR_STRUCT, etc.)
- All SIM_OPCODE functions (108 opcodes) named to match CCL manual documentation
- All 332 tiles extracted and named from 19 TLB files
- 9 Python reader scripts verified against the binary

### Tools

- **Ghidra** — Primary reverse engineering environment
- **Ghidra MCP Server** — Local MCP bridge for programmatic access (port 8089)
- **Custom Java Scripts** — Bulk operations for renaming, enum creation, plate comment fixes
- **Python Scripts** — File format readers/extractors for all game data files

### Documentation

- [ARCHITECTURE.md](ARCHITECTURE.md) — Technical architecture and module breakdown
- [SIM.md](SIM.md) — The CCL virtual machine and simulation engine
- [GRAPHICS.md](GRAPHICS.md) — Rendering system, tile formats, and color palette
- [FILEFORMATS.md](FILEFORMATS.md) — File format specifications for all data files
