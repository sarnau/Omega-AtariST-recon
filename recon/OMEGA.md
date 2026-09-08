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

## Two flags are contradicted, and it is not yet clear why

The last 7% of the text -- file offset `0x2d000` and up -- behaves differently:

	arithmetic straight to (sp)   27 sites, 27 of them in that region
	clr.x Dn                      50 sites, 41 of them in that region

Both are things `c168 -r` and `optimize -r` suppress outright. Seventeen frames
there also reserve the argument slot *and* have locals, which the slot rule
derived from `COMMAND.PRG` says cannot happen.

The obvious explanation is that the region is the linked library, compiled by
the kit's compiler. That is **not** confirmed: `tools/libmatch.py` matches the
shipped `LIBF`/`GEMLIB` members against the program, masking each member's own
relocated words, and finds exactly one -- `GEMLIB(ldiv.o)`, 158 bytes at
`0x30996`. So OMEGA links its own build of the library, not the kit's binaries.

Until that is resolved, `c168 -r` and `optimize -r` should be treated as the two
least-supported of the nine flags. Both were derived from a single site in
`COMMAND.PRG`, which is exactly the pattern that the corpus caught before.

## What is already reconstructed

The startup is. `command/crunts1.s` builds a 116-byte module, and the first 116
bytes of `OMEGA.PRG` differ from `COMMAND.PRG`'s only in 18 words, every one of
which begins a longword listed in OMEGA's relocation table. The code is
byte-for-byte identical; only the addresses relocate differently.

That is 116 of 199568 bytes, and it is the only part that comes for free.

## What reconstructing the rest would take

`COMMAND.PRG` is 532 bytes and ten functions, and reaching byte-identical text
took the whole of this work: nine compiler flags, a 112-object regression
corpus, a frame oracle, and a per-function source reconstruction. `OMEGA.PRG` is
375 times larger with a hundred times the functions and no names.

The pieces that carry over are the toolchain -- which now reproduces the kit's
objects exactly -- and the flags. What does not carry over is the method: at ten
functions a human-readable source can be recovered by hand from the
disassembly, and at a thousand it cannot. Progress would need

- a harness that extracts OMEGA's functions by frame and reports reconstructed
  bytes, the equivalent of `verify.py`;
- module boundaries recovered from `jsr` against `bsr`, as was done for
  `COMMAND.PRG`, to fix link order;
- the two disputed flags settled against the tail region;
- and then the actual per-function work, which is the bulk of it.

None of that is blocked. It is simply a project of a different size, and this
file is the starting point for it rather than a report of it.
