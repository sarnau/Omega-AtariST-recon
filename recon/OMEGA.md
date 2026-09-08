# OMEGA.PRG

Reconnaissance for the main program, done the same way as `COMMAND.PRG`. It is a
much larger target and one key crutch is gone, so this records what is
established before any reconstruction is attempted.

## Scale, and what is missing

	                 COMMAND.PRG    OMEGA.PRG
	text                    532       199568     375x
	data                    104        22776
	bss                       0        19304
	functions                10         1037
	symbol table       27 entries    none

**OMEGA.PRG carries no symbol table.** `COMMAND.PRG`'s 27 entries gave every
function a name and an exact boundary, and the whole reconstruction was driven
off them. Here there is nothing: boundaries have to come from `link a6` frames
and control flow, and the original names are simply gone.

That cuts both ways. The symbol table was also the one thing we could not
reproduce -- 292 of `COMMAND.PRG`'s 295 remaining differing bytes. With no
symbol table to match, a byte-identical `OMEGA.PRG` needs only text, data and
relocations, all three of which we already reproduce exactly for `COMMAND.PRG`.

Ghidra has the program loaded at base `0x10000`, so a Ghidra address is the file
text offset plus `0x10000`.

## The compiler is the same revision

`tools/markers.py` counts the instruction signatures each of the nine flags was
derived from. The bulk of `OMEGA.PRG` shows Origin's revision, not the kit's:

	nop (as68 -k)                     78 sites, 67 of them outside the tail
	move.b #imm,Dn (c168 -b)         364 sites, 350 outside the tail
	lea d(a6),An / move.l a6,Dn (-p)  81 / 2

The kit's own library has zero `move.b #imm,Dn` in 3113 symbols' worth of code
and never leaves a `nop` from a branch, so these are decisive.

## The odd region is not a library, and not another compiler

Ghidra names the largest function in it: `play_sound_effect`, at `0x2f15e`,
which loads sample data from TLB groups and converts rates to YM2149 timer
periods. The region is Origin's own game code -- the sound driver and its
neighbours -- and nothing else.

What sets it apart is a single C construct that `COMMAND.PRG` never uses:
**passing the address of a local**. All 27 of the arithmetic-to-`(sp)` sites,
every one, is preceded by a push of the frame pointer:

	2f714: movel %fp,%sp@          the frame pointer into the argument slot
	2f716: addil #-130,%sp@        making it &local at fp-130

	2f748: movel %fp@(8),%sp@      a long in the slot
	2f74c: movel %fp,%sp@-
	2f74e: addil #-80,%sp@         &local at fp-80, pushed

So the region is not a third body of code with its own conventions. It is the
same compiler meeting constructs that ten functions of `COMMAND.PRG` never
exercised, and the "odd" markers are what those constructs generate.

## Which means three flags are wrong, one of them just re-confirmed

**`c168 -r` is wrong, and the previous entry in this file saying it was
confirmed was wrong too.** The reasoning there -- 27 sites in the odd region,
zero in 187904 bytes of Origin's code -- treated the region as foreign. It is
not: those 27 sites are the ordinary stack skeleton doing `&local` as an
argument, and suppressing it is only harmless in a program that never takes the
address of a local. `COMMAND.PRG` does not, so it cannot see the difference.

Two more, both from the argument-slot rule and both invisible in `COMMAND.PRG`:

	writes to the (sp) slot, by size    move.w 30   move.l 39
	frames using the slot               34, of which 14 also have locals

**`c168 -s` restricts the slot to a word-sized last argument.** OMEGA puts a
long in it more often than a word.

**`c068 -s` reserves the slot only when the frame has no locals.** Fourteen of
the thirty-four frames that use the slot have locals as well.

Both were derived from `COMMAND.PRG`'s eight frames, where `_Load` has locals
and no slot and `_main` has neither. A rule that reserves the slot whenever some
call uses it -- the version before the `!nlocs` condition was added -- fits all
three of `_main` (link #0, no call slots an argument), `_Load` (link #-32, no
call slots an argument) and OMEGA's `0x2f744` (link #-84, slot plus 80 bytes of
locals). What is still unexplained is the c168 half: why `_Load` pushes both of
`Pterm`'s arguments when a slot-using rule would put the last one in the slot.

**`optimize -r` was wrong and is now fixed**, and this is the one OMEGA settles
cleanly, because the evidence does not depend on which band the code is in:

	reg        move #0   clr
	d0             327     0
	d1              20     0
	d2               1     0
	d5-d7            2     9

`move #0` into scratch, 348 times against never a `clr`; `clr` into a register
variable. Alcyon allocates variables from `R7` down and the prologue's
`movem.l Rn-R7` says how many, so `clr2mvi` tracks that line and rewrites only
registers below it. A probe confirms it: `clr R7` survives, `clr R0` becomes
`move #0,R0`.

## Re-derivation: two of the three fixed, one still open

**`c168 -r` is now an operand-class test, not a blanket suppression.** The
stack skeletons work on `(sp)` in place and the original does use them -- that
is what all 27 `&local` pushes are. What it will not do is drive one from a hard
left operand: for a function call it evaluates into a register and lets
`fixresult()` push. So `match()` refuses the stack column only when the left
operand is not `ADDRESSABLE`:

	if (rflag && bop && !ADDRESSABLE(ltp))
		return 0;

A probe shows both halves at once: `g(&buf[0], n)` keeps the in-place form,
`g(h() + 0x100L)` gets `add.l #$100,R0` then a push, which is `_main`.

**`c168 -p` now applies only to a register destination.** Bound for the stack
the original does not `lea`; it pushes the frame register and adds. So the ADDR
case leas for `FORREG` and otherwise rewrites to `ADD(reg, offset)` exactly as
`canon.c` would, then falls through to the ordinary match. This was predicted at
the end of the last round and OMEGA confirms it.

A side result: `pea d(a6)` appears **672 times in OMEGA and not once in the
kit's 24112 bytes of library**, so folding a push-and-add into a `pea` is
Origin's behaviour and ours is right to do it. The 27 sites are the exception
because most write the argument slot, `%sp@` with no pre-decrement, which a
`pea` cannot express.

**`c068 -s`'s `!nlocs` condition is still wrong, and is still there.** Removing
it costs `_Load` three bytes: it starts reserving a slot the original does not
have. So the rule is neither "no locals" -- OMEGA has fourteen frames carrying
locals and a slot -- nor "whenever some call uses one". The c168 half is wrong
too: it restricts the slot to a word-sized last argument, and OMEGA puts a long
in it 39 times against a word 30.

### The call-site census

`tools/callsites.py` extracts all **5027 call sites** in OMEGA.PRG with the
enclosing frame, any write to the `(sp)` slot, and the bytes cleaned up
afterwards. What it establishes:

	slot-using frames                    32 of 1037
	slot-using calls                     67 of 5027
	calls in a link #0 frame           1336, none using a slot
	what goes in the slot              37 long, 30 word
	calls inside slot-bearing frames     84, of which 67 use the slot,
	                                     2 have no arguments, 15 push

Three things follow. The slot is **rare** -- three per cent of frames, not the
common case COMMAND.PRG's eight made it look. **Both sizes go in it**, 37 longs
against 30 words, so `c168 -s` restricting it to a word-sized last argument is
refuted outright rather than merely unsupported. And within a frame that has
one, c168 uses it for 67 of the 82 calls that carry arguments, so the c168 side
is close to "use it whenever the frame has one" and the real determinant sits in
c068's reservation.

What that condition is remains unknown. It is not "no locals" (14 frames carry
both), not "any call with arguments" (`_main` has three and no slot), and not
"any call whose last argument is word-sized" (`_Load`'s `Pterm(0)` is exactly
that and it has no slot). The census is the dataset to fit against, and the
condition is commented as unresolved in `icode.c` where it is applied. The flag
stays meanwhile because `COMMAND.PRG` is byte-identical with it and `make
verify` would catch any regression.

## The standing lesson

`COMMAND.PRG` is 532 bytes and ten functions. Four of the nine flags turned out
to be fitted to constructs it happens to contain, and three of those four are
still wrong. Two of the three have now been re-derived against OMEGA and are properly
conditioned; the third is known-wrong and marked as such at the source. Every
remaining flag should get the same treatment before any bulk reconstruction is
built on it.

## The harness

`make omega` runs `tools/omega_verify.py`. COMMAND.PRG is verified by linking
the whole program and diffing it against the original; OMEGA.PRG cannot be,
because until every one of its thousand functions exists there is nothing to
link. So each module is located inside the original on its own.

An object and the linked image disagree at every absolute address, so the search
masks the words the object's own relocation table marks as fixups and requires
every other word to match. The DRI types are in `sendc68.h`: 0 is an absolute
data word and 7 the first word of an instruction, neither of which moves; 1-6
are data, text, bss, external, the upper word of a long, and a pc-relative
external, and all six differ after linking. Masking anything else -- as a first
version of this did, treating every non-zero type as a fixup -- throws away most
of the evidence and lets modules match in several places at once.

A module that is found is reconstructed: those bytes of the original are
accounted for, wherever the linker put them. Coverage is reported in bytes and
in whole functions, a function being a `link a6` frame, and the target fails if
coverage drops below its recorded baseline.

## What is already reconstructed

Two modules, both shared with `COMMAND.PRG` and both already written:

	crunts1.s     116 bytes  at 0x000000   the startup
	cmd2.c        104 bytes  at 0x0307a2   PTPut, puts, putchar

	220 of 199568 text bytes (0.11%), 3 of 1037 functions

`cmd2` was found by the harness rather than assumed: 48 of its 52 words match
exactly and the remaining 4 are the two `jsr _trap` addresses. It was meant to
be a negative control -- a COMMAND.PRG module that should not appear in OMEGA --
and turned out to be genuinely shared.

The startup is likewise byte-for-byte identical; its 18 differing words against
COMMAND.PRG's copy all begin longwords listed in OMEGA's relocation table.

## Ghidra's annotations make this tractable

The program in Ghidra has types and variable names on essentially every
function, which changes the method entirely. `Pterm` at `0x2f72c` decompiles to

	void Pterm(uint16_t retcode)
	{
	  _gemdos(GEMDOS_Pterm,retcode);
	}

and written back as K&R C in `omega/gemdos.c` it compiles **byte-for-byte
identical** to the original, `4e56 fffc / 3eae 0008 / 3f3c 004c / jsr / 548f /
4e5e / 4e75`, the only masked word being the relocated `jsr` target. `make
omega` finds it at `0x2f72c`, which is where Ghidra said it was.

So the workflow is: read the typed decompilation, write K&R C in the style the
compiler expects, compile with the nine flags, and let the harness confirm the
bytes. Names cost nothing here because OMEGA has no symbol table.

Two cautions from the first two functions. Ghidra's `lVar1` in `Fopen` is a
decompiler temporary, not a local -- the original returns the `_gemdos` result
directly, which is why its frame is 84 rather than 88. And OMEGA's OS bindings
are real functions where COMMAND.PRG's are macros, so `command/osbind.h` does
not carry over.

### Fopen is the test case for the last open flag

`Fopen` sits right after `Pterm` and does not match, in a way that isolates the
unresolved condition exactly:

	original   link #-84   80 bytes of name[] plus a 4-byte slot,
	                       all three calls delivered through the slot
	ours       link #-84   80 bytes of locals and no slot, everything pushed

Our c068 refuses a slot to a frame that has locals. `Fopen` has 80 bytes of them
and a slot; `COMMAND.PRG`'s `_Load` has 32 and none.

### What compiling both establishes

Dropping the `!nlocs` condition and giving `_Load` 28 bytes of pad rather than 32
brings it out at the **right size with only two differing bytes in the whole
program**, both in one place: `Pterm(0)`, where the original pushes the zero
with `clr.w -(sp)` and we write it into the slot. So `_Load` really does carry a
slot, its pad is 28 bytes, and the frame half of the rule is `usesslot` with no
`!nlocs` -- which is also what OMEGA says, with 14 frames carrying locals and a
slot.

The obvious fix for the residue does not work. OMEGA pushes a zero argument 759
times against 5 slot writes, but making c168 push zero constants costs `_Load`
eight bytes rather than two: other calls change with it. So the exception is not
simply "a zero is pushed".

Nor is the frame condition simply `usesslot`: `_Load` pushes *every* argument,
including non-zero ones like `filename`, while `Fopen` slots every one. Under
`usesslot` alone `_Load` would slot `filename` too.

Two features distinguish them that nothing so far has tested: `_Load` is
recursive, and it takes the address of a **parameter** where `Fopen` takes the
address of a **local**. Both are cheap to probe and neither has been.

The flag therefore stays as it is. It is wrong -- `Fopen` proves that -- but the
replacement is not yet known, and `COMMAND.PRG` is byte-identical with the
current one.

## What reconstructing the rest would take

`COMMAND.PRG` is 532 bytes and ten functions, and reaching byte-identical text
took the whole of this work: nine compiler flags, a 112-object regression
corpus, a frame oracle, and a per-function source reconstruction. `OMEGA.PRG` is
375 times larger with a hundred times the functions and no names.

The pieces that carry over are the toolchain -- which now reproduces the kit's
objects exactly -- and the flags. What does not carry over is the method: at ten
functions a human-readable source can be recovered by hand from the
disassembly, and at a thousand it cannot. Progress would need

- module boundaries recovered from `jsr` against `bsr`, as was done for
  `COMMAND.PRG`, to fix link order;
- the two disputed flags settled against the tail region;
- and then the actual per-function work, which is the bulk of it.

None of that is blocked. It is simply a project of a different size, and this
file is the starting point for it rather than a report of it.
