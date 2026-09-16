*
* SWITCH.S - the searched-switch dispatcher, at 0x30a52.
*
* Hand-written assembly, Origin's own: it matches none of the 728 assembly
* sources in the Alcyon trees, and it has no link at all.  c068 -B emits
*
*	move.l #table,a1 / move #2n,d1 / move.l #_func,a0 / jsr switch / jmp (a0)
*
* for a switch too sparse for a jump table, the table being n word case
* values, n word offsets from the function's entry label, then the default's
* offset.  This routine binary-searches the value half for d0 between d2 = 0
* and d1 = 2n, and adds the chosen offset to a0: on a hit the offset sits d1
* (the saved 2n) bytes past the matching value, on a miss the default sits at
* 4n.  Clobbers d1-d3.
*
* NAME: `switch' is the symbol c068 -B writes (parser/icode.c), and the
* only one edarea.o, numedit.o and pargs.o reference for this address.  The
* compiler fixes it, but the name was itself coined in this project
* (edarea.c) -- the binary carries no symbol table.
*
* BOUNDARIES: its own file, as Alcyon's libsrc keeps each runtime helper
* (ldiv.s, lrem.s) -- weak evidence, the bytes cannot tell one file from
* four.  Nothing here references the other three helpers.
*
* ASFLAGS: none.  Every branch is short in the image; with -n as68 keeps
* the four forward ones word-sized and the module comes out 56 bytes, not 48.
*
	globl	switch
	text
switch:
	move.w	d1,-(sp)
	clr.w	d2
sw1:
	move.w	d1,d3
	add.w	d2,d3
	lsr.w	#2,d3
	asl.w	#1,d3
	cmp.w	0(a1,d3.w),d0
	beq	sw4
	bcc	sw2
	move.w	d3,d1
	bra	sw3
sw2:
	move.w	d3,d2
	addq.w	#2,d2
sw3:
	cmp.w	d1,d2
	bne	sw1
	move.w	(sp)+,d3
	add.w	d3,d3
	bra	sw5
sw4:
	move.w	(sp)+,d1
	add.w	d1,d3
sw5:
	adda.w	0(a1,d3.w),a0
	rts
