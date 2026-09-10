* LREM.S - Alcyon's long-arithmetic runtime, at 0x30a34.
*
* Not a reconstruction: this is the shipped Alcyon source, which assembles
* to the original's bytes exactly.  Taken from th-otto's libsrc, the same
* tree the regression corpus is built from.
*
	globl	_ldiv
	xref	_ldivr
	comm	_ldivr,4
	globl	_lrem
	globl	lrem
	text
_lrem:
lrem:
	link	a6,#-2
	move.l	12(a6),-(sp)
	move.l	8(a6),-(sp)
	jsr	_ldiv
	cmpm.l	(sp)+,(sp)+
	move.l	_ldivr,d0
	unlk	a6
	rts
