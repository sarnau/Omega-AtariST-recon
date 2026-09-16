*
* LMUL.S - Origin's signed long multiply, at 0x30af4.
*
* Hand-written assembly, Origin's own: it matches none of the 728 assembly
* sources in the Alcyon trees, including their lmul.s.  Both operands are
* made positive (d7 tracks the sign), multiplied 32x32 through three mulu,
* the product negated if needed and written over 12(a6).  The tail
*
*	unlk a6 / move.l (sp)+,(sp) / tst.l 4(sp) / rts
*
* copies the return address over the first argument slot, so the helper
* drops four of the caller's eight bytes itself and returns with the flags
* set on the product; the caller's move.l (sp)+ takes the result and
* balances the stack (c168 -z, ctbop12m).
*
* NAME: `lmul' is what c168 writes for a long multiply (smatch.c, opcall),
* and all sixteen objects that call this address reference it by that name
* (dupgo pcvar pisvlab plabela pstep ptokstr rand shwcode simstrt slddrag
* sldpos teblock tefile tepalet varshow wrtsym).  Nothing else in the tree
* defines lmul.  sndplay.o also references `lmul', but at 0x30b4e, the
* unsigned twin -- see ulmul.s.
*
* BOUNDARIES: its own file, as Alcyon's libsrc keeps each runtime helper --
* weak evidence; ulmul.s is its near twin and could have shared a file.
*
* ASFLAGS: none.  With -n as68 keeps the five forward branches
* word-sized and the module comes out 100 bytes, not 90.
*
	globl	lmul
	text
lmul:
	link	a6,#0
	movem.l	d0-d3/d7,-(sp)
	clr.w	d7
	move.l	8(a6),d1
	bge	lm1
	moveq	#1,d7
	neg.l	d1
lm1:
	move.l	12(a6),d2
	bge	lm2
	eori.w	#1,d7
	neg.l	d2
lm2:
	move.l	d1,d3
	andi.l	#$ffff0000,d3
	beq	lm3
	swap	d3
	mulu	d2,d3
lm3:
	move.l	d2,d0
	swap	d0
	tst.w	d0
	beq	lm4
	mulu	d1,d0
	add.w	d0,d3
lm4:
	swap	d3
	clr.w	d3
	mulu	d1,d2
	add.l	d2,d3
	tst.w	d7
	beq	lm5
	neg.l	d3
lm5:
	move.l	d3,12(a6)
	movem.l	(sp)+,d0-d3/d7
	unlk	a6
	move.l	(sp)+,(sp)
	tst.l	4(sp)
	rts
