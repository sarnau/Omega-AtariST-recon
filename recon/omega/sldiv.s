*
* SLDIV.S - Origin's signed long divide, at 0x30a82.
*
* Hand-written assembly, Origin's own: it matches none of the 728 assembly
* sources in the Alcyon trees.  The caller pushes the divisor and then the
* dividend (c168 -z -@divadr); the quotient is written back over 8(a6), the
* dividend's slot, and the remainder over 12(a6), with every register
* restored.  The caller pops the quotient with move.l (sp)+ and discards the
* other four bytes itself, since this ends in a plain rts.  A zero divisor
* traps with divu #0 and yields 0 and 0.  -2(a6) holds the sign: +3 for a
* negative dividend, +1 for a negative divisor; the remainder takes the
* dividend's sign (>= 3), the quotient the xor of both (odd).
*
* NAME: COINED.  The four objects that call this address (rand, slddrag,
* sldpos, sndplay) reference it as `ldiv', because c168 writes that name for
* every long divide (smatch.c, opcall).  But `ldiv' is already Alcyon's
* helper at 0x30996, defined by ldiv.s and called under that name by
* doprint.o with the standard convention -- one symbol cannot be both, so
* Origin's compiler must have written a different name under -z.  `sldiv'
* is invented; until c168 -z writes it, the four objects above reference a
* symbol that resolves to the wrong routine at link time.
*
* BOUNDARIES: its own file, as Alcyon's libsrc keeps each runtime helper --
* weak evidence.
*
* ASFLAGS: none.  With -n as68 keeps the eight forward branches
* word-sized and the module comes out 130 bytes, not 114.
*
	globl	sldiv
	text
sldiv:
	link	a6,#-2
	movem.l	d0-d3,-(sp)
	move.l	8(a6),d2
	bne	ld1
	divu	#0,d0
	clr.l	d0
	clr.l	d1
	bra	ld7
ld1:
	move.l	12(a6),d1
	clr.w	-2(a6)
	tst.l	d1
	bge	ld2
	addq.w	#3,-2(a6)
	neg.l	d1
ld2:
	tst.l	d2
	bge	ld3
	addq.w	#1,-2(a6)
	neg.l	d2
ld3:
	moveq	#1,d3
ld4:
	cmp.l	d1,d2
	bcc	ld5
	asl.l	#1,d2
	asl.l	#1,d3
	bra	ld4
ld5:
	clr.l	d0
ld6:
	cmp.l	d1,d2
	bhi	ld8
	or.l	d3,d0
	sub.l	d2,d1
ld8:
	lsr.l	#1,d2
	lsr.l	#1,d3
	bcc	ld6
	cmpi.w	#3,-2(a6)
	blt	ld9
	neg.l	d1
ld9:
	lsr.w	-2(a6)
	bcc	ld7
	neg.l	d0
ld7:
	move.l	d0,8(a6)
	move.l	d1,12(a6)
	movem.l	(sp)+,d0-d3
	unlk	a6
	rts
