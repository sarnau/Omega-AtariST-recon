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
  inside eight characters including the leading underscore.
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

## The doprint module: written, four bytes short

`omega/doprint.c` holds all four functions of the module at `0x3011c` --
`fmtchr`, `doprnt`, `putnum` and `putlnum` -- and **1664 of its 1668 bytes come
out right**. It is not in `OMEGA_OBJS`, because the harness only counts an exact
match, and two things remain.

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

### What is left

	putlnum's remainder folds to divs.w where the original calls the long helper
	one bra short, around instruction 390 of 511

The first is still open, and four explanations for it have now been tried and
disproved by direct test:

- **not `unsigned` handling** -- that is correct, and the corpus confirms it
  (below);
- **not `smatch.c`'s `op == ASSIGN` conversion strip** -- gating it changes
  nothing, and disabling the strip outright still gives `divs.w`;
- **not `canon.c`'s LONG2I narrowing** of a long divide assigned to an int --
  that guard needs `LDIV`/`LMOD` at that point and never fires here;
- **not the source** -- explicit `(WORD)`, `(UWORD)` and `(ULONG)` casts,
  `v - v / b * b`, `(0L + b)` and `(b * 1L)` all fold identically.

What it comes down to is the skeleton table. `canon` turns the `MOD` into
`LMOD`, and `skelmatch` maps an unsigned type to its base type before comparing
-- `if ((unsignf = UNSIGN(type)) != 0) type = BASETYPE(type);` -- so a `UWORD`
divisor satisfies `T_ANY`, and `fr_div`'s row
`{ SU_ANY | T_LONG, SU_EASY | T_ANY, ctdiv07 }` matches and emits the word
divide. Matching the original means changing that table, which is a larger step
than a flag and wants the corpus run either side of it. That is where the next
attempt should start.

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

## What reconstructing the rest would take## The gemdos module: thirteen functions, 610 bytes, exact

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
  inside eight characters including the leading underscore.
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

## The doprint module: started, one of four functions

`omega/doprint.c` covers `0x3011c` to `0x30156` so far -- `fmtchr`, 58 bytes,
exact. The module runs to `0x307a2` and holds four functions; the other three
are not done.

`fmtchr` is worth recording for one pattern. The original saves and restores the
condition codes across a pointer increment:

	cmpb %fp@(13),%d0
	movew %sr,%d0
	addql #1,%fp@(8)
	movew %d0,%ccr

That is a comparison made before a postfix increment is applied, and it falls
out of `if (*s++ == ch)` without any special handling.

### What the formatter needs

`doprnt` at `0x30156` is 1312 bytes, the largest function attempted so far, and
Ghidra cannot recover its jump table. Its anatomy, read off the disassembly:

- a frame of `-38`, and five parameters: format, an argument pointer, an
  `addchar` routine, a parse table, and the variadic arguments themselves;
- `%*` and a digit run parsed into a width, with `%0` setting a zero-pad flag;
- an optional caller-supplied **parse table**: `fmtchr` finds the format letter
  in it, and a matching entry dispatches through a function pointer read out of
  the argument list with `moveal %fp@(14,%a0:l),%a0` -- indexed varargs;
- otherwise a **thirty-case switch** through Alcyon's `outswitch` table at
  `0x36398`, dispatched by the `DSW` idiom, `cmp.l (R8)+,R0 / dbeq / jmp`.

The cases are, in the sorted order c168 emits them:

	# & ( ) * + - / : ; < > [ \ ] ^ b c d g l o r s u x z | ~ and 0

So this is not the standard printf: Origin extended it heavily, and the thirty
cases have to be recovered one at a time from the jump table before the function
can be written. The two remaining helpers, a recursive radix printer at
`0x30676` and `0x30700`, are straightforward by comparison but cannot be added
until `doprnt` sits between them and `fmtchr`.

	2822 of 199568 text bytes (1.41%), 49 of 1037 functions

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
