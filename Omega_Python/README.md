# OMEGA Battle Simulator

A Python + PySDL2 reimplementation of the battle simulator from OMEGA (1989, Origin Systems).
Reads original Atari ST game data files directly — no asset conversion needed.

## Requirements

- Python 3.10+
- PySDL2 + SDL2 library
- Pillow
- Original OMEGA game files (from an Atari ST disk image)

## Installation

```bash
pip install -r requirements.txt
```

## Usage

```bash
python main.py \
    --disk-path /path/to/omega/files/ \
    --tank1 OGRE \
    --tank2 EIDOLON \
    --battlefield AUSTIN \
    --speed 5 \
    --scale 3
```

The `--disk-path` should point to a folder containing the extracted game files:
`*.TLB`, `*.TN`, `*.FL`, `*.DAT`, `*.FON`, `*.BTX`

## Controls

| Key   | Action                        |
|-------|-------------------------------|
| Space | Pause / Resume simulation     |
| Tab   | Switch tracked tank           |
| +/-   | Speed up / slow down          |
| S     | Toggle satellite minimap view |
| Esc   | Quit                          |

## Architecture

- `omega_sim/data/` — File readers adapted from verified Python scripts
- `omega_sim/sim/` — P-code VM (108 opcodes), movement, combat, scanning
- `omega_sim/render/` — PySDL2 battlefield renderer + debug panel
- `omega_sim/config.py` — All game data tables extracted from the binary

## Data Sources

All data tables, file formats, and simulation mechanics were reverse-engineered
from `OMEGA.PRG` (Atari ST, M68000) using Ghidra and verified against the
original game manual.
