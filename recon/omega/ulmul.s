*
* ULMUL.S - Origin's unsigned long multiply, at 0x30b4e.
*
* Hand-written assembly, Origin's own, and lmul.s without the sign handling:
* the same three mulu, the product written over 12(a6), and the same tail
* that drops one argument slot and sets the flags on the result.
*
* NAME: COINED.  Its one caller, sndplay.o (a ULONG product), references it
* as `lmul', because c168 writes that name for every long multiply, signed
* or not.  Sixteen other objects reference `lmul' at 0x30af4, so one symbol
* cannot be both and Origin's compiler must have written a separate name for
* the unsigned case.  `ulmul' is invented; until c168 -z writes it for an
* unsigned multiply, sndplay.o resolves to the signed routine at link time.
*
* BOUNDARIES: its own file, as Alcyon's libsrc keeps each runtime helper --
* weak evidence.
*
* ASFLAGS: none.  With -n as68 keeps the two forward branches
* word-sized and the module comes out 70 bytes, not 66.
*
	globl	ulmul
	text
ulmul:
	link	a6,#0
	movem.l	d0-d3,-(sp)
	movem.l	8(a6),d1-d2
	move.l	d1,d3
	andi.l	#$ffff0000,d3
	beq	um1
	swap	d3
	mulu	d2,d3
um1:
	move.l	d2,d0
	swap	d0
	tst.w	d0
	beq	um2
	mulu	d1,d0
	add.w	d0,d3
um2:
	swap	d3
	clr.w	d3
	mulu	d1,d2
	add.l	d2,d3
	move.l	d3,12(a6)
	movem.l	(sp)+,d0-d3
	unlk	a6
	move.l	(sp)+,(sp)
	tst.l	4(sp)
	rts
