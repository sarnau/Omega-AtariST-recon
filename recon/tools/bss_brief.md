# Brief: lay out one stretch of OMEGA.PRG's bss

You are working in `/Users/sarnau/GitHub/Omega-Origin-Systems/recon`, where OMEGA.PRG (Atari ST, Origin Systems, Alcyon C) is being reconstructed. All 199568 text bytes already rebuild byte-identically from `omega/*.c` and `omega/*.s`. The next goal is a byte-identical link, and your part is the uninitialised data (bss). Read `tools/bssgen.py`, `tools/omega_link.py` and `git show 433fabc` first: that commit is the worked example.

## The model (settled)

OMEGA.PRG's bss starts at 0x36488 and is 0x4b68 bytes long, in two regions.

- **Region 1, 0x36488..0x38eb2: each source file's own bss, file by file in link order.**
  - Link order is text order (`build/ranges.txt`).
  - c068 `-G` puts a global that is *defined* without an initialiser into its module's own bss, in definition order. `static` variables at file scope go there too, in the same order.
  - A run of the image's bss is reproduced like this:
    - define all of the run's variables, in address order, in ONE host module (the run's first user in link order), compiled with `-G`;
    - every other module keeps `EXTERN` declarations.
  - `authscr.c` (0x36488..0x36492) and `terscr.c` (0x36492..0x36748) are done this way.
- **Region 2, 0x38eb2..0x3aff0: the commons.**
  - link68 places commons by hashing their names, and Origin's names are lost, so the order cannot be recreated through hashing.
  - They are laid out by one explicit module, linked after every other module, that defines them in image order with `-G`.
  - A global definition also absorbs any `.comm` of the same name (link68's asgncomn), for example ldiv.s's `.comm _ldivr,4`.

## Tools

- **Address map:** every symbol's image address is what `tools/verify_obj.py build/X.o ADDR --strong` prints under "externals resolved". `build/ranges.txt` gives each module's ADDR. The EXTERN address comments in `omega/*.c` carry the same information.
- **`python3 tools/bssgen.py LO HI`** prints a run's definitions:
  - types come from the tree's EXTERN declarations, and sizes from the next known address;
  - bytes nothing names become `static BYTE bssXXXXX[n]` pads.
  - Check its output: a scalar followed by a pad may really be an array, and a type may need fixing. Keep the output only where the tree's uses agree with it.
- **`python3 tools/omega_link.py --build DIR`** trial-links everything and reports data and bss symbols at or away from their image offsets.
  - Other agents are working on other runs at the same time, so bss offsets past your run can be shifted by runs that are not done yet.
  - Judge your own run by **the host object itself**, using `python3 tools/symdump.py DIR/HOST.o`:
    - the bss size must equal HI-LO;
    - each symbol's bss value must equal its image address minus LO.
  - No other module in your run may have any bss of its own.
- **`python3 tools/omega_data.py --build DIR`** must report the same data placement as before your change. `-G` must not move any data.

## How to build without touching the shared tree

```bash
cd /Users/sarnau/GitHub/Omega-Origin-Systems/recon
W=<your scratch dir>
mkdir -p $W/src $W/b
cp omega/*.c omega/*.s $W/src/
cp Makefile $W/Makefile
# edit $W/src/*.c and $W/Makefile (add -G to the host's CP := line; create the line if missing)
make -f $W/Makefile OSRC=$W/src BUILD=$W/b names
make -f $W/Makefile OSRC=$W/src BUILD=$W/b omega
python3 tools/omega_link.py --build $W/b
```

- `make ... names` writes `$W/b/ranges.txt`, which the other tools read.
- A Makefile change does not rebuild existing objects: delete `$W/b/HOST.o` after changing flags.

## Acceptance for each run

1. The host's text is unchanged: `verify_obj.py $W/b/HOST.o ADDR --strong` gives 0 unmasked and 0 strong mismatches.
2. The host's bss size is exactly HI-LO, and every defined bss symbol sits at image address minus LO.
3. `make ... omega` and `make ... names` pass on your scratch tree: 100% coverage, no name hazards.
4. `omega_data.py --build $W/b` is unchanged, and no other module in the run has bss.

## Evidence and naming rules

- The tree's existing name for an address wins; do not rename anything.
- If a module in your run currently *defines* one of your variables (a plain `WORD x;` at file scope, which today becomes a `.comm`), make it an `EXTERN` with an address comment, and define the variable only in the host.
- Pads (`static BYTE bssXXXXX[n]`) are fine where no C module names the bytes. Say in the host's comment what reaches them, if anything does (assembly `Lg` references, for example).
- `Lg`-prefixed externals such as `Lg37460` are hand-written assembly referring to absolute addresses. C cannot define a name without a leading underscore. If such bytes fall in your run, either define them in an assembly host's `.bss`, or rename the assembly's reference to the C name. Report what you did and why.
- Add a short comment block above the definitions in the host: which run this is, and that `-G` lays it out.

## Rules (strict)

- **Protected paths:** do not write into `recon/omega/`, `recon/Makefile`, `recon/build/` or `recon/tools/`, not even additively. Registering is the PARENT's job.
- **No commits, no Ghidra:** do not commit, and do not rename anything in Ghidra.
- **Shared toolchain:** NEVER modify `recon/toolchain/` and NEVER run `make` inside it; it is shared with seven concurrent agents. No toolchain change should be needed. If you believe one is, stop and report instead.
- **Private toolchain links:** if you need one, create it only like this: `L=/tmp/z$RANDOM$RANDOM; ln -sn "$PWD/toolchain" "$L" || { echo "link $L exists"; exit 1; }`. Never reuse a `/tmp` name you did not create in this session, and never build or edit through one.
- **Your files only:** touch only the source files your runs need. The file list you were given is yours; other agents own the other modules. If a file outside your list must change, stop and report instead.

## Report

- **Changed files:** the full path in your scratch dir of every source file you changed. The parent copies them.
- **Makefile lines:** the exact lines to change.
- **Per run:**
  - LO..HI and the host;
  - the host's bss size and symbol check (from symdump);
  - the `verify_obj` result;
  - anything you could not place, and why.
- **Checks:** the result of `omega`, `names` and `omega_data.py` on your scratch tree.
