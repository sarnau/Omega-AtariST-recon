# OMEGA.PRG

**What this file is.** The reconnaissance record for the main program: what was known
about the target before anything was reconstructed, and then, module by module, how each
compiler and assembler difference between the kit's Alcyon revision and Origin's was
found and turned into a flag. It is a working log, written forward in time. Sections are
in the order they were written, a later one may correct an earlier one, and the byte
tallies scattered through it -- `4830 of 199568 text bytes (2.42%)` and so on -- are the
coverage *at that point*, not a claim about the tree. Nothing has been deleted; where
something was later settled or refuted, a **Resolved** note says how.

**How current: superseded by the finished reconstruction in `recon/omega/`.** This file
stops at 19.4% coverage, which is roughly where the method stopped being interesting and
started being repetition. The work carried on for another 80% of the binary and finished:

	make -C recon omega-prg    OMEGA.PRG IS BYTE-IDENTICAL
	                           header 28, text 199568, data 22776, reloc 11279,
	                           0 bytes differing in any region; 233651 bytes,
	                           the same length as the original
	make -C recon omega        199568 of 199568 text bytes reconstructed (100.00%)
	                           1037 of 1037 functions
	make -C recon names        no name hazards

"What reconstructing the rest would take", two thirds of the way down, is where the
plan for that was written; the sections after it are the last few rounds this file
records, and the closing section, "How it finished", is what happened once it stopped
being updated. Read this as the record of *how Origin's compiler was reconstructed*;
read `recon/omega/` for the result, where each module's own header comment carries its
address, its flags and the evidence for its source shape.

Since this file was written the source was also made readable: hundreds of magic numbers
became named constants in headers under `recon/omega/*.h`. The quotations below are from
the sources as they stood at the time, so a constant quoted here may now be spelled as a
name, and one identifier named here never survived the paragraph that names it (marked
where it occurs). The byte output is unchanged -- that is what `make -C recon omega-prg`
gates.

*The file's original opening, kept for the position it was written from:*

> Reconnaissance for the main program, done the same way as `COMMAND.PRG`. It is a
> much larger target and one key crutch is gone, so this records what is
> established before any reconstruction is attempted.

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

***The third is settled too, two sections further down.** "The slot is a per-module
property -- settled" is where it ends: the `!nlocs` condition and the `usesslot`
machinery behind it were deleted, and `-s` became a flag saying *this module has no
argument slot*. The census below is what forced that, and it is still the evidence, so
it is left exactly as it was written.*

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

***Resolved: there is no per-function condition.** Every candidate above was rejected
because the question was the wrong shape. The two clusters in the next-but-one section
give it away -- the slot follows the *object*, not the function. `icode.c`'s comment is
now a description of that rule rather than a note that it is unknown, and the `usesslot`
flag is gone.*

## The standing lesson

`COMMAND.PRG` is 532 bytes and ten functions. Four of the nine flags turned out
to be fitted to constructs it happens to contain, and three of those four are
still wrong. Two of the three have now been re-derived against OMEGA and are properly
conditioned; the third is known-wrong and marked as such at the source. Every
remaining flag should get the same treatment before any bulk reconstruction is
built on it.

*This held for the whole project and is the single most useful paragraph in the file.
Every flag added after this point was derived from a count over the whole 199568-byte
image -- the sites a rule requires **and** the sites it forbids -- rather than from a
diff of the module in hand. Several later sections record a flag that matched its own
control perfectly and still had to be reverted because the second count was never taken.*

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

***Superseded, and the sentence about linking is no longer true.** Once every function
existed there *was* something to link: `make omega-prg` links the whole program with
`tools/omega_prg.py` and compares it with the original region by region, which is the
check that gates everything now. The located-module search is still there as `make
omega`, and `make names` runs `tools/namecheck.py` over the ranges it produces -- link
hazards a byte comparison cannot see, such as two names on one address, one name on two
addresses, or two names that collide when truncated to eight characters.*

## What is already reconstructed

*The starting line: 0.11%. Every tally like it below is a milestone on the way, and the
last one in this file reads 19.43%. It finished at 199568 of 199568 bytes and 1037 of
1037 functions, from 428 objects.*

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

### The slot is a per-module property -- settled

`Fopen` was the test case, and probing it settled the last open flag.

Recursion is not the determinant: 3 of OMEGA's 13 recursive frames use the slot.
Address-of-parameter looked possible -- 0 of 8 such frames use one -- but against
a 3.3% base rate that proves nothing.

What settles it is where the slot-using frames **are**. All 34 lie in the last
5.5KB of a 199568-byte text, in two tight clusters:

	0x2f614 .. 0x30156   27 frames
	0x30676 .. 0x30b4e    7 frames

`cmd2` sits at `0x307a2`, inside the second one. And in `COMMAND.PRG` exactly
`cmd2`'s three functions use the slot while `cmd1`'s and `cmd3`'s five do not.
So the slot is **a property of the module, not of the function**, and every
per-function rule tried against it was fitting noise.

The same is true of the push-and-add-to-`pea` fold, with a perfectly
complementary distribution: **0 of OMEGA's 672 `pea d(a6)` sites are in those two
clusters**. The modules that carry a slot also never fold.

So both are per-module flags now, set per target in the `Makefile` the way
`ASFLAGS` already was:

	c068/c168 -s   this module has no argument slot
	optimize  -x   this module does not fold a push and an add into a pea

`cmd1` and `cmd3` get `-s`; `cmd2` and OMEGA's `gemdos` get `-x`. With that,
`Fopen` compiles byte-identically and `omega/gemdos.c` is back in the build at
90 bytes.

Two details fell out of the implementation. c168 learns whether the frame has a
slot from a `*slot` marker c068 writes into the link file, and that marker has to
be emitted whenever the slot **exists** -- not only when it costs four frame
bytes. With registers saved it is instead the extra register the `movem` saves
and the epilogue's `tst.l (sp)+` discards. Getting that wrong cost the corpus 40
of its 62 exact matches, which is precisely what the corpus is for. And the old
`usesslot` machinery in c068 is gone, since nothing decides the slot per
function any more.

## The gemdos module: thirteen functions, 610 bytes, exact

`omega/gemdos.c` now holds the whole run from `0x2f72c` to `0x2f98e` and matches
byte for byte: `Pterm`, `Fopen`, `Fcreate`, `Fread`, `Fwrite`, `Fclose`,
`Fdelete`, `Frename`, `Fseek`, an unused 128-byte-unit `Fseek128`, and the
three-function bump allocator -- `get_BSS_top`, an unused stack probe, and
`alloc`, which takes memory from the end of BSS upward and refuses to come
within about 2K of the stack. Each was
read off Ghidra's typed decompilation and checked against the disassembly for
argument order and widths -- Ghidra prints the GEMDOS argument list in call
order, which is the reverse of the push order, and its `lVar1` temporaries are
not locals.

`tools/omega_diff.py` was added for this: where `omega_verify.py` only says found
or not found, it lines a module up at the offset it should occupy and names the
first word that differs.

### The older modules take a different flag set entirely

Extending the module turned up two more per-module differences, both visible in
`Fseek128`:

- it ends `moveq #-1,%d0` / `clr.w %d0`, so as68's `-q` is off here -- the
  moveq folding that `cmd1` and `cmd3` have to suppress is wanted;
- `clr.w %d0` survives into a scratch register, so `optimize -r` is off too;
- and `0x2f94c` reaches its neighbour with `bsr`, so `-j` is off as well.

Put together with the slot and the `pea` fold, the picture is simple: **the
older modules are the stock toolchain, and the newer ones carry every flag.**

	older (slot-bearing)   optimize -x, and nothing else at all
	newer                  c068/c168 -s -p -b -r, optimize -r, as68 -j -q -k

The `alloc` function proved the "nothing at all" half. Written with `-p` still
on it produced `cmp.l #-2040(R14),R0`, which as68 rejects as an invalid
instruction length: with `-p` the ADDR node survives `canon.c` and the compare
skeleton then uses a frame-relative address as an immediate. Dropping every
c168 flag for the module gives the original's `move.l fp,d1 / add.l #-2040,d1 /
cmp.l d1,d0`.

That is what an upgraded compiler and a prebuilt runtime linked in unchanged
would look like, and it means a new module's flags follow from which cluster it
falls in.

	830 of 199568 text bytes (0.42%), 16 of 1037 functions

## The fileio module: four functions, 648 bytes, exact

`omega/fileio.c` covers `0x2f98e` to `0x2fc16`. It is a separate module from
`gemdos.c` -- it reaches `Fopen` with `jsr` but its own `appendsep` with `bsr`,
and that pairing is what fixes the boundary. `bsr` is PC-relative and so is not
masked by the relocation table, which means a module has to contain every
function between two of its own that call each other, or the match fails.

	fopensearch   opens a file, retrying under A:\etc or A:\bin
	Fsize         seek to end, seek back, return the end position
	addext        append an extension unless one is already there
	appendsep     append the path separator unless the path ends in one

Only `Fsize` is reachable in the shipped game; the linker kept the other three
because they share the module.

One correction was needed after the first attempt, and it is the kind that will
recur. Written as

	h = Fopen(filename, mode);
	if (h >= 0)

it produced a `tst.w` the original does not have: the original leans on the
`move.w %d0,h` to set the condition codes, so the assignment belongs inside the
test.

	if ((h = Fopen(filename, mode)) >= 0)

`omega_diff.py` located it immediately -- first divergence at module offset
`0x18` -- which is what makes this practical at four functions a time.

	1478 of 199568 text bytes (0.74%), 20 of 1037 functions

## The string module: nine functions, 372 bytes, exact

`omega/string.c` covers `0x2fc16` to `0x2fd8a`: `atoi`, two empty functions, two
printer bindings, `strcat`, `strcmp`, `strcpy` and `strlen`. `strcat` reaches
`strcpy` by `bsr`, which is what holds the module together.

The two empty ones are not padding -- each has its own frame, so they were
written as empty functions and kept.

`atoi` accumulates negatively, `n = n * 10 - (*s - '0')`, and negates at the end
unless a minus sign was seen. That is the standard way of not overflowing on the
most negative value, and it has to be written that way round to match.

`strcpy` needed the same kind of correction as `fopensearch` did, one level
deeper. The obvious

	while (*dst++ = *src++)
		;

reuses the value it stored, but the original stores memory to memory and then
re-reads the source for the test, which is a `do`/`while`:

	do
		*dst++ = *src;
	while (*src++);

Everything before it -- 302 of the 372 bytes -- was already right, so
`omega_diff.py` pointed straight at the one function that was not.

	1850 of 199568 text bytes (0.93%), 29 of 1037 functions

## The strsearch module: three functions, 184 bytes, exact

`omega/strsearch.c` covers `0x2fd8a` to `0x2fe42`: `strchr` and two span
routines. The printf layer above reaches `strchr` with `jsr`, which is what puts
the boundary here rather than further on.

Ghidra's prototype for the span routines is confused -- it folds the four
parameters into two and reads the loop counter as part of a pointer -- so these
came off the disassembly instead. The parameter layout there is unambiguous:
`+8` long, `+12` word, `+14` long, `+18` word, and the call passes the last
three of them as `memchr(set, setlen, *p)`.

`memchr` at `0x308fe` returns an **index** rather than a pointer, and returns
the set length when the character is absent. That is what the two routines test:
one spans while the result equals the length, the other while it is less. They
are `strcspn` and `strspn` in effect.

This one matched on the first attempt, the first module to do so.

	2034 of 199568 text bytes (1.02%), 32 of 1037 functions

## The parse module: sixteen functions, 730 bytes, exact

`omega/parse.c` covers `0x2fe42` to `0x3011c`: token scanning, a
case-insensitive prefix match, the console layer -- `kbhit`, blocking and timed
waits, raw in and out, a line reader -- a busy-wait `tick`, and `printf` and
`sprintf` over a shared `_doprint`. Sixteen functions, and the largest module so
far.

The `bsr` web fixes its extent at both ends: `0x2ff4a` reaches `0x2ff9a` and
`0x2ff64` reaches `0x3008a`, so all of that is one unit, while `0x30156` is
reached by `jsr` and `0x3011c` is `bsr`-ed from inside `0x30156`, which puts the
far end at `0x3011c`.

Four corrections were needed, and three are new kinds:

- **Eight-character significance.** `conwait` and `conwaitfor` both truncate to
  `_conwait`, which as68 rejects as a redefinition. Names have to be distinct
  inside eight characters including the leading underscore. *The timed wait is
  called `conwtim` in `omega/parse.c`; `conwaitfor` never survived this
  paragraph. `make names` exists to catch this class of clash across the whole
  tree, and it caught several later ones.*
- **`if`/`else` versus early return.** An `else` after a returning block emits a
  dead branch. Two functions here have that branch and two do not, so the source
  distinguishes them: with `else` for `prnready` in `string.c`, without for
  `kbhit` and the timed wait.
- **`ext.w` means an explicit cast.** `pstr[0] = min(maxlen, 128)` stores
  directly; the original sign-extends first, which is `TOCHAR`, so the source
  reads `pstr[0] = (BYTE) min(maxlen, 128)`. Declaring `min` as returning `char`
  does *not* produce it -- the cast has to be written.
- **`&fmt + 1`** is how both `printf` and `sprintf` reach their variadic
  arguments.

### Three more per-module flags

This module also needed three toolchain behaviours turned off for the older
cluster, all of which the earlier modules simply never exercised -- the whole
range `0x2f72c`-`0x30156` contains no absolute `pea`, no `lea` stack cleanup and
two long-form `adda.l`:

	optimize -x   now also suppresses mvi2pea, the immediate-push pea fold,
	              and the adda.l-to-adda.w narrowing
	c168 -k       lea for stack cleanup past 8 bytes; without it, adda.l

`popstack()` had lost its `adda.l` branch entirely when the `lea` went in, so
that is restored and now selected by `-k`. `COMMAND.PRG` takes `-k` and is
unaffected.

	2764 of 199568 text bytes (1.38%), 48 of 1037 functions

## The doprint module: four functions, 1670 bytes, exact

`omega/doprint.c` holds all four functions of the module at `0x3011c` --
`fmtchr`, `doprnt`, `putnum` and `putlnum` -- and is **byte-identical, all
1670 bytes**. Its length was the first thing to get right: the module is 1670
bytes, not the 1668 that an earlier build's own output had suggested.

Walking the jump table was the first step. The `DSW` dispatch puts the case
values at `0x36398` and the targets 120 bytes further on, so the thirty cases
and their code blocks read straight out of the data segment. The format language
turns out to be far larger than printf: alongside `%c %d %u %x %o %s %l` there
is an arithmetic set that rewrites the current argument in place and re-parses
(`%+ %- %* %/ %# %& %| %^ %~ %< %> %\ %b`), a repeat block `%N(...%)`, a select
`%[...%;...%]`, argument positioning `%g`, recursion `%r`, and `%z` for N nuls.
A caller may also supply a parse table, whose matching entry is called through a
function pointer indexed out of the variadic arguments.

Six corrections were needed along the way, four of them new kinds:

- **`VOID (*f)()` is rejected** as a parameter type; `WORD (*f)()` is accepted.
- **`(&p)[n]` is rejected** where `p` is a parameter, but `*(&p)[n]` and
  `*(&p + n)` are accepted, and calling one needs the cast written out:
  `(*(WORD (*)()) *(&parsetab + n))(...)`.
- **`while (1)` and `for (;;)` differ.** The former emits the entry branch to a
  folded always-true test that the original has; the latter emits nothing.
- **A skip loop with the test at the top** and no entry branch is a `while` with
  an *empty* body and the condition inverted -- `while (*fmt && (*fmt++ != '%'
  || *fmt != ')')) ;` -- whose entry `bra` as68 then deletes.

Plus two already-familiar ones: an assignment belongs inside its test where the
original leans on the move's flags, and an `ext.w` before a byte store means an
explicit `(BYTE)` cast.

### One more per-module optimizer pass

`optimize -x` now also suppresses `mv2wtol`, which merges two adjacent word
pushes into one long push. The original pushes `doprnt`'s width and argument
separately. Gating all four word-to-long passes overshoots by eighteen bytes --
only the stack-modification variant is wrong here.

### The long remainder: canon's narrowing, now behind -w

`putlnum`'s `base = value % (LONG) base` came out as a 32/16 `divs.w` where the
original calls the long-remainder helper. Four earlier explanations had been
tried and disproved, and a fifth -- a `fr_div` skeleton row -- was wrong too:
the instrumentation that produced it printed every row whose *types* matched,
not the row finally selected, so it named a row the compiler never chose.

Compiling the shape in isolation settles it. With the result returned as a
`LONG` the compiler emits `jsr lrem`, signed or unsigned divisor alike; only
assigning the result back into the `UWORD` gives `divs`:

	LONG v; UWORD b;
	t = v % (LONG) b;   /* t is LONG  */   jsr lrem
	b = v % (LONG) b;                      divs 12(a6),d0

So it is the **assignment**, not the divide. `canon.c`'s `ASSIGN` case carries a
rule for exactly this -- *"long / int, assigned to int: we can make use of the
fact that divs does exactly that"* -- which strips the `INT2L` off the divisor
and turns the `LMOD` back into a `MOD`. Its own comment marks it as a rule that
already caused trouble elsewhere in the kit.

It now sits behind c168's **`-w`**, off by default (`-n` was
already taken by `as68`). That default is the one choice here with no corpus
backing either way, and the reason is worth stating plainly: instrumenting the
rule and compiling all 146 library sources fires it **zero times**, and it fires
nowhere in `COMMAND.PRG` either. The corpus can neither confirm nor refute it,
and `OMEGA`'s `putlnum` is the only witness. Both settings are byte-identical
for every other module in the project.

The kit's own `c168` does narrow -- compiling the control above under Hatari
with the original binary gives `divs` -- so `-w` off is a deliberate deviation
from it, not a reconstruction of it. `make compare` therefore passes `-w` on the
native side, or it would be comparing two different compilers rather than
checking that ours reproduces the kit's.

### The duplicated bra: samebra, gated on -x

`c168` emits the default case's `bra L22` and then its own end-of-switch
`bra L22` immediately after. `optimize`'s `samebra` pass deletes one of the
pair; the original keeps both. Gating that pass on `-x` matches, alongside the
other passes the older revision does not run.

One trap: `samebra` is the **last** pass, and the passes ping-pong between
`in_buff` and `out_buff` with a `SWAP()` after each. Only `samebra` has no
`SWAP` after it, because the file is written from `out_buff`. Skipping it
therefore has to hand the text over by hand, or the previous pass's stale buffer
gets written -- which showed up as `as68` failing every OMEGA module with
`i.t. overflow` on a truncated `.s`.

### The parsetab escape is a goto

The one remaining word was the displacement of a single `bra`. Three targets sit
six bytes apart at the end of `doprnt`: the switch's end label, the `while (1)`
continue label, and the loop's exit. The original branches to the first.

	break;      -> loop exit,      six bytes wide
	continue;   -> continue label, two bytes wide
	goto done;  -> switch end,     exact

No C statement jumps to the end of a switch from before it, so the original used
a label placed after the switch, which then falls into the loop's own `break`.
Everything else in the module was already byte-for-byte.

	4434 of 199568 text bytes (2.22%), 52 of 1037 functions

## The tail past cmd2.c

`cmd2.c` ends at `0x3080a`, leaving 902 bytes to the end of the text. Fifteen
functions sit there, and one piece of structure sorts them: the only call
*inside* the region is a `jsr` from `0x30a40` to `0x30996`, and a `jsr` between
two functions means two modules. Everything below that boundary carries the
argument slot -- `link #-4` for the register-less bodies, and for the rest a
`movem` that saves one register more than the epilogue restores, with the spare
discarded by `tst.l (sp)+`. Everything above it does not.

Every one of the fifteen is reached only by `jsr`, from outside. Nothing calls
them with `bsr`, so the call encodings say where the modules divide but not how
the functions group within them -- which does not matter for the bytes, since
the linker concatenates and the per-module flags are uniform across the run.

## The minmax module: five functions, 138 bytes, exact

`abs`, `max`, `min` and unsigned `max`/`min`. The last two have **no caller
anywhere in the program**, which is the mark of a library module linked whole
rather than game code -- the same signal as `gemdos`'s unused `Fseek128`.

Each body is a conditional expression, not an `if`/`else`. An `if`/`else` leaves
both the `return`'s branch and the join branch in place, and with `samebra` now
off under `-x` that duplicate survives; the original has one branch per body.
Exact on the first build.

## The mem module: five functions, 258 bytes, exact

An overlap-aware `memmove(src, dest, n)` -- note the argument order, which is
not the ANSI one -- then `memset`, `memchr`, `findshort` and a backward
`strrchr_offset`. `memchr` is the one `strsearch.c` already declares `EXTERN`
and calls as `memchr(set, setlen, *p)`, returning an index rather than a
pointer, and that call site matches this definition exactly.

Seven words were wrong on the first build, in two groups:

- **the pointer comparison.** `if (dest < src)` gives `bcc`; the original has
  `bls`, which is what `if (src > dest)` emits. The two are the same test and
  the compiler encodes them differently.
- **`memset`'s registers.** The original puts `n` in `d6` and `c` in `d7`; we
  had them swapped. Alcyon assigns data registers from `d7` down in
  *declaration* order, while emitting the loads in frame-offset order, so the
  original declares `register BYTE c;` before `register WORD n;` even though
  the call order is `(p, n, c)`. K&R lets the two orders differ, and here they
  do.

`memchr`, `findshort` and `strrchr_offset` were right first time: there `c` is a
parameter and `i` a local, so the declaration order already gives `c` `d7`.

	4830 of 199568 text bytes (2.42%), 62 of 1037 functions

## What is left in the tail is runtime, not source

The 260 bytes above the slot boundary are compiler runtime, and two of them come
straight from the kit:

	GEMLIB(ldiv.o)   158 bytes  at 0x30996
	lrem.o            30 bytes  at 0x30a34

`tools/libmatch.py` finds `ldiv` outright, and `lrem` is small enough to be
skipped there but assembles from the kit's own `lrem.S` to the exact 30 bytes.
These are the two helpers `putlnum` calls, and identifying them confirms the
`-w` work above from the other side: `0x30732` is the divide and `0x30772` the
remainder.

Assembling all 33 of the kit's `.S` sources and matching them against the whole
text finds only these two (plus `trap`, inside `crunts1`). The rest of Origin's
library is the older revision, as everywhere else.

The remaining ~250 bytes are hand assembly, not compiled C: `0x30a52` is a leaf
with no `link` at all, and `0x30a82` returns its quotient and remainder by
writing back into the caller's own argument slots. They would be reconstructed
as `.s` files if at all, not as C.

## Below gemdos: the ctype cluster, three modules, 326 bytes, exact

`gemdos` starts at `0x2f72c`; below it, `0x2f3e0` to `0x2f526` holds eight
functions -- `isalpha`, `isdigit`, `islower`, `isupper`, `tolower`, `toupper`,
`strlower`, `strupper`. `doprint.c` already declares `isdigit` and `tolower`
`EXTERN` and calls both, so this is where they live.

### The calls prove one object per group

There is no `bsr` anywhere between `0x2ec42` and `0x2f72c` -- 58 call sites, all
`jsr`. On its own that proves nothing, but `doprint` *does* reach its own
functions with `bsr`, so the assembler shortens a same-object call and every
`jsr` here is a real boundary. `isalpha` calls `isupper` and `islower` with
`jsr`, so it cannot share their object.

Grouping by that constraint, and by address order, gives three objects, which is
also the classic one-function-per-member library layout:

	isalpha.c   isalpha, isdigit                        0x2f3e0
	isupper.c   islower, isupper                        0x2f42a
	tolower.c   tolower, toupper, strlower, strupper    0x2f46e

Two flags fall out. Every frame is `link #0`, so unlike `minmax` and `mem` this
run carries no argument slot and needs `-s`. And `tolower` and `toupper` each
end in a `nop`: the `else` arm's `return` branches to the instruction after it,
and `as68 -k` keeps that branch long enough for pass 2 to turn it into a `nop`
instead of deleting it.

### Relationals as values: the Scc path, now behind -v

The original computes a relational used as a **value** with `Scc`, where the
stock revision branches around a load of 0 and a load of 1:

	cmpi.w #97,8(a6)     ; c >= 'a' && c <= 'z'
	sge    d0
	tst.b  d0
	beq    Lend
	cmpi.w #122,8(a6)
	sle    d0
	tst.b  d0
	Lend:
	and.w  #1,d0

`hardrel` in `codegen.c` now has both, selected by c168's **`-v`**. The Scc form
is `sccval`, a small recursive walk:

- a **relational** is generated `FORCC` and then `Scc reg` / `tst.b reg`. The
  `Scc` name comes from `brtab`, which already maps a relational and its
  signedness onto a branch mnemonic -- every m68k branch becomes its `Scc` by
  swapping the leading `b`, so the two cannot drift apart, and `as68` knows the
  whole set including `slo`.
- **`&&`** and **`||`** evaluate the left operand, branch `beq`/`bne` to a join
  label, evaluate the right, and place the label. The short-circuit tests the
  flags, which is what the `tst.b` above is for -- `Scc` sets none.
- **anything else**, a call most often, is generated `FORREG`, *not* `FORCC`.
  This is the second half of the difference: Origin's revision does not re-test
  a call's result, because the `addq.l` that cleans the arguments off the stack
  names an address register and so leaves the CCR alone. A `FORCC` here adds the
  `tst.w` the original omits.
- the walk returns whether the value ended up in the register. When it did not
  -- the last operand was a call -- an `sne` materialises it. Either way one
  `and #1` normalises at the end, which both masks the result and sets the flags
  the caller branches on.

`isalpha.c` and `isupper.c` are byte-identical with it. `-v` is off by default,
and as with `-w` the corpus can neither confirm nor refute the default: **none
of the kit's 163 shipped library members contains a single `Scc`**, and neither
does any of the nine modules already matched. `COMMAND.PRG` and the corpus are
unchanged either way.

	4972 of 199568 text bytes (2.49%), 66 of 1037 functions

### The flags rule again, in condbr

The same "do not re-test a value you just produced" rule applies to a plain
`if`, not only to a boolean used as a value. Under `-v`, `condbr` now generates
a non-relational condition `FORREG` rather than `FORCC`. That removes two
different artefacts at once: the `tst.w d0` after a call, and the `tst.b (a0)`
that tested memory in place where the original loads the byte into a register.
An address register sets no flags, so that case still takes the explicit
compare.

A `char` condition needed one more thing. The load skeleton is keyed on
`T_CHAR` and always follows the byte move with `ext.w` -- the C promotion, and
correct where the byte is passed as an argument, which is why the original has
it at `strlower`'s call to `isupper`. In the *condition* the original has only
the byte load, so `-v` drops that one line of the skeleton, narrowly: the guard
is a `char`-typed condition that is a leaf or a single dereference.

### tolower.c: three more, and one of them was the source

	ours  add.w #-32,d0            original  sub.w #32,d0
	ours  two branches at the join original  one, plus a trailing nop

The first is `canon.c`, which rewrites `x - c` into `x + (-c)` whenever the
right operand is a constant. It is now behind c168's **`-i`**, off by default,
so the corpus and `COMMAND.PRG` keep the rewrite.

The second was **not** a compiler difference at all. `tolower` and `toupper`
are conditional expressions, not `if`/`else`: an `if`/`else` with a `return` in
both arms emits the return's branch *and* the if/else join branch, and the
original has one. The same shape as `minmax`, and the same lesson.

### nextbra: only a line that starts with the branch

That left a missing `nop`. `optimize`'s `nextbra` deletes a `bra L` whose target
label starts the next line, and it was deleting the one the original keeps for
`as68 -k` to turn into a `nop`.

Gating the pass per module was the wrong answer -- it fixed `tolower` and broke
`isalpha` and `isupper`, which need the deletion. The real rule is in the text:

	isupper   bra L1              deleted, no nop
	tolower   L10001:bra L1       kept, becomes the nop

`nextbra` now fires only when the branch **starts** its line. A line carrying a
label of its own -- here the conditional expression's join label -- is left for
`-k`. That also restates COMMAND's `_EndExt` and `_Load` distinction without
contradicting it: `_EndExt`'s branch starts its line and is deleted, `_Load`'s
target is the second label of the next line and the text comparison already
failed. No flag was needed, `COMMAND.PRG` stays 10/10, and the corpus is
unchanged -- `nextbra` scored zero against it when bisected, and still does.

	5156 of 199568 text bytes (2.58%), 70 of 1037 functions

## Above the ctype cluster: stricmp.c, two functions, 238 bytes, exact

`0x2f526` to `0x2f614` holds two case-insensitive string routines, 238 bytes.
Both reach `tolower` with `jsr`, so neither is in `tolower.c`, and neither calls
the other, so nothing argues against them sharing an object. The second returns
`-1` when `s1` sorts after `s2` and `0` otherwise -- a predicate rather than a
three-way compare, and it never reports "less".

### The char compare was never a promotion

The original compares two chars as bytes, where we loaded both into registers
and compared words:

	original  move.b (a0),d0 / movea.l 12(a6),a0 / cmp.b (a0),d0
	ours      move.b, ext.w, move.b, ext.w, cmp.w

The first guess was that the operands had been promoted to `int` somewhere
upstream, in the parser or in `canon`. **That was wrong**, and two checks
settled it. The `.1` intermediate that `c068` hands to `c168` types both
operands `1`, which `icode.h` gives as `CHAR`; and instrumenting `match` prints

	@REL op=31 L su=0x900 type=1 op=61  R su=0x900 type=1 op=61@

-- both operands `CHAR` (type 1) and both `INDR` (op 61). The types are right
all the way through. What is wrong is the **Sethi-Ullman class**.

`sucomp` has no `case INDR`, so an indirection falls to the default arm, where a
unary node with `su <= SU_XREG` is raised to `SU_EASY`. A pointer variable is a
`SYMBOL` at `SU_ADDR`, so `*p` comes out `SU_EASY` (0x900). `fc_rel`'s
`{ SU_ANY | T_CHAR, SU_ADDR | T_CHAR, ctbop05 }` needs the right operand at
`SU_ADDR` (0x700), so it can never be reached, and matching falls through to the
`{ SU_ANY | T_ANY, SU_EASY | T_ANY, ctbop06 }` catch-all -- whose skeleton is
`LEFT; EXLR; RIGHT; EXRLN; OP` , the two loads and the widened compare.

Relaxing the class is not the fix. Letting `INDR` keep `SU_ADDR` under `-v`
makes `c168` emit *invalid operator U\** -- `RADDR` cannot materialise a pointer
by itself, which is exactly what the `S_INDR` modifier exists for, and what
every other `T_INDR` row in the table uses.

So the gate is a row, in the shape `ctrel02` already uses for `int`:

	static char const ctrelc[] = {
		LEFT, 0,
		RIGHT, S_INDR,
		OP, TLEFT, ' ', ROFFSET, '(', CAR, ')', ',', CR, '\n',
		0
	};

	{ SU_ANY | T_CHAR, SU_ANY | T_CHAR | T_INDR, ctrelc },

placed ahead of the catch-alls and skipped in `match` unless `-v` is on, by
comparing against the exported `ct_relchar`. The left's load must not widen
either, so `-v`'s existing `vnoextw` is scoped around a relational whose two
operands are both `char`. With that, `if (*a != *b)` on two `BYTE *` gives the
original's three instructions, and without `-v` the output is unchanged.

### Evaluation order for a binop with two hard operands

	ours      *s2 first, spilled as a word, cmp (sp)+,d0
	original  *s1 first, spilled as a long, move.l d0,d1 / move.l (sp)+,d0

Both operands of `tolower(*s1) != tolower(*s2)` are calls, so matching lands on
`fc_rel`'s `{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctbop09 }`, whose skeleton is
`RIGHT, S_STACK; LEFT; OP POP,CR` -- right first, pushed at its own width, and a
popping compare. Origin's revision is the mirror of it, so `-v` adds one more
row ahead of that one:

	static char const ctbop09v[] = {
		LEFT, 0,
		MOVL, ' ', CR, ',', PSH, '\n',
		RIGHT, 0,
		MOVL, ' ', CR, ',', NR, '\n',
		MOVL, ' ', POP, ',', CR, '\n',
		OP, ' ', NR, ',', CR, '\n',
		0
	};

The left goes first and is spilled long; the right is then moved aside into the
next register so the left can come back into the compare's own register. Like
`ctrelc` it is skipped in `match` unless `-v` is on.

### Two corrections to the Scc path, and three more flags

Finishing the module turned up two things the earlier `-v` work had got wrong,
both visible only once the order was right:

- **`tst.b` belongs to the short-circuit, not to the relational.** `Scc` sets no
  flags, so a `&&` or `||` that branches on an operand needs it -- but a
  relational standing on its own does not, because the `and #1` that normalises
  it sets the flags itself. `sccval` and `sccrel` now carry an "inside a logical
  operator" flag, and `isupper`, which is inside a `&&`, still matches.
- **`x == 0` is the value's own flags.** The original loads the operand and sets
  on that, where a `FORCC` tests it in memory in place. `sccval` now handles a
  relational against a zero constant by generating the operand `FORREG` and
  emitting `seq`/`sne`, with `vnoextw` for a `char`.

Three flags the cluster had not needed until now also fall out, and all four
ctype objects take the same set:

	as68 -q       keep move #n rather than making it moveq
	optimize -r   a register clr becomes move #0
	c168 -b       a (BYTE) cast of a constant is a byte immediate

`-b` needs the cast to be in the source: the `-1` return is written
`(BYTE) -1`, and plain `-1` gives a word move. That is the only source detail in
the module.

	5394 of 199568 text bytes (2.70%), 72 of 1037 functions

## The startup module: one function, 280 bytes, exact

`0x2f614` to `0x2f72c`, the last gap before `gemdos.c`, and with it the run from
`0x2f3e0` to `0x30a34` is continuous.

It is the command-line splitter: it terminates the line at `len`, folds it to
lower case through `strlower` -- the one in `tolower.c` -- then walks it into
`argv`, honouring double quotes and a backslash escape inside them, and calls
`main(argc, argv)`.

Two things place it in the older cluster rather than with ctype below it. It
**carries the argument slot**: the call to `strlower` writes into `(sp)` rather
than pushing, and only `argc`'s two bytes are cleaned off after `main`, leaving
the slot in place. And it tests a character with `tst.b (a0)` in place, where
`strlower` next door loads the byte into a register -- so it does *not* take
`-v`. It builds with the plain flags every other older-cluster module uses.

The condition codes are saved across the `cmdline++` in the quote loop, the same
shape `fmtchr` and `strrchr_offset` have, because the comparison is made before
the postfix increment is applied.

### One local is inferred rather than observed

The module came out byte-identical apart from a single word: the `link`, ours
`-134` against the original's `-136`.

The reserve rule is a flat four bytes, and `parse.c`'s `conrs` pins it down
exactly -- a lone `BYTE pstr[130]` with a 134-byte frame, no padding of the
array and none of the total. `startup`'s `argc` and `argv[32]` come to 130, so
the original's locals are 132, and the two extra bytes must be declared *after*
`argv` to be allocated below it.

Nothing in the code ever touches them. A trailing `WORD` reproduces the frame
and the module is then byte-identical, but its existence is deduced from the
frame size alone -- it is the one thing in the module the instructions do not
show, and it is named `unused` to say so.

	5674 of 199568 text bytes (2.84%), 73 of 1037 functions

## Below ctype: the sound player, and the -p defect

`0x2f15e` to `0x2f3e0` is one 642-byte function, and it is **game code rather
than library** -- the first such module here. It takes a repeat count and then a
variadic run of four-word entries, turns each sample's two-byte rate into a
YM2149 timer period, and plays the table through, stopping early on a mouse
click or a key. It calls `memmove_src2dest` from `mem.c`, a useful cross-check
on that reconstruction.

Three things about it are settled:

- the frame is **exactly** its locals, 320 bytes with no reserve, so the module
  carries no argument slot and takes `-s` -- the no-slot cluster reaches further
  down than ctype, and `startup.c` above it is the boundary;
- the abort check is a `jsr` followed straight by `beq` with no `tst`, `-v`'s
  flags rule;
- the ten-byte stack cleanups come out as `lea`, which is `-k`. Adding `-k` to
  the four ctype objects leaves them byte-identical, so it costs nothing there.

### The -p defect, fixed

Reaching for `-p` to form `&tbl[i].speed` made `c168` emit

	add.l #-300(R14),R1

which `as68` rejects outright. The cause was in `sucomp`, not in `-p`'s own code
path: an `ADDR` inherits the class of the symbol under it, so `&frameobj` came
out `SU_ADDR`, *addressable*, and an enclosing skeleton then rendered it inline
as an immediate. Under `-p` it is not addressable -- it needs a `lea` -- so

	case ADDR:
		su = sucomp(ltp, nregs, flag);
		if (pflag && ltp->t_op == SYMBOL && ltp->t_sc == REGOFF)
			su = MAX(SU_EASY, su);
		break;

sends it through `codegen`'s own `ADDR` case instead, which knows the `lea`. A
bare `&frameobj` is unaffected: it reaches that case directly whatever its
class, which is why `COMMAND.PRG` -- 27 stack-bound uses, all taking the rewrite
arm -- is byte-identical either way, and why nothing in the corpus moved.

This was a real bug rather than a revision difference: no setting of `-p` should
produce something the assembler will not take. Nothing in `COMMAND.PRG` or the
corpus indexes a frame array, so neither regression check could have found it.

### What still separates sndplay from the original

`omega/sndplay.c` assembles now and the `tbl[i]` addressing is right, but the
body is not yet exact:

Twenty-three hunks separate it from the original, and they come from **five
independent causes**. Each was reproduced on its own with a three-line control
compiled under the same flags, so none of them is a guess read off a diff hunk:

**1. Indexed frame array** -- most of the hunks, every `tbl[i]` touch:

	original  movew -314(a6),d1 / mulsw #12,d1 / lea -300(a6),a0
	          movel d0,a0@(6,d1:w)
	ours      lea -300(a6),a0 / move -302(a6),d1 / muls #12,d1
	          add.l d1,a0 / move d0,6(a0)

The original keeps the scaled index in a data register and uses the
`d(An,Dn.w)` mode; we fold it into the address register and use `d(An)`.

Cause 1 is **fixed for loads** and still open for stores and for taking the
address. The route to it is worth recording, because two guesses missed.

`codegen.c`'s `loadexpr` is the routine that turns `INDR(ADD(...))` into an
addressing mode, and it is the only caller of `xnalloc`, which makes the
`INDEXED` node `outaexpr` renders as `off(Rn,Rx.t)`. A first attempt added a
`-p`-gated arm there and changed nothing; a probe said the block never ran. That
probe was misleading, because the control was a **store**, and `loadexpr` is not
called on an assignment's destination. A load reaches it perfectly well.

The second guess was the predicate. At that point the base is not a bare frame
symbol but an `ADDR` over one -- the probe reads

	@LX  l.op=60 l.sc=... r.op=3 ... off=4
	@LXL under-ADDR op=69 sc=5 off=-300

`60` is `ADDR`, `69` is `SYMBOL`, `5` is `REGOFF`, `-300` is the array's frame
offset, and `3` is the `MULT` that scales the index. So the test is

	#define ISFRAMEADDR(p)	((p)->t_op == ADDR && (p)->t_left->t_op == SYMBOL \
							 && (p)->t_left->t_sc == REGOFF)

With that, `loadexpr` puts the frame array in the address register and leaves
the scaled index in a data register, computing the index first because the
original does, and renders it as a word -- a frame array is well inside 32K, so
the scaled index needs no more:

	before  muls #12,R0 / move.l R0,R8 / lea -300(R14),R9 / move 4(R8,R9.l),R0
	after   move 8(R14),R0 / muls #12,R0 / lea -300(R14),R9 / move 4(R9,R0),R0
	theirs  movew -314(a6),d1 / mulsw #12,d1 / lea -300(a6),a0
	        movew a0@(4,d1:w),d0

Left to itself the code picked the *index* as the base and put the array in the
index register as a long, which is where the odd `d(An,An.l)` came from.

`COMMAND.PRG` stays 10/10 and the corpus 62/112, as expected: neither indexes a
frame array, which is also why the arm is gated on `-p` rather than taken
unconditionally.

`sndplay` moves from 656 bytes to 630 against 642, from 289 differing words to
280, and from 23 hunks to 22. That is less than cause 1's share of the count
suggested, because most `tbl[i]` uses in that function are **not** loads:

	tbl[i].m = x        a store; loadexpr is not called on the destination
	f(&tbl[i].m)        an address; the original does pea d(An,Dn.w)

Both want the same `INDEXED` node, and both form the address somewhere other
than `loadexpr` -- the assign skeleton materialises the destination with
`LEFT, S_INDR` into an address register, and the skeleton language has no index
directive at all. Closing those two is the rest of cause 1.

#### The store, fixed

Probing `match`'s return settled this. For `t[i].m = <computed>` it reports

	@MATCH op=18 tab=2 row=45 left=0x914 right=0x904 | l.op=61 l.su=0x900 ...

`op` 18 is `ASSIGN`, `tab` 2 is `fe_assign`, and row 45 is
`{ SU_EASY | T_LONG | T_INDR, SU_EASY | T_LONG, ctasg05 }`. Two facts fall out
of that line. An assignment **statement** uses `fe_assign`, not `fr_assign` --
`optab`'s row is `{ I_MOVE, I_CLR, FE_ASSIGN, I_NULL, I_NULL, FR_ASSIGN }`, and
only an assignment used as a *value* reaches the latter. And the destination of
a pointer member is `T_LONG`, so the `T_ANY` rows above it never match.

An earlier note here claimed the store faced an unavoidable ordering conflict.
It does not: `ctasg05` is `RIGHT, 0; EXRL; LEFT, S_NEXT | S_INDR; OP ...`, so
the destination address is already generated after the right-hand side, which is
the order the original has. The skeleton merely hard-codes `d(An)` and folds the
index in with an `add`.

The fix mirrors the load arm:

	static char const ctasg05v[] = {
		RIGHT, 0,
		EXRL,
		LEFT, S_INDR,
		OP, TLEFT, ' ', CR, ',', LADDR, '\n',
		0
	};

with four rows ahead of the `ctasg05` group in `fe_assign`, a gate in `match` on
`-p` and on `idxframe()`, and a rewrite in `expand`'s `LEFT` handler that
generates the index into a data register and the array's address into the
address register, then replaces the destination with an `xnalloc` `INDEXED`
node so `LADDR` renders it:

	before  lea -300(R14),R9 / move idx,R2 / muls #12,R2 / add.l R2,R9
	        move.l R0,6(R9)
	after   move idx,R1 / muls #12,R1 / lea -300(R14),R8 / move.l R0,6(R8,R1)

`S_INDR` without `S_NEXT`, so the base lands in the address register belonging
to the current one, which is where the original puts it.

One process note, because it cost two rounds: the gate probe was first placed
while the rows were still in `fr_assign`, which is never consulted for a
statement, and then removed in the same step that moved them. It therefore never
observed the gate with the rows in the right table, and the change looked inert
when it was only mis-filed.

`sndplay` goes from 280 differing words to 255, and from 630 bytes to 624
against 642. The address-taken case is still open, and keeps its own obstacle:
`f(&t[i].m)` cannot borrow `optimize`'s `pea` folding, since `mvi2pea` is gated
on `!xflag` and this cluster builds with `-x`, so the `pea` must come from
`c168`; and `canon` cancels `ADDR(INDR(x))` to `x`, so the shape arrives as a
bare `ADD` with no `INDR` for `loadexpr` to catch.

#### Taking the address, fixed

`f(&t[i].m)` reaches `codegen` as a bare `ADD` with cookie `FORSTACK` -- `canon`
has already cancelled the `ADDR` against the `INDR` -- and matches `fs_op`'s
`{ SU_ANY | T_LONG, SU_CONST | T_INT }`, which pushes the base and then adds the
member offset to `(sp)`. The original has one `pea` instead.

Two false starts are worth recording. `c168` has no `pea` at all: `strtab` holds
`lea` and nothing else, and every `pea` in our output so far came from
`optimize`'s `mvi2pea`, which rewrites `move.l #x,-(sp)`. Building
`ADDR(INDEXED)` and letting that pass fold it looked right -- `outaexpr` renders
an `ADDR` as `#d(An,Dn)` -- but `mvi2pea` scans to the **first** comma, and an
indexed operand has one of its own, so nothing folded. Widening that scan to
take the trailing `,-(sp)` did work and passed all three suites, but it left the
arm depending on a pass `-x` turns off: under `-x` the unfolded
`move.l #d(An,Dn),-(sp)` is not something `as68` will take, the same class of
hazard as the original `-p` defect.

So the arm emits the `pea` itself, and the `mvi2pea` widening was reverted as no
longer on the path:

	before  lea -300(R14),R8 / move.l R8,R0 / move idx,R1 / muls #12,R1
	        add.l R1,R0 / move.l R0,-(sp) / add.l #4,(sp)
	after   move idx,R0 / muls #12,R0 / lea -300(R14),R8 / pea 4(R8,R0)

It is restricted to `FORSTACK`. A first version took every cookie but `FORCC`
and produced `move.l #0(R8,R0),R8` for a register destination, which `as68`
rejects -- a register wants a `lea`, not an immediate. `FORSP` is excluded too,
since that cookie means the push must not move `sp`.

Cause 1 is now closed in all three forms -- load, store and address. `sndplay`
sits at 618 bytes against 642, and the remaining shortfall is causes 2 and 3,
where the original's idioms are *longer* than ours: the `and.l #65535` widening
and the helpers that return through the argument slot.

**2. UWORD widened to ULONG:**

	original  and.l #65535,d0
	ours      move.l #0,R0 / move 8(R14),R0      (or a swap of the halves)

#### Cause 2, behind -y

The widening turned out to have **two** idioms, not one, and only the first is a
skeleton:

	clr.l d0 / move.w src,d0        fr_itl row 1, ctitl02, source addressable
	swap d0 / clr d0 / swap d0      OUTUEXT, value already in a register

Both become `and.l #65535,d0` under **`-y`**. The skeleton half is a new
`ctitl02v` ahead of `ctitl02`, gated in `match`; the mask is spelt out as
literal characters, since the skeleton language has no `and` and anything below
128 goes straight to the output. The register half is `OUTUEXT`, reached from
`outextend` and from `expand`'s `extf` tail -- both gated, or the two halves
would disagree.

Probing first paid off again: `-y` on the skeleton alone changed nothing in
`sndplay`, because every widening there is the register form.

	before  swap R0 / move #0,R0 / swap R0        (clr becomes move #0 under -r)
	after   and.l #65535,R0

**A caveat on the numbers.** Each site now matches the original, and the control
reproduces it exactly, but `sndplay`'s aggregate got *worse*: 618 bytes to 610
against 642, and 260 differing words to 263. That is the same effect the `pea`
had. `and.l #65535` is six bytes where the swap form is eight under `-r`, so
closing cause 2 moves us further below the target, and the byte count cannot
improve until cause 3 is closed -- there the original's forms are the longer
ones. Byte distance is not a reliable progress signal while more than one cause
is outstanding; only per-site agreement is.

**3. The `ldiv` and `lmul` helpers' return convention:**

	original  jsr helper / movel (sp)+,d0 / addql #4,sp
	ours      jsr helper / addq.l #8,sp          (result in d0)

The original's return through the caller's own argument slot, which is what the
helpers do: `0x30a82` and `0x30b4e` write back into `8(a6)` and `12(a6)`.

#### Cause 3, behind -z

`fr_ldiv` row 13 -- `{ SU_ANY | T_LONG, SU_ANY | T_LONG, ctbop12 }` -- is the
helper call, and `ctbop12` is

	RIGHT, S_STACK,
	LEFT, S_STACK,
	JSR, ' ', OPCALL, '\n',
	POP8, 0

so the result is taken from `d0` and all eight argument bytes are discarded.
Origin's helpers do not return in a register: `0x30a82` and `0x30b4e` write into
`8(a6)` and `12(a6)` and restore every register they touched, so the caller pops
the first four bytes *as the value* and discards only the other four. `-z`
selects a variant with the tail replaced:

	MOVL, ' ', POP, ',', CR, '\n',
	POP4, 0

`POP` and `POP4` each drop `stacksize` by one, which comes to the same two as
`POP8`, so the stack accounting is unchanged. The row is added ahead of all
three `ctbop12` long rows and gated in `match`.

	before  jsr ldiv / addq.l #8,sp            (result in d0)
	after   jsr ldiv / move.l (sp)+,R0 / addq.l #4,sp

This is the first of the five causes whose fix moves **both** numbers the right
way: `sndplay` goes from 610 bytes to 614 against 642, and from 263 differing
words to 259. That is the counterpart of the caveat under cause 2 -- the slot
return is the longer form, so closing it buys back the length that causes 1 and
2 gave up.

**4. Postfix `++` in a call argument:**

	original  moveal ap,a0 / addql #2,ap / movew (a0),-(sp) / jsr
	ours      move.l ap,a0 / move (a0),-(sp) / jsr / addq.l #2,sp / add.l #2,ap

#### Cause 4, behind -h

`scodegen` prunes every postfix `++` and `--` out of the tree into a `clist[]`
and replays them after the whole expression -- `addptree` swaps the node for its
pre-value and files a copy for later. That is a statement later than the
original applies it:

	original  moveal ap,a0 / addql #2,ap / movew (a0),-(sp) / jsr
	ours      move.l ap,a0 / move (a0),-(sp) / jsr / addq.l #2,sp / add.l #2,ap

The increment is safe as soon as the pointer has been read into a register, and
that is where the original puts it. `-h` leaves the node in the tree, so
`fr_postop` generates it in place: `ctpst01` is
`MOV TLEFT LADDR-,CR; OP TLEFT RADDR,LADDR+`, which loads the pre-value and then
applies the increment to the operand -- exactly the original's pair.

The pruning is not arbitrary; the comment above it explains that a deferred
postfix needs the condition codes patched afterwards, which is what the `ccflag`
machinery does. `-h` sidesteps that by never deferring, so the codes are still
those of the expression itself.

**On the numbers, again.** The site itself now matches -- the postfix hunk is
gone from the diff and the first remaining one is cause 5. But `sndplay`'s
differing words go from 259 to 261 with `-h` on, at the same byte count. Unlike
cause 2, where the direction was explained by instruction length, this one is
not yet accounted for: some other postfix site in the module was evidently
closer under the deferred scheme. That is worth chasing before `-h` is trusted
beyond this module, and it is a reminder that a flag can be right at the site it
was derived from and still not be right everywhere.

#### Cause 5: understood, and deliberately left

***Not left in the end** -- see "Cause 5: the lea that did not need copying out" below,
where it closes without either of the two coordinated changes feared here. The scope
judgement recorded here was reasonable on the evidence at the time and is kept for it.*

`ap = &count` matches `fe_assign` row 32,
`{ SU_ADDR | T_LONG, SU_ANY | T_LONG, ctasg18 }`, and `ctasg18` is

	RIGHT, 0,
	EXRL,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n'

-- it stores from `CR`, and `CR` is a **data** register. The copy comes from
`-p`'s own `FORREG` arm, whose `outmovr(r, reg, tp)` moves the `lea`'s address
register into it. Returning the address register from that arm instead does not
help, and this is why the experiment two turns ago changed nothing: `expand`'s
adoption path coerces with `freg = DREG(sreg)`, and where it does not adopt it
emits `outmovr(sreg, DREG(freg), p)`. `CR` is wired to data registers
throughout.

Closing it therefore needs one of two things: teaching `CR` to hold an address
register, which touches `freg` handling everywhere it is used; or a third
`expand` special-case coordinated across a new skeleton rendering `CAR`, its
rows, and the adoption logic that would otherwise copy the value out again.

It is worth **two bytes at one site** in `sndplay` -- a single `move.l R8,R0`.
Set against the other four causes, each of which was a contained gate worth many
sites, that is not a good trade, and the second option in particular is the kind
of coordinated three-place change that went wrong twice earlier in this work. It
is left understood rather than done, which is a scope decision and not a
blocker.

**5. `&frameobj` assigned to a pointer** -- the original stores the address
register the `lea` produced; we copy it into a data register first. The copy is
the assign skeleton's, not `-p`'s: returning the address register from `-p`'s
own arm changes nothing, which was checked and reverted.

Cause 1 dominates by count and would close most of the gap on its own. Causes 2
and 3 are each a small, self-contained idiom. None of them is reachable from
`COMMAND.PRG` or the corpus, so as with `-w` and `-v` the corpus can neither
confirm nor refute a change -- only guard against collateral damage.

## sndplay after four causes: a fresh separation

With `-p`'s indexed addressing, `-y`, `-z` and `-h` in, `sndplay` is 614 bytes
against 642 with 260 differing words over 19 hunks. The original five causes
were separated from a diff taken before any of that, so the remainder was
re-separated from scratch rather than assumed.

The first thing it turned up was **mine**: every indexed access used `a1` where
the original uses `a0`, seven hunks of it. The `-p` arm generated the index into
`DREG(r)` and then stepped `r` before the `lea`, but a data register and an
address register cannot collide, so the step only pushed the base up one.
Removing it took 21 hunks to 19.

What is left divides into six, and the division matters more than the count:

**One was mine, and is fixed.** The `pea` arm over-applied at a zero
displacement:

	ours    pea %a0@(0,%d0:w)
	theirs  extl %d0 / addl %a0,%d0 / movel %d0,%sp@-

The original reaches for the indexed `pea` only where there is a displacement to
fold in, and computes `&t[i]` arithmetically when the member sits at offset 0 --
`&t[i]` and `&t[i].m` are not the same case. Adding `off != 0` to the arm's
condition restores the arithmetic form for the first and keeps the `pea` for the
second. This is the one change so far that moved **both** measures the right
way at once: 618 bytes to 620 against 642, and 270 differing words to 258.

The offset-0 form still differs in its own right -- the original extends the
index and adds the base, where we copy the base into a data register first and
add the index to it -- but that is cause 5's copy again, not the `pea` arm.

**One looked like the source and is not that simple.**

	ours    muluw %fp@(-320),%d0
	theirs  mulsw %fp@(-320),%d1 / extl %d1

`unit` is declared `UWORD` and the original multiplies *signed*, so `WORD` was
the obvious try. It is wrong, and so is a cast at the one site, because the two
uses of `unit` disagree:

	tbl[i].data += *ap * unit          wants muls   -- signed
	tbl[i].size  = (ULONG) *ap * unit  wants and.l  -- unsigned, zero-extended

Measured the same way each time:

	UWORD unit                620 bytes  258 words  1 muluw wrong  1 extl wrong
	WORD unit                 610        266        0             2
	UWORD unit + (WORD) cast  616        260        0             2

Each of the two fixes the multiply and breaks the widening -- one wrong site
traded for another -- so `UWORD` stands.

The resolution is not a declaration. At the second site the original zero-extends
`*ap` as well, and `ap` is definitely `WORD *`: the loop tests are `tstw / blt`
and `tstw / ble`, both signed. So that expression carries explicit casts of its
own rather than inheriting anything from how `unit` is declared, and working out
which is source archaeology rather than a compiler question.

**Four are compiler differences, none yet attempted:**

	ours  addql #2,%fp@(-312)          theirs  load, addq in a register, store
	      (attempted and reverted -- see below)
	ours  round-trips the helper's      theirs  keeps the two operands in d0/d1
	      operands through the stack           (fixed -- one cause, see below)
	ours  addl #614400,%d0              theirs  movel #614400,%d0 / addl %d1,%d0
	ours  movel #16711815,%sp@-         theirs  movew #135,-(sp) / movew #255,-(sp)

### The merged push: -x was only half gated

The last of those was probed first, because it contradicted a flag believed
settled. `c168`'s own output has the two pushes separate, so the merge is
`optimize`'s -- but `mv2wtol`, the pass `-x` gates, matches
`move d(R14),-(sp)` twice: the **frame-variable** form. The constants go through
`imoveop`, which matches `move #n,-(sp)` twice, and `imoveop` was **not gated at
all**. `-x`'s own comment claims the older modules "push two word arguments
separately rather than merging them into one long push"; only half of that was
implemented. `imoveop` is now gated the same way, and the site matches.

Two notes on how this went wrong twice before it went right. The merged constant
is written in **hex** in the assembly -- `move.l #$00F80087,-(sp)` -- so the
first search, for the decimal `16711815` that `objdump` prints, found nothing and
suggested the merge was not happening at all. And once gated, the differing-word
count went **up**, 260 to 270, which read as a regression and prompted a revert;
the byte count had moved the right way, 614 to 618 against 642, and the hunk
itself was gone. Un-merging a push shifts everything after it and changes the
displacements, so the word count measures the shift rather than the fix. Byte
distance was already known to be unreliable while several causes are outstanding
-- the word count is no better, and only per-site agreement settles it.

Cause 5 from the earlier list -- the `&frameobj` copy through a data register --
is unchanged and still deliberately left.

### The helper operands: evaluation order, folded into -z

This was mis-named in the first separation. Nothing round-trips through the
stack, and the two entries above are one cause. `ctbop12v` was

	RIGHT, S_STACK,
	LEFT, S_STACK,

which computes an operand and pushes it, then computes the next and pushes that.
The original evaluates **both** into registers first and only then pushes:

	movel #614400,%d0 / ... / addl %d1,%d0     the dividend, in d0
	movew ... / andl #65535,%d1                the divisor, in d1
	movel %d0,%sp@- / movel %d1,%d0 / movel %d0,%sp@-

which is also why the constant is `movel #614400,%d0` rather than an
`addl #614400`: with both operands live at once it has to be materialised in a
register. The separate "constant in a register" entry was a symptom of this, not
a cause of its own. `ctbop12v` now reads

	LEFT, 0,
	RIGHT, S_NEXT,
	MOVL, ' ', CR, ',', PSH, '\n',
	MOVL, ' ', NR, ',', CR, '\n',
	MOVL, ' ', CR, ',', PSH, '\n',
	JSR, ' ', OPCALL, '\n',
	MOVL, ' ', POP, ',', CR, '\n',
	POP4, 0

and stays under `-z`, since the operand order belongs to the same convention as
the slot return rather than being a separate revision choice.

The helper sites go from wholly wrong to three residual words, all of them that
constant. Hunks fall from 19 to 17 and bytes from 620 to 626 against 642; the
differing-word count rises, 258 to 273, which by now is the familiar shape when
a fix shifts everything after it. No new kind of difference appears in the
breakdown -- the `movew` majority is the pre-existing `d0`/`d1` numbering.

### The d0/d1 numbering: commutation, behind -C

The register numbering was the largest remaining group, and it is not a register
allocator difference at all. For

	period = (614400L + (tbl[i].speed >> 1)) / tbl[i].speed;

`canon`'s `commute` sorts a commutable tree so the harder operand is leftmost
and the constant ends on the right, which lets the add use an immediate:

	ours    ... into d0 ... / add.l #$96000,R0
	theirs  movel #614400,%d0 / ... into d1 ... / addl %d1,%d0

The original does not commute this. Keeping the constant on the left puts it in
`CR` and pushes the computed half into `NR`, which is where every `d1` in that
region comes from -- the numbering was a symptom, not a cause. `-C` skips the
`COMMOP` arm of `commute`.

	-C off  626 bytes  273 words  17 hunks
	-C on   630        248        18

Bytes move toward the 642 target and 25 differing words go, the largest single
step of the five.

**Narrowed, and the narrowing was free.** `commute`'s own comment says *canon
assumes that commute has placed constant operands in the right sub-tree*, so
switching the pass off wholesale worked against a documented postcondition
rather than merely selecting a different skeleton. `-C` now declines to reorder
only a node with a **long** constant operand:

	static int lconstop(tp)
	{
		...
		return l->t_op == CLONG || l->t_op == DCLONG ||
			   r->t_op == CLONG || r->t_op == DCLONG;
	}

	if (COMMOP(op) && !(Cflag && lconstop(tp)))

`sndplay` is byte-for-byte the same either way -- 630 bytes, 248 differing
words, 18 hunks -- so the long-constant case was the only one that mattered and
the blast radius shrinks for nothing. It also puts the postcondition back where
it is load-bearing: `canon`'s own folds look for an *int* constant on the right,
and those trees are now untouched.

What is left of the caveat is smaller but real. Declining to commute still means
a long constant can sit on the left where `canon` would not expect it, and the
folds that look right simply do not fire there -- a missed optimisation rather
than wrong code, but unexercised either way, since `sndplay` is still carried and
no module in the build passes `-C`.

### The last indexed accesses: not a register cause

The four remaining mismatches were listed as `d0`/`d1` register numbering. They
are not. Instrumenting `loadexpr` shows its `INDR(ADD(...))` block is entered
**four times** in the whole module and the `-p` indexed arm fires on every one
of them:

	@LX l.op=60 l.su=0x900 r.op=3 r.su=0x900 off=4 frameL=1 frameR=0   x4

So nothing is wrong with the arm or with which register it picks. The accesses
that still differ never reach that block at all. They come out as

	ours    addal %d2,%a1 / movew %a1@(4),%d1
	theirs  mulsw #12,%d1 / lea -300(a6),a0 / movew %a0@(4,%d1:w),%d1

-- an address built arithmetically and then a plain `d(An)`.

The route is **not yet identified**, and an earlier note here claiming it was
the ordinary `ADD` path was wrong. Running all three probes in one build --
entry, first branch, indexed branch -- gives consistent counts for the first
time:

	7   INDR(ADD) reach loadexpr      4 at cookie 4, 3 at cookie 3
	7   take the indexed arm          offsets 0, 4, 6 and 10, all frameL=1
	0   take the first branch

So the `-p` arm fires on **every** `INDR(ADD)` that reaches `loadexpr`, at every
offset. The earlier reading of "four" came from `sort | uniq -c` collapsing the
output: the count-4 line for `off=4` was mistaken for the total, and the
`off=6`, `off=10` and `off=0` entries were missed. Comparing counts across
separate runs hid it; one run with every probe in place did not.

Instrumenting `outaexpr` at the point it renders an operand finally settles it,
after four rounds of chasing node-creation sites found nothing:

	3  @RENDER op=69 sc=8 reg=8 off=4  type=7     INDEXED, the -p arm working
	2  @RENDER op=69 sc=8 reg=8 off=6  type=17
	2  @RENDER op=69 sc=8 reg=8 off=10 type=1
	   every other render is sc=5 reg=14, a plain frame variable off a6

`sc=8` is `INDEXED` and `reg=14` the frame pointer. There is **no** render with
`reg=9` at all, so `outaexpr` never produces the `4(R9)` in the output. The
skeleton emits it directly, through `LOFFSET, '(', CAR, ')'`, and
`clr R1 / move 4(R9),R1` is `ct14d`:

	static char const ct14d[] = {
		LEFT, S_INDR,
		CLR, ' ', CR, '\n',
		MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
		0
	};

`LEFT, S_INDR` materialises the whole address into `CAR` and the skeleton then
hard-codes `d(An)`. This is the same mechanism as the store, which `ctasg05v`
already fixes -- `ct14d` and its `ctlod04`/`ctlod05` siblings are the load-side
version of it, and the `expand` hook that rewrites `ltp` into an `INDEXED` node
for `ct_asgidx` is the piece to extend. It also explains why `-y` never reached
this widening: it is not `fr_itl`'s `ctitl02` but `ct14d`'s own `clr`/`move`.

Four candidate routes were eliminated before this one by instrumenting where
nodes are *created* -- `loadexpr`'s two branches, `canon`'s `indexreg` fold and
its other `REGOFF` sites. None of them could have found it, because the text is
never built as a node. Instrumenting the point of *emission* took one build.

### Extending the hook to ct14d: right shape, wrong registers

The extension is small -- a `ct14dv` rendering `LADDR` where `ct14d` has
`LOFFSET, '(', CAR, ')'`, a row ahead of it in the load table, and
`ct_loadidx` added to the two places `ct_asgidx` is already tested. It works:
the indexed mode is formed, `move 4(R9,R2),R1`.

The registers are wrong, and that is what stops it being an improvement:

	ours    base AREG(1) = R9   index DREG(nreg) = R2   value R1
	theirs  base a0 = AREG(0)   index d1                value d1

One `addal` site goes and bytes move from 630 to 634 against 642, but the
differing-word count rises from 248 to 274, because every indexed instruction
now carries two wrong register fields instead of a wrong shape. Right form,
wrong registers, is a trade rather than a gain -- the same criterion that
reverted the `-E` attempt -- so this was reverted too.

The allocation rule is the thing to settle first, and there are two data points
for it:

	store  value in d0   base a0   index d1     index = DREG(nreg), what the hook does
	load   value in d1   base a0   index d1     index shares the value's own register

### ct14d's clr is redundant, not conditional

Coupling `ct14dv` to `-y` was the plan, on the theory that dropping `ct14d`'s
`clr` is only safe where a mask follows. That theory was wrong, and `-y` would
have been neither sufficient nor necessary.

`CLR` renders as `clr` -- a **word** clear -- and `ct14d` serves
`{ SU_ANY | T_UCHAR | T_INDR, ... }`, written for an unsigned *char*: `clr.w`
then `move.b` zero-extends the byte. But `skelmatch`'s `T_UCHAR` arm is only
`return unsignf`, so an unsigned **word** load matches the row too, and there
`TLEFT` is a word: the `clr` zeroes exactly the bits the `move` overwrites. The
original omits it at those sites because it does nothing, not because anything
downstream compensates.

So the gate is the operand's type, not a flag:

	if (skp->sk_def == ct_loadidx &&
		!(pflag && idxframe(ltp) && BASETYPE(ltp->t_type) != CHAR))
		continue;

Dropping the `clr` is also *forced* rather than merely allowed: a load indexes
with its own destination register, so clearing that register first would destroy
the index. The type rule and the register rule agree, which is a good sign both
are right.

Both classes of difference go to zero:

	sites where ours has a clr theirs lacks        0
	sites where ours uses d(An) and theirs d(An,Dn)  0

and the differing instruction counts fall -- `movew` 10 to 6, `lea` 3 to 2.
`sndplay`'s differing-word total rises, 248 to 273, which is displacement shift
rather than wrongness; the instruction breakdown is what settles it, exactly as
the `-E` case was settled by counting broken sites rather than reading a total.

### The register pairing, from all fourteen sites

Rather than guess a third rule, every indexed access in the original was
tabulated:

	0x2f19c  pea %a0@(4,%d0:w)               a0  d0  -
	0x2f1ba  movew %a0@(4,%d0:w),%d0         a0  d0  d0
	0x2f1d8  movew %a0@(4,%d1:w),%d1         a0  d1  d1
	0x2f1f8  movew %a0@(4,%d1:w),%d1         a0  d1  d1
	0x2f226  movew %d0,%a0@(4,%d1:w)         a0  d1  d0
	0x2f26a  movel %d0,%a0@(6,%d1:w)         a0  d1  d0
	0x2f282  movel %a0@(6,%d0:w),%d0         a0  d0  d0
	0x2f2a0  movel %d0,%a0@(6,%d1:w)         a0  d1  d0
	0x2f2e0  movel %d0,%a0@(0,%d1:w)         a0  d1  d0
	0x2f2fe  moveb %d0,%a0@(a,%d1:w)         a0  d1  d0
	0x2f34e  moveb %a0@(a,%d0:w),%d0         a0  d0  d0
	0x2f362  movew %a0@(4,%d0:w),%d0         a0  d0  d0
	0x2f374  movel %a0@(0,%d0:w),%d0         a0  d0  d0
	0x2f386  movel %a0@(6,%d0:w),%sp@-       a0  d0  -

Fourteen sites, and the rule is complete and without exception:

- **the base is always `a0`**, never `AREG(freg)`;
- **a load indexes with its own destination register** -- seven of the fourteen
  have index and destination the same, because the index is dead the moment the
  load issues;
- **a store indexes with the next register**, the value already holding
  `DREG(freg)` -- five sites, all `value d0, index d1`;
- **an address or a push indexes with `DREG(freg)`**, nothing else being live.

So: base `AREG(0)`; index `DREG(nreg)` for a store, `DREG(freg)` otherwise.

The three arms already written are right only by accident: `ctasg05v`, the
`loadexpr` arm and the `pea` arm all use `AREG(reg)`/`DREG(reg)` and happen to
be correct because `reg` is 0 wherever they fire. `ct14dv` was the first to fire
with `freg` non-zero, which is why it exposed the difference. Making the base
`AREG(0)` explicit and choosing the index by context is a line in each of the
four places, and the table says exactly which line.

	ours    move.l #$96000,R0 / lea -300(R14),R9 / move -314(R14),R2
	        muls #12,R2 / add.l R2,R9 / clr R1 / move 4(R9),R1
	theirs  movew -314(a6),d1 / mulsw #12,d1 / lea -300(a6),a0
	        movew %a0@(4,%d1:w),%d1

The `%d2` is the signature. This is `period = (614400L + (tbl[i].speed >> 1)) /
tbl[i].speed`, so by the time the subscript is reached `d0` holds the constant
and `d1` the accumulating half; the index takes the next free register and the
base takes `AREG(1)`, which is not the pairing the `-p` arm uses. The widening
at that site is `clr`/`move` from a different table again, not `fr_itl`, which
is why `-y` does not reach it either.

So the rule is: an indexed frame access **nested inside a larger expression
whose registers are already committed** is compiled by the generic address path
rather than being built as an `INDEXED` node, and none of the `-p`, `-y` arms
see it. Reaching it means giving that path the same node construction, which is
a fourth place to teach about `INDEXED` rather than an adjustment to the three
that exist.

The lesson repeats: naming a difference from what the instructions look like --
"register numbering" -- pointed at the wrong mechanism. The probe cost one build
and disproved it.

### The in-place op= on a frame long: attempted, reverted

`s += 2` on a long in the frame matches `fe_eqop` row 3,
`{ SU_ADDR | T_LONG, SU_CONST | T_INT, ctasg09 }`, whose skeleton is a single
`OP TLEFT RADDR,LADDR` -- one read-modify-write. The original loads the value,
operates in the register and stores it back, so a gated variant was added:

	MOVL, ' ', LADDR, ',', CR, '\n',
	OP, TLEFT, ' ', RADDR, ',', CR, '\n',
	MOVL, ' ', CR, ',', LADDR, '\n'

It reproduces the original exactly in a control, and all three suites stayed
green with it off by default. **It is still wrong**, and counting both
directions is what showed it:

	2 sites fixed    src += 2   at -312, which the original does in a register
	3 sites broken   ap++       at -308, which the original does in place

`sndplay` went from 620 bytes to 644 -- past the 642 target -- and from 258
differing words to 276. Both forms are a frame long incremented by a constant,
so the type and the operand do not separate them; what differs is the source
construct, `p++` against `p += 2`, and `canon` collapses a postfix used for
effect into the compound form before the tables are consulted. A flag on the
table cannot tell them apart, and the variant was reverted.

This is the second time a change that matched its own control turned out to be
too broad -- `-h` was the first, and its two stray words are probably the same
kind of thing. The lesson that held: count the sites a change *breaks* as well
as the ones it fixes, because both aggregates and the target site can agree and
still be misleading.

## sndplay after nine flags: the second re-separation

626 bytes against 642, 17 hunks. Everything the first separation named is now
closed except what is listed below, and the residue divides into five, of which
only two are new.

**Already characterised, and parked:**

	ap = &count       movel %a0,%d0 / movel %d0,-308   theirs stores %a0 direct
	src += 2          addql #2,-312                    theirs loads, adds, stores
	tbl[i].data +=    addl %d0,%a0@(6)                 theirs computes and stores

The first is cause 5 -- `ctasg18` stores from `CR`, and `CR` is wired to data
registers throughout, so `-p`'s `lea` has to be copied out. It also accounts for
the `&t[i]` hunk at offset 0, where the base lands in `d0` and the index is
added to it rather than the reverse. The other two are the in-place `op=`,
attempted and reverted: `canon` collapses `p++` used for effect into `p += 1`,
so no gate on the table can tell the two apart.

**Source rather than compiler:**

	ours  muluw -320,%d0        theirs  mulsw -320,%d1 / extl %d1
	ours  extl %d0              theirs  andl #65535,%d0

Both are the `unit` question. The two uses disagree about its signedness and
neither a declaration change nor a single cast satisfies both; the second site
zero-extends `*ap` as well, so that statement carries casts of its own.

**New, and not yet looked at:**

	ours  movel #614400,%d0 before the shift    theirs after it
	ours  movew %a0@(4,%d0:w),%sp@-             theirs loads to %d0, then pushes

The first is where the constant load is placed inside a commutable `ADD`: both
end with the same three values, but the original computes the shift first and
materialises the constant second. `-C` settled which side the constant sits on,
not when it is loaded. The second is a push of an indexed operand -- the
original will not push straight from memory, it loads to a register first.

Neither is large, and both looked like the ones that yielded: a skeleton
choosing a different sequence for the same expression. Both are taken up in the
next two sections, and both are now closed -- the first was not a skeleton
question at all. The parked three each have a recorded reason they did not
yield.

## The indexed-operand push

The second of those two is closed. The site is one of four consecutive pushes
of `tbl[i]` fields into the same call, and the four together say what the rule
is:

	moveb %a0@(a,%d0:w),%d0 / extw / movew %d0,%sp@-   char, same both sides
	movew %a0@(4,%d0:w),...                            word, ours pushed direct
	movel %a0@(0,%d0:w),%d0 / movew %d0,%sp@-          long as word, same
	movel %a0@(6,%d0:w),%sp@-                          long, direct both sides

Only the word differs, so the first guess was a size rule in `fs_ld` -- rows 4
and 5 are `SU_ADDR | T_INT` and `SU_ADDR | T_LONG` and both point at `ctlod08`,
which renders `MOV TLEFT LADDR,PSH`, straight from memory. Splitting the row
would have been a two-line change.

It would also have been wrong. `movew %a0@,%sp@-` earlier in the same function
pushes a word from memory and is identical on both sides -- that one is row 7,
`T_INDR` -- and tabulating every push in `OMEGA.PRG` by size and addressing mode
gives 1502 word pushes straight from a frame slot. Direct is the norm, not the
exception.

What the tabulation does show, once each indexed push is classified by the `lea`
that set its base register:

	movew  indexed base=static   17
	movew  indexed base=frame     0
	movel  indexed base=static   38
	movel  indexed base=frame      1

Zero. In the whole binary a word is never pushed straight out of a frame array,
and the one frame-based long that is pushed direct is this function's fourth
push, which already matches. The 17 static ones are all `lea 0x…,%a0` -- a
different route, and untouched.

So the rule is not about the table at all; it belongs to `-p`'s own indexed
path, and the place that knows a base is a frame object is `loadexpr`, where
`dxreg` is set by the `ISFRAMEADDR` arm and still live at the tail:

	if (dxreg && cookie == FORSTACK
		&& !LONGORPTR(type) && BASETYPE(type) != CHAR)
	{
		r = codegen(tp, FORREG, DREG(reg));
		... move<t> Rn,-(sp)
	}

`char` is excluded because it already loads first, through `ctlod07`, and long
because the original pushes it direct.

`sndplay` goes from 626 bytes to 628 against 642, 273 differing words to 272,
and 17 hunks to 16. Both sides now hold exactly one indexed push -- the long --
and it matches. `COMMAND.PRG` stays 10/10 and the corpus 62/112: neither pushes
a field of a frame array.

The lesson is the same one the earlier misses taught. The diff showed a
word-versus-long split and the skeleton table had a word-versus-long row pair
sitting right there. Counting the shape across the whole binary rather than
across the one function is what separated the coincidence from the rule.

## The constant-load placement

The other new one. `period = (614400L + (tbl[i].speed >> 1)) / tbl[i].speed`
compiles to the same five instructions on both sides, in a different order:

	ours    movel #614400,%d0 / movew ..,%d1 / lsrw #1,%d1 / andl #65535,%d1 / addl
	theirs  movew ..,%d1 / lsrw #1,%d1 / movel #614400,%d0 / andl #65535,%d1 / addl

A probe puts the site at `fr_add` row 13, which is `ctbop06`:

	LEFT, 0 / EXLR / RIGHT, S_NEXT / EXRLN / OP TEITHER NR,CR

so ours materialises the constant first because `LEFT` comes first. The original
evaluates the right operand first -- and a second, independent `ctbop06` site in
the same function agrees, computing the scaled index before the `lea` that is
its left operand. Two sites, so the order is a property of the skeleton rather
than of one expression, and it becomes **`-q`** with a `ctbop06v` that swaps the
two directives and leaves the registers alone.

`-q` alone does not finish it. It puts the constant one instruction too late:

	ours -q  movew / lsrw / andl #65535,%d1 / movel #614400,%d0 / addl

because the `andl` is not the skeleton's `EXRLN` at all -- it is emitted inside
the right operand, by the `INT2L` node over the `UWORD`, through `-y`'s
`OUTUEXT`. The original has the mask *after* the constant load, which is the
`EXRLN` slot, so in its revision the conversion is not expanded on its own: the
binop compiles the operand as the word it is and its own extend widens it.

`canon` already does exactly this strip for a shift count at

	case LSH: if (tp->t_type == LONG && rtp->t_op == INT2L && ...)
		tp->t_right = rtp->t_left;

but doing it in `canon` would be wrong here, because a skeleton like `ctbop02`
renders the right operand inline and would then add a word from memory to a
long. The strip has to be tied to a skeleton that has an extend, so it goes in
`expand` instead, as a new sub-tree modifier alongside `S_INDR`:

	#define S_CVT 16        /* skip a widening conversion; the
	                           skeleton's own extend does it */

`ctbop06v` asks for `RIGHT, S_NEXT | S_CVT`, and `expand` descends past the
`INT2L`, retargeting `rtp` so that `EXRLN` and `TEITHER` see the same node. Row
matching is untouched -- it still sees the conversion node and still picks row
13 -- so nothing else can be pulled in by the change.

With both halves the site is instruction-for-instruction identical across the
whole statement. `sndplay` goes from 16 hunks to 14.

The aggregate went the other way, 272 differing words to 274, and it is worth
saying why once more: `omega_diff.py` compares word by word at fixed offsets, so
moving an instruction later counts every word it displaced. Aligning the two
instruction streams instead gives the real direction:

	          differing blocks   wrong in ours   missing from ours
	before          15                25                26
	-q              15                23                24
	-q + S_CVT      13                22                23

`COMMAND.PRG` stays 10/10 and the corpus 62/112. Both are inert here: `-q` is
off by default, and `S_CVT` is reachable only through `ctbop06v`, which only
`-q` admits.

## Cause 5: the lea that did not need copying out

`ap = &count` is one instruction longer on our side:

	ours    lea %fp@(8),%a0 / movel %a0,%d0 / movel %d0,%fp@(-308)
	theirs  lea %fp@(8),%a0 / movel %a0,%fp@(-308)

The recorded diagnosis was that `ctasg18` stores from `CR` and `CR` is wired to
data registers throughout, which is true -- `expand` opens with `freg =
DREG(freg)` -- but it named the wrong instruction as the culprit. A probe on
`expand`'s "result was not in the expected register" fallback never fired. The
copy is emitted a level down, in `codegen`'s own `ADDR` arm:

	r = AREG(reg);				/* a lea needs an address register */
	oprintf("lea "); ...
	outmovr(r, reg, tp);		/* no-op when the caller wanted an areg */

and the comment says exactly what to do about it. The caller never does want an
address register, because `expand` has already forced `freg` to a data one.

Whether the original keeps the address register is not a blanket rule. Of its 81
`lea d(a6),An` sites:

	32  use the areg directly in the next instruction
	29  copy it into Dn
	17  store it straight to memory
	 3  extl Dn first, then add the areg

So it is copied out when it has to become a *destination*, and used as it stands
when it is a *source operand* -- which the 68000 allows for both a move to
memory and an add into a data register. Our site is a source operand, and 17 of
the original's are the same store-direct shape with none going through `Dn`.

That is one new sub-tree modifier and one gated skeleton:

	#define S_AOK 32      /* an address register is an acceptable
	                         result: adopt it as CR, do not copy */

	static char const ctasg18v[] = {
		RIGHT, S_AOK,
		EXRL,
		OP, TLEFT, ' ', CR, ',', LADDR, '\n',
		0
	};

`S_AOK` asks `codegen` for `a0` -- the scratch address register every `-p` arm
uses -- which turns that `outmovr` into the no-op its comment promises, and then
adopts the returned register as `CR`. The gate is `pflag && ISFRAMEADDR(rtp)`,
so it needs no flag letter of its own, exactly like the other `-p` arms.

The site is now exact. `sndplay` goes to 626 bytes against 642, 13 hunks, and on
the aligned instruction count from 22 wrong / 23 missing to **20 wrong / 22
missing**.

### The same rule on the left, and why it is not applied

`&t[i]` as a call argument is the mirror image, and the original does there what
the tabulation's third row describes:

	ours    lea %fp@(-300),%a0 / movel %a0,%d0 / addl %d1,%d0
	theirs  lea %fp@(-300),%a0 / extl %d0 / addl %a0,%d0

The right operand is the accumulator and the `lea` is the added operand. A
`ctbop06a` with `RIGHT, 0 / LEFT, S_NEXT | S_AOK / ... / OP NR,CR` reproduces
it, including the redundant `extl` -- redundant because `muls.w` already yields
32 bits, but the original extends on the declared type, and `canon` has retyped
the scaled index to the pointer type so `EXRL` sees a long and emits nothing.
The signature that survives is the one `codegen` already tests for a `MULT`:
both operands still `INT`.

It is not applied, because it fires three times in this function and the
original has the shape once. At the other two the original writes an indexed
store and forms no address at all:

	theirs  lea %fp@(-300),%a0 / movel %d0,%a0@(6,%d1:w) / addql #2,%fp@(-308)

Those two are the parked in-place `op=` case, where `canon` collapses the
compound assignment into something that computes `&t[i]` explicitly. Until that
is fixed the arm adds two spurious extends, and the four configurations measure:

	                        hunks  blocks  wrong  missing
	before cause 5            14      13     22      23
	ctasg18v                  13      12     20      22
	ctasg18v + ctbop06a       11      10     21      22
	  ... with the extl       10       9     23      21

The hunk and block counts prefer the last row and the instruction count prefers
the second, which is the same disagreement as before and settled the same way:
blocks merge when two nearby differences join up, so they can improve while the
code gets further from the original. So `ctasg18v` was kept here and `ctbop06a`
was not, to be revisited with the in-place `op=` cause rather than on its own.

That is what happened: once `-u` compiles those two sites as an indexed load
and store, `ctbop06a` no longer fires on them, and it is applied. See the
in-place `op=` section below.

`COMMAND.PRG` stays 10/10 and the corpus 62/112. Neither assigns the address of
a frame object to a pointer, which is why `-p`'s existing 27 stack-bound uses
were unaffected.

## The in-place op=

Two sites, and on both of them ours is the *shorter* code:

	src += 2          ours addql #2,%fp@(-312)   theirs loads, adds, stores
	t[i].data += x    ours addl %d0,%a0@(6)      theirs loads, adds, stores

The recorded reason this had been attempted and reverted was that `canon`
collapses `p++` used for effect into `p += 1`, so no gate on the table could
tell the two apart. That is not what happens. Both do reach the same table and
the same row -- `fe_eqop` row 3, `ctasg09`, which is `OP TLEFT RADDR,LADDR` --
but the operator survives, and a probe on the row shows it:

	op=17 ck=2 tab=1 row=3 ... lt=19    ap++      POSTINC
	op=19 ck=2 tab=1 row=3 ... lt=17    src += 2  EQADD

`17` is `POSTINC` and `19` is `EQADD`. The row is shared; the op is not. Which
matters, because the original's behaviour splits exactly along that line -- it
leaves `++` and `--` in place and unfolds a compound assignment:

	ap++      addq.l #2,d(a6)      in place
	i++       addq.w #1,d(a6)      in place
	src += 2  load, add, store

So `ctasg09v` is `ctasg09` written out long, gated on `uflag` and on the
operator being none of `POSTINC`, `POSTDEC`, `PREINC`, `PREDEC` -- the new
**`-u`**. After it, the set of in-place frame arithmetic in the two objects is
identical instruction for instruction: five `addq.l #2,-308` for `ap++`, and
three `addq.w #1` for `i++`, `j++` and `k++`.

### The indexed half, and compiling a destination twice

`t[i].data += x` is the same cause through a different skeleton -- `cteop10`,
for an indirect destination -- and the original's version is more interesting:

	movew ..,%d0 / mulsw #12,%d0 / lea %fp@(-300),%a0
	movel %a0@(6,%d0:w),%d0      load the member, index in d0
	... right-hand side into d1 ...
	addl %d1,%d0
	movew ..,%d1 / mulsw #12,%d1 / lea %fp@(-300),%a0
	movel %d0,%a0@(6,%d1:w)      store it back, index in d1

It compiles the destination address **twice**, and with a different index
register each time, because the first one now holds the value. Those are
precisely the two conventions the existing `-p` arms use one each: `ct_loadidx`
indexes with `DREG(freg)` and `ct_asgidx` with `DREG(nreg)`. The hook chose
between them by skeleton identity, which cannot express "both, at different
points in one skeleton", so it now takes the choice from `S_NEXT` instead:

	xxr = codegen(xip, FORREG,
				  (skp->sk_def == ct_asgidx || (flag & S_NEXT) != 0)
				  ? DREG(nreg) : DREG(freg));

Neither existing arm passes `S_NEXT`, so both keep the register they had.

The second descent needed one more thing. The hook replaces `ltp` with the
`INDEXED` node it builds, so a skeleton reaching the destination a second time
would find no `INDR` there and take the "code skeleton error" path. `expand` now
keeps the untouched subtree in `oltp` and descends from that, which changes
nothing for a skeleton that descends once.

`cteop10v` then reads as the original does: `LEFT S_INDR` and load, `RIGHT
S_NEXT`, the extend, the operate, `LEFT S_INDR|S_NEXT` and store.

	                      hunks  blocks  wrong  missing
	before                 13      12     20      22
	-u, ctasg09v           12      11     19      19
	   + cteop10v           9       9     16      14
	   + ctbop06a           8       7     16      12

`sndplay` is 648 bytes against 642 and 143 differing words, down from 189.

### What this unblocked

`ctbop06a` -- the `lea` kept as a binop's added operand, characterised in the
cause 5 section and *not* applied there -- is now applied. It was rejected
because it fired three times where the original has the shape once, and the two
extra sites were these compound assignments. With them compiling as indexed
load and store, one of the two is gone, and the arm now costs nothing: wrong
stays at 16 while missing falls from 14 to 12.

The one site that still draws it wrongly is `t[i].size = (ULONG) *ap * unit`,
where the original writes an indexed store and ours computes the address
because the value arrives from the long-multiply helper on the stack. That is a
new and separate question about an assignment whose right-hand side is a helper
call, not this one.

`COMMAND.PRG` stays 10/10 and the corpus 62/112 throughout: `-u` is off by
default, and nothing in either uses a compound assignment on a frame object
that the in-place form would have caught.

## The helper-call assignment

`t[i].size = (ULONG) *ap * unit` was the site still drawing `ctbop06a` where the
original has no address computation at all. It turned out to be two separate
facts, and the second one corrects `-z`.

	ours    jsr / movel %sp@+,%d0 / addql #4,%sp / movel %d0,%sp@-
	        movew ..,%d0 / mulsw #12,%d0 / lea %fp@(-300),%a0
	        extl %d0 / addl %a0,%d0 / moveal %d0,%a0 / movel %sp@+,%a0@
	theirs  jsr / movel %sp@+,%d0
	        movew ..,%d1 / mulsw #12,%d1 / lea %fp@(-300),%a0
	        movel %d0,%a0@(0,%d1:w)

### The multiply helpers discard a slot themselves

The `addq.l #4,%sp` is ours alone here -- but not at the *other* helper call in
the same function, where both sides have it. Two helpers, two conventions, and
reading their tails says why. The multiply helpers at `0x30af4` and `0x30b4e`
end

	movel %d3,%fp@(12) / moveml %sp@+,%d0-%d3 / unlk %fp
	movel %sp@+,%sp@ / tstl %sp@(4) / rts

`movel %sp@+,%sp@` writes the return address over the first argument slot, so
the helper consumes four of the eight bytes itself and the caller's own
`movel (sp)+` balances the stack. The divide helper at `0x30a82` writes both
slots and returns with a plain `rts`, so its caller must discard four. Counting
the call sites confirms it: after the divide helper the original discards four
bytes at all five, and after the multiply helpers at none of its twenty-two.

`-z` was derived from the divide helper and applied to both, which is why
`ctbop12v` ends in `POP4`. `ctbop12m` is the same skeleton without it, added to
`fr_mult` and gated on `zflag && (op == LMULT || op == LEQMULT)`. `fr_div` and
`fr_ldiv` keep `ctbop12v`.

### The original never pops into memory

The rest is `ctasg23`, which is `RIGHT S_STACK / LEFT S_INDR / OP POP,d(An)` --
push the value, compute the address, pop it into memory. `ctasg05v`, the `-p`
indexed store, would have been right, but its rows want `SU_EASY` on both sides
and a value arriving from a call is `SU_ANY`, so the match falls through.

Whether to widen it is not a judgement call, because the shape can be counted.
Of the 80 places `OMEGA.PRG` pops the stack:

	70  into a register
	 5  movew %sp@+,%sr        hand-written code restoring the status register
	 3  into an absolute
	 2  movel %sp@+,%sp@       the helper tails above

Not one is a store through an address register. `ctasg23`'s shape does not occur
in the binary at all. So `ctasg23v` keeps the value in `CR` and stores it
through the indexed mode, with the scaled index in `NR`'s register as every
`-p` store has it -- `LEFT, S_INDR | S_NEXT`, using the register-selection the
in-place `op=` work had already added to the hook. Gated `pflag &&
idxframe(ltp)`, so no new flag letter.

With both, the statement is identical to the original instruction for
instruction.

	                      hunks  blocks  wrong  missing
	before                  8      7      16      12
	ctbop12m + ctasg23v     6      5       8       9

`sndplay` is 640 bytes against 642, 120 differing words, six hunks. `ctbop06a`
now fires only where the original has its shape. `COMMAND.PRG` stays 10/10 and
the corpus 62/112 -- neither calls a long helper.

### What is left

	unit's signedness      muluw/andl against mulsw/extl, at two sites
	(BYTE) *ap++           one spurious extw
	break out of a loop    bne against beq/bra, at two sites

The first is the source question already recorded; the other two are new and
small.

## The break out of a loop, which was not a compiler difference

Two sites, both `if (check_for_mouse_or_key()) break;`:

	ours    bnes 0x24e
	theirs  beqs 0x240 / bras 0x24e

Ours inverts the test and branches straight to the break label; the original
branches over a body that is itself an unconditional branch. `optimize` is not
responsible -- it reports "0 redundant bra's removed" and the raw `c168` output
already has the `bne` -- and neither is `c168`, because the direction arrives
from the intermediate file:

	VOID outifgoto(tp, dir, lab)

It comes from `c068`, and the parser says so in as many words. `stmt.c` has an
**easy goto** case: when the body of an `if` is a bare `goto`, `break`,
`continue` or `return;`, it takes that exit label directly and emits

	outifgoto(tp, TRUE, exitlab);		/* easy goto, do branch if true */

otherwise it falls to the hard path, `outifgoto(tp, FALSE, elselab)` followed
by the statement and the label. The obvious conclusion is that Origin's `c068`
lacked the easy path, and the obvious next step is a tenth flag.

That would have been wrong. If the easy path were absent, `if (cond) return;`
could never reach a function epilogue in one branch, and `OMEGA.PRG` does it
**154 times** -- against 359 unconditional branches to an epilogue. The
shortcut is there.

What defeats it is a brace. `nextrw(R_BREAK)` peeks for the keyword, and `{` is
not the keyword, so `if (cond) { break; }` takes the hard path and produces
exactly the original's shape. This is a source difference, not a compiler one,
and the fix is two pairs of braces in `sndplay.c`. Both hunks close.

	                      hunks  blocks  wrong  missing
	before                  6      5       8       9
	braced                  3      3       6       5

The 38 places in `OMEGA.PRG` with the `bcc X / bra Y / X:` shape are the braced
bodies; the rest of the game wrote the one-liner.

This one is worth keeping as a caution. The compiler hypothesis was specific,
the mechanism was found in the parser's own source with a comment naming it,
and it was still the wrong answer. What settled it was a count that the
hypothesis forbade -- if the easy path is missing, conditional branches to an
epilogue cannot exist -- rather than a count of the shape that prompted it.

## The unit question, settled

Three hunks were left, and the recorded note said neither a declaration change
nor a single cast satisfied both `unit` sites. That was right as far as it went.
Each site needed its own answer:

	site 1  t[i].data += *ap * unit
	        ours  muluw / andl #65535      theirs  mulsw / extl
	site 2  t[i].size = (ULONG) *ap * unit
	        ours  extl %d0                 theirs  andl #65535,%d0
	site 3  t[i].count = (BYTE) *ap++
	        ours  a spare extw %d0         theirs  nothing

`outextend` decides on the **source** type -- zero-extend if it is unsigned --
so site 2's zero-extended `*ap` says the value is unsigned there, while site 1's
`muls.w` says both operands are signed. One declaration cannot do both, which is
what the old note observed. Casts can.

Testing rather than reasoning, one change at a time:

	                                     blocks  wrong  missing
	baseline                                3      6       5
	WORD unit                               4      5       4
	site 1: (WORD) unit                     3      4       3
	site 2: (ULONG)(UWORD) *ap              2      5       4
	site 3: drop the (BYTE) cast            2      5       5
	all three together                      1      2       2

`ap` is `WORD *` and stays that way: the guard compiles to `tst.w` and `ble`,
the signed form, on both sides.

Site 3 is the plainest of the three. `(BYTE) *ap++` makes the compiler truncate
to a byte and widen back before a store that is a byte store anyway; without the
cast the extra `ext.w` goes and the object matches.

### Three spellings, one object

The two casts can be placed in more than one way, and the object cannot tell
them apart. These all compile to the **same bytes** -- identical sha256:

	UWORD unit,  *ap * (WORD) unit,   (ULONG)(UWORD) *ap * unit
	WORD  unit,  *ap * unit,          (ULONG)(UWORD) *ap * (UWORD) unit
	WORD  unit,  *ap * unit,          (ULONG)(UWORD) *ap * (ULONG)(UWORD) unit

So the reconstruction fixes the object, not the source. `WORD unit` is what is
written, on the reading that leaves site 1 free of casts and puts them where a
programmer would have had to think -- forcing a 32-bit unsigned product for a
duration that can exceed 32767 when scaled. That is a judgement, and the other
two spellings are equally consistent with the binary.

### 642 bytes, and the one word left

`sndplay` is now **642 bytes against 642**, 172 instructions against 172, and
two differing words in a single hunk:

	ours    moveal %fp@(-308),%a1 / movew %a1@,%d1
	theirs  moveal %fp@(-308),%a0 / movew %a0@,%d1

`a0` held the frame array's base for the member load that `cteop10v` just
emitted, and is dead afterwards, so the original reuses it; our `S_INDR` ties
the address register to the data register with `reg = AREG(reg)`, and the data
register here is the second one.

The `-p` arms already pin their base to `AREG(0)`, and the binary looks like it
would support the general rule -- 6459 mentions of `a0` against 91 of `a1`, and
1925 `moveal <mem>,%a0` against 27. Making `S_INDR` use `AREG(0)` unconditionally:

	sndplay        2 differing words -> 1
	OMEGA coverage 5674 bytes        -> 3374
	corpus         62 identical      -> 58

I read that as a refutation and stopped. It was not one, and the mistake is
worth naming: **both** of those regressions are the *older* revision. The corpus
is the kit's library, and the OMEGA modules reconstructed so far are all from
the older, slot-bearing cluster. Judging a newer-cluster rule by them is like
judging `-p` by the corpus, which is exactly why every other flag here is off by
default.

### Instrumenting the allocator

`c168`'s `S_INDR` path was made to report `op`, `cookie`, `S_NEXT`, `freg`,
`nreg` and the address register it chose, and the corpus was rebuilt with each
site labelled by whether its object came out byte-identical to the shipped one.
A site inside a byte-identical object is ground truth: the original made the
same choice we did.

	111 objects instrumented, 61 byte-identical

	S_NEXT  freg   -> areg   sites
	     0     0        a0      10
	     0     1        a1       1
	     1     0        a1       3

The single `freg=1 -> a1` site is in `prtld.o`, and it is `op=17` for effect --
a postfix `++`, not `sndplay`'s `op=39` load for a register. So the corpus never
exercises `sndplay`'s state at all, and the four objects that broke earlier were
telling me only that `a1` is right *somewhere*, not that it is right here.

### The cluster boundary

The binary answers it directly. Tabulating every `moveal <mem>,%aN` whose value
is then loaded into `%dM`, for `M = 1`:

	a0 with d1    44 sites    0x11fc .. 0x2f286
	a1 with d1     5 sites    0x2fc42 .. 0x30976

The two sets do not overlap. `a0` is the norm below `0x2f286` and `a1` the norm
above `0x2fc42`; `sndplay` occupies `0x2f15e .. 0x2f3e0`, and the last of the 44
is its own site. That is the boundary between the game code and the library
cluster sitting above it -- the same split the `Makefile` already records, and
the reason the reconstructed library modules pair while this one does not.

So it is a revision difference, and it becomes **`-B`**: the scratch address
register is `a0` whatever data register the value lands in. Off by default, so
the corpus, `COMMAND.PRG` and the older-cluster modules are untouched.

Two details made it work. `-B` redirects only the *first* `S_INDR` descent in a
skeleton, because four skeletons -- `cteqa03`, `cteqa06`, `ctasg20`, `cteop02`
-- use `CAR` and `NAR` together and need two distinct address registers. And
`CAR` rendered `AREG(freg)`, which no longer matches what `S_INDR` handed out,
so `expand` now records the register each descent allocated and `CAR`/`NAR`
render that, falling back to the old expression when no descent has run.

	sndplay        642 bytes, IDENTICAL

## sndplay is byte-identical

	 6316 of 199568 text bytes reconstructed (3.16%)
	 74 of 1037 functions

`COMMAND.PRG` stays 10/10, the corpus 62/112, and `make compare` still reports
the native and emulated toolchains identical in text, data, relocations and
symbols.

`sndplay.c` is the first module recovered from the newer cluster, and the first
that is game code rather than library. Nine compiler differences and two source
ones separated it from the original:

	1  indexed frame array, in five forms          -p
	2  UWORD widened to ULONG                      -y
	3  the ldiv and lmul helper conventions        -z
	4  postfix ++ in a call argument               -h
	5  &frameobj stored without copying out        -p, ctasg18v
	6  operand order in a register binop           -q
	7  in-place op= against ++                     -u
	8  a helper result assigned to t[i].m          -p, ctasg23v
	9  the scratch address register                -B
	-  braces around a break                       source
	-  unit's signedness at two sites              source

Four of the nine were found by counting a shape across the whole binary rather
than by reading the diff, and two of those counts refuted a hypothesis that the
diff had made look obvious. The last one was found only after the first
refutation was itself refuted.

## The next module: path.c

`sndplay` left the reconstructed region contiguous from `0x2f15e` to
`0x030996`, so the next module is adjacent to one end of it. Below `sndplay`
sits a self-contained group of ten functions, `0x2eee0 .. 0x2f15e`, 638 bytes,
that splits and builds filenames. Its extent is fixed on both sides: everything
it calls is outside it -- `strcpy`, `strcat` and `strchr` from the string
modules, `appendsep` from `fileio` -- the only internal calls are to its own
`basename()` and `haspath()`, and the function below it reaches into `tolower`
and belongs to another group.

It is newer-cluster code, so `sndplay`'s flags applied, and two more came out of
it -- both with the same kind of clean cluster split that settled `-B`.

**`-E`, promoting a char before comparing it.** `fc_rel` row 15 is `ctasg19`,
which renders `cmp.b #imm,(An)`; the original loads the byte, sign-extends it
and compares as a word. The count decides it:

	cmpi.b #imm,(An)        25 sites, every one at 0x2f3e0 or above
	moveb / extw / cmpw     69 sites, every one below it

Zero overlap in either direction. (`-b` looked like the flag for this from its
name -- "(char)const as a byte immediate" -- but toggling it changes nothing
here, so this is its own path.)

**`-F`, comparing a pointer as a signed long.** `codegen` sets the unsigned
branch flavour with `UNORPTR`, which counts a pointer as unsigned. After a
`cmp.l`:

	game region     signed 76   unsigned 1
	library region  signed  3   unsigned 6

Not quite as absolute as `-E`, but 76 against 1 is decisive, and the one
exception is as likely to be a genuinely unsigned comparison in the source.

Two flags the module needed that are not new: as68 **`-j`**, because the calls
to `basename()` and `haspath()` are `jsr` in the original rather than the `bsr`
as68 shortens them to; and optimize **without `-x`**, because the original
pushes a string literal with `pea`, which is `mvi2pea` and `-x` turns it off.
`sndplay` wanted `-x`, so that one is per-module rather than per-cluster.

	                          blocks  wrong  missing
	first build                 15      29      47
	-j, braces                  14      28      45
	optimize without -x          9      19      40
	-E                          13      13      10
	-E without its stray EXTW    6       5      10
	-F                           5       3       8
	-G                           4       1       4
	-H                          IDENTICAL

`COMMAND.PRG` stays 10/10, the corpus 62/112 and OMEGA 6316 bytes throughout:
both new flags are off by default.

**`-G`, no negative `d(An)` displacement.** The third flag, and the most
absolute split of the three:

	positive d(An) on an address register   1385 below 0x2f3e0,  2 above
	negative                                   0 below,          4 above

Not one negative displacement in the whole game region. `loadexpr` folds the
constant at

	if (rtp->t_op == CINT && ((off = rtp->t_value) < -128 || off > 127 || ...))

and under `-G` a negative `off` keeps the whole `ADD` with a zero displacement
instead, so the address is computed and then dereferenced.

Two attempts were needed. Returning `-1` to hand the tree back to the generic
path fails with `no code table for U*`, because `loadexpr` *is* the handler for
an `INDR` and there is no skeleton behind it. And computing the address into
`AREG(reg)` gives `subq #1,%a0`, where the original computes in a data register
and then moves: the request has to be `DREG(reg)`, and the existing `ISDREG`
arm below it already does the move.

	sndplay's site      moveal %fp@(-4),%a0 / subql #1,%a0        first try
	the original        movel %fp@(-4),%d0 / subql #1,%d0 / moveal %d0,%a0

**`-H`, the flags where a `&&` or `||` joins.** The last cause, and the shape
reads straight off `haspath()`'s four-term chain:

	a: seq/tstb   bne J1
	b: seq/tstb
	J1: tstb      bne J2          <- the join re-test
	c: seq/tstb
	J2: tstb      bne J3
	d = (*s && s[1] == ':')
	J4: sne / tstb                <- && normalises as well
	J3: andw #1                   <- the outermost emits nothing

`sccval`'s `LAND`/`LOR` arm emitted nothing after `OUTLAB(lab1)`. The newer
cluster re-establishes the flags there so that an enclosing operator can branch
on the byte the `Scc` left -- `tst.b` for `||`, `sne` and `tst.b` for `&&`. Only
where there *is* an enclosing operator: `J3`, the outermost, emits nothing, and
`sccval` already carried that distinction in its `inlog` argument, which the
recursive calls pass as `TRUE` and the top-level call does not.

`-H` also drops the `ext.w` on a bare char inside a logical operator, which is
the rule the relational arm two lines above already applied. `OMEGA.PRG` has 33
of the paired `tst.b`'s below `0x2f3e0` and none above it.

	path.c    638 bytes, IDENTICAL

## path.c is byte-identical

	 6954 of 199568 text bytes reconstructed (3.48%)
	 84 of 1037 functions

The second newer-cluster module, ten functions, and the first one whose flags
were mostly settled before it was started -- `sndplay`'s thirteen carried over
and four more came out of this one. `COMMAND.PRG` stays 10/10, the corpus
62/112, and `make compare` still reports both toolchains identical.

## The runtime tail, and a distinction worth keeping

With `path.c` in, the reconstructed region ran from `0x2eee0` to `0x030996`, and
the text ends at `0x30b90` -- 506 bytes, bounded on both sides. It holds six
routines of Alcyon's long-arithmetic runtime, and they are hand-written
assembly, not compiler output: the two multiply helpers end

	unlk %fp / movel %sp@+,%sp@ / tstl %sp@(4) / rts

and the routine at `0x30a52` has no prologue at all.

The right move here was not to transcribe them. The Alcyon trees on this
machine carry the shipped runtime sources, and the corpus is already built from
one of them, so this is a search rather than a reconstruction: assemble every
candidate and compare. Two land exactly, with no flags at all --

	ldiv.S   158 bytes at 0x30996   IDENTICAL
	lrem.S    30 bytes at 0x30a34   IDENTICAL

A sweep of all 728 assembly sources in those trees, tried against each of the
four remaining addresses, produces nothing: the switch dispatcher at `0x30a52`
and the three argument-slot helpers at `0x30a82`, `0x30af4` and `0x30b4e` -- the
ones `-z` describes, and the ones `sndplay` actually calls -- match no source
here. They stay unaccounted for.

**These two are not reconstructions.** They are the vendor's own source, and
`omega/ldiv.s` and `omega/lrem.s` say so at the head of each file, as does the
rule that builds them. The coverage figure now mixes two things and the split is
worth stating plainly:

	 6954 bytes reconstructed from recovered source
	  188 bytes accounted for by Alcyon's own source
	 1192 bytes of copy protection converted from the shipped code
	  236 bytes of it carried verbatim
	 8570 total, 86 of 1037 link frames

Every earlier figure in this file is the first kind.

## Finding module boundaries: tools/fnscan.py

The obvious way to find functions -- look for `link a6,#n` -- is what
`omega_verify.py` does, and it says so: a link frame is "our stand-in for
functions". It misses every leaf function that needs no frame, and those are
exactly the ones a module's internal calls reach, so a boundary hunt built on it
collapses. It also means the 1037 in the coverage line is a stand-in count;
`fnscan` finds 1422.

Three kinds of evidence, none depending on the prologue:

	call    the target of a jsr or bsr -- a called address is an entry point
	reloc   a relocated long whose value lands in the text.  The program's own
	        fixup table marks every long holding an address, which finds jump
	        tables and function pointers as well as call operands
	after   an instruction following rts/rte/jmp/bra that no branch reaches

For module extents it uses the bsr edges. as68 shortens a call to bsr only when
the target is in the same object, so every bsr is intra-module -- checked, not
assumed: of every bsr in the library cluster, not one crosses a known boundary.
Overlapping component spans are merged, because the linker lays modules out
contiguously and disjointly, so interleaved ranges have to be one object.

Validated against what is already known, it reproduces `fileio`, `doprint` and
`cmd2` exactly, returns correct subsets inside `gemdos`, `string` and `parse`,
and gets the function counts and sizes in `path.c` and `sndplay` right.

Two limits worth knowing. A span is a **lower bound** -- it covers only the part
of the module the bsr web reaches. And a module built with as68 `-j` calls its
own functions with jsr and leaves no trace at all; `path.c` is one, which is why
it never appears. The partition also has to use every start including the weak
`after` ones: dropping them makes it too coarse, and a call inside one module
then maps back into the module before it, producing a span that straddles the
boundary.

Pointed at the unreconstructed region below `path.c`, it gives one candidate:

	0x2deca .. 0x2e45e    34 fns    1428 bytes

## The copy protection at 0x2deca, and why it is not ordinary source

`fnscan`'s one candidate below `path.c` is `0x2deca .. 0x2e45e`, bounded above by
`strfindchar`. Ghidra's symbols say what it is:

	0x2deca  COPYPROT_ENTRY            0x2e2e0  COPY_PROT_DELAY
	0x2e180  COPY_PROT_READ_TRACK      0x2e30a  COPY_PROT_XOR_CODE
	0x2e222  COPY_PROT_RESTORE_REGS    0x2e37c  COPY_PROT_XOR
	0x2e258  COPY_PROT_GENERATE_CHECKSUM  0x2e3be  COPY_PROT_RESTORE
	0x2e276  COPY_PROT_SEEK_SAVED_TRACK   0x2e404  COPY_PROT_SEEK
	                                      0x2e428  COPY_PROT_FDC_CMD

which fits the hardware it touches -- raw FDC commands at `0xff8604/8606`, the
DMA base address at `0xff8609/860b/860d`, drive and side select through the YM
port A at `0xff8800/8802`, and the MFP GPIP at `0xfffa01` -- with 13 status
register accesses and 10 privileged operations. 1428 bytes, no `link` anywhere:
hand-written assembly.

**236 of those bytes are encrypted in the file.** Disassembling the module leaves
21 words that decode as nothing, in a single cluster, and comparing the file
against Ghidra's own listing shows why:

	0x2dfc0   lea (0x37460).l,A0      file and Ghidra agree
	0x2dfc6   20 5b 00 67 66 97       Ghidra has move.l #0x1f0,D0
	0x2e0b2   clr.w (0x3629c).l       file and Ghidra agree again

So `0x2dfc6 .. 0x2e0b2` is ciphertext on disk, decrypted at run time by
`COPY_PROT_XOR_CODE` with a key the protection derives from the disk itself.
The Ghidra database holds the decrypted form. The brackets are exactly where
they should be: the instruction before the region loads the track buffer
address, and the code resuming after it is the failure path.

That makes this module different in kind from every other one here. Those 236
bytes are not the output of `as68` -- no source assembles to them. Reproducing
them means either reproducing the obfuscation pass, or carrying the region as a
literal blob, which is plausibly what Origin's own build did: assemble the
verification code, obfuscate it, include the result.

One correction to the first reading of it. This is not a clean contiguous
ciphertext block. Matching words are interleaved with differing ones, the two
streams resynchronise, and the four longs the loader relocates inside the region
match exactly. The XOR residue is dominated by `$67` but is not a constant key.
Whether the region is decrypted at run time by `COPY_PROT_XOR_CODE` or the
Ghidra database holds a patched view is not settled here -- and does not need to
be, because the shipped bytes are the authority for reproducing this file.

### Done, with the region carried verbatim

`omega/copyprot.s` is generated from the shipped code: the plaintext is real
source, converted instruction by instruction, and the obfuscated region is
carried as `.dc.b`, with the four relocated longs emitted as symbols so the
object still relocates correctly.

	1428 bytes, IDENTICAL

It assembles with plain `as68 -u` -- no compiler, so no flags. The conversion
needed one fix worth recording: a byte-sized immediate lives in the low half of
a word, so a negative one has to be written as its two's complement or `as68`
sign-extends it and five words come out `$ffff` where the original has `$00ff`.

	1192 bytes of real source
	 236 bytes carried verbatim

`copyprot` has no `link` frames, so it adds bytes to the coverage figure but no
functions to the count beside it, which counts frames.

**It does not affect anything else.** The encryption is confined to those 236
bytes inside the protection. Every module reconstructed so far sits well away
from it and compiles to the file's bytes exactly, which is the direct evidence
that the rest of the text is plaintext.

## strfindchar, -M, and a flag that was only half there

`strfindchar` at `0x2e45e` is the first module above the copy protection: a
bounded scan returning the index of the first byte matching either of two
characters, or the length if neither occurs. 64 bytes, and it took three things.

**Declaration order picks the registers.** The original holds `c1` in d7, `c2`
in d6 and `n` in d5, which no ordering of the parameter *list* produces. In K&R
C the list fixes the stack offsets and the *declarations* drive register
allocation, and the two need not agree: the list is `(s, n, c1, c2)` and the
declarations are `s, c1, c2, n`. With that the prologue and all four parameter
loads match exactly.

**A comparison's destination is d0.** The first scan for this was far too
narrow -- one addressing mode, nine sites, a 6:1 split that looked like a
cluster difference and was not. Widening it across every addressing mode, size
and destination register gives 512 comparisons with a memory operand:

	cmp <mem>,Dn            439, every one naming d0
	move <mem>,D0 ; cmp Dn,D0    73, loaded into d0 in every case

and 287 more between registers, 272 direct into d0 and 15 moved there first.
The memory or left operand always ends up in d0; the two shapes differ only by
whether it was there already. Every apparent counterexample is hand-written
assembly -- four in the copy protection, four in `snd_playback` -- leaving two
in ~800 sites of compiled code.

`-M` adds the two skeletons that follow from it. They differ in which operand
moves, because the direction matters: the memory case loads the right operand,
while two registers compared with each other load the left, since `i < n` has
to come out `i - n`. Getting that backwards is invisible on `==` and wrong on
`<`, which is how the first attempt passed the char comparisons and failed the
loop.

### -s was only half implemented

What remained was a frame saving one more register than it restored, with a
`tst.l (sp)+` discarding the extra -- the argument slot, in a module compiled
`-s`, which means it has none. `c068`'s `outbexit` writes both halves:

	oprintf("\ttst.l (sp)+\n\tmovem.l (sp)+,");   /* epilogue */
	...
	oprintf("movem.l R%d-R7", 7 - nds);            /* prologue, one extra */

and neither consults `sflag`. Only the `*slot` marker and the `nlocs += 4` for
a frame with no saved registers were guarded. So `-s` suppressed the slot
exactly where the frame had no registers to hide it in, and left it everywhere
else -- which is why it went unnoticed: `strfindchar` is the first reconstructed
module with register variables at all.

Guarding both halves is a fix rather than a flag, and the suites say so:
`COMMAND.PRG` stays 10/10, the corpus 62/112 and `make compare` clean, with
`cmd1` and `cmd3` both compiled `-s`.

	64 bytes, IDENTICAL
	8634 of 199568 text bytes (4.33%), 87 link frames

## snd_playback, and generalising the generator

`snd_playback` at `0x2e4a6` is the YM2149 sample playback loop: take a byte from
the buffer, split it into nibbles, look each one up in a 3 x 16 table of chip
register values, wait on the timer for the sample period, and write three
registers with `movep`, the whole loop with interrupts masked. `movep` is the
tell -- Alcyon C never emits it -- and the routine also holds the chip and timer
addresses in address registers as constants. Its caller `snd_do_playback` just
above it is ordinary C reaching it through `Supexec`, so the two are separate
objects.

160 bytes, 48 instructions, nothing undecodable and no obfuscated region, so it
is the straightforward case of what `copyprot` needed. The one-off generator
became `tools/rdis.py`, which takes a range and an optional region to carry
verbatim.

Generalising it exposed three forms `copyprot` happened not to contain -- `link`
carries no size suffix in DRI syntax, a `movem` register list needs converting a
part at a time, and `movep` takes a suffix like any other -- and then one that
matters more.

**objdump prints the two displacement forms in different bases.** An indexed
`d(An,Xn)` displacement comes out in hex with no prefix, and a plain `d(An)`
displacement in decimal. Reading `10` as decimal put `$a` where the original has
`$10`; reading `16` as hex put `$16` where the original has `$10`. Both are
silent -- the source assembles cleanly either way.

The second of those was only caught by regenerating `copyprot` with the changed
tool and re-checking it, which is worth keeping as a habit: a fix made for one
module is a change to every module the tool has produced.

	sndplay2.s   160 bytes, IDENTICAL
	copyprot.s  1428 bytes, IDENTICAL, regenerated and re-verified
	8794 of 199568 text bytes (4.41%), 88 link frames

## snd_do_playback: four causes, three of them already had flags

`snd_do_playback` at `0x2e546` is the C half of the sample player: `Giaccess`
silences the mixer, `Xbtimer` sets timer A to the sample period, then `Supexec`
runs `sndplay2.s` once per repeat. 126 bytes, and it went from 40 differing
words to zero through four causes -- three of which turned out to be flags that
already existed but did not reach the construct.

**The frame.** `link #-8` with `-s`, eight bytes of locals nothing reads. The
first reading was slot-plus-local, and dropping `-s` disproved it: the frame
size then comes out right but the last argument moves *into* the slot, `%sp@`
rather than `%sp@-`, with a smaller cleanup, which the original does not do.

**mvi2pea is conditioned on the operand.** Counting every long push by whether
the loader relocates it:

	game     pea abs.l        reloc     1102
	game     move.l #,-(sp)   constant    14
	library  move.l #,-(sp)   reloc        2

Total separation below `0x2f3e0` -- every address folds to a `pea`, every plain
constant stays a push -- and the older cluster folds neither. That is optimize
**`-a`**, testing the first character of the operand: a symbol starts with a
letter or underscore, a constant with `$`, a digit or a minus. It needed a
second change to be reachable at all: `-x` skips the pass, and this module wants
`-x`'s other suppressions, so the call site became `if (!xflag || aflag)`.
Without that `-a` measured as doing nothing, which reads like a wrong idea
rather than an unreachable one.

**-y did not reach the widening.** `snd_size = size` never goes through
`fr_itl`, where `-y`'s row lives. A probe put it at `fe_assign` row 23, where
`ctasg01` does the conversion inline -- clear the long, move the word in. Same
rule by a different route, so `-y` gained `ctasg01v`, which masks instead:

	game     move.w + and.l    27
	game     clr.l + move.w     1   inside the copy protection
	library  clr.l + move.w     7

27 to 0 in compiled code. `ctasg01` also serves a row in `fr_assign`, which is
left alone.

**-M did not reach the loop test.** `ctrel01` is `LEFT, S_FORCC`: compile
`--count` for its condition codes and branch on the `subq`'s flags. The newer
cluster reloads and tests. The count looked like two genuine counterexamples
until they were split by branch kind:

	reloads, ordered           19
	trusts flags, equality      2

No crossover, and it makes sense -- `subq` sets Z correctly, so equality is safe
on the flags and a signed ordering is not. So the gate is `-M` plus the
relational being ordered rather than equality, which is what the two apparent
exceptions were telling us rather than contradicting.

	126 bytes, IDENTICAL
	8920 of 199568 text bytes (4.47%), 89 link frames

## fs_replace_filename, and a measurement that pointed the wrong way

`fs_replace_filename` at `0x2e5c4` walks to the end of a path, adds a separator
unless one is there, and copies the name on. 140 bytes with its forwarder, and
it took three things -- one of them a bug in work from two turns earlier.

**A latent miscompilation in `-M`.** `ctrelmv` brings the *right* operand into
`CR`, so it computes right minus left where every other compare skeleton
computes left minus right, while `condbr` still chose the branch as if the
operands were in the usual order. `p > path` came out `bge` where it needs
`ble`. Equality does not care, and every memory comparison in `strfindchar` was
`==`, so it sat there through a full suite run. The fix routes the relation
through the existing `swaprel` table when that skeleton was used; `swaprel` maps
`EQUALS` to itself, so nothing already matching moved.

That is worth naming: `-M` went in on 512 sites of evidence and passed every
suite, and still shipped a bug. Coverage of a rule's evidence is not coverage of
its implementation.

**The measurement that said stop.** The pointer addition looked like a codegen
difference -- ours keeps the extended int in `CR` and adds the pointer, the
original puts the pointer in `CR` and adds the int. A loose count made it look
open (194 against 92). Tightening it to the actual instruction sequence settled
it the other way:

	extended int in CR, pointer added      118   ours
	pointer into CR, extended int added      2   the original, here

Our shape is what the compiler normally emits, and this site is one of two
exceptions in the whole text. A flag would have been the `-z` mistake again. The
difference had to be upstream, in the tree.

**It was `canon` commuting.** Sorting by Sethi-Ullman hoists the harder operand
left, which puts `strlen(path)` before `path`. `-C` already declines to reorder,
but had been narrowed to trees holding a long constant, that being the only
evidence at the time. Widening it to every commutable tree leaves `COMMAND.PRG`,
the corpus and all nine reconstructed modules byte-identical -- so the narrowing
was not load-bearing, and `lconstop` is gone.

**Then the stack.** With the operands in source order the add fell to `ctbop07`,
which pushes the right operand and adds it back off the stack. `OMEGA.PRG` has
no such instruction: 206 register-to-register binops below `0x2f3e0`, seven
above, and not one `add.l (sp)+,Dn` anywhere. `ctbop06c` moves the right operand
to `NR` instead.

The move is written out rather than asked for with `S_NEXT`, and the first
attempt showed why: `S_NEXT` adopts whatever register the sub-tree used, a call
leaves its result in `CR`, and `LEFT` then overwrote it -- `add.l R0,R0`, the
pointer doubled.

	140 bytes, IDENTICAL
	9060 of 199568 text bytes (4.54%), 91 link frames

## Checking the unsigned handling against the corpus

`unsigned` is honoured correctly. Probing the three places it shows gives `divu`
against `divs`, `bcc` against `bge`, and `lsr` against `asr`, each switching
with the declared type.

The corpus does show a correlation -- objects whose source mentions `unsigned`,
`size_t` or `UWORD` are byte-identical 12 times in 33, against 50 in 79 for
those that do not -- but `tools/signedscan.py` shows only **one** object differs
purely by signed-versus-unsigned branch selection, and that one is a source
problem rather than a compiler one:

	strncat.o   1 branch differs, bgt against bhi

th-otto's `libsrc` has been modernised. `strncat`'s own header comment reads
`char *s1, *s2; int n;` while the code below declares `P(size_t) num`. Changing
it back to `int` makes the object **byte-identical**. So the shipped library was
built from sources using `int` where the reconstruction now uses `size_t`, and
the corpus measures source fidelity as well as toolchain fidelity.

	62 byte-identical
	 1 differs only in signed/unsigned branch selection
	49 differ otherwise

The other 49 are not explained by this, so the correlation is mostly that
`unsigned`-using sources are also the more complicated ones.

## drive_is_available: four causes, and three of them were countable

`0x2e650` to `0x2e6c2`, 114 bytes and two functions. `Drvmap()` reports drive B
as present on a single-drive machine, because TOS fakes it by asking the user to
swap disks, so drive 1 is checked again against the system's own count of
attached floppies at `0x4a6`. That word is in protected memory, which is what
the first function -- a bare `nflops = NFLOPS;` reached through `Supexec` -- is
for.

Four differences, and each one was settled by counting the shape in the image
rather than by reasoning about the compiler.

**The `&` operand order.** The original loads `map` into `d0` first and then
builds `1L << drive` in `d1`; we built the shift first. That is `-q`'s
right-first evaluation, and the probe showed the `&` taking `fr_add` row 17,
`ctbop06v`. But `-q` was derived from a *constant* left operand, where the
original puts the constant after the right's code rather than before it -- the
comment on the skeleton says so. A left operand with code of its own still goes
first, so the row now requires `CINT` or `CLONG` on the left. The `&` falls
through to plain `ctbop06`.

**The missing `ext.w`.** After `move.b #-1,d0` the original extends and we did
not, because `-b` narrows a `(BYTE)` constant to a byte immediate and dropped
the widening with it. Counting says the widening is not a module property:

	move.b #imm,Dn followed by ext.w      234 sites
	move.b #imm,Dn with no ext.w          133 sites

and both live in the game code. Splitting by what consumes the value makes it
clean:

	pushed as an int argument     193 widen,   0 do not
	stored to a char              0 widen,    20 do not
	returned or branched over    41 widen,   103 do not

The first two are the rule stated plainly. The third is `?:` against a pair of
`return` statements, which compile to the same control flow, and the two forms
coexist 34 bytes apart at `0x27df2` and `0x27e14` -- so it is the construct, not
a flag. `-N` widens a `char` arm of `?:` whose sibling is not `char`. There is a
reason: the arms share one register, and without it the byte arm leaves the
upper byte stale where the other arm wrote a whole word. It only shows with
`-b`, since the stock byte arm is a `move.w` plus an `ext.w` and already agrees.

**The shift count in `d3`.** We put it in `d2`, the next free register.
`asl.l d3,d1` appears exactly once in the image, which looked like a one-off
until the count register was tabulated against how the count was produced:

	count loaded straight from memory     12 sites, d3 every time
	count computed                        87 sites, wherever its code left it

The twelve have the shifted value in `d0`, `d1`, `d4`, `d5` and `d6`, so the
count's register does not follow the rest of the allocation at all. `-S` adds a
`fr_shft` row for an addressable right operand that names `d3` directly. It has
to name it: `HICREG` is 2, so `d3` is outside the compiler's own temporaries and
`outcreg` rejects it -- which is the same fact from the other side.

**The long absolute.** `move $4a6,_nflops` assembled to a long absolute where
the original has a short one. as68 shortens only when the operand says `.W`, so
c168 has to say it, and the `CLINDR` operand -- `*(WORD *)0x4a6` -- now does
when the address fits in a signed word. Excluding relocated words, the whole
image contains exactly **one** long absolute whose high word is zero, at
`0x2df58`, inside the hand-written copy protection. This one is not gated: no
module in either cluster offers a counterexample.

	114 bytes, IDENTICAL
	9174 of 199568 text bytes (4.60%), 93 link frames

## fs_validate_filename: ten causes, and a fixpoint in the assembler

`0x2e6c2` to `0x2e85e`, 412 bytes and the largest single function reconstructed
so far. It splits the base name off whatever path precedes it, folds it into the
8.3 form TOS wants, leaves that in `fs_name` for the caller, and then asks TOS
whether the name is usable at all -- `Fsetdta` on the module's own buffer, then
`Fsfirst`. A name that is simply not there is not an invalid name, so
`E_FILENOTFOUND` reads as success.

The bss layout settles the declarations exactly: `0x38e70` is written up to
eight characters and then a dot and three more, `0x38e7e` is handed to
`Fsetdta`, and `0x38eaa` is a byte flag. Thirteen bytes rounded even, then
forty-four, then one -- `BYTE fs_name[13]; BYTE fs_dta[44]; BYTE fs_has_ext;`.
The frame settles the locals the same way: `-4`, `-8`, `-12`, an eighty-byte
buffer at `-92` and a word at `-94`, in declaration order.

Four of the ten causes were flags that did not exist, and each was measured
first:

	move.l a6,-(sp) / addi.l #d,(sp)   16 sites, every one above 0x2f3e0
	pea d(a6)                         672 sites, every one below

	lea _sym,An                       770 sites, every one below 0x2f3e0
	move.l #_sym,<mem>                  1 site, above it, at 0x2f62e

	move.b (Ax),(Ay)                    1 site, in strcpy at 0x2fd4a
	ext.w Dn / cmp.w #0,Dn             65 sites, none above 0x2f3e0

The first two extend `-p`: bound for the stack a frame address is a `pea`, and a
static's address is a `lea` rather than an immediate -- including inside an
assignment, where the skeletons would otherwise render it as their source
operand, and including `fs_name + 8`, which this revision does not fold into one
relocatable expression. The third is `-R`: the newer revision never moves memory
to memory, so `*q++ = *p++` loads the source into a data register first, which
also frees the scratch address register so both sides can use `a0`. The fourth
extends `-E` to a `char` compared against zero; the branch after those 65 sites
is an equality 37 times and an ordered one 22, so it is not the ordered-only
rule `-M` carries.

`-O` is the fifth new flag. The loop over the base name is `while (TRUE)`, and
the original loads the constant and branches on it where this compiler folds the
test away:

	move.[bwl] #imm,Dn followed by a conditional branch
	  newer cluster   24 sites (23 of them move.b #-1, Origin's own TRUE)
	  older cluster    0

`for (;;)` is unaffected -- c068 emits a bare `bra` for an empty condition, so it
never reaches `condbr`.

`-C` turned out to already cover a sixth: swapping a relational so the harder
side lands on the left is the same Sethi-Ullman reordering the flag exists to
suppress, and the swap sat just above the gate. `q < ext + 4` is loaded and
computed in the order written.

Two causes were source rather than compiler, and both are distinctions this
module and `drive_is_available` had already taught: `if (!*p)` rather than
`if (*p == 0)`, which is what `-v` needs to load the byte instead of testing it
in place, and a pair of `return` statements rather than a `?:` at the end, which
is what leaves the second one falling into the epilogue with no branch of its
own.

**The assembler needed a fixpoint.** The last difference was one branch: a `bra`
120 bytes forward that the original assembles short and ours assembled long.
`pass1a` shortens in address order and measures each branch against pass 1's
guesses for the ones after it, so the five forward branches between this one and
its target still counted four bytes each -- 130, three over the limit. `-r`
calls the pass until nothing more moves. Doing that correctly needs the recorded
locations brought up to date as it goes: on a second call `loctr` would
otherwise be pass 1's address less a reduction that no longer covers the
statements before it, and `fixsyadr` would move the wrong symbols. The first
attempt got the size right and seven displacements wrong, which is the failure
that mistake produces.

	412 bytes, IDENTICAL
	9586 of 199568 text bytes (4.80%), 94 link frames

## fs_add_dot, and where the address fold belongs

`0x2e85e`, 74 bytes, and the same translation unit: it reads `fs_dta`,
`fs_fname` and the module's own globals, so it is appended to `fsvalid.c`
rather than given a file of its own. A plain file whose name has no extension
comes back from `Fsfirst` without one and the caller wants the dot, and
`strchr` lands on the terminator when there is none, which is where the new one
goes.

Two things had to be settled first.

**Where `-p` stops folding an address.** The flag suppresses canon's
`&sym + k` fold so that `fs_name + 8` keeps its displacement separate, which is
what `fs_validate_filename` needed. `fs_dta.d_attrib` is the same tree and the
original folds it, into one absolute `move.b`. The two are told apart by what
consumes the address, and the binary says which way each goes:

	lea _sym,An / move.l An,Dn / addq.l #k,Dn      4 sites
	  0x425a, 0x42fe and 0xb30c push the result; 0x2e7ca compares it

Three of those four *push* the address and still compute it in a data register,
where a fold would have given `pea k+_sym`. So the fold is off for an address
used as a value and on for one that is dereferenced, and it now happens in
canon's `INDR` arm where that is known rather than in the general `ADD` case.

**The DTA is thirty bytes, and the name is its own symbol.** `.comm` sizes are
rounded even, so nothing can begin at `0x38e93` -- the attribute byte is inside
a larger object, and reading it is a fold. `0x38e9c` is even and is reached by a
bare `pea` with no displacement, so it is a symbol in its own right. That fixes
the declarations: a 30-byte struct ending at the file length, then
`BYTE fs_fname[14]`, then `fs_has_ext` at `0x38eaa`. `Fsetdta` is handed the
struct and fills all forty-four bytes because the two are adjacent.

The last difference was braces. `if (cond) return;` collapses in c068 into one
inverted branch to the epilogue; the original keeps the skip-branch and the
`goto`, which is the braced form -- the same distinction that disposed of the
"easy goto" theory earlier.

	 74 bytes, IDENTICAL (fsvalid.c now 486)
	9660 of 199568 text bytes (4.84%), 95 link frames

## fs_next_filename: no new flags, and an assignment used as a test

`0x2e8a8`, 154 bytes, the third function of the same unit. It hands back the
next matching name or NULL, and `fs_found` carries the state between calls:
negative means the search never started, positive that `Fsfirst`'s own hit is
still in the DTA unconsumed, and zero that the next one has to be fetched. The
loop is a `do`/`while` around `fs_match`, with the dot normalised on to the
candidate before matching when the pattern had an extension and back on to the
result afterwards when it did not.

Nothing in the toolchain needed changing. The only difference from a first
reading was two instructions:

	ours    move.w %d0,%fp@(-2) / move.w %fp@(-2),%d0 / beq
	theirs  move.w %d0,%fp@(-2) / beq

The original does not reload what it has just stored, and `-v` will not save it:
`if (rc)` is a condition of its own and gets its own load. The store's flags are
reused only when the store *is* the condition, so the source is
`if (rc = _gemdos(0x4f))`. With that, the long branch above it came back to a
short one on its own -- it had only been long because of the two extra bytes.

	154 bytes, IDENTICAL (fsvalid.c now 640)
	9814 of 199568 text bytes (4.92%), 96 link frames

## fs_match: two more cluster splits, and a flag that replaced -N

`0x2e942`, 306 bytes, and recursive. `?' stands for a character that has to be
there and `*' for the rest, with the three spellings of a trailing star that TOS
produces -- `*', `*.' and `*.*' -- all matching whatever is left. Anything else
compares as itself or as its upper case, which is what makes the match
insensitive without folding the name first.

Two of the differences were source shape, both already familiar: `if (!pat[1])`
rather than `if (pat[1] == 0)`, which is what makes `-v` load the byte instead
of testing it in place, and an `else if` chain rather than separate `if`s --
the branch past the else at `0x2ea00` is the tell, and it is unreachable code
that the compiler emits anyway.

**A pushed operand is computed, not adjusted in place.**

	addi.l #k,(sp) / addq.l #k,(sp)   28 sites, every one above 0x2f3e0
	addq.l #k,Dn / move.l Dn,-(sp)    31 sites, every one below

`-p` now declines the stack skeletons for a binop, so `fs_match(s, pat + 1)`
computes `pat + 1` in `d0` and pushes that. The old comment on the `rflag` arm
next to it cited "27 times" for the in-place form; those 27 `addi.l` are the
library's, and reading them as the game code's was what put the wrong form
there in the first place.

**`-W`, and what `-N` was really seeing.** All four `return ((BYTE) -1)` in
this function are a `move.b` and an `ext.w`, where `stricmp` in the library has
the same statement as a bare `move.b`. `-N` could not help: it widens a `char`
arm of a `?:` whose sibling is wider, and there is no `?:` here. `-W` promotes
a `(BYTE)` constant once it is in a data register, which covers both -- so
`drive_is_available` takes `-W` instead of `-N` and stays byte-identical.

`-N` keeps its own evidence and no longer has a user. It is the narrower rule,
and `0x27df2` and `0x27e14` are why both exist: 34 bytes apart in one module,
the `?:` widens and the plain return does not, so that module does what `-N`
describes and not what `-W` does. The two are never passed together.

	306 bytes, IDENTICAL (fsvalid.c now 946)
	10120 of 199568 text bytes (5.07%), 97 link frames

## The three DTA accessors

`0x2ea74`, `0x2ea84` and `0x2ea92`, 16, 14 and 14 bytes: what the DTA says
about the entry the last call handed back. One `return` each, and all three
byte-identical first time -- the attribute is a `char` promoted for a `WORD`
return, the other two are the longs at offsets 22 and 26 that fixed the struct
in the first place.

	 44 bytes, IDENTICAL (fsvalid.c now 990)
	10164 of 199568 text bytes (5.09%), 100 link frames

## fs_classify

`0x2eaa0`, 204 bytes, byte-identical first time. It answers 0 if the string
could not name anything, 1 for a plain name and 2 for one holding a wildcard.
A separator restarts the character count, so a path ending in one has no name
at the end of it and comes back 0, and a dot does not count either, which makes
"." and ".." names of length zero as well.

Two shapes the module had already taught read straight off the listing: the
`nop` before `unlk` says the tail is `return (nchars ? kind : 0)` rather than a
pair of returns, and the two locals are declared count-first because `-2` is
the first slot.

One thing had to be worked around rather than derived. Alcyon truncates symbols
to eight characters, so `fs_name_kind` would have collided with the `fs_name`
buffer; the function is called `fs_classify` here for that reason and the
original's own name for it is not recoverable.

	204 bytes, IDENTICAL (fsvalid.c now 1194)
	10368 of 199568 text bytes (5.20%), 101 link frames

## fs_current_path: two more places a value goes through a register

`0x2eb6c`, 214 bytes. It builds the current directory into the caller's buffer
as a whole path -- drive letter, colon, separator, then whatever `Dgetpath`
returns. TOS answers with either separator, so the first one seen is remembered
in `fs_sep` and used from then on; and when `Dgetpath`'s own answer already
starts with one, the separator written by hand is shifted out from under it
with `movmem`.

The `and.l` and `add.l` on `Dgetdrv`'s result settle a declaration the module
had left open: `_gemdos` returns `LONG`. The earlier functions are unaffected --
`rc = _gemdos(0x4f)` with a `WORD rc` is the same word move either way -- and
all 1194 bytes already written stayed byte-identical across the change.

Two differences, both the same idea as `-R` and both folded into it.

**A destination address is not saved across a call.** `ctasg06` pushes it and
pops it back into an address register afterwards; OMEGA.PRG contains no
`movea.l (sp)+,An` at all, in either cluster. `buf[0] = ...` at `0x2eb88`
reloads the parameter after the call instead, so `-R` now has a row for a plain
pointer destination that does that.

**A constant is loaded at the destination's width.** `ctasg04` takes the
address first and loads the constant at the *source's* width, which makes
`fs_sep = buf[2] = '/'` a `move.w`. The original loads it at the width it is
about to be stored at and only then works out where it goes -- `move.b #47,d0`
and two byte stores.

	214 bytes, IDENTICAL (fsvalid.c now 1408)
	10582 of 199568 text bytes (5.30%), 102 link frames

## fs_set_path, and a module boundary found by a missing ext.w

`0x2ec42`, 164 bytes. A leading drive letter is set first and then stepped
over, so that what is left is a path on that drive; `Dsetdrv` answers with the
map of drives that exist and a letter past the end of it is refused. A string
that was nothing but a drive letter succeeds with no directory change at all.

**It is not part of `fsvalid.c`.** The `(BYTE) -1` at `0x2ecdc` is a bare
`move.b`, and every one of `fs_match`'s four is a `move.b` and an `ext.w`.
c068 does not record a function's return type -- `BYTE p()` and `WORD q()`
returning the same constant give identical icode -- so the two cannot be
distinguished within one compilation, and the widening is a flag. Two flag sets
means two objects, however adjacent the functions look. Dropping `-W` and `-u`
leaves this one 164 bytes with two words wrong, and the data layout agrees:
Alcyon emits a module's initialised globals where they are declared and its
string literals at the end, so `fs_found` then `".*"` then `fs_sep` then `"A:"`
is more than one module's worth of that pattern.

**`-c`: a char local is one byte of frame.** `drive` is at `-1` with a frame of
2, where c068 rounds every local up to a word and would put it at `-2`. The
rounding is of the frame, not of each local. Anything wider still starts on a
word boundary; only the single char case is evidenced here, so the flag leaves
the rest where it was, and the frame is rounded where the `link` is emitted
instead. It is a c068 flag rather than a c168 one, which the Makefile had no
way to express -- `S` goes to both stages -- so there is now a `CP` for the
parser alone.

	164 bytes, IDENTICAL
	10746 of 199568 text bytes (5.38%), 103 link frames

## fs_full_path

`0x2ece6`, 506 bytes, and byte-identical first time on `fsdrive.c`'s flags --
the largest function so far to need nothing new. It turns a name into a whole
path: drive letter, colon, and an absolute path with the leading `.` and `..`
steps taken out of it. A relative name is measured from that drive's own
current directory, which `Dgetpath` supplies; one that was already absolute is
copied across untouched.

Everything it needed was already there. The two chained stores are the rows
`-R` gained for `fs_current_path` -- `*out++ = toupper(*in)` computes the value
before the destination, and `fs_sep = *out = '/'` loads the constant at the
destination's width -- and `in += 2` and `in += 3` are in place, which is why
this module does not take `-u`.

`fs_sep` moved here from `fsvalid.c`. Alcyon emits a module's initialised
globals where they are declared and its literals at the end, and the original's
run is `fs_found`, `".*"`, `"."`, `"C"`, `fs_sep`, `"A:"`, `"\\"` -- so `fs_sep`
opens a later module rather than sitting beside `fs_found`. `fsvalid.c` names
it EXTERN now and both objects still match, since a data address reaches the
text only through a relocation.

That leaves a loose end worth recording: the `"."` and `"C"` literals belong to
the module holding `fs_found`, and none of the eleven functions written into
`fsvalid.c` uses either. Either that module has functions not yet found, or the
boundary is somewhere other than where these two files put it. The text is
unaffected either way.

***Resolved by the data segment, once it had to link.** Neither literal belongs to
`fsvalid.c`: the `"."` is `path.c`'s, from `strcat(dest, ".")`, and the `"C"` is
`startup.c`'s. `fs_sep` ended up defined in `fileio.c`. The four bytes of `alloc`'s bump
pointer sit between the two literals, so `_allocTop` is defined in `startup.c` in front
of its string pool even though `alloc` itself is in `gemdos.c` -- `gemdos.c` links after
`startup.c` and could not own it. The whole 22776-byte data segment is byte-identical,
which is the check that forced all of this.*

	506 bytes, IDENTICAL (fsdrive.c now 670)
	11252 of 199568 text bytes (5.64%), 104 link frames

## The run above the copy protection is continuous

There is no next `fs_` function. The three that follow `fs_full_path` at
`0x2eee0` are `path.c`, reconstructed earlier: the directory part, the name
without its extension, and the extension, with `basename()` at `0x2f08a` as
their shared tail. The family runs straight into it.

Locating every object against the image gives one unbroken run:

	0x2deca  copyprot   0x2e6c2  fsvalid    0x2f526  stricmp    0x2fd8a  strsearch
	0x2e45e  strfind    0x2ec42  fsdrive    0x2f614  startup    0x2fe42  parse
	0x2e4a6  sndplay2   0x2eee0  path       0x2f72c  gemdos     0x3011c  doprint
	0x2e546  snddo      0x2f15e  sndplay    0x2f98e  fileio     0x307a2  cmd2
	0x2e5c4  fsrepl     0x2f3e0  isalpha    0x2fc16  string     0x3080a  minmax
	0x2e650  drvavail   0x2f42a  isupper    0x30894  mem        0x30996  ldiv
	                    0x2f46e  tolower

`0x2deca` to `0x30a34` -- 11260 bytes, a fifth of it hand-written assembly --
with one hole left in it: eight bytes at `0x2e49e` that are `link`, `unlk`,
`rts` and nothing else. An empty function, called from nowhere in the image, so
what it was for is not recoverable. It goes on the end of `strfind.c` under a
name of ours, since anything beginning `strfind` truncates to the same eight
characters as `strfindchar` and collides with it.

	  8 bytes, IDENTICAL (strfind.c now 72)
	11260 of 199568 text bytes (5.64%), 105 link frames

Everything still unreconstructed is now below `0x2deca`: 187990 bytes of game
code in one block.

## Below the copy protection: txtres.c

`0x2de0c` to `0x2deca`, 190 bytes and two functions, the pair directly under
`COPYPROT_ENTRY`. A TEXT file opens with a twelve-byte header carrying the
magic and a count, followed by that many longs; both are read straight into the
group's memory and only then is the body appended. Every failure is the same
answer, so the caller's reservation has to be handed back on the way out, which
is what the second function is for.

Ghidra names them `fileio_read_text_resource_header` and
`fileio_read_text_resource` -- both truncate to the same eight characters
Alcyon keeps, so the identifiers here are shorter.

The module takes `fsdrive.c`'s flags less `-M`, which is one more piece of
evidence that these flags are per-module and not per-cluster. It needed one new
one.

**`-I`: a long immediate compares against memory in place.** `fc_rel` offers
the in-place compare only when the constant is an int, so a long one is loaded
first. OMEGA.PRG does it in place five times and every one is below `0x2f3e0`;
the header magic at `0x2de2a` is one `cmpi.l` against the frame.

Two things about the row are worth recording, because both looked like the flag
not working:

- A long constant's Sethi-Ullman class is not `SU_CONST`, so a row asking for
  `SU_CONST | T_LONG` never matches it. The row asks for `SU_ADDR` and the gate
  tests for `CLONG` or `DCLONG` instead -- which it has to, since the skeleton
  renders the right operand in place and memory against memory is not an
  instruction.
- The new skeleton's body is identical to `ctasg09`'s, and identical const
  arrays can be merged, which would make the gate fire on `ctasg09`'s own rows.
  It carries a second terminator so that cannot happen.

	190 bytes, IDENTICAL
	11450 of 199568 text bytes (5.74%), 107 link frames

## Eight at once

The game code below the copy protection is one block of nearly 188K with no
family to follow upward, so the next stretch was cut into eight independent
functions and handed to eight agents at the same time. The shared state is the
toolchain: `toolchain/bin` is one set of binaries and the changes to it are not
committed, so an agent given its own checkout would silently build with the
wrong compiler. The brief therefore forbade touching `toolchain/`, running
`make`, and writing anywhere but the agent's own scratch directory -- a flag
that turns out to be missing is reported back, not invented. Each compiled
through `tools/alcyon_cc.py`, which works in a `mkdtemp`, so eight concurrent
builds do not collide.

Six came back byte-identical, five of them on the baseline flags and at the
first attempt. Every one was re-verified here before being believed, which
caught the two things a report can get wrong:

- **A flag claim.** The `btx_load` agent needed `-W` and suggested `txtres.c`
  could take it too, since its `(BYTE) -1` is only a return value. Re-verifying
  `txtres.c` with `-W` breaks it: the flag fires on returns as well as
  arguments, and an `ext.w` appears at `0x2de98`. That failure is what pins a
  module boundary between `0x2dc6c` and `0x2de0c` -- one object widens a byte
  constant and the other does not, so they cannot be the same compilation.
- **A truncation claim.** The `parser_startup` agent read
  `parser_startup` and `parser_variables_setup` as differing within eight
  characters. The leading underscore counts, so both are `_parser_`; the
  identifiers had to be shortened after all.

Grouped by contiguity and by that `-W` boundary, the six became two modules:

	btxres.c    0x2dc5c  180  two unnamed stubs, btx_load, btx_release,
	                          btx_get_size            baseline + -W
	parsinit.c  0x2d79a  240  parser_startup, parser_check_all_labels
	                                                  baseline

`btx_get_size` was derived by its agent with the same twelve-byte `TEXTHDR`
`txtres.c` uses, reading the count at offset 10 -- two independent derivations
agreeing on the layout. `parser_startup` reproduced the `-p` address rule from
the other side as well: the bare array name folds to an absolute `pea`, and
`array + constant` as a value does not.

	420 bytes, IDENTICAL
	11870 of 199568 text bytes (5.95%), 114 link frames

### parser_tokenize_input, and -Y

`0x2db40`, 284 bytes, byte-identical once the compiler learned one thing. It
walks a line of AI source handing each token to the tokenizer and writing the
packed id-plus-offset into the caller's list; a line beginning with `*` is a
comment, only the first token may be a label, and a label is copied aside into
`gCurrentLineLabelStr` for whoever resolves it later.

Its agent settled two flags by itself -- c068 `-c` for the one-byte line-start
flag at `-11`, and `-M` for `if ((len = len - tokenStart) <= 0)`, which reloads
and tests rather than trusting the store's flags -- and got to within a single
`ext.w`.

**`-Y`: a char load feeding a byte mask is not widened.** `*str & 0xFF` is a
bare `move.b` into the `and.w #255`, the mask making the sign extension
pointless. The agent reported this as 159 sites against 2 and concluded it was
worth a shared flag; re-counting here gives **30 against 3**, because its scan
also counted `and.w #255` whose previous instruction was not a byte load at
all. The conclusion survives the correction -- 30 to 3 is still decisive -- but
the number did not, which is why the count is repeated here rather than quoted.

	284 bytes, IDENTICAL
	12154 of 199568 text bytes (6.09%), 115 link frames

## Eight at once, again: the parser block

`0x2d19a` to `0x2d79a`, the tokenizer `ptokinp.c` calls into, cut into its
eight functions and handed out at once. Three came back byte-identical and
were integrated -- `parser_variables_setup` (128), `parser_is_cmd_valid` (54)
and `parser_create_label_b` (78). Five did not, and unlike the previous batch
the reason was never the source: two of the five hand-patched their own
generated assembly to **zero mismatches**, which proves the C and isolates the
gap to c168.

Three toolchain changes came out of it, all verified against the four suites.

**`-H` emitted its `sne` unconditionally.** It is only wanted when the register
does not already hold a byte, and since either arm of the `&&` can reach the
join, both must have left one. The left arm's result was being discarded. This
is what makes `parser_create_label_b` exact.

**`-B` was miscompiling.** On an indexed load with a static base, the forced
`lea` into `a0` overwrote the scaled index already sitting there, so
`cmdtab[i]` read `cmdtab[cmdtab]` -- wrong code, not a missed optimisation. It
now forces `a0` only when the caller wanted a data register. No reconstructed
module contained the construct, which is why it had gone unseen.

**`fr_mult`'s helper row moved above the three `POP8` rows.** The long multiply
is called 30 times in OMEGA.PRG and **all 30** are followed by the slot return,
never `addq.l #8,sp`, so `ctmul05..07` are never what the original used. (This
corrects the figure of 22 in the `sndplay.c` note above.) Below them the helper
was unreachable whenever either operand was a small literal, a constant
matching `SU_CONST` and `SU_ANY` alike.

### What the five have in common

Three of the five -- `0x2d2b2`, `0x2d37e` and `0x2d518` -- are blocked by the
same thing, and it is the same shape as `0x2dd10` from the previous batch:

	ours    moveaw index,%a0 / lea sym,%a1 / moveb %a0@(0,%a1:l),%d0
	theirs  lea sym,%a0      /              moveb %a0@(0,%d0:w),%d0

`loadexpr`'s `-p` arm already emits the original's form -- index into a data
register as a word, base into `a0` -- but it is gated on `ISFRAMEADDR`, the
address of a *frame* object. A static array, an extern array or a pointer held
in a parameter all fall through to the generic arm, which makes the **index**
the base and the array a long index. One agent probed five spellings of the
subscript and every one produced the broken form, so no source change avoids
it. Widening that gate is the highest-value change left: it unblocks four
functions across two batches.

The `d(An,An.l)` form our build emits appears **nowhere** in OMEGA.PRG.

Two smaller gaps are recorded rather than fixed. `ctasg23`, which pushes a
value and pops it into memory, is not `-R`-gated the way its siblings are, and
`move (sp)+,(An)` occurs nowhere in the image either. And `outswitch` takes its
jump-table arm at five dense cases where the original emits a compare chain:
the jump-table prologue `asl #2,d0 / movea.w d0,a0 / adda.l #imm,a0` has **no
hits** in the whole binary, while compare chains of four or more cases occur 47
times, some as long as ten.

	260 bytes, IDENTICAL
	12414 of 199568 text bytes (6.22%), 118 link frames

### Widening the indexed-base gate

`loadexpr`'s `-p` arm already emitted the original's form; it was gated on
`ISFRAMEADDR`, so only a *frame* array reached it. A static or extern array
fell to the generic arm, which makes the index the base and the array a long
index -- `d(An,An.l)`, a form that appears nowhere in OMEGA.PRG. The gate now
tests `ISBASEADDR`, which is that or the address of a static.

That alone was not enough. The index still came out with an `ext.l` on it:

	ours    move.w i,d0 / asl #2,d0 / ext.l d0 / lea sym,a0 / move.l 0(a0,d0)
	theirs  move.w i,d0 / asl #2,d0 /            lea sym,a0 / move.l 0(a0,d0.w)

canon retypes a scaled index to the pointer type it is being added to, so the
node says pointer while both operands are still `INT` -- and it is a `LSH` by
then, not the `MULT` that `ISWORDMULT` was written for, which is why the
existing test did not catch it. The addressing mode uses the word anyway
(`xt = INT` two lines further on), so the extend is dead; the index is now
compiled at the width its operands still have.

`parser_cmd_bsearch_cmd_index` is byte-identical with that, on the baseline
flags -- including `-B`, which its own agent had had to drop before the
miscompilation was fixed.

The change does not finish the other three that were waiting on something of
this shape, because each has a second, different cause: `0x2d2b2` indexes off a
*pointer* held in a parameter rather than an array's address, `0x2dd10` is an
indexed *store* of a zero and never reaches `loadexpr` at all, and `0x2d37e`
still needs the `switch` threshold and `cmpi`.

	162 bytes, IDENTICAL
	12576 of 199568 text bytes (6.30%), 119 link frames

### The pointer base, and one row order

`p[i]` with `p` a pointer held in the frame has neither operand an `ADDR`, so
it did not reach the widened gate either -- it fell to the arm that picks the
*index* as the base. The pointer is the base; it differs from an array only in
reaching the address register with a `move.l` where an array's address needs a
`lea`. With that arm added, `str[i]` compiles to `move.w i,d0 / movea.l p,a0 /
move.b 0(a0,d0.w),d0`, which is what the original has at `0x2d2d6`.

That left `parser_ascii_to_number` with one hunk, the store through its result
pointer:

	ours    move.w %d0,-(sp) / movea.l %fp@(12),%a0 / move.w (sp)+,%a0@
	theirs                     movea.l %fp@(12),%a0 / move.w %d0,%a0@

`ctasg23`, which pushes the value and pops it into memory, sat above the `-R`
row that stores it directly. Its agent reported `move (sp)+,(An)` as occurring
nowhere in the image; re-counting gives **two sites, both above 0x2f3e0** --
not "never", but never in the game code, which makes it a cluster split like
the rest of `-R` rather than a dead row. So the `-R` rows go first and the
push-and-pop pair stays for the library.

	126 bytes, IDENTICAL
	12702 of 199568 text bytes (6.36%), 120 link frames

### -T: a dense switch dispatches through a word table

`outswitch` has three arms -- compares for four cases or fewer, a jump table
for a dense switch, and a table search for the rest.

This section used to argue the opposite of what follows, and the flag it
justified was called `-J`. It read the middle arm's absence like this:

	jump-table prologue  asl #2,R0 / move R0,An / add.l #Ltab,An      0 sites
	its tail             move.l (An),An / jmp (An)                    0 sites

Both counts are right and the conclusion drawn from them was wrong. They are
counts of *the kit's* table. Origin's revision has a table of its own, and it
is a different shape: an out-of-range value is clamped to the slot one past
the last case instead of branching to the default, and the table holds a word
offset from the enclosing function's own entry label rather than a long
address -- half the size, and no relocation entry per case.

	clamp   cmp #vdif,R0 / bls.s +4 / move #vdif+1,R0                10 sites
	tail    adda.w d(An,Dn.w),Am / jmp (Am)                          10 sites

Every one of the twenty is below `0x2f3e0`, and each clamp sits exactly 24
bytes before its tail, so they pair one to one:

	clamp  0x3494 0x5600 0xb952 0xc464 0xca30 0xd48a 0x1f7e2 0x23326
	       0x2bd38 0x2c7a6
	tail   each of those plus 0x18

`main` at `0x2c536` is the worked example: `movea.l #0x3586c,a0` is the table,
`movea.l #0x2c536,a1` is `main` itself, and `adda.w 0(a0,d0.w),a1 / jmp (a1)`
lands in the case body. Its table is eighteen words for seventeen cases plus
the default, and the default shares `case 2`'s entry.

`-T` emits that form. `-J` is gone: no module ever passed it, so removing it
changed no output, and the reasoning behind it does not survive the scan above.

The lesson is the one this file keeps relearning. A count of the shape a
hypothesis predicts is worth nothing on its own; what settles a question is
counting the shape it *forbids*, and being sure the mask for that shape is
right. Here the forbidden shape was there all along, ten times over, and the
scan simply could not see it.

### -K: cmpi against a computed value

`cmp #imm,Dn` and `cmpi #imm,Dn` are both four bytes and mean the same thing,
and OMEGA.PRG has both -- 764 of the first and 136 of the second, coexisting
inside single functions, so this is not a cluster split and not a whole-module
choice. `parser_find_token` has eight and two, and the split there is clean:

	cmp   0x2d3ba, 0x2d420, 0x2d468   a promoted char load, -E's own row
	cmp   0x2d4ee .. 0x2d50c          the switch chain, which outswitch
	                                  writes as "cmp" itself in c068
	cmpi  0x2d4ba                     an assignment expression's value
	cmpi  0x2d4e0                     the result of an and

So `cmpi` is what the row that *compiles the left operand and then compares it*
renders -- a value already sitting in CR -- while a loaded or promoted operand
keeps `cmp`. `-K` gives that row a variant spelling `cmpi`, gated on the right
operand really being a constant, since `cmpi` takes nothing else. as68 already
knows the mnemonic; it was only c168 that had no way to ask for it, its
`mnemonics[]` holding just "cmp".

The two `cmpi` hunks go with that.

### The computed index, and a second clobber

`parser_find_token` has one cause left, and probing it turned up something
worth more than the byte count. On its own the construct is already right:

	tab[*s & 0x7f]   ->  movea.l s,a0 / move.b (a0),d0 / ext.w / and.w #127,d0
	                     lea tab,a0 / move.b 0(a0,d0.w),d0

Five sites in that function have the shape and four of them compile that way.
The fifth is inside `while (startPos < len && tab[*str & 0x7f] == 0)`, and it
never reaches `loadexpr` at all -- with `FORCC` the `INDR` is taken by the
`S_INDR` descent in `smatch` instead, which compiles the address with the ADD
skeleton. There the two operands fight over the same register:

	lea _tab,a0        the base
	movea.l str,a0     the index's own scratch, on top of it
	move.b (a0),d1     ...
	add.l d1,a0        index added to str, not to the table
	tst.b (a0)

That is **wrong code**, not a longer sequence -- the same class as the `-B`
clobber, and reachable with `-p` alone. No reconstructed module contains the
construct, so nothing built here is affected, but it is a live trap for the
next module that indexes a static array from inside a condition.

The fix is a register-allocation one rather than another skeleton row: a
sub-tree that leaves its value in a0 keeps it there while the *other* sub-tree
is compiled, so `-B` must not hand a0 out again in the meantime. `expand` now
sets a flag when a sub-tree returns a0 and restores it on the way out, and the
`-B` rule consults it.

Scoping that flag correctly took two attempts, and the first one is the
instructive half. Marking a0 live where the `lea` is emitted broke `sndplay`
-- the module `-B` was derived from -- because a base that is consumed inside
one operand is dead immediately afterwards, and the next statement really does
get a0 again. Liveness belongs to the sub-tree boundary, not to the `lea`:
the base is only live while a *sibling* still has to be compiled. Marking it in
`expand` instead fixes the clobber and leaves `sndplay` byte-identical.

	lea _tab,a0 / movea.l str,a0   ->   lea _tab,a0 / movea.l str,a1

`parser_find_token` is correct code now but still not the original's. What is
left is no longer addressing: the original *loads* the byte through the indexed
mode and compares it, `ext.w` then `cmp.w #0`, where ours tests memory in place
with `tst.b`.

### -E for a char at a computed address

`fc_rel` already had the row that does it -- `ctrelzc`, `LEFT, 0` and then a
compare, which under `-E` promotes the char on the way in. It asks for
`SU_ADDR` on the left, an operand the compiler can address directly, so a char
reached through an address it had to work out never got there and fell to the
`T_INDR`-against-zero row six places earlier, which tests in place. The same
row with `SU_ANY | T_CHAR | T_INDR` covers it, and `tab[*s & 0x7f] == 0`
compiles instruction for instruction:

	movea.l s,a0 / move.b (a0),d0 / ext.w d0 / and.w #127,d0
	lea tab,a0 / move.b 0(a0,d0.w),d0 / ext.w d0 / cmp.w #0,d0

`parser_find_token` goes from 171 mismatched words to 54, and every one of
those is one missing instruction repeated through the shift.

### The assignment's type: diagnosed, not landed

The original promotes the value of `(tokenType = tab[...])` a second time
before comparing it:

	theirs  ext.w d0 / move.w d0,-6(a6) / ext.w d0 / cmpi.w #1,d0
	ours    ext.w d0 / move.w d0,-6(a6) /            cmpi.w #1,d0

c068 types a plain assignment with `type = ltype`, the destination's -- which
is what C asks for, the value being the stored value converted to the
destination's type. Making it `rtype` does change the icode, `12.3` becoming
`12.1`, so the diagnosis is right at that level.

It changes no generated code, though. `LEFT` alone promotes a char *load*,
because the load skeleton emits the extend itself; an assignment node emits
none, so the relational row has to widen what the assignment left in CR. A
char variant of the `-K` row that does exactly that never fires either -- the
node is no longer `CHAR` by the time `fc_rel` matches, so something between
`maketree` and the row normalises it, and finding that is a third step.

Both pieces are backed out. Two changes that alter no output, kept only
because a third might one day make them visible, are worse than the one
instruction they would buy: a flag nothing passes and a row nothing reaches
still have to be understood by whoever reads this next. The diagnosis is
recorded here instead, which is the part that keeps its value.

## Eight at once, a third time

`0x2cf78` to `0x2d19a`, the eight functions below the parser block. Six came
back byte-identical, and the two toolchain gaps the seventh found were both
real. Grouped by flag set the six are two objects:

	dlgtone.c  0x2cf78  228  func_return_n1, fileio_read_disk_config,
	                         play_beep_sound, and the descending tone
	                                                  baseline + -K
	cyberr.c   0x2d05c   86  error_illegal_cybertank, and the label count
	                                                  baseline + -W

The boundary between them is forced rather than guessed: `func_return_n1` is
`return ((BYTE) -1)` as a bare `move.b`, and `error_illegal_cybertank` passes
the same constant with an `ext.w` after it. One object cannot do both.

**`-K` and `-W` were each confirmed from a second, unrelated function.** Both
were derived from a single site; `fileio_read_disk_config` reaches `-K` on its
own `cmp.w #1` and `error_illegal_cybertank` reaches `-W` on a pushed argument
rather than a return.

Two more gaps came out of `play_beep_sound`, whose agent hand-patched its own
assembly to zero mismatches before blaming the compiler:

**`clr2wtol` was ungated.** Its siblings `mv2wtol` and `imoveop` are both
`if (!xflag)`, with a comment about not merging separate word pushes; the
`clr` form was simply missed. OMEGA.PRG has 29 runs of `clr.w -(sp)` back to
back, which the unconditional pass can never leave behind.

**`fc_rel` had no `ct_bopreg` row.** The binop table already carries it above
its own `ctbop07`, so a compare of memory against a call stacked the right
operand instead of keeping it in a register. The image has exactly one
stack-form compare anywhere -- a word one in doprnt, above `0x2f3e0` -- and no
long one at all.

Three things about the tables are worth writing down, because two of them cost
a wrong edit each:

- The row text `{ SU_ANY | T_LONG, SU_ANY | T_ANY, ctbop06c }` followed by a
  `ctbop07` row exists in **both** `fr_add` and `fc_rel`. A textual replace
  takes the first. Insert by index within the named table and assert the
  neighbours.
- The probe prints the **array index**; listing a table by line number counts
  the comments too, and the two diverge. Count only the rows.
- `T_ANY` on the right does **not** cover a `LONG` operand -- which is why
  every table carries a separate `T_LONG` row beside each `T_ANY` one. A row
  added without its long twin silently never matches.

A collision check over every reconstructed name also turned up one already in
the tree: `parser_is_cmd_valid` and `parser_create_label_b` sit in separate
objects, so as68 never complained, but both truncate to `_parser_` and the
link would have. They are `pcmdval` and `plabelb` now. The check is worth
running whenever a module lands.

	314 bytes, IDENTICAL
	13016 of 199568 text bytes (6.52%), 126 link frames

### The indexed source of an assignment

The same indexed-addressing rule, in its third context. A load into a register
and a `FORCC` test were handled earlier; this is an assignment whose *source*
is an array element:

	theirs  move.w i,d0 / asl.w #2,d0 / lea tab,a0 / move.l 0(a0,d0.w),d(a6)
	ours    lea tab,a0 / move.w i,a1 / add.l a1,a1 / add.l a1,a1 / add.l a1,a0
	        move.l (a0),d(a6)

It takes `ctasg17`, whose `S_INDR` on the right hands `codegen` the bare `ADD`,
so `loadexpr`'s arm never sees an `INDR`. The `S_INDR` block that *does* build
an `INDEXED` node fires only for four named skeletons; `ctasg17x` is a fifth,
and three things had to change with it:

- `idxframe` accepts a static base, not only a frame one -- the same widening
  `loadexpr` already had.
- The block wrote its node into `ltp` unconditionally. For an indexed *source*
  the descent is the right, so it now writes whichever side it descended;
  without that the operands came out swapped, `move.l (a0),0(a0,d0.w)`.
- It codegens the index without undoing canon's retype, so the scaled index
  kept a dead `ext.l`. The same strip `loadexpr` does was needed here.

The skeleton renders the element with `RADDR`, not `ROFFSET(CAR)`: an
`INDEXED` node has no left child, and asking for its offset segfaults c168.
That was the first thing tried, and the crash is worth knowing about -- it is
the third time this area has bitten, and each time it was the node shape
rather than the rule.

`parser_check_create_label` is byte-identical with it.

	 78 bytes, IDENTICAL
	13094 of 199568 text bytes (6.56%), 127 link frames

### The long multiply's call head, and why it needed a second row

`ctbop12m` evaluates the right operand into the next register before pushing
either, which costs a move and uses a register the parser's calls never touch:

	theirs  move.w n,d0 / ext.l d0 / move.l d0,-(sp) / move.l #14,d0
	                                / move.l d0,-(sp) / jsr
	ours    move.w n,d0 / ext.l d0 / move.l #14,d1 / move.l d0,-(sp)
	                                / move.l d1,d0  / move.l d0,-(sp) / jsr

Rewriting `ctbop12m` to push first **broke `sndplay.c`**, and that is the
useful half. Of the 30 calls to the long multiply, 22 have `move.l #imm,d0`
immediately before the second push and four more materialise into `d1` or `d2`
under pressure -- but `sndplay`'s right operand is not a constant, it is a
masked load, and there the original really does evaluate into the next
register before either push:

	move.w (a0),d0 / and.l #65535,d0      the left
	move.w -320(a6),d1 / and.l #65535,d1  the right, before the pushes
	move.l d0,-(sp) / move.l d1,d0 / move.l d0,-(sp)

So both shapes are the original's and the discriminator is the operand, not
the module: a constant can be materialised after the push because it needs no
register of its own, and anything that is real work cannot. `ctbop12k` is the
constant head, gated on the right being `CINT` or `CLONG`; `ctbop12m` keeps
the rest.

Rewriting the row in place would have been wrong, and the count that seemed to
justify it -- "none has the constant loaded ahead of the first push" -- was
true only of the constant sites, which is what I had scanned for.

`parser_is_valid_label` is byte-identical with that, closing the last of the
round-two parser functions bar one.

	 98 bytes, IDENTICAL
	13192 of 199568 text bytes (6.61%), 128 link frames

### An indexed store through a computed pointer

The label table's terminator, `record[len] = '\0'`, indexes off a pointer that
is worked out at run time -- the scaled record number plus the buffer base --
so `idxframe`'s "one side is an object's address" never holds. `idxptr` is the
same question for a base that is arithmetic, and it accepts a subscript still
wearing canon's widening to the pointer type, which is what an `INT2L` around
the index is.

Two things had to give beyond the predicate:

- The base choice was `ISBASEADDR`, an address; `ISANYBASE` also takes
  anything long or pointer typed, so a computed pointer is picked as the base
  rather than left to be the index.
- The base cannot go straight into the address register. It is arithmetic, and
  the register the subscript is already using is the one it would land in --
  the first attempt put both in `d0` and the multiply overwrote the index. The
  original computes it in the next data register and moves it over:

	move.w len,d0                       the subscript
	move.w n,d1 / ext.l d1 / ... jsr    the record number, in the next one
	move.l (sp)+,d1 / add.l base,d1
	movea.l d1,a0 / clr.b 0(a0,d0.w)

  An address base still leas straight into a0, so the two cases take different
  registers and the arm now says which.

`parser_create_label` is byte-identical with that and with the constant
multiply head, closing the parser block bar `parser_tokenize`.

	154 bytes, IDENTICAL
	13346 of 199568 text bytes (6.69%), 129 link frames

### parser_tokenize, and a rule that was only half laid down

The last of the parser block, 480 bytes. Its agent had left it at ten
mismatched words with two causes; six of them had already gone by the time it
was retried, the indexed store of a zero into its local buffer being the same
`ctasg08x` the label table needed. Only the chained assignment was left:

	theirs  move.w #0,d0 / movea.l tokid,a0 / move.w d0,a0@
	ours    movea.l tokid,a0 / move.w #0,d0 / move.w d0,a0@

`ctasg04v` -- the row that loads a constant at the destination's width before
working out where it goes -- had been added for `fs_sep = buf[2] = '/'` and
written for a `char` destination only. The rule has nothing to do with width;
a word destination wants exactly the same thing. It has a twin for each now.

That is worth noting as a habit rather than a fact: a row added for the one
type in front of it will silently not match the others, and the table gives no
hint that a twin is missing. It is the same shape of mistake as the `T_ANY`
row that never matched a long.

	480 bytes, IDENTICAL
	13826 of 199568 text bytes (6.93%), 130 link frames

The parser block from `0x2d0b2` to `0x2d79a` is now continuous.

### btx_get_text_id, and one instruction that is not reachable yet

`0x2dd10`, 252 bytes, is the right length with **six words wrong** -- three
instructions in one statement -- and is not counted. Its agent got everything
else, including a flag finding worth keeping: this module drops `-q`. With `-q`
the right-first skeleton fires on `(UWORD)(12 + textid * 4)`, whose left
operand is the constant, and the original loads the constant first. That makes
`0x2dd10` a third object in this run, distinct from both `btxres.c` and
`txtres.c`, which keep `-q`.

What is left is the final `textptr[len] = 0`:

	theirs  move.w -26(a6),d0 / movea.l 12(a6),a0 / clr.b 0(a0,d0.w)
	ours    movea.l 12(a6),a0 / movea.w -26(a6),a1 / adda.l a1,a0 / clr.b (a0)

Both are twelve bytes, so nothing downstream shifts. The original builds an
INDEXED destination: index into a data register first, base into a0 second.
`smatch` does build that node, but only for four named skeletons and only when
`idxframe()` holds, and `idxframe()` requires `ISFRAMEADDR` -- the *address of
a frame object*. Here the base is a pointer *value* in a parameter slot, so it
is a `moveal` rather than a `lea` and the test fails.

Widening the test to accept a frame pointer, and adding an indexed variant of
the `clr` skeleton so the node gets built at all, **segfaults c168**. The row
is never reached -- the clear matches an earlier row -- and the crash is in the
`S_INDR` arm, which assumes the ADD shape that `idxframe()` would have
guaranteed. The whole attempt is backed out: a compiler that crashes on a flag
is worse than a function that is six words short, and the four suites are clean
without it. The missing behaviour is recorded here rather than half-built.

## What reconstructing the rest would take

***It took all three of the things this section lists, and the last one turned out to be
tractable at a thousand functions after all -- run in parallel, sixteen agents to a
round, one module family each. The flag count below, "seventeen", is the count on that
day; it finished at 46 single-letter and 151 named `c168` flags, eleven `c068` ones,
`optimize -r`/`-x`, and `as68 -j -q -k -m -g -r -c -x -D`. The three bullets under
"Progress would still need" were all closed. Read the rest of this section as the plan;
the sections after it are the execution, and "How it finished" at the end is the
result.***

`COMMAND.PRG` is 532 bytes and ten functions, and reaching byte-identical text
took the whole of this work: nine compiler flags, a 112-object regression
corpus, a frame oracle, and a per-function source reconstruction. `OMEGA.PRG` is
375 times larger with a hundred times the functions and no names.

The pieces that carry over are the toolchain -- which now reproduces the kit's
objects exactly -- and the flags, of which there are now seventeen. What does not
carry over is the method: at ten functions a human-readable source can be
recovered by hand from the disassembly, and at a thousand it cannot.

`sndplay.c` changes the position in one way that matters. Until it, everything
reconstructed from `OMEGA.PRG` came from the older, slot-bearing cluster --
library code, and code the kit's own compiler could already reproduce. It is the
first module from the newer cluster and the first that is game code, so the
revision that built the bulk of the program is now characterised rather than
inferred: four more flags (`-q`, `-u`, `-B` and the `-z` correction) and three
new skeleton mechanisms came out of one 642-byte function.

Progress would still need

- module boundaries recovered from `jsr` against `bsr`, as was done for
  `COMMAND.PRG`, to fix link order;
- the two disputed flags settled against the tail region;
- and then the actual per-function work, which is the bulk of it.

What the newer-cluster flags cost is worth recording for whoever picks this up:
of the nine differences in `sndplay`, four were found by counting a shape across
the whole binary rather than by reading the diff, and in two of those the count
refuted what the diff had made look obvious. The aggregate byte and word
totals pointed the wrong way three times. Counting wrong sites in both
directions, and counting the shape a hypothesis *forbids* rather than the one
that suggested it, is what the method reduces to.

None of that is blocked. It is a project of a different size, and this file is
the starting point for it rather than a report of it.

*It was not blocked. The remaining ~80% of the text went the same way as everything
above, in rounds of roughly sixteen modules, and the program has been rebuilding byte
for byte since. What that took beyond this plan: the flag letters ran out and `c168`
grew a named form; the `jsr`/`bsr` boundary work became `tools/fnscan.py` plus a pinned
list in `omega_verify.py` for functions too small or too duplicated to identify by their
bytes; and forward branch widths, the one genuinely open item at the time, turned out to
be four separate assembler rules rather than one. See "How it finished".*

## The roster screen, and the day the flag letters ran out

`0x25b5c` to `0x28a38` is one screen and its animation: three list panels of
tanks and teams, the buttons that move a tank between them, the keyboard and
scroll-bar handlers behind them, and the splash animation above.  Sixteen
functions were reconstructed against it and eight came out byte-identical --
`sldpos` (258), `slddraw` (540), `sldset` (154), `cntteam` (68), `selupd`
(332), `tnkbutn` (324), `teamsel` (818) and `splanim` (1166), 3660 bytes.

Five compiler behaviours were needed, and one of them could not be spelled.

**The single-letter flag space is full.**  All 62 alphanumerics were already
flags, so c168 grew a named form, `-@name`, with a table of one line per flag.
Letters keep their meanings and no module that already built changed.  The
three named flags so far are `-@pea`, `-@cmpidx` and `-@right`, plus
`-@idxreg` and `-@idxstore`.

`-@pea` is the narrowest rule yet found.  `canon.c` deliberately declines to
fold `&static + const` into one relocatable immediate under `-p`, so the tree
reaches `loadexpr` as `ADD(ADDR(static), CINT)`; the `-p` `pea` arm there wants
a frame address and lets it past.  Scanning the whole 199568-byte text for
`lea <abs.l>,An` followed by `pea d16(Am)` finds exactly **one** site,
`0x25f6e` -- the 38th argument of `teamsel`'s first `dlgadd`.  The flag closes
one instruction in the program.

Two findings were defects in our own work rather than new behaviour:

- **The `-B` rule was only half applied.**  `smatch.c`'s comment already
  recorded the evidence -- a `movea.l` feeding a load into `d1` is `a0` 44
  times and `a1` five, and the two sets do not overlap at the cluster boundary
  -- but the rule ran only on a skeleton's own address operand.  A base
  compiled recursively still took `AREG(reg)` and so landed in `a1`.  That was
  the last two bytes of `sldpos`.
- **The indexed-address budget charged for a register it did not use.**  In
  `loadexpr`'s `dxreg` arm the base goes to `a0`; the arm says so itself ("No
  r++ here: the index is a data register and the base an address one").  The
  guard above it counted both operands anyway, so with `HICREG` at 2 anything
  targeted above `d0` fell out of the indexed arm and was added up by hand with
  `ext.l`/`add.l`/`movea.l`.  The original indexes from `d1` and `d2` as freely
  as from `d0`.  Four independent reconstructions hit this one.

Both are gated rather than unconditional, and every change here was measured
the same way: all 96 previously registered objects still compile byte-identical,
and the corpus stays at 62.

Naming had to be reconciled rather than chosen.  Sixteen reconstructions ran
against one screen and coined their own names for its globals -- `0x348ea` came
back as `teambox`, `tklist`, `tmbox` and `lists`, and `0x390c8` as `selidx`,
`tmsel` and `cursel`.  Byte-identity is blind to this (every reference is a
relocated word), so the tie-breaks were: a name the binary's own strings attest
beats a coined one (`DLItem`, from `"DLItem index %d/%d invalid"`, over
`sldmsg`); a name already committed beats a new reading (`numtank` over
`nfiles`); otherwise the reconstruction that actually produced the function
names it.  The two readings of the 14-byte descriptor disagreed about whether
the corner is x-then-y, but agreed that offset 2 is the limit and offset 12 the
scroll top, which is all either registered module reads.

	27952 of 199568 text bytes (14.01%), 237 of 1037 functions

Eight of the sixteen stopped on toolchain limits rather than source questions,
and they converge on three:

- **Branch widths.**  Still unresolved, but better characterised: forward `bra`s
  that fit a byte are word-wide in the original at 259 sites, and two
  independent scans agree on the specimen at `0x26aba`, where one `switch` holds
  word branches at displacements 22 and 24 alongside short ones at 12 and 14.
  One offshoot was concrete and testable, and is now settled -- see below.
  *All of it is settled now, as four separate assembler rules rather than one
  -- `as68 -g`, `-r`, `-c` and `-D`/`-x`.  The specimen at `0x26aba` is a
  `switch`, which is the clue: the word branches span a case label.  See the
  resolution note under "Forward branch widths are now the only unresolved
  item".*
- **The switch default is `jmp`, not `bra`.**  `parser.h`'s `OUTGOTO` is
  unconditional and `icode.c` uses it for `deflab`.
- **A `long op int` helper call**, now solved as `-0` but only after the rows
  were put in `fr_ldiv` rather than `fr_div`: `ldiv` dispatches through the
  former, and a row in the latter is simply never reached.


### The -128 boundary, settled

The backward half of the branch-width problem turned out to be one comparison.

`as68`'s shortening pass in `pass1a.c` asks `ival.l >= -128 && ival.l <= 127`.
Origin's revision used the open bound: it would not shorten a backward branch
whose displacement is exactly -128, though the encoding reaches it.

The image says so without ambiguity.  Over OMEGA.PRG's 199568 bytes there are
866 short backward branches and the most negative is **-126**; there are seven
backward branches encoded as words whose displacement would have fitted a byte,
and **every one of them is at exactly -128**, with no other backward
displacement where a word branch would have fitted.  (-127 cannot occur:
branch displacements are even.)  The counter-check is the decisive half --
zero short backward branches at -128 anywhere in the image.

    disp   -128   -127   -126   -124   -122 ...
    short     0      0      8      4      7
    word      7      -      0      0      0

All seven sit below `0x2f3e0`, so this is the game code's assembler.  The
library cluster has no branch at that displacement either way and so says
nothing, and `bsr` gives no evidence either -- seven short backward, none at
-128, and no word-encoded one that would have fitted -- so the `jsr` arm is
left alone.

The flag is `as68 -m`, and it joins `-j`, `-q` and `-k` as a revision flag that
`compare` clears.  No module registered so far has such a branch, so it is
inert today -- verified rather than assumed: all 104 objects build
byte-identical with it on.

This does not touch the forward half, which is the larger part: 282 forward
branches that fit a byte are word-encoded, and no displacement bound explains
them, since short forward branches exist at every displacement up to 126.

Rebuilding `as68` cleanly on this host for the first time turned up the same
trap the parser had: `make` had been linking objects built elsewhere, and a
fresh build failed on `close()`, which the `mktemp` shim at `main.c:25` needs.
`<unistd.h>` cannot simply be included -- it declares a `getmode` that clashes
with as68's own -- so the one function is declared where the shim is.  The
rebuilt assembler produces byte-identical output for all 104 objects, which is
the check that matters: the stale objects were not hiding a difference.

## The sim setup screen, and what sixteen readings of one screen cost

`0x24b40` to `0x25d52` is the simulation setup screen -- the sibling of the
roster screen above it -- plus two accessors of the file selector's disk block
that sit just below.  Sixteen functions were reconstructed against it and
thirteen came out byte-identical, 3476 bytes:

	simset  994   simclik 854   simdraw 556   fixmenu 224   deltank 176
	simscrl 152   lsttitl 142   loadsim 110   setcat  104   numtnk   58
	dirpath  44   tkslmax  38   dskdrv   24

	31428 of 199568 text bytes (15.75%), 250 of 1037 functions

Six more codegen behaviours and a second assembler one came out of it.
`-@peaptr` is `pea d(An)` off a pointer *variable* rather than an address:
`0x1e288` decides the key, because in one call a frame array's address plus 2
takes the unfolded form while a pointer variable plus 9 two instructions
earlier takes the `pea`, so the rule is `SYMBOL`/`REGOFF` and must leave `ADDR`
alone.  `-@leaidx` keeps a member array's own base `lea` (`0x185e6`,
`0x18614`, `0x18648`, `0x24b74`); a plain pointer subscript still folds.
`-@bopidx` lets an indexed element be a binop's memory operand.  `-@relvh`
keeps a call-with-arithmetic right operand in a register instead of stacking
the left across the call.  `-@idxstore` grew four `fe_eqop` arms, and that one
is not cosmetic: without them stock `c168` emits a `move.w` into an address
register, which `as68` rejects outright.

### Two of our own rules were wrong

`ct_bopaddr` required `-q`.  But `-q` also enables `ct_bopright`'s
constant-left arm, which is unconditional, and that flips `8057 + i * 4` to
evaluate the shift first where the original loads the constant.  A module
needing both rules could not have them.  `-q` was incidental to the modules
`ct_bopaddr` was derived from, and dropping it from the gate costs nothing
measurable.

`-@idxreg` was still charging for one register too many.  Its first version
stopped counting the base under `dxreg`; but the index is compiled into
`DREG(reg)` itself, not a register beyond it, so it should not be counted
either.  With `HICREG` at 2 that is the difference between the indexed form
surviving at `d1` and surviving at `d2`, and the original indexes with `d2`
freely.

### as68 -g: the second assembler difference

`pass1a` decides a branch's form from the displacement it has *while still
word-sized*.  A forward branch whose final displacement would be 126 therefore
measures 128, one over the bound, and stays word for ever -- no number of `-r`
iterations lowers it, because the two bytes in question are the branch's own.
The image is unambiguous: the largest short forward displacement anywhere is
**126**, with four sites at exactly that and none above, which is precisely the
set our assembler could not produce.  Forward only; a backward branch's own
shrinkage does not move its target.

### The forward branch widths, after four hypotheses

***All four are dead, including "recency rank".** The four readings here, and the two
more in "Forward branch widths: two more hypotheses dead" below, are all quantities
measured along the branch -- distance, labels, reduction, rank. The answer is none of
them: it is whether the branch steps over a label the assembler has already pinned.
Kept in full, because six refuted hypotheses are the reason the seventh was looked for
somewhere else. Recency rank is worth a second look as a *correlate*: a branch that
crosses a case label will usually also have later forward references pending, which is
why it held inside one region and failed outside it.*

Still open, but three readings are now dead and the fourth is measured.

- **A displacement threshold** is refuted by `simmenu`: four `break`s to the
  *same label in the same switch*, word at displacements 112 and 54, short at
  42 and 38.
- **Labels crossed** looked convincing on `simmenu` -- the word ones cross 8
  and 5, the short ones 1 each -- and is refuted by the committed modules,
  where 58 short forward branches cross two or more labels, one crossing 13.
  Label count tracks distance, which is why it fit one function.
- **Accumulated reduction within a module** was proposed from `simbar` and
  `selbar`, whose splits sit between pass-1 displacements 24 and 26; its own
  author supplied the counter-evidence, five committed modules with no
  word-but-fits branch at all.
- **Recency rank** is the first that survives its own region.  Rank a forward
  branch by how many later-created forward references are still pending when
  its target is reached.  In `0x24000..0x2a800` every one of the 511 fitting
  branches at rank 0 or 1 is short, and every one of the 31 fitting-but-word
  branches has rank >= 2.  Whole-image there are 52 counterexamples, all of
  them outside that range and plausibly linear-disassembly desync on data,
  which has not been checked.  It is necessary, not sufficient: rank >= 2 is
  mixed, 340 short against 81 word.  So it cannot yet be implemented.

Four modules -- `simbar` (84), `simbutn` (218), `simmenu` (248) and `setname`
(282) -- are instruction-for-instruction identical and wait only on this.

### Naming, when sixteen readings meet

Byte-identity is blind to names, so the reconciliation rules are about
consistency: a name the binary's own strings attest beats a coined one, a
committed name beats a new reading, and otherwise the reconstruction that
produced the function names it.  Two cases were not cosmetic.

`0x38f94` and `0x38f9d` are **two adjacent symbols, not one array**.  Three
readings disagreed; `deltank` settles it, because a deletion shifts one against
the other and that only works if both are real symbols.  Written as a single
table, every `0x38f9d` site needs `arr[i+1]`, which costs an `addq` in front of
the `muls #9`.  That in turn removed a flag: `numtnk` had been reaching the
second symbol as `&tanknam[1]` with `-9`, and needs no flag at all once the
symbol is named.

The other was a mechanism, not a name.  `fixmenu` first closed with `-@extl` --
a flag, a guard suppressing the `CONVOP` strip, and a duplicate skeleton row.
`simdraw` showed the whole thing is one line: `EXLR` in `ctrelzc`, which widens
the left operand to the comparison's width and emits nothing unless that width
is long.  `-@extl` was deleted rather than left standing beside it.

## Two modules in one block: the report writer and the disk block

`0x23ef0` to `0x24b40` turned out to be two modules rather than one.  Above
`0x246be` is the printer/report writer -- 66-line pages, a line counter at
`0x36fb2` and a page number at `0x36fb0`; below it are the file selector's
disk-block methods.  Sixteen functions were reconstructed and sixteen came out
byte-identical, 2172 bytes:

	prnt    488   dirscan 244   dskadd  238   dksplit 234   prnwait 198
	ctrline 144   dskok   140   setdrv  102   dskpop   98   prhead   80
	prtline  48   rdsim    40   endpage  36   dskcurr  36   skip     32
	dsknum   14

	33600 of 199568 text bytes (16.84%), 266 of 1037 functions

The disk block is a 212-byte object with one static instance at `0x36bf8`: a
word count, a 79-byte path at offset 2, ten 13-byte entries at 81.  All ten of
its methods are byte-identical, including `dskadd` and `dskpop`, which mirror
each other exactly -- the same 117 = 9 x 13 bytes moved up or down, the count
adjusted, the path extended or trimmed to match.

### Three flags, out of five proposed

Sixteen agents working one module family in parallel proposed five codegen
flags.  Cross-testing after the merge cut that to three.

- **`-@bopcall`** was replaced by one row under the existing `-X`.  `ctbop06w`
  is exactly the shape the original emits for `90 - strlen(buf)`, but the row
  lived only in the relational table, so `-X` could not reach a subtraction.
- **`-@addptr`** proved unnecessary: its own module, `dskpop`, verifies at 98/0
  on `-@leaidx` and `-@leaadd`, which another agent had written for a function
  two doors away.
- **`-@memarr`** carries `-@leaidx`'s rule from a constant subscript to a
  variable one.  17 sites of `moveal d(fp),An` followed by `lea k(An),An` in
  the image, every one below the cluster boundary; the `addal` form our
  compiler produced has none.
- **`-@leaadd`** widens `-@leaidx`'s canon rule from an `INDR` parent to any
  parent *and* fixes the clobber that widening exposes -- the two have to move
  together, which is why lifting the restriction alone miscompiled `sndplay`.
- **`-@bopvh`** is two hard operands kept in registers.  The image contains no
  `add` or `sub` of any width against `(sp)+`; the only such instruction
  anywhere is one `cmp.w` at `0x2fee0`, which `ct_bopcall`'s own comment
  already names.  Its `RCORE`/`RREST` directives express a schedule, not new
  instructions: the call's result moves out and the spilled left operand comes
  back *before* the right operand's arithmetic runs.

`-@leaadd` also closed a module that had reported itself blocked.  `setdrv`
stopped at 88/15 on the canon restriction; the flag another agent needed for
`dskadd` took it to 102/0.  Neither agent knew of the other's module.

### A bug in a committed flag

`-@peaptr`, landed one round earlier, did not check its operand's type.  It
fired on `drive + 'A'` -- a WORD -- and emitted `pea 65(a0)`, pushing four
bytes where two belong.  That is a miscompile, not merely different bytes.
The guard is `ISPOINTER(rtp->t_type)`; every existing user still verifies at
zero.  Two rounds of "inert on all committed objects" did not catch it, because
no committed module passed the flag a non-pointer.

### Where a row lands decides whether it exists

Twice now a correct skeleton has been inert because its row sat in the wrong
table.  `-0`'s rows went into `fr_div` when `ldiv` dispatches through
`fr_ldiv`; `-@bopvh`'s went into `fc_rel` when the operand is arithmetic and
wants `fr_add`.  Both looked exactly like the flag doing nothing.  A patch
whose context matched somewhere plausible is the way this happens: `fr_add`
had already been edited, so the context matched further down.

### The masked-word trap, stated properly

`0x24f8c` looked like a verbatim third copy of the committed `wrtsim`.  It is
not: it is `rdsim`, the Fread twin, and the two differ in nothing but the call
target -- which is precisely the word the object comparison masks.  So each
matches the text at all three of `0x1e130`, `0x24f8c` and `0x2c9c8`, and only
a disassembly of the call target tells them apart.  `omega_verify.py`'s PINNED
list exists for near-duplicates that recur verbatim; `rdsim` is in it for a
sharper reason, and the comment there now says so.

### Forward branch widths: two more hypotheses dead

`prthead` (1020 bytes) is instruction-identical and joins the four modules
already waiting on this, 1852 bytes in all.

Two further readings were tested and rejected.  **Pass-1 displacement** -- the
quantity `as68` itself has in hand at decision time -- does not separate the
populations at all: over 606 fitting forward branches in `0x24000..0x2a800`, no
threshold works, and the 0-15 and 112-127 buckets are both mixed.  **Recency
rank** is the best correlate found so far and holds exactly inside that range
(all 511 fitting branches at rank 0 or 1 are short, all 31 fitting-but-word
ones are rank >= 2) but is necessary and not sufficient: rank >= 2 is 340 short
against 81 word, so it cannot decide the cases that matter.  Whole-image it has
52 counterexamples, all outside that range.

One mechanism was ruled out directly: **`as68` ignores an explicit `.w`**.  A
branch written `bra.w` is shortened anyway, because `pass1a` never consults
`explmode`.  So "the original compiler emitted the suffix" is not expressible
with the assembler as it stands -- which is worth knowing, because the other
open item, the switch default being `jmp` rather than `bra`, is also a
difference in how Origin's compiler emitted a jump.  If both have one cause it
lives in the compiler, and the assembler would need to honour an explicit size
before the compiler could say it.

*They did not have one cause, and neither needed the compiler to say a size. The
`default:` is `c068 -j`, emitting `jmp` where `OUTGOTO` emits `bra` -- the next section.
The branch widths are four rules in `as68` itself, and the one that closed most of them
is that a forward branch stepping over a pinned label keeps its word form; see the
resolution note at the end of that section. `as68` still ignores an explicit `.w`, and
it never needed to honour one.*

## The switch default, and thirteen more modules

Two rounds were run against `0x23b68..0x2a4c8`: the seven frames below the
frontier, and nine functions earlier rounds had stepped past as the frontier
moved down.  Thirteen came out byte-identical, 3300 bytes:

	slddrag 856   fillrec 734   scrinit 368   prnask  308   msgbox6 236
	bltbmsk 164   drawbox 144   drwpat  136   bltbcpy 134   bigwait  76
	msgwait  68   prnopen  52   prnclos  20

	36896 of 199568 text bytes (18.49%), 279 of 1037 functions

`fillrec` is the one that mattered: 734 bytes, called from a dozen committed
modules, with its two sixteen-word edge-mask tables matching the image's data
byte for byte.

### The switch default is a jmp -- solved

One of the two long-standing unresolved items is closed.  `parser.h`'s
`OUTGOTO` is an unconditional `bra`, and the original reaches a `default:`
with `jmp`.  The parser is what made the rule falsifiable.  In `doswitch`,
`dlabel` stays zero until the switch body has been walked, so a source
`default:` has already had its label emitted by the time the dispatch is
generated -- a **backward** reference -- while a switch without one falls back
to the break label, emitted afterwards, and is **forward**.  That predicts two
things, and the image agrees with both: all **31** absolute `jmp` in the text
are backward, and **not one** falls inside any of the 129 located
byte-identical modules -- which is what must hold if every module carrying a
real default had been failing to match.

It is c068 `-j`, inert on all 117 objects with the corpus and `verify`
unchanged, which is itself the confirmation that no committed module has a
real `default:`.  It moves every module that cited it, and each one's
remaining deficit is then exactly its reported branch-width count: `dlgkey`
480 -> 488 of 502 (7 branches), `listkey` 522 -> 528 of 532 (2), `tmlist`
1444 -> 1448 of 1450 (1).

**Forward branch widths are now the only unresolved item**, and they block
eight modules and 3806 bytes, every instruction of which is already correct.

***Resolved, and the reason no threshold ever fitted is that it was not one rule but
four.** Origin's `as68` differs from the kit's in *when* it may shorten a forward branch,
and each difference is now a flag, all four off by default:

	as68 -g   a forward branch is measured as the shortened form it will
	          become.  The kit measures it word-sized, so a branch whose
	          final displacement is 126 measures 128 and stays word for ever.
	          (Already recorded above as "the second assembler difference".)
	as68 -r   iterate the shortening pass to a fixed point.  Origin's made
	          ONE pass, so a branch that only comes into range once the
	          branches ahead of it shrink stays word.  This is the flag we
	          leave OFF for such a module -- resume (0x1f268) was the first
	          off the list this way.
	as68 -c   a forward branch spanning a label that a switch's compare
	          chain selects is not shortened.  46 compare-chain switch
	          heads in the image, 45 of them word-encoded and 41 of those
	          at displacement 127 or less, some as low as 22.
	as68 -D   the same, for a label measured by a .dc expression -- a jump
	          table -- and as68 -x for a label an absolute operand names.

`-c`, `-D` and `-x` share one predicate, `spansdc()` in `pass1a.c`: a forward branch
that steps over a pinned label keeps its word form whatever its displacement. That is
why every displacement-based hypothesis below failed, including the two that survived
their own region -- the quantity that decides is what the branch *crosses*, not how far
it goes. Two rival accounts were refuted against the corpus before these landed:
dropping `fixsyadr` would have broken 63 shortenings that are right today, and pinning
on a backward branch's target would have broken 118.

The eight modules blocked here all came off the list, `mnuqry`, `mainmnu` and `sndfx`
being the last three. One useful correction fell out of it: the sizes recorded for those
modules in earlier rounds were **our short builds**, not the targets. Under `-c` they
each reach the correct size -- 178, 312, 300, 490 and 606, read off the frame boundaries
rather than from notes.*

### Seven flags, and why sixteen parallel agents produce that many

`-@helpvh` is the third row of the long-helper family, discriminated by
whether the right operand is addressable.  It also explains an earlier
misreading: `-0` was tried on `slddrag` some rounds ago, went from 79 to 87
mismatches and was dropped as a regression.  It was not -- the row it needed
did not exist yet.

`-@ptridx` closes `drwpat`, the function four earlier attempts failed on.  The
diagnosis recorded then was wrong in a way that mattered: it said canon
rewrites the x2 scale into an `LSH` so `ISWORDMULT` can never fire.  The real
mechanism is one step earlier -- canon's `INT2L(X*Y) -> X*Y` retypes the whole
product to the *pointer* type before `power2` makes it a shift, so `ISINTIDX`
fails because the node claims to be a pointer.  And `loadexpr` was never on
the path at all: the statement is an `ASSIGN` matched in `fe_assign`.  Four
inert patches followed from believing the first account.

`-@idxlong` and `-@idxstore` are correctness, not cosmetics: without them c168
emits an addressing mode `as68` rejects outright, so the module does not build.

`-@adoptld`, `-@ldzmov` and `-@asgcc` are `fillrec`'s three.  The middle one
is a good example of how narrow these rules are: a constant zero loaded into a
*register variable* is `move #0`, but into a scratch register it stays `clr`,
because `optimize -r`'s `clr2mvi` only rewrites registers below the `movem`
low-water mark.  Two sites in the image, one of them four words from a `clr`
the flag correctly leaves alone.

Against that, `bltbmsk`, `bltbcpy` and `prnask` each had a new flag
half-written and abandoned once an existing one was found to cover the shape --
`-P` in the first two cases, nothing at all in the third.

### Two findings that are not compiler gaps

`tmlist`'s third parameter is a **union**, not two `WORD`s: one case moves a
long from offset 14 while three others read a word there.  No cast spelling
can produce it, because `c068`'s `tree.c` discards the cast and returns the
symbol with its own type -- four spellings were tried and all emit the same
thing.  A by-value `union { WORD a_w[2]; WORD *a_p; }` gives all three forms
with no toolchain change.

`(BYTE)` on a call is where the `ext.w` after a `jsr` comes from:
`return (bytefunc())` emits no widening, `return ((BYTE) intfunc())` does.
Attested in the committed corpus at `parse.c:141`, the only such site in
`build/*.s`.

### A third pin, and the cheapest version of the trap

`prnclos` is twenty bytes -- `link`, two `jsr`, `unlk`, `rts` -- and both call
targets are relocated words the comparison masks.  It therefore matches *any*
function of that shape, and `0x15d1a` is one, calling `0x15d2e`/`0x2ae5c`
where `prnclos` calls `0x23ef0`/`0x2fcc0`.  The first two pins existed because
a small function recurs verbatim; `rdsim` needed one because it differs from
its twin only in the masked word; `prnclos` needs one because it is too small
to carry any distinguishing unmasked content at all.

`namecheck.py` also earned its keep: `scrinit` declared `nplanes` and
`linewds` as `WORD` where seven other modules use `UWORD`.  It only assigns
constants to them, so the fix was expected to be free -- and was, but it was
verified rather than assumed.

### An original bug, reproduced

`bigwait` at `0x23c98` pushes six string pointers and calls `msgbox` at
`0x23abc`, the **four**-line box, not `msgbox6` at `0x23bac`.  Its fifth and
sixth arguments are pushed and discarded.  It survived because both six-line
routines are dead: neither address appears anywhere in text or data, while
`msgwait` has 13 references and `msgbox` 7.  Reproducing it is what the byte
match requires.

## The glyph plotter and the scroller: four more rows

`drwchar` (0x29172, 1106 bytes) and `scrlrec` (0x29a5a, 772) close the round.

	38774 of 199568 text bytes (19.43%), 281 of 1037 functions

`drwchar` is the glyph plotter -- the only caller of `plnmask` and the only
consumer of `fontdat`, both already committed, so three modules now interlock.
It draws one sixteen-row glyph in whichever of the three ST screen modes is
up, and `doprnt`'s character sink adds its return to the column.

Four rows, three of them new:

- **`-@xorop`** -- `eor` is the one arithmetic operator whose right operand
  must be a data register, and `fr_xor` had no row saying so, so a word
  operand fell past every folding row into the next compiler temporary.  All
  **16** `eor.w Dn,Dm` in the image source d3 eleven times, d5 twice, d7 twice
  and d0 once, and **never d1 or d2** -- precisely the temporaries the stock
  path would have used.  All below the cluster boundary.
- **`-@callspl`** -- `reg = A op B` is not split into `reg = A; reg op= B`
  when the leftmost leaf of the right side is a call, because a call leaves
  its result in d0 whatever the destination was.
- **`-@asgnar`** -- a data register stored into a *narrower* destination is
  loaded at its own width first: `move.w d6,d0 / move.b d0,(a3)`.  This one is
  positively attested by one function only, which is worth recording; but the
  negative evidence is image-wide and clean, with **zero** `move.b Dn,(An)`
  for n > 2 anywhere against three sites of the form the flag produces.
- `-@asgcc`, which `fillrec` had already introduced, covers
  `if (hid = scrshow)` exactly.

`scrlrec` needed **`-@bconst`**: a constant assigned to a `char` is typed from
the destination, giving `move.b #0,d0` and two byte stores with no `ext.w`,
where the kit loads the int constant and stores its low byte twice.  19 sites
in the image against zero of the word form.

Its frame is also the clearest case yet of a local proved by arithmetic rather
than by use: `link a6,#-20` over sixteen bytes of live locals leaves a two-byte
hole after `src` and a one-byte hole before `lpart`, neither ever referenced.
Only their sizes and their places in the declaration order are evidence, and
the module says so.

### A brief of mine that cost an agent work

`as68 -g` -- the shortened-measurement rule -- was solved earlier in the
session and then left out of this round's brief `ASFLAGS`.  `scrlrec`'s
forward `bra` at 0x29c2c is in byte range only once shortened, so its agent
diagnosed the whole thing from scratch.  It correctly identified it as the
*solved* half rather than the open one and did not report it as a blocker, but
the work was avoidable.  Both `-m` and `-g` belong in the template.

## How it finished

*This section was added afterwards. The file stops above at 19.43%; the work carried on
through the remaining 160000 bytes in the same rhythm -- roughly sixteen modules a
round -- and finished. What follows is the state of the tree, not a narrative: the
rounds are in `git log` and each module's own header comment in `recon/omega/` carries
its address, its flags and the evidence for its source shape.*

	make -C recon omega-prg    OMEGA.PRG IS BYTE-IDENTICAL
	                           header 28, text 199568, data 22776, reloc 11279
	                           0 differing in every region
	                           linked 233651, original 233651
	make -C recon omega        199568 of 199568 text bytes (100.00%)
	                           1037 of 1037 functions
	make -C recon names        no name hazards; undefined symbols 0
	make -C recon verify       COMMAND.PRG 10/10 functions byte-identical
	make -C recon corpus       112 library objects, 62 byte-identical
	make -C recon compare      only the documented divergences (none)

`make -C recon all` runs `verify` and `omega-prg`; a compiler or assembler change
invalidates every object, so a before/after comparison cannot silently compare a build
to itself.

**What the source looks like.** 417 `.c` files and 445 headers in `recon/omega/`, plus
`crunts1.s` and `cmd2.c` from `recon/command/`, shared with `COMMAND.PRG` -- 428 objects
in the link. Nine modules are hand-written assembly, because nothing compiled produces
them:

	ldiv.s lrem.s           Alcyon's own long helpers, from the kit's sources
	switch.s sldiv.s        Origin's: the searched-switch dispatcher c068 -B
	lmul.s ulmul.s          calls, and the three -z long helpers
	gfxasm.s                the graphics module at 0x2a892 -- 73 roxl/roxr,
	                        which c168 cannot emit at all, and a multiply by
	                        repeated subtraction
	sndplay2.s              the YM2149 playback loop at 0x2e4a6, which drives
	                        the chip with movep and runs interrupts masked
	copyprot.s              the copy protection at 0x2deca, 1428 bytes,
	                        carried verbatim rather than reconstructed

`commons.c` is bss only -- OMEGA's commons, `0x38eb2..0x3aff0`, laid out explicitly
under `c068 -G` and linked last.

**What the flags look like.** 46 single-letter and 151 named `-@name` `c168` flags,
eleven `c068` ones, `optimize -r` and `-x`, and `as68 -j -q -k -m -g -r -c -x -D`, all set
per module in the `Makefile` next to the evidence for them. Every one is off by default,
which is what lets `corpus` and `compare` keep scoring the kit's own revision: they are
the guard against collateral damage, not a measure of progress, and 62/112 has not moved
since this file was started.

**Three things the method needed that the plan above did not anticipate.** The
single-letter flag space filled up, so `c168` grew `-@name`. Byte comparison masks every
relocated word, so a function whose only distinguishing content *is* a call target can
match in several places at once -- `omega_verify.py` carries a small `PINNED` list for
those, each with the reason it is there (`rdsim` differs from its `Fwrite` twin in
nothing but the masked word; `prnclos` is twenty bytes of `link`, two `jsr`, `unlk`,
`rts` and has no distinguishing unmasked content at all). And byte-identity is blind to
names, so sixteen reconstructions of one screen coin sixteen sets of them:
`tools/namecheck.py`, run by `make names`, is what catches the resulting truncation
clashes, one address under two names and one name over two addresses.

**What is not reproduced.** Nothing in `OMEGA.PRG`. It carries no symbol table, so the
one divergence `COMMAND.PRG` could never close never applied here.

*Since this file stopped being updated the sources were also made readable: hundreds of
magic numbers became named constants in headers, a change measured the same way as every
other -- against a byte-identical rebuild. `OMEGA.PRG` has stayed byte-identical
throughout, which is what makes that safe.*
