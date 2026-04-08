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

Ad-hoc N-tank line-up (2–8 tanks, optional teams):

```bash
python main.py \
    --tank1 OGRE --tank2 EIDOLON \
    [--tank3 PANDA --tank4 MIRAGE ...] \
    [--teams 1,1,2,2] \
    --battlefield AUSTIN \
    --speed 5 --scale 3
```

Or load an original `.SIM` line-up file:

```bash
python main.py --sim ORIENTAT
```

Run headlessly as a local web preview (no SDL2 needed) — useful for the
Claude Code Preview integration or any browser:

```bash
python main.py --web --web-port 8765 --tank1 OGRE --tank2 EIDOLON
```

`--disk-path` defaults to `./disk` and should contain the extracted
game files: `*.TLB`, `*.TN`, `*.FL`, `*.SIM`, `*.DAT`, `*.FON`, `*.BTX`.

## Controls

| Key   | Action                        |
|-------|-------------------------------|
| Space | Pause / Resume simulation     |
| Tab   | Switch tracked tank           |
| +/-   | Speed up / slow down          |
| S     | Toggle satellite minimap view |
| Esc   | Quit                          |

## Architecture

- `omega_sim/data/` — File readers (`.TN`, `.FL`, `.TLB`, `.SIM`, `.DAT`, `.FON`, `.BTX`)
- `omega_sim/sim/` — P-code VM dispatcher (`vm.py`) and `SimState`
- `omega_sim/sim/opcodes/` — 108 opcode handlers split by group
  (`movement`, `combat`, `scanning`, `conditionals`, `control`, `special`)
- `omega_sim/render/` — PySDL2 battlefield renderer + debug panel
- `omega_sim/render/web_renderer.py` + `web_server.py` — PIL-based PNG
  renderer and stdlib HTTP server for `--web` preview mode
- `omega_sim/tools/disasm.py` — CCL p-code disassembler
  (`python -m omega_sim.tools.disasm_cli OGRE`)
- `omega_sim/config.py` — All game data tables extracted from the binary

## Tests

Unit tests live in `tests/` and run on stdlib `unittest`:

```bash
python -m unittest discover tests -v
```

`tests/test_opcode_coverage.py` exercises every opcode handler module,
the SYSVAR / user-var bank semantics, scanner lock tracking, movement
terrain effects, repair dispatch, and the VM dispatch loop —
**100% line coverage** across `omega_sim/sim/opcodes/`,
`omega_sim/sim/vm.py`, and `omega_sim/sim/sim_state.py`.

## Data Sources

All data tables, file formats, and simulation mechanics were reverse-engineered
from `OMEGA.PRG` (Atari ST, M68000) using Ghidra and verified against the
original game manual.
