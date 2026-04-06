# OMEGA — Neural Cybertank Design and Simulation

## About the Game

OMEGA is a cybertank design and simulation game created by Stuart B. Marks and published by ORIGIN Systems in 1989. The Atari ST version was converted by MicroMagic. Players take the role of engineers employed by the Organization for Strategic Intelligence (OSI), tasked with designing autonomous robotic tanks ("cybertanks") and pitting them against each other in simulated combat.

The game is unique for its era: rather than directly controlling units, players design a cybertank's physical chassis and then program its artificial intelligence using the Cybertank Command Language (CCL), a high-level scripting language compiled into p-code and executed by an onboard virtual machine during battle simulations.

## Core Gameplay Loop

1. **Design a Chassis** — Select tank class, fuel cells, drive system, weapon type, scanner, and special items within a budget determined by the player's security clearance level (STANDARD through OMEGA, with budgets from 1,000 to unlimited credits).

2. **Program the AI** — Write CCL code that controls the cybertank's behavior: scanning for enemies, navigating obstacles, firing weapons, repairing damage, coordinating with teammates via CommLink, and responding to keyboard input for manual control.

3. **Build a Battlefield** — Design terrain maps with trees, buildings, walls, water, and other obstacles using a tile-based editor with block-copy tools.

4. **Run Simulations** — Configure battles with up to 15 cybertanks, assign teams, position headquarters, and watch the AI duke it out. The simulator runs all cybertank programs concurrently in a round-robin fashion, consuming CPU cycles per instruction.

5. **Earn Promotions** — Achieve a 70%+ win ratio in clearance evaluations to unlock higher security clearance levels, which grant larger budgets and access to more powerful chassis components.

## Platform

This binary (`OMEGA.PRG`) targets the **Atari ST** with a **Motorola 68000** CPU. It uses GEM/TOS for file I/O, BIOS for keyboard/mouse input, and a custom tile-based rendering engine with RLE-compressed sprite formats.

## About This Project

This repository documents the systematic reverse engineering of `OMEGA.PRG` using Ghidra. The goal is a comprehensive cleanup of the binary's annotations: function names, global variable names, struct definitions, enum types, flow overrides, and plate comments.

### Project Status

As of the current session, the Ghidra project contains approximately 1,014 functions with meaningful names. The reverse engineering covers all major subsystems including the menu system, dialog engine, text editor, file selector, tile renderer, p-code compiler/VM, simulation engine, and all UI modules.

### Key Statistics

- ~1,014 functions identified and named
- ~250+ global variables named with module prefixes
- ~20 custom enums created (CLEARANCE_LEVEL, MENU_FLAGS, MENU_TITLE_INDEX, TANK_TYPE, EDIT_COMMAND, etc.)
- ~15 structs defined (MENU_TITLE, MENU_ITEM, MENU_BAR_ITEMS, TEXT_STRUCT, DIALOG_ITEM, TANK_SIMULATOR_STRUCT, etc.)
- All SIM_OPCODE functions named to match CCL manual documentation
- 56 CALL_RETURN flow overrides removed

### Tools

- **Ghidra** — Primary reverse engineering environment
- **Ghidra MCP Server** — Local MCP bridge for programmatic access (port 8089)
- **Custom Java Scripts** — Bulk operations for renaming, enum creation, plate comment fixes, and data auditing

### Documentation

- [ARCHITECTURE.md](ARCHITECTURE.md) — Technical architecture and module breakdown
- [SIM.md](SIM.md) — The CCL virtual machine and simulation engine
- [FILEFORMATS.md](FILEFORMATS.md) — File format specifications for all data files
