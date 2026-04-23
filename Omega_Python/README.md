# OMEGA Python Simulator

A faithful Python reimplementation of **OMEGA** (Origin Systems, 1989), the Atari ST cybertank programming simulator. Players design autonomous cybertanks by writing CCL (Cybertank Command Language) programs, equip them with chassis, weapons, scanners, and special items, then pit them against each other on tile-based battlefields.

This project was built by reverse-engineering the original Atari ST binary (`OMEGA.PRG`) using Ghidra. Every opcode handler, damage table, terrain interaction, and scanner algorithm was extracted from the decompiled source and verified against the game manual.

## Features

- **Complete 108-opcode P-code VM** matching the original Atari ST implementation
- **Full CCL compiler** (SYNTAX.DAT-driven) with round-trip fidelity to the original bytecode
- **SCANTBL.DAT scanner sweeps** using the original precomputed line-of-sight tables
- **Multi-tank battles** supporting 1--15 cybertanks across up to 6 teams
- **Dual victory conditions** -- win by eliminating all enemy tanks OR destroying their headquarters
- **CommLink coordination** between allied tanks (transmit/copy/clear scan data)
- **Scanner lock, jammer, and listener** special-item interactions
- **Three display modes**: SDL2 desktop window, web browser preview, and headless
- **Developer tools**: P-code disassembler, execution tracer, tank inspector, tournament runner
- **Live code view**: `--show-code` overlays each tank's currently executing opcodes inside the running battle display
- **648 tests** covering all opcodes, game mechanics, compiler, and integration scenarios

## Requirements

- Python 3.10+
- **PySDL2** and **SDL2** libraries (for desktop display mode)
- **Pillow** (PIL) (for web display mode and font rendering)
- Original OMEGA game data files in a `disk/` directory

Install Python dependencies:

```bash
pip install pysdl2 pysdl2-dll pillow
```

## Quick Start

### Run a Battle (SDL2 Desktop Window)

```bash
python main.py --tank1 OGRE --tank2 EIDOLON --battlefield AUSTIN --speed 5 --scale 3
```

### See the Executing Code Live

```bash
python main.py --tank1 OGRE --tank2 EIDOLON --show-code
```

Toggle the live P-code view in three ways:

* Press **C** on the keyboard (SDL2 window or web browser).
* Click the **CODE: ON / CODE: OFF** button in the SDL2 debug panel (top-center above the minimap region).
* Click the matching button below the web viewer's frame.

The panel shows the most recent opcode dispatches with their program-counter addresses, re-disassembled at the exact moment the VM executes them. Press TAB to switch which tank's trace is displayed. When the view is on, the minimap region is replaced by the code trace; press the button (or `C`) again to restore the minimap.

The button is hidden when the simulator is running without `--show-code` so it never appears as a dead control.

### Run a Battle (Web Browser)

```bash
python main.py --tank1 OGRE --tank2 EIDOLON --web --web-port 8765
```

Then open `http://127.0.0.1:8765` in your browser.

### Run a Battle (Headless)

```bash
python main.py --headless --tank1 OGRE --tank2 EIDOLON --seed 42
```

### Multi-Tank Team Battle

```bash
python main.py --tank1 OGRE --tank2 EIDOLON --tank3 PANDA --tank4 MIRAGE \
    --teams "1,1,2,2" --battlefield AUSTIN
```

### Load a .SIM File

```bash
python main.py --sim ORIENTAT
python main.py --sim SCOUTSTR --headless --seed 7
```

### Run a Tournament

```bash
python main.py --tournament OGRE,EIDOLON,PANDA,MIRAGE --tournament-rounds 4 --seed 42
python main.py --tournament-all --tournament-matrix
```

### Record and Replay a Battle

```bash
python main.py --headless --tank1 OGRE --tank2 EIDOLON --seed 42 --record battle.json
python main.py --replay battle.json
```

## SDL2 Keyboard Controls

| Key | Action |
|-----|--------|
| Space | Pause / Resume |
| Tab | Cycle tracked tank |
| S | Toggle satellite (minimap) view |
| C | Toggle live P-code view (requires `--show-code`) |
| +/- | Increase / Decrease simulation speed |
| Q / Escape | Quit |

## Command-Line Reference

### main.py

```
python main.py [options]
```

**Battle Setup:**

| Flag | Default | Description |
|------|---------|-------------|
| `--disk-path` | `./disk` | Path to OMEGA game data directory |
| `--tank1` .. `--tank8` | -- | Tank names (without .TN extension) |
| `--teams` | free-for-all | Comma-separated team numbers (e.g. `1,1,2,2`). `0` = free-for-all. |
| `--battlefield` | `AUSTIN` | Battlefield name (without .FL extension) |
| `--sim` | -- | Load a .SIM simulation file instead of `--tankN` flags |

**Display:**

| Flag | Default | Description |
|------|---------|-------------|
| `--speed` | `5` | Ticks per rendered frame (1 = slow, 20 = fast) |
| `--scale` | `3` | Pixel scale factor (1--5) |
| `--show-code` | off | Enable the live P-code view (toggle with `C` at runtime) |
| `--web` | off | Run as HTTP server for browser-based preview |
| `--web-host` | `127.0.0.1` | Web server bind address |
| `--web-port` | `8765` | Web server port |
| `--headless` | off | No display; print outcome to stdout |

**Headless Options:**

| Flag | Default | Description |
|------|---------|-------------|
| `--max-ticks` | `100000` | Tick budget per battle |
| `--seed` | random | RNG seed for reproducible results |
| `--record FILE` | -- | Write a reproducible BattleRecord JSON to FILE |
| `--replay FILE` | -- | Replay a recorded battle and verify the outcome matches |

**Tournament:**

| Flag | Default | Description |
|------|---------|-------------|
| `--tournament TANKS` | -- | Comma-separated tank list for round-robin |
| `--tournament-all` | off | Use every .TN file on disk as a contestant |
| `--tournament-rounds` | `2` | Matches per pair (home + away balances spawn bias) |
| `--tournament-matrix` | off | Print pairwise win/loss matrix after rankings |

## Developer Tools

All tools run from the `Omega_Python/` directory.

### Disassemble a Tank

```bash
python -m omega_sim.tools.disasm_cli OGRE
python -m omega_sim.tools.disasm_cli EIDOLON --no-labels
```

Translates compiled P-code back to human-readable CCL mnemonics with automatic label resolution. Uses the opcode description table from `NEW_SYN.DAT`.

### Compile CCL Source

```bash
python -m omega_sim.tools.ccl_compile_cli disk/USER/MYTANK.CCL
python -m omega_sim.tools.ccl_compile_cli disk/USER/MYTANK.CAP -o out.TN --emit-map -v
```

Compiles a `.CCL` or `.CAP` source file to a `.TN` tank file using the SYNTAX.DAT-driven parser. The `--emit-map` flag generates a `.MAP` sidecar file for source-level debugging with the tracer. Hardware configuration is optional:

```bash
python -m omega_sim.tools.ccl_compile_cli --tank-class 10 --weapon 6 --scanner 10 \
    --special-items "1,0,2,0,3" disk/USER/MYTANK.CCL
```

### Format CCL Source

```bash
python -m omega_sim.tools.ccl_format_cli OGRE > ogre.ccl
```

Disassembles a `.TN` file and pretty-prints it as canonical CCL source. The output round-trips: compiling it produces identical P-code bytes.

### Inspect a Tank

```bash
python -m omega_sim.tools.inspect_cli OGRE --histogram
```

Prints chassis, equipment summary, P-code byte count, and (with `--histogram`) a frequency table of the most-used opcodes.

### Trace VM Execution

```bash
python -m omega_sim.tools.trace_cli --tank1 OGRE --tank2 EIDOLON --ticks 300 --only OGRE
```

Single-steps through the VM logging every opcode dispatch with program counter, mnemonic, and cycle cost. Use `--source` to overlay CCL source lines from a `.MAP` sidecar:

```bash
python -m omega_sim.tools.trace_cli --tank1 MYTANK --tank2 EIDOLON \
    --source MYTANK=disk/USER/MYTANK.MAP
```

### Run a Standalone Tournament

```bash
python -m omega_sim.tools.tournament_cli OGRE EIDOLON PANDA MIRAGE --rounds 4 --matrix
python -m omega_sim.tools.tournament_cli --all --rounds 2
```

## Running Tests

```bash
cd Omega_Python
python -m unittest discover tests -v
```

The test suite contains **648 tests** covering:

- **Opcode behavior** -- all 108 opcodes verified for correct state changes, operand consumption, and cycle costs
- **Damage model** -- hit tables, shield protection shifts, tank-class armor reduction
- **Terrain interactions** -- water damage, tree collision, bridge destruction, HQ damage
- **Scanner sweeps** -- SCANTBL.DAT-driven and cone fallback, all 6 scan modes
- **CommLink** -- end-to-end data pipeline between SCOUT and STRIKER tanks in a live 4-tank battle
- **Scanner lock, jammer, listener** -- lock encoding, jam break, listener gating
- **HQ victory** -- destruction eliminates teams, partial destruction does not, mutual destruction is a draw
- **CCL compiler** -- tokenizer, symbol table, compilation, round-trip against shipped .TN corpus
- **.SIM files** -- read/write round-trip, tank ranking updates, multi-battle aggregation
- **Golden battles** -- deterministic outcomes for known campaign matchups
- **Replay** -- recorded battles replay identically with the same RNG seed

## Game Data Files

The simulator reads the original OMEGA game data files from a `disk/` directory:

| File | Purpose |
|------|---------|
| `*.TN` / `*.TNK` | Tank definitions (P-code bytecode + equipment) |
| `*.FL` / `*.FLD` | Battlefield maps (64x64 tile grids) |
| `*.SIM` | Simulation configurations (lineups, teams, rankings) |
| `TERRAIN.TLB` | Terrain tile graphics (96 tiles) |
| `TANKS.TLB` | Tank and combat sprite graphics |
| `ALWAYS.TLB` | 16-color Atari ST palette |
| `OMEGA.FON` | 8x8 bitmap font (128 ASCII glyphs) |
| `SCANTBL.DAT` | Precomputed scanner sweep lookup table (5 angles x 8 directions) |
| `NEW_SYN.DAT` | Opcode description table (108 entries for disassembly) |
| `SYNTAX.DAT` | CCL parser state-transition table (for compilation) |
| `MESSAGES.BTX` | 87 game message strings |
| `ERRORS.BTX` | 24 error message strings |

**Campaign tanks on disk:** OGRE, EIDOLON, PANDA, MIRAGE, BUSTER, DINKY, DUCKY, INTREPID.
**User-authored tanks** (in `disk/USER/`): SCOUT, STRIKER, HUNTER, WANDER.
**Simulation files:** ORIENTAT.SIM, SCOUTSTR.SIM.

## Victory Conditions

A battle ends when only one team remains. Per the OMEGA manual (Section 3), a team is eliminated by either:

1. **Tank elimination** -- all of the team's cybertanks are destroyed (internal damage reaches 100%)
2. **HQ destruction** -- every HQ tile assigned to the team has been destroyed by enemy fire

Both routes are active simultaneously when HQ tiles are present on the battlefield. Battlefields without HQ tiles use tank elimination only. Teams that were never assigned any HQ tiles can only be eliminated by route 1.

## Project Structure

See [ARCHITECTURE.md](ARCHITECTURE.md) for detailed implementation documentation.

```
Omega_Python/
    main.py                     # CLI entry point (598 lines)
    omega_sim/
        config.py               # Game constants & data tables (313 lines)
        data/
            file_readers.py     # Binary file format parsers (691 lines)
            game_data.py        # Unified asset loader & cache (153 lines)
        sim/
            vm.py               # P-code virtual machine tick loop (321 lines)
            sim_state.py        # Battle state: tanks, teams, HQs, CommLink (361 lines)
            tank.py             # Per-tank runtime state (143 lines)
            battlefield.py      # 64x64 tile grid with destruction (81 lines)
            opcodes/            # 108 opcode handlers (~2,550 lines total)
                table.py        #   Central dispatch table
                movement.py     #   Move, turn, align (9 opcodes)
                combat.py       #   Fire, damage (8 opcodes)
                scanning/       #   Scan, detect, rotate, lock (20+ opcodes)
                conditionals.py #   All If...Then branches (43 opcodes)
                control.py      #   Branch, gosub, set variable (12 opcodes)
                special.py      #   Shield, repair, CommLink, jammer (16 opcodes)
                _helpers.py     #   Shared VM utilities
        render/
            renderer.py         # SDL2 desktop renderer (734 lines)
            web_renderer.py     # PIL-based web renderer (693 lines)
            web_server.py       # HTTP server for browser preview (366 lines)
            _layout.py          # Shared layout constants (119 lines)
        tools/
            disasm.py           # P-code disassembler (430 lines)
            disasm_cli.py       # Disassembler CLI
            inspect_cli.py      # Tank inspector CLI
            trace.py            # VM execution tracer (125 lines)
            trace_cli.py        # Tracer CLI
            battle.py           # Headless battle runner (146 lines)
            sim_runner.py       # .SIM multi-battle runner with rankings (261 lines)
            tournament.py       # Round-robin tournament engine (195 lines)
            tournament_cli.py   # Tournament CLI
            replay.py           # Deterministic replay engine (234 lines)
            ccl_compile_cli.py  # CCL compiler CLI
            ccl_format_cli.py   # CCL formatter CLI
            ccl/                # CCL compiler pipeline (~2,000 lines)
                compiler.py     #   SYNTAX.DAT-driven walker (939 lines)
                tokenizer.py    #   Lexical analysis (297 lines)
                symbols.py      #   Symbol table management
                keywords.py     #   CCL keyword definitions
                sourcemap.py    #   Source-to-bytecode mapping
                tank_writer.py  #   .TN file writer
                formatter.py    #   Code formatting
    tests/                      # 648 tests (~13,000 lines)
        opcodes/                # Per-opcode-group unit tests
        test_*.py               # Integration & regression tests
    disk/                       # Original OMEGA game data
        USER/                   # Player-authored content
```

**Total:** ~9,500 lines of production code, ~13,000 lines of tests.

## Data Sources

All data tables, file formats, and simulation mechanics were reverse-engineered from `OMEGA.PRG` (Atari ST, Motorola 68000) using Ghidra and verified against the original game manual. The Ghidra project database contains ~1,014 named functions, ~250 globals, ~20 enums, and ~15 structs.

## License

This is a reverse-engineering project for preservation and research purposes. The original OMEGA game is copyright Origin Systems, Inc. (1989). The game data files in `disk/` are from the original Atari ST release.
