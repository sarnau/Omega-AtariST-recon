*
* GFXASM.S - the hand-written graphics module at $2a892.
*
* One assembly module, not compiler output.  Three independent tells, each
* enough on its own:
*
*   roxl/roxr.  c168 has no rotate-with-extend in its code generator at all --
*   the string does not occur in the c068, c168 or optimize binaries; only
*   as68 contains it, in its mnemonic table.  This module has 73 of them.
*
*   Register use.  Alcyon allocates register variables downward, data from d7
*   and address from a5, and keeps d0-d2 as scratch (HICREG is 2).  Here d1,
*   d2, a0 and a1 hold values live across whole loops, and the movem sets are
*   blanket saves of everything callee-saved -- a4 and a5 among them in
*   pixdbl4, which never touches either.
*
*   Multiply by repeated subtraction.  blt_mask and blt_copy both compute the
*   end-of-row skip with "sub.l d3,d4 / dbf", a multiply no codegen path emits.
*
* The C calling convention is kept throughout except in dblbits and dblline,
* so C callers reach these directly.
*
*   $2a892  blthit(...)                       - stub, returns nothing
*   $2a89a  bltcopy(...)                      - stub
*   $2a8a2  bltmask(...)                      - stub
*   $2a8aa  dblbits(byte)                     - double 8 bits to 16
*   $2a8be  dblline(src, dst, n)              - the unrolled array form
*   $2a906  pixdbl4(count, src, stride, tab, dst) - four-plane pixel doubler
*   $2aa34  blt_mask(image, mask, high, wide, skip) - masked screen blit
*   $2aa9e  blt_copy(image, high, wide, skip)      - plain screen blit
*
* Generated from the shipped bytes by tools/rdis.py and then named; there is
* no C to reconstruct.  Assembled with ASFLAGS := -n, as68's no-branch-
* optimisation switch, the same rule crunts1.o and initar.o already use.
*
giselect	equ	$ffff8800	* YM2149 register select, $ff8800 sign-extended
*				  so it fits an abs.short; giselect+2 writes

	.globl	_blthit
	.globl	_bltcopy
	.globl	_bltmask
	.globl	_dblbits
	.globl	_dblline
	.globl	_pixdbl4
	.globl	_blt_mask
	.globl	_blt_copy
	.globl	_boxfill
	.globl	_sndwreg
	.globl	_dissolv
	.globl	_unhuff
	.globl	_unrle
	.globl	_toplane
	.globl	_nplanes
	.globl	_drwaddr
	.globl	_linewds
	.text
*
* The three blit primitives -- $2a892, $2a89a, $2a8a2.
*
* All three are empty in the shipped binary: link A6,#0 / unlk / rts, and no
* body at all.  The clipped bitmap draw at $1727c still dispatches on its mode
* byte into them -- mode 0 to bltcopy, mode 2 to bltmask with a second plane
* pointer, anything else to a per-plane loop that ORs blthit's byte result
* into a hit flag -- so the call sites push full argument lists that nothing
* reads.  Whatever these did was cut before the game shipped.
*
_blthit:
	link	A6,#0
	unlk	A6
	rts
_bltcopy:
	link	A6,#0
	unlk	A6
	rts
_bltmask:
	link	A6,#0
	unlk	A6
	rts
*
* dblbits(WORD b) -- $2a8aa
*
* Doubles every bit of the low byte of b into a word: eight pixels of a
* monochrome row stretched to sixteen.  asr.b pushes the next source bit
* (least significant first) into X, roxr.w pulls it into bit 15 of d0, and
* asr.w then shifts the word right once more, so each source bit lands as a
* pair at the top and the whole word walks down two places per round.  After
* eight rounds the word is full and in the right order.
*
* Four callers, all of them wide-screen sprite expansion: $29266, $292a2,
* $294d6 and $2954a, each pushing one byte through move.b (a4)+,d0 / ext.w.
* Result in d0.  No frame -- the argument is read straight off (sp).
*
_dblbits:
	move.w	4(sp),d1
	moveq	#0,d0
	moveq	#7,d2
L2a8b2:
	asr.b	#1,d1
	roxr.w	#1,d0
	asr.w	#1,d0
	dbf	d2,L2a8b2
	rts
*
* dblline(BYTE *src, WORD *dst, WORD n) -- $2a8be
*
* dblbits over an array, with the eight steps unrolled and no reload of d0
* between words.  Nothing calls it: no jsr and no pointer anywhere in the file
* holds $2a8be, so it is dead code the linker carried along.
*
_dblline:
	move.l	4(sp),a0
	move.l	8(sp),a1
	move.w	12(sp),d2
	subq.w	#1,d2
L2a8cc:
	move.b	(a0)+,d1
	asr.b	#1,d1
	roxr.w	#1,d0
	asr.w	#1,d0
	asr.b	#1,d1
	roxr.w	#1,d0
	asr.w	#1,d0
	asr.b	#1,d1
	roxr.w	#1,d0
	asr.w	#1,d0
	asr.b	#1,d1
	roxr.w	#1,d0
	asr.w	#1,d0
	asr.b	#1,d1
	roxr.w	#1,d0
	asr.w	#1,d0
	asr.b	#1,d1
	roxr.w	#1,d0
	asr.w	#1,d0
	asr.b	#1,d1
	roxr.w	#1,d0
	asr.w	#1,d0
	asr.b	#1,d1
	roxr.w	#1,d0
	asr.w	#1,d0
	move.w	d0,(a1)+
	dbf	d2,L2a8cc
	rts
*
* pixdbl4(count, src, stride, tab, dst) -- $2a906
*
* The colour counterpart of dblbits: eight source pixels become sixteen
* output pixels of one plane.  Each pass reads one byte from each of the four
* planes -- src, src+stride, src+2*stride, src+3*stride, so the planes are
* separate buffers stride bytes apart -- and peels them a bit at a time, least
* significant first, into a four-bit colour index.  tab[index] is a word
* saying what that colour looks like in the plane being built; the mask picks
* out the bit pair belonging to this pixel, so a table of 0 and -1 doubles the
* pixel and any other table halftones it.  The eight masks $3, $c, $30, $c0,
* $300, $c00, $3000, $c000 walk the output word from the bottom up, matching
* the source byte's bit 0 being its rightmost pixel.
*
* count is decremented in place in the caller's frame, so it is passed by
* value and destroyed.  Nothing calls this either -- no jsr and no pointer in
* the file holds $2a906.
*
_pixdbl4:
	link	A6,#0
	movem.l	D3-D7/A2-A5,-(SP)
	moveq	#0,D1
	move.w	$e(A6),D1
	movea.l	$a(A6),A0
	movea.l	$10(A6),A1
	movea.l	$14(A6),A2
L2a920:
	movea.l	A0,A3
	move.b	(A3),D2
	adda.l	D1,A3
	move.b	(A3),D3
	adda.l	D1,A3
	move.b	(A3),D4
	adda.l	D1,A3
	move.b	(A3),D5
	addq.l	#1,A0
	moveq	#0,D6
	asr.b	#1,D5
	roxl.b	#1,D6
	asr.b	#1,D4
	roxl.b	#1,D6
	asr.b	#1,D3
	roxl.b	#1,D6
	asr.b	#1,D2
	roxl.b	#1,D6
	asl.w	#1,D6
	move.w	0(A1,D6.W),D7
	and.w	#$3,D7
	move.w	D7,D0
	moveq	#0,D6
	asr.b	#1,D5
	roxl.b	#1,D6
	asr.b	#1,D4
	roxl.b	#1,D6
	asr.b	#1,D3
	roxl.b	#1,D6
	asr.b	#1,D2
	roxl.b	#1,D6
	asl.w	#1,D6
	move.w	0(A1,D6.W),D7
	and.w	#$c,D7
	or.w	D7,D0
	moveq	#0,D6
	asr.b	#1,D5
	roxl.b	#1,D6
	asr.b	#1,D4
	roxl.b	#1,D6
	asr.b	#1,D3
	roxl.b	#1,D6
	asr.b	#1,D2
	roxl.b	#1,D6
	asl.w	#1,D6
	move.w	0(A1,D6.W),D7
	and.w	#$30,D7
	or.w	D7,D0
	moveq	#0,D6
	asr.b	#1,D5
	roxl.b	#1,D6
	asr.b	#1,D4
	roxl.b	#1,D6
	asr.b	#1,D3
	roxl.b	#1,D6
	asr.b	#1,D2
	roxl.b	#1,D6
	asl.w	#1,D6
	move.w	0(A1,D6.W),D7
	and.w	#$c0,D7
	or.w	D7,D0
	moveq	#0,D6
	asr.b	#1,D5
	roxl.b	#1,D6
	asr.b	#1,D4
	roxl.b	#1,D6
	asr.b	#1,D3
	roxl.b	#1,D6
	asr.b	#1,D2
	roxl.b	#1,D6
	asl.w	#1,D6
	move.w	0(A1,D6.W),D7
	and.w	#$300,D7
	or.w	D7,D0
	moveq	#0,D6
	asr.b	#1,D5
	roxl.b	#1,D6
	asr.b	#1,D4
	roxl.b	#1,D6
	asr.b	#1,D3
	roxl.b	#1,D6
	asr.b	#1,D2
	roxl.b	#1,D6
	asl.w	#1,D6
	move.w	0(A1,D6.W),D7
	and.w	#$c00,D7
	or.w	D7,D0
	moveq	#0,D6
	asr.b	#1,D5
	roxl.b	#1,D6
	asr.b	#1,D4
	roxl.b	#1,D6
	asr.b	#1,D3
	roxl.b	#1,D6
	asr.b	#1,D2
	roxl.b	#1,D6
	asl.w	#1,D6
	move.w	0(A1,D6.W),D7
	and.w	#$3000,D7
	or.w	D7,D0
	moveq	#0,D6
	asr.b	#1,D5
	roxl.b	#1,D6
	asr.b	#1,D4
	roxl.b	#1,D6
	asr.b	#1,D3
	roxl.b	#1,D6
	asr.b	#1,D2
	roxl.b	#1,D6
	asl.w	#1,D6
	move.w	0(A1,D6.W),D7
	and.w	#$c000,D7
	or.w	D7,D0
	move.w	D0,(A2)+
	subq.w	#1,$8(A6)
	bne.w	L2a920
	movem.l	(SP)+,D3-D7/A2-A5
	unlk	A6
	rts
*
* blt_mask(image, mask, high, wide, skip) -- $2aa34
* blt_copy(image, high, wide, skip)       -- $2aa9e
*
* Two screen blitters over the address drwaddr() returns.  Per word
* blt_mask does *dest = (*dest & *mask++) | *image++ and blt_copy the plain
* *dest = *image++.  wide is the row width in bytes, halved to a word count;
* skip is added to the source pointers after each row.  The destination steps
* nplanes*2 bytes per word -- the ST interleaves its bitplanes, so the same
* plane repeats every four words in low resolution -- and the end-of-row
* correction linewds*2 - (wide/2)*nplanes*2 is built by repeated subtraction
* in a dbf loop, since Alcyon has no 32-bit multiply short of calling lmul.
*
_blt_mask:
	link    A6,#0
	movem.l D3-D6/A2,-(SP)
	jsr     _drwaddr
	movea.l D0,A0
	movea.l $8(A6),A1
	movea.l $c(A6),A2
	move.w  $10(A6),D0
	subq.w  #$1,D0
	move.w  $12(A6),D1
	asr.w   #$1,D1
	subq.w  #$1,D1
	moveq   #0,D2
	move.w  $14(A6),D2
	moveq   #0,D3
	move.w  _nplanes,D3
	asl.l   #$1,D3
	moveq   #0,D4
	move.w  _linewds,D4
	asl.l   #$1,D4
	move.w  D1,D6
L2aa76:
	sub.l   D3,D4
	dbf     D6,L2aa76
L2aa7c:
	move.w  D1,D6
L2aa7e:
	move.w  (A2)+,D5
	and.w   (A0),D5
	or.w    (A1)+,D5
	move.w  D5,(A0)
	adda.l  D3,A0
	dbf     D6,L2aa7e
	adda.l  D2,A1
	adda.l  D2,A2
	adda.l  D4,A0
	dbf     D0,L2aa7c
	movem.l (SP)+,D3-D6/A2
	unlk    A6
	rts
_blt_copy:
	link    A6,#0
	movem.l D3-D5,-(SP)
	jsr     _drwaddr
	movea.l D0,A0
	movea.l $8(A6),A1
	move.w  $c(A6),D0
	subq.w  #$1,D0
	move.w  $e(A6),D1
	asr.w   #$1,D1
	subq.w  #$1,D1
	moveq   #0,D2
	move.w  $10(A6),D2
	moveq   #0,D3
	move.w  _nplanes,D3
	asl.l   #$1,D3
	moveq   #0,D4
	move.w  _linewds,D4
	asl.l   #$1,D4
	move.w  D1,D5
L2aadc:
	sub.l   D3,D4
	dbf     D5,L2aadc
L2aae2:
	move.w  D1,D5
L2aae4:
	move.w  (A1)+,(A0)
	adda.l  D3,A0
	dbf     D5,L2aae4
	adda.l  D2,A1
	adda.l  D4,A0
	dbf     D0,L2aae2
	movem.l (SP)+,D3-D5
	unlk    A6
	rts
*
* boxfill(colour, mask, rows, nbytes) -- $2aafc
*
* One bitplane of a rectangle starting at the current drawing address:
* *p = (*p & mask) ^ colour, stepping as the blitters above do.  The three
* callers at $29806, $2984c and $298d2 loop over the planes with the plane's
* colour bit spread to a full word -- (rgb >> plane) & 1 ? -1 : 0 -- passing
* either (bit & m) with mask = ~m, which drops the covered pixels in and
* leaves the rest, or bit itself with mask = -1, which exclusive-ors it in.
*
* sndwreg(reg, val) -- $2ab5c
*
* The supervisor half of the YM2149 register write at $2ade4: masks to IPL 7,
* selects the register through giselect ($ff8800) and writes the value
* through $ff8802.  Its arguments sit at 7(SP) and 9(SP) because the pushed SR has
* already moved SP by two.  $2ade4 calls it directly when already supervisor
* and goes through Giaccess (XBIOS 28) otherwise.  The lea needs its explicit
* .w: as68 defaults an address that large to abs.long and the tail shifts.
*
_boxfill:
	link    A6,#0
	movem.l D3-D7,-(SP)
	jsr     _drwaddr
	movea.l D0,A0
	move.w  $8(A6),D0
	move.w  $a(A6),D1
	move.w  $c(A6),D2
	subq.w  #$1,D2
	move.w  $e(A6),D3
	asr.w   #$1,D3
	subq.w  #$1,D3
	moveq   #0,D4
	move.w  _nplanes,D4
	asl.l   #$1,D4
	moveq   #0,D5
	move.w  _linewds,D5
	asl.l   #$1,D5
	move.w  D3,D6
L2ab38:
	sub.l   D4,D5
	dbf     D6,L2ab38
L2ab3e:
	move.w  D3,D6
L2ab40:
	move.w  (A0),D7
	and.w   D1,D7
	eor.w   D0,D7
	move.w  D7,(A0)
	adda.l  D4,A0
	dbf     D6,L2ab40
	adda.l  D5,A0
	dbf     D2,L2ab3e
	movem.l (SP)+,D3-D7
	unlk    A6
	rts

_sndwreg:
	move.w  SR,-(SP)
	ori.w   #$700,SR
	lea     giselect.w,A0
	move.b  $7(SP),(A0)
	move.b  $9(SP),$2(A0)
	move.w  (SP)+,SR
	rts
*
* dissolv(BYTE *src, BYTE *dst) -- 0x2ab74
*
* Copies a 320x200 four-plane screen a pixel at a time, in the pseudo-random
* order x = (x + 1) * 321 mod 65536, so the destination fills in as a fizzle
* fade rather than a wipe.  Called from 0x29e84 with the two screen globals
* at 0x3afd4 and 0x39270, in whichever order the flag byte at 0x36fbc says.
*
* That recurrence is a full-period affine map: starting from 0 it walks all
* 65536 values before returning to 0, which is the loop's exit test, so every
* pixel 0..63999 is touched exactly once.  The out-of-range values are thrown
* away by "cmp.w #$fa00 / bhi" -- note bhi, not bhs, so the single value
* x = 64000 is *not* rejected and the routine reads and writes seven bytes
* past the end of both 32000-byte screens.  That is the original's behaviour
* and is reproduced here.
*
* Pixel x becomes byte (x >> 4) * 8 + (x & 8 ? 1 : 0) and bit x & 7, which is
* the ST word layout with the bit order inside the byte mirrored -- 7 - (x & 7)
* would be the visually correct bit.  It does not matter: mirroring the bits
* inside a byte is still a bijection, so the dissolve covers every pixel of
* every plane exactly once, just not in the order the index suggests.
*
* Takes a3 = src, a4 = dst; d0 is the pixel index, d1 the bit number, a0 the
* byte offset.  Returns nothing.
*
_dissolv:
	link    A6,#0
	movem.l A3-A4,-(SP)
	movea.l $8(A6),A3
	movea.l $c(A6),A4
	moveq   #0,D0
L2ab86:
	move.w  D0,D1
	lsr.w   #$4,D1
	lsl.w   #$3,D1
	movea.w D1,A0
	move.w  D0,D1
	btst    #$3,D1
	beq.w   L2ab9a
	addq.l  #$1,A0
L2ab9a:
	and.w   #$7,D1
	btst    D1,0(A3,A0.W)
	beq.w   L2abae
	bset    D1,0(A4,A0.W)
	bra.w   L2abb2
L2abae:
	bclr    D1,0(A4,A0.W)
L2abb2:
	btst    D1,$2(A3,A0.W)
	beq.w   L2abc2
	bset    D1,$2(A4,A0.W)
	bra.w   L2abc6
L2abc2:
	bclr    D1,$2(A4,A0.W)
L2abc6:
	btst    D1,$4(A3,A0.W)
	beq.w   L2abd6
	bset    D1,$4(A4,A0.W)
	bra.w   L2abda
L2abd6:
	bclr    D1,$4(A4,A0.W)
L2abda:
	btst    D1,$6(A3,A0.W)
	beq.w   L2abea
	bset    D1,$6(A4,A0.W)
	bra.w   L2abee
L2abea:
	bclr    D1,$6(A4,A0.W)
L2abee:
	addq.w  #$1,D0
	mulu.w  #$141,D0
	tst.w   D0
	beq.w   L2ac02
	cmp.w   #$fa00,D0
	bhi.s   L2abee
	bra.s   L2ab86
L2ac02:
	movem.l (SP)+,A3-A4
	unlk    A6
	rts     

*
* unhuff(BYTE *src, BYTE *dst, WORD count, BYTE *table) -- 0x2ac0a
*
* Decodes a variable-length bitstream into count bytes, driven by a table of
* 256-byte pages.  The top eight bits of the window index page n for the byte
* to emit and page n+1 for the code's length; a length byte with bit 7 set is
* an escape, meaning the eight bits were only a prefix -- the emitted byte is
* taken back, the count is undone, the table page advances by two, and the low
* nibble of the escape byte gives how many bits the prefix really consumed.
* Because the next lookup index is loaded with "move.b d0,d4", d4's high byte
* carries that page across the iteration.
*
* Called once, from 0x161f2, with the resource pointer at 0x32b06 as the
* destination and the table at 0x36ee4.  Returns in d0 the source pointer just
* past the last byte consumed.
*
* Registers: a0 = src, a1 = dst, d1 = count-1 (the dbf counter), a2 = table,
* d2 = the 16-bit bit window, d3 = bits still valid in it, d4 = page + index.
*
* Note the compare at the refill test: the shipped bytes are b403, cmp.b d3,d2
* -- the window's low byte against the bit count.  The two arms of the branch
* only make sense as cmp.b d3,d0, the code length against the bits available,
* so this looks like a slip of the pen in the original.  It is what shipped.
*
_unhuff:
	link    A6,#0
	movem.l D2-D4/A2,-(SP)
	movea.l $8(A6),A0
	movea.l $c(A6),A1
	move.w  $10(A6),D1
	movea.l $12(A6),A2
	move.w  (A0)+,D2
	moveq   #$8,D3
	moveq   #0,D4
	subq.w  #$1,D1
L2ac2a:
	move.w  D2,D0
	lsr.w   #$8,D0
	move.b  D0,D4
	move.b  0(A2,D4.W),D0
	move.b  D0,(A1)+
	add.w   #$100,D4
	move.b  0(A2,D4.W),D0
	bpl.w   L2ac52
	subq.l  #$1,A1
	add.w   #$100,D4
	addq.w  #$1,D1
	and.w   #$f,D0
	bra.w   L2ac54
L2ac52:
	moveq   #0,D4
L2ac54:
	cmp.b   D3,D2
	blt.w   L2ac68
	lsl.w   D3,D2
	move.b  (A0)+,D2
	sub.w   D3,D0
	dbf     D1,L2ac2a
	bra.w   L2ac70
L2ac68:
	lsl.w   D0,D2
	sub.w   D0,D3
	dbf     D1,L2ac2a
L2ac70:
	move.l  A0,D0
	subq.l  #$1,D0
	cmp.w   #$8,D3
	bne.w   L2ac7e
	subq.l  #$1,D0
L2ac7e:
	movem.l (SP)+,D2-D4/A2
	unlk    A6
	rts     

*
* unrle(BYTE *src, BYTE *dst, WORD count) -- 0x2ac86
*
* PackBits-style run decoding.  Each control byte is followed either by one
* byte to repeat (control negative, repeat -control + 1 times) or by
* control + 1 literal bytes.  Stops once count bytes of control-plus-payload
* have been consumed.  Returns in d0 the source pointer just past the block,
* which both callers store back so the next block picks up where this left off.
*
* Called from 0x16a68 and 0x16ac8, decoding one 160-byte row at a time into a
* stack buffer that toplane below then converts.
*
* Registers: a0 = src, a1 = dst, d0 = bytes left, d1 = the control byte,
* d2 = the byte being repeated, d3 = the dbf counter.
*
_unrle:
	link    A6,#0
	movem.l D2-D3,-(SP)
	movea.l $8(A6),A0
	movea.l $c(A6),A1
	move.w  $10(A6),D0
	moveq   #0,D1
L2ac9c:
	move.b  (A0)+,D1
	bpl.w   L2acb2
	neg.b   D1
	move.w  D1,D3
	move.b  (A0)+,D2
L2aca8:
	move.b  D2,(A1)+
	dbf     D3,L2aca8
	bra.w   L2acba
L2acb2:
	move.w  D1,D3
L2acb4:
	move.b  (A0)+,(A1)+
	dbf     D3,L2acb4
L2acba:
	sub.w   D1,D0
	subq.w  #$1,D0
	bgt.s   L2ac9c
	move.l  A0,D0
	movem.l (SP)+,D2-D3
	unlk    A6
	rts     

*
* toplane(BYTE *src, BYTE *dst, WORD stride, WORD count) -- 0x2acca
*
* Converts a 4-bit chunky image -- two pixels per byte, the high nibble the
* left one -- into four ST bitplanes.  dst is plane 0; planes 1, 2 and 3
* follow it stride bytes apart, so the caller passes one contiguous buffer.
* count is the number of source bytes; each pass consumes a long (eight
* pixels) and emits one byte to each plane, so the dbf counter is count / 4.
*
* The split is done with asr.l/roxr.b: asr.l pushes the long's low bit into X
* and roxr.b pulls it into bit 7 of the plane byte, which after eight rounds
* has walked down to bit 0.  Rotating d2, d3, d4, d5 in turn hands bit 0 of
* every nibble to plane 0, bit 1 to plane 1 and so on, and taking the long
* from its low end first means the leftmost pixel -- the first byte's high
* nibble -- ends up in bit 7 of each plane byte, which is where it belongs.
* The whole 32-bit split is unrolled; there is no inner loop.
*
* No link frame: the arguments come straight off (sp) before the registers are
* pushed.  Called from 0x16af6 with stride 40, i.e. a 320-pixel row.
*
* Registers: a0 = src, a1..a4 = the four plane pointers, d0 = the long being
* split then scratch, d1 = the dbf counter, d2..d5 = the four plane bytes.
*
_toplane:
	movea.l $4(SP),A0
	movea.l $8(SP),A1
	moveq   #0,D0
	move.w  $c(SP),D0
	move.w  $e(SP),D1
	movem.l D2-D5/A2-A4,-(SP)
	asr.w   #$2,D1
	subq.w  #$1,D1
	movea.l A1,A2
	adda.l  D0,A2
	movea.l A2,A3
	adda.l  D0,A3
	movea.l A3,A4
	adda.l  D0,A4
L2acf0:
	move.l  (A0)+,D0
	asr.l   #$1,D0
	roxr.b  #$1,D2
	asr.l   #$1,D0
	roxr.b  #$1,D3
	asr.l   #$1,D0
	roxr.b  #$1,D4
	asr.l   #$1,D0
	roxr.b  #$1,D5
	asr.l   #$1,D0
	roxr.b  #$1,D2
	asr.l   #$1,D0
	roxr.b  #$1,D3
	asr.l   #$1,D0
	roxr.b  #$1,D4
	asr.l   #$1,D0
	roxr.b  #$1,D5
	asr.l   #$1,D0
	roxr.b  #$1,D2
	asr.l   #$1,D0
	roxr.b  #$1,D3
	asr.l   #$1,D0
	roxr.b  #$1,D4
	asr.l   #$1,D0
	roxr.b  #$1,D5
	asr.l   #$1,D0
	roxr.b  #$1,D2
	asr.l   #$1,D0
	roxr.b  #$1,D3
	asr.l   #$1,D0
	roxr.b  #$1,D4
	asr.l   #$1,D0
	roxr.b  #$1,D5
	asr.l   #$1,D0
	roxr.b  #$1,D2
	asr.l   #$1,D0
	roxr.b  #$1,D3
	asr.l   #$1,D0
	roxr.b  #$1,D4
	asr.l   #$1,D0
	roxr.b  #$1,D5
	asr.l   #$1,D0
	roxr.b  #$1,D2
	asr.l   #$1,D0
	roxr.b  #$1,D3
	asr.l   #$1,D0
	roxr.b  #$1,D4
	asr.l   #$1,D0
	roxr.b  #$1,D5
	asr.l   #$1,D0
	roxr.b  #$1,D2
	asr.l   #$1,D0
	roxr.b  #$1,D3
	asr.l   #$1,D0
	roxr.b  #$1,D4
	asr.l   #$1,D0
	roxr.b  #$1,D5
	asr.l   #$1,D0
	roxr.b  #$1,D2
	asr.l   #$1,D0
	roxr.b  #$1,D3
	asr.l   #$1,D0
	roxr.b  #$1,D4
	asr.l   #$1,D0
	roxr.b  #$1,D5
	move.b  D2,(A1)+
	move.b  D3,(A2)+
	move.b  D4,(A3)+
	move.b  D5,(A4)+
	dbf     D1,L2acf0
	movem.l (SP)+,D2-D5/A2-A4
	rts     
