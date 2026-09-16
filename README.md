# Atari-Omega

Omega: Neural Cybertank Design & Simulation

Reverse engineering of the Atari ST version. But I've included the Amiga and the Macintosh version as well.

## Byte-identical rebuild of OMEGA.PRG

`recon/` holds reconstructed C and assembly source for the Atari ST program `OMEGA.PRG`. It also holds the Alcyon C toolchain (Digital Research / Atari Developer's Kit) that compiles it. Compiled and linked, the source reproduces the original executable byte for byte:

| | size | differing bytes |
|---|---:|---:|
| header | 28 | 0 |
| text | 199568 | 0 |
| data | 22776 | 0 |
| bss (not stored in the file) | 19304 | laid out at the original addresses |
| relocation table | 11279 | 0 |
| **whole file** | **233651** | **0** |

SHA-1 of both the original and the rebuilt file: `d3a44538e58815c0b227460d4a4753b08e64491b`.

### Building and checking

```bash
make -C recon all
```

`make all` does the following:

- rebuilds `COMMAND.PRG` (the loader in `AUTO/`) and checks it function by function;
- compiles every module of `OMEGA.PRG`;
- runs the name check;
- links the program and compares it with `Omega Game Code/OMEGA.PRG`.

It fails unless the linked file is identical. The comparison reports each region separately (header, text, data, relocations), so it shows where a difference sits.

Other targets in `recon/Makefile`:

| target | what it does |
|---|---|
| `make omega` | locates every compiled module in the original's text; coverage must stay at 100% |
| `make names` | checks link-level names: 8-character truncation clashes, and one address with two names or one name with two addresses |
| `make omega-prg` | the full link and byte comparison; the linked file is `recon/build/omega.prg` |
| `make corpus`, `make compare` | regression checks for the toolchain itself |
| `make tools` | rebuilds the native Alcyon tools from `recon/toolchain/src` |

### Layout

- `recon/omega/`: 416 C modules and 10 assembly modules. Each file's header comment gives its address in the original, the evidence for its boundaries and names, and the compiler flags it needs.
- `recon/command/`: the reconstructed `COMMAND.PRG`. Its startup (`crunts1.s`) and `cmd2.c` are linked into `OMEGA.PRG` as well.
- `recon/toolchain/`: the Alcyon tools. `cp68`, `c068`, `c168`, `optimize`, `as68`, `link68` and `relmod` are native builds of the DRI sources; the original Atari binaries are kept for emulation under Hatari.
- `recon/tools/`: the verification scripts (`verify_obj.py`, `omega_verify.py`, `omega_data.py`, `omega_link.py`, `omega_prg.py`, `namecheck.py`, …) and the briefs used to split the work across agents.
- `recon/OMEGA.md`, `recon/FINDINGS.md`, `recon/MISMATCHES.md`: notes on the program and on the compiler.

### How it matches

- **Compiler.** Origin built OMEGA with an earlier Alcyon revision than the one that survives. The differences are modelled as extra, per-module code-generator options (`c168 -@…`, `c068 -G/-P/…`). Each option is off by default and measured against every other module before it is used. A module's options are listed in its header and in `recon/Makefile`.
- **Text.** All 1037 functions (427 modules with code) are rebuilt from source. The link order is the order of the modules in the original text.
- **Data.** Each module's initialised data is laid out in link order: its definitions where they stand in the file, then its pooled string literals. Where the original data order shows that two of today's modules were one source file, they are merged (`posedit.c` into `btlscr.c`, `pcvar.c` into `shwcode.c`).
- **Bss.** The original bss has two parts:
  - **Each source file's own variables, in link order.** c068 `-G` lays a file's globals out in its own bss section.
  - **The commons.** link68 ordered these by hashing their original names, which are lost, so `commons.c` defines them explicitly and is linked last. Some of their names sit at odd addresses; c068 `-N` keeps a char array at its exact size there.
- **Names.** `OMEGA.PRG` has no symbol table, so almost every name in the source is reconstructed. The exceptions come from `COMMAND.PRG`'s symbol table (the startup's `_trap`, `_trap13`, `_trap14` and `__main`), the Alcyon library, and the game's own strings. The name check guarantees that every module refers to each address by a single name.

`COMMAND.PRG` itself rebuilds with identical code, data and relocations, but not identical symbol-table bytes: the surviving compiler emits a different set of local symbols. See `recon/MISMATCHES.md` and `recon/toolchain/README`.
