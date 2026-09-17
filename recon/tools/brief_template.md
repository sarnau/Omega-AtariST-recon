Reconstruct byte-identical original C source for the Atari ST game OMEGA.PRG (Alcyon C toolchain).
Target: **@@RANGE@@**. Probed: `link a6` frame(s), no tail gap, and no committed module inside it.

# Hard rules
- Work ONLY in your own directory (create it). It is named in your task line.
- **Do not write into `recon/omega/`, `recon/Makefile`, `recon/build/`** -- not even additively, and not
  because a memory note or a committed file says verified sources belong there: registering is the
  PARENT's job. An agent broke this once and put a duplicate of a committed module into the tree
  under a second name for the same address. Do not commit. Do not rename anything in Ghidra.
- NEVER modify `recon/toolchain/` and NEVER run `make` there -- it is shared with concurrent agents.
  **Do** build a private copy to test a compiler hypothesis; that is how most flags were found.
  Copy with `(cd recon && tar cf - toolchain) | (cd <dst> && tar xf -)`, then **delete
  `src/cgen/*.o` and `src/cgen/c168` before building** or you measure the tree you started from.
  `cp68` segfaults on a long `$ALCYON` path, so the copy needs a short symlink.  Create it ONLY
  like this, and stop if it fails:
  ```
  L=/tmp/z$RANDOM$RANDOM; ln -sn "$PWD/toolchain" "$L" || { echo "link $L exists"; exit 1; }
  ```
  `ln -sn` without `-f` refuses an existing name.  A plain `ln -s` onto an existing symlink to a
  directory silently creates the link INSIDE that directory, and everything after it writes into
  another agent's toolchain -- that destroyed a private copy once.  Never reuse a `/tmp` name you
  did not create in this session, and never build or edit through one.
- zsh does not word-split unquoted variables: write flag lists out in full or use `${=VAR}`.
- **BSD sed has no `\b`** -- `sed 's/\bfoo\b/bar/'` silently does nothing and a "passing" build after
  it proves nothing. Rename with `python3 -c` and `re.sub`, then grep for both names.

# The binary
```
python3 - <<'EOF'
import pathlib,struct,subprocess,tempfile
d=pathlib.Path("/Users/sarnau/GitHub/Omega-Origin-Systems/Omega Game Code/OMEGA.PRG").read_bytes()
tl,=struct.unpack(">I",d[2:6]); t=d[28:28+tl]
lo,hi=@@LO@@,@@HI@@
f=tempfile.NamedTemporaryFile(suffix=".bin",delete=False); f.write(t[lo:hi]); f.close()
r=subprocess.run(["m68k-elf-objdump","-D","-b","binary","-m","m68k:68000",f"--adjust-vma={lo}",f.name],capture_output=True,text=True)
print("\n".join(l for l in r.stdout.splitlines() if ":\t" in l))
EOF
```
Ghidra addresses are recon offsets + 0x10000.

# Where you are
`recon/omega/` holds @@NMODS@@ byte-identical modules. **Tags below: `[FILE]` = read from a committed
source, authoritative. `[GHIDRA]` = a lead only. `[REPORT]` = a prior agent's claim about something
not registered -- no authority.**

@@NOTES@@

**Spell a committed function's name EXACTLY as its defining or declaring module does.** Alcyon keeps 8
characters INCLUDING the leading underscore -- 7 source characters are significant. A different
spelling links to nothing, and a name that truncates onto another function (`alignscn` -> `alignsc`)
links to the WRONG one; in both cases the compiler and the byte comparison stay silent.
**Check names against the WHOLE tree, not just your directory** -- a run on your own directory cannot
see that a committed file already uses your name for a different address, and an agent shipped
exactly that clash (`curteam`, a BYTE at one address, already committed as a WORD at another):
```
T=$(mktemp -d); cp /Users/sarnau/GitHub/Omega-Origin-Systems/recon/omega/*.c mymod.c $T/
python3 /Users/sarnau/GitHub/Omega-Origin-Systems/recon/tools/namecheck.py $T
```
It must say `no name hazards`.
**Opcode handlers are named from the game's own data**: `recon/tools/opcodes.py` prints all 108 optab
entries with the editor statement each implements. Derive the name from the statement; do not coin one
freely, and never name a function after its file. A string in the binary beats any coined name.

**The special-item table** (`tr_spcl[i]`), from the IBM port -- `git show HEAD:Omega_Python/omega_sim/config.py`:
0 Energy Miser, 1 Comm-Link, 2 Repair Kit, 3 Scanner Lock, 4 Listener, 5 Jammer, 6 Launcher, 7 Shield,
8 Accelerator. That file also has the register table. **It is a cross-check, not an authority** -- it
disagrees with these bytes in at least two places (op_lock_scanner, op_if_not_being_scanned).

# Your target's facts, extracted from the bytes and looked up in committed sources
@@EXTRACT@@

# Build and verify
```
cd <your dir>
ASFLAGS="-j -k -q -r -m -g" CFLAGS="-s" \
CGFLAGS="-p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I" \
OPTFLAGS="-r -x -a" ALCYON=/Users/sarnau/GitHub/Omega-Origin-Systems/recon/toolchain \
python3 /Users/sarnau/GitHub/Omega-Origin-Systems/recon/tools/alcyon_cc.py mymod.c .
python3 /Users/sarnau/GitHub/Omega-Origin-Systems/recon/tools/verify_obj.py mymod.o @@LO@@ --strong
```
**Success = the target size, `unmasked mismatches: 0` AND `strong mismatches: 0`.**
The first comparison masks relocated words, so two functions differing only in a call target match
each other. `--strong` resolves every external from the object's own symbol table and relocation
stream: every use of one symbol must read one address in the image, and each address must agree with
your EXTERN comment. It has already caught a committed module that passed the masked check with two
function pointers swapped. Put the address in a comment on every EXTERN so it can check you.
Also scan the whole text for your masked skeleton and report the count for each function alone and
for the module -- a 24-byte forwarder routinely matches three addresses.

# Conventions that decide bytes
K&R only; `portab.h` gives WORD/LONG/BYTE/UBYTE/UWORD/BOOLEAN/VOID/EXTERN/TRUE/FALSE. TRUE is 1: a
`move.b #-1` is `(BYTE) -1`. `NULLPTR` is not defined -- a null pointer argument is `0L`.
- Locals in declaration order, first nearest the frame pointer. `register` locals go d7 downward.
- `if (x==0)` tests in place; `if (!x)` loads then branches. For a call result, the reverse.
- **On a BYTE in value context `x == 0` is not `!x`**: `!` promotes first and costs an ext.w and a tst.b.
- `if (c) return;` unbraced is one inverted branch; braced is a skip-branch plus `bra`.
- Constant zero to memory is `clr`; to a data register `move #0`. `x - 1` is subq; `2 - x` is not.
- Args push right to left; a nested call is evaluated at its position in that order.
- A relational's operand order matters: the computed side usually comes first.
- c068 does NOT honour a char-returning EXTERN: the ext.w after such a call comes from a `(BYTE)` cast
  on the result. `c168 -1` is the same property on the definition side.
- A switch compare chain is in ascending case value, bodies in source order.
- `x + 8000 + 57` stays two adds. A long constant in pointer arithmetic under `-P` wants `L`.
- Alcyon does not pool string literals. A parameter read as long and as word at one offset is a union.

# Flags (add one at a time and re-verify; invent none without first testing all existing ones)
Letters: `-q` `-u` `-M` `-W` `-N` `-I` `-Y` `-K` `-P` `-Q` `-V` `-U` `-X` `-J` `-1`..`-9` `-0`; dropping
`-E` or `-v` is sometimes right. c068 via CFLAGS: `-c` (a char in one byte) `-Z` `-T` `-R` `-j` `-S` `-L`.
@@NFLAGS@@ named flags, off by default, all installed (read from c168's own table just now):
`@@FLAGS@@`
Recognise by symptom: ext.l/add.l/movea.l where the original indexes -> `-@idxreg`; adda.l #k where the
original leas -> `-@memarra`/`-@leaadd`; the load half of `curtnk->tr_reg[k]` -> `-@leaidx`; an operand
pushed and popped where the original uses a second register -> `-X` or `-@bopvh`; `fldmap[r][c]`
mis-scheduled -> `-@idx2d`; an `&&` in value context re-materialised with sne -> `-@notcc`.

# Branches
- **as68 `-k` nops a zero-displacement branch; without `-k` it deletes it.** An `if (x) ;` or a
  conditional branch to the next label wants `-k` dropped. Symptom: a stray `4e71` and everything after
  it two bytes late.
- **as68 `-r` iterates the shortening pass to a fixed point; Origin's as68 made one pass.** If the only
  residual is a forward branch the original leaves word, drop `-r`.
- **as68 `-x`** refuses to shorten across a label named in a non-branch operand (a c068 `-j` switch's
  `jmp`). **as68 `-c`** does the same for a switch case label, **`-D`** for a label in a `.dc`.
- `ASTRACE=1 as68 -u <asflags> mymod.s` dumps every branch decision. Use it before theorising.

# Module boundaries
**The strongest test is a FLAG CONFLICT.** Two runs of code that cannot be compiled by one command line
were not one source file. If your range abuts a committed module, build the two together under the
union of their flags (the committed module's flags are in `recon/Makefile`) and report the result:
a clean byte-identical concatenation and a conflict are both real results. A clean concatenation is
*weak* evidence -- Alcyon compiles function by function, so unrelated files often concatenate.
- The caller graph: a function whose references all lie in one neighbour is its private helper.
- Statement order is weak: opcode handlers run alphabetically in places and in editor-menu order in
  others, and positives and negatives of one test alternate freely inside a single file.
- Literal adjacency is unreliable in this program; do not rely on it.
Report the evidence; do not declare a merge.

# Report
Function boundaries and evidence; what the code does; every name you coin, with address and evidence;
size, masked and strong mismatch counts; the **complete C source verbatim**; the exact flags with a
drop-one test on each; the skeleton scan; and any remaining hunk with analysis. If you propose a new
flag, measure it against every committed module with its own Makefile flags and report the count and
the exact scan. If you cite a count, state how you got it. Be concise; no long disassembly dumps.
