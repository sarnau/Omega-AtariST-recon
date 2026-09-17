# Brief: fill one stretch of OMEGA.PRG's initialised data

You are working in `/Users/sarnau/GitHub/Omega-Origin-Systems/recon`, where OMEGA.PRG (Atari ST, Origin Systems, Alcyon C) is being reconstructed.

State of the reconstruction:
- **Text:** all 199568 bytes rebuild byte-identically from `omega/*.c` and `omega/*.s`.
- **Bss:** fully laid out (see `tools/bss_brief.md`, commits bad2c66 and bd9a130).
- **Data (your part):** OMEGA.PRG's initialised data is 0x58f8 bytes, from 0x30b90 to 0x36488, and only about 45% of it is defined by a module today.

## The model

- **Link order.** link68 lays the modules' data out in link order, which is text order (`build/ranges.txt`).
- **Order within a module.** c068 emits a module's data in source order: initialised definitions where they stand in the file. The string literals are pooled at the end of the file. c068 `-L` writes a `-T` jump table to the string pool as well.
- **Worked example.** `git show 739136f` is `omega.c`: its tables (`clrtab`, `usrrec`, the tile maps, `drvnum`) are defined *after* `main`, and its .data then matches 0x357a2..0x35900 exactly.
- **Gaps.** A GAP is a run of image data that no module defines yet. It lies between two placed modules in link order, so it belongs to one or more of the modules between them, including those two:
  - usually tables and initialised variables that the tree declares EXTERN today and has to define;
  - sometimes string literals of a module whose strings are not pooled the way the object does it.
- **MISPLACED modules.** Their .data exists but cannot be found in order. Their content or order is wrong: the string order, a missing definition in front of the strings, a wrong type width, or a wrong initialiser. A module can also be placed at a spurious match (a few zero bytes, or a short string that matches too early); `--strong` exposes that.

## Tools

- **`python3 tools/omega_data.py [--gaps] [--strong] [--build DIR]`** places every module's data in link order.
  - It lists the gaps, and the modules it cannot place (MISPLACED).
  - `--strong` checks every relocated long in the placed data: pointers into the module's own data or text, and externals against their image addresses. A wrong pointer means a wrong placement or a wrong initialiser.
- **Reading the image data:** dump it with Python, for example `d=open('../Omega Game Code/OMEGA.PRG','rb').read(); data=d[28+0x30b90:28+0x30b90+0x58f8]`.
  - An image address A is `data[A-0x30b90]`.
  - OMEGA.PRG ends with a relocation table (after text+data, with no symbol table). It tells you which data longs are pointers: the first long's offset, then byte steps where 1 means +254, 0 ends the table, and anything else is added.
  - A pointer's target tells you what it is: a string, a function (`build/ranges.txt` plus the defining module), or a variable.
- **Finding the users of an address:**
  - `python3 tools/verify_obj.py build/X.o ADDR --strong` lists every external a module uses, with its image address.
  - The EXTERN address comments in `omega/*.c` carry the same information.
  - A gap's contents are usually named by the modules around it; `grep` the tree for the addresses inside the gap.
- **`python3 tools/omega_link.py --build DIR`** trial-links everything and reports data symbols at or away from their image offsets.

## How to build without touching the shared tree

```bash
cd /Users/sarnau/GitHub/Omega-Origin-Systems/recon
W=<your scratch dir>
mkdir -p $W/src $W/b
cp omega/*.c omega/*.s $W/src/
cp Makefile $W/Makefile
# edit $W/src/* (and $W/Makefile only if a flag must change: prefer not to)
make -f $W/Makefile OSRC=$W/src BUILD=$W/b names
make -f $W/Makefile OSRC=$W/src BUILD=$W/b omega
python3 tools/omega_data.py --gaps --strong --build $W/b
```

A Makefile change does not rebuild existing objects: delete `$W/b/X.o` after changing flags.

## Acceptance

1. **Gaps and modules.** Each of your gaps is closed, or reduced as far as the evidence allows; say which bytes remain and why. Each of your MISPLACED modules is placed.
2. **Strong check.** `omega_data.py --strong --build $W/b` reports no wrong relocated long in any module in your range.
   - The whole report must not get worse outside your range either: any module outside it that was placed stays placed.
   - Note: the placement is sequential. A fix early in the file can move later matches, so compare the full `--gaps` output before and after.
3. **Text unchanged.** Every module you changed keeps its text byte-identical: `verify_obj.py $W/b/X.o ADDR --strong` gives 0 unmasked and 0 strong mismatches.
   - Its bss must not change either: check the bss size in the object header against `build/X.o`.
4. **Suites.** `make ... omega` (100%) and `make ... names` (no hazards) pass on your scratch tree.

## Evidence and naming rules

- **Names.** The tree's existing name for an address wins; do not rename. A new table gets a short name in the style of its module, marked COINED in the module's header comment, with an address comment.
- **EXTERN into definition.** When you define something a module declared EXTERN, remove that EXTERN from the defining module. Other modules keep their EXTERNs, with address comments.
- **Initialisers.** Write them the way the original would have: string pointers as string literals, function pointers as function names, small tables as brace lists.
  - Bytes that are plainly padding or unknown can be a BYTE array with hex values, but say so.
- **Placement.** Where a definition goes inside the file decides the data order: before or after the functions, and relative to other definitions. The string pool is always last.
- **Deciding the owner.** Pick the module that owns each part of a gap from the evidence: who uses it, what the pointers point at, and where the pool boundary falls. If the evidence says the bytes belong to a module outside your file list, stop and report.
- **Assembly modules** (`*.s`) define data with `.data` / `.dc.b` / `.dc.w` / `.dc.l`.

## Rules (strict)

- **Protected paths.** Do not write into `recon/omega/`, `recon/Makefile`, `recon/build/` or `recon/tools/`, not even additively. Registering is the PARENT's job. Do not commit, and do not rename anything in Ghidra.
- **Toolchain.** NEVER modify `recon/toolchain/` and NEVER run `make` inside it: it is shared with seven concurrent agents. If you believe a compiler change is needed, stop and report instead.
- **Private toolchain links.** If you need one, create it only like this: `L=/tmp/z$RANDOM$RANDOM; ln -sn "$PWD/toolchain" "$L" || { echo "link $L exists"; exit 1; }`. Never reuse a `/tmp` name you did not create in this session, and never build or edit through one.
- **Your files only.** Touch only the source files in your list; other agents own the other modules. If a file outside your list must change, stop and report instead.

## Report

- **Changed files:** the full path in your scratch dir of every source file you changed; the parent copies them.
- **Makefile lines:** any to change, which should be rare.
- **Per gap and per MISPLACED module:**
  - what the bytes are and which module owns them;
  - the evidence;
  - the before and after placement;
  - anything left unplaced, and why.
- **Checks:**
  - the `--gaps --strong` summary lines, before and after;
  - `verify_obj` for every changed module;
  - `omega` and `names`.
