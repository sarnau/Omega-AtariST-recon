*
* COPYPROT.S - the disk copy protection, at 0x2deca.
*
* Eleven routines, named from the Ghidra database: COPYPROT_ENTRY,
* COPY_PROT_READ_TRACK, _SEEK, _SEEK_SAVED_TRACK, _FDC_CMD, _DELAY,
* _GENERATE_CHECKSUM, _XOR, _XOR_CODE, _RESTORE and _RESTORE_REGS.  It drives
* the WD1772 directly -- raw FDC commands at $ff8604/8606, the DMA base address
* at $ff8609/860b/860d, drive and side select through the YM port A at
* $ff8800/8802, and the MFP GPIP at $fffa01 -- masking interrupts around each
* transfer.  Hand-written assembly: there is no link/unlk anywhere in it.
*
* NOT A RECONSTRUCTION in the sense the C modules are.  Bytes $2dfc6..$2e0b2
* differ between OMEGA.PRG and the deobfuscated form in the Ghidra database,
* patchily -- matching words interleaved with differing ones, resynchronising,
* and 21 words in the shipped file do not decode as 68000 at all.  Whether that
* is decrypted at run time by COPY_PROT_XOR_CODE or the database holds a
* patched view is not settled here.  Either way the shipped bytes are the
* authority for reproducing this file, so that region is carried verbatim.  The
* four longs the loader relocates inside it are emitted as symbols, so the
* object still relocates correctly.
*
* The TOS system variables and the hardware registers this file touches,
* under Atari's names.
*
flock		equ	$43e		* nonzero: the floppy VBL leaves the FDC alone
_nflops		equ	$4a6		* how many floppies TOS found
diskctl		equ	$ff8604		* DMA: FDC register data
dmamode		equ	$ff8606		* DMA: mode on write, status on read
dmahigh		equ	$ff8609		* DMA: transfer address, high byte
dmamid		equ	$ff860b		*   middle byte
dmalow		equ	$ff860d		*   low byte
giselect	equ	$ff8800		* YM2149: register select (read: data)
giwrite		equ	$ff8802		* YM2149: register data
gpip		equ	$fffa01		* MFP: general purpose I/O, bit 5 FDC INT

	.globl	Lg3629c
	.globl	Lg3629e
	.globl	Lg362a0
	.globl	Lg36302
	.globl	Lg3630f

	.globl	_COPYPROT_ENTRY	* cprot.c's name; as68 keeps _COPYPRO
_COPYPROT_ENTRY:
	move.l  A6,Lg37418
	lea     Lg3745c,A6
	movem.l D1-A5,-(A6)
	move.l  A6,Lg3741c
	move.w  #$22,-(SP)
	trap    #$e
	addq.w  #$2,SP
	movea.l D0,A0
	move.l  $10(A0),Lg373f0
	move.l  Lg373f0,-(SP)
	lea     Lg36302,A0
	move.l  A0,-(SP)
	clr.w   -(SP)
	clr.w   -(SP)
	trap    #$e
	adda.l  #$c,SP
	move.w  SR,D0
	btst    #$d,D0
	bne.s   L2df30
	clr.l   -(SP)
	move.w  #$20,-(SP)
	trap    #$1
	addq.w  #$6,SP
	move.l  D0,Lg37410
	move.l  #-$1,Lg37404
	bra.s   L2df36
L2df30:
	clr.l   Lg37404
L2df36:
	move.b  #$ff,flock
	move.w  SR,-(SP)
	ori.w   #$700,SR
	clr.l   D0
	clr.l   D7
	move.w  (SP)+,SR
	move.w  #$19,-(SP)
	trap    #$1
	addq.w  #$2,SP
	cmpi.b  #$1,D0
	bne.s   L2df66
	move.w  _nflops,D5
	cmpi.w  #$2,D5
	beq.s   L2df66
	clr.l   D0
L2df66:
	move.w  D0,Lg373ee
	addq.b  #$1,D0
	lsl.b   #$1,D0
	or.w    #0,D0
	eori.b  #$7,D0
	and.b   #$7,D0
	moveq   #$2,D4
	bsr.w   L2e38a
	move.w  #$82,dmamode
	bsr.w   L2e3b0
	move.w  D0,Lg373f6
L2df94:
	bsr.w   L2e3be
	btst    #0,D6
	bne.w   L2e0b2
	bsr.w   L2e400
	btst    #0,D6
	bne.w   L2e0b2
	clr.l   D3
	moveq   #$2,D5
L2dfb0:
	bsr.w   L2e180
	btst    #0,D6
	bne.w   L2e0b2
	bsr.w   L2e2fc
	lea     Lg37460,A0

* --- obfuscated region, carried as bytes: see the header ---
* The Lg2d.../Lg2e... labels inside it are the addresses the code above and
* below loads with lea; they are local, since nothing else refers to them.
Lg2dfc6:
	.dc.b	$20,$5b,$00,$67,$66,$97,$1e,$18
	.dc.b	$7b,$18,$d9,$06,$66,$08,$36,$c8
	.dc.b	$98,$f8,$07,$00,$00,$d8,$55,$88
	.dc.b	$45,$f9
	.dc.l	Lg362a0
Lg2dfe4:
	.dc.b	$1c,$7f,$1e,$7d,$be,$3c,$67,$32
	.dc.b	$67,$00,$67,$c4,$d9,$06,$67,$63
	.dc.b	$3d,$4a,$07,$89,$17,$04,$1c,$7f
	.dc.b	$bc,$7d,$66,$00,$00,$d5,$51,$af
	.dc.b	$ff,$91,$42,$00,$06,$67,$02,$2a
	.dc.b	$35,$00,$7b,$18,$bc,$3c,$67,$99
	.dc.b	$66,$00,$00,$9c,$1c,$18,$db,$5b
	.dc.b	$00,$28,$66,$00,$00,$92,$7b,$7f
	.dc.b	$bc,$3c,$67,$00,$01,$00,$00,$88
	.dc.b	$7b,$7f,$bc,$00,$01,$00,$67,$e7
	.dc.b	$61,$00,$01,$fe,$7b,$18
Lg2e03a:
	.dc.b	$bc,$3c
	.dc.b	$67,$9c,$01,$00,$00,$15,$d1,$9b
	.dc.b	$67,$00,$65,$00,$b0,$5b,$67,$09
	.dc.b	$66,$dd,$61,$67,$01,$e4,$7b,$7f
	.dc.b	$bc,$5b,$67,$99,$66,$58,$7b,$18
	.dc.b	$4b,$7c,$00,$00,$67,$0a,$db,$3c
	.dc.b	$67,$4f,$66,$2d,$7b,$18,$bc,$5b
	.dc.b	$00,$67,$66,$42,$42,$21,$7b,$18
	.dc.b	$bc,$3c,$00,$0a,$6d,$38,$33,$c6
	.dc.l	Lg3629c
Lg2e080:
	.dc.b	$61,$00,$01,$d5,$1c,$7f,$bc,$3c
	.dc.b	$00,$9c,$01,$26,$42,$27,$42,$46
	.dc.b	$1c,$18,$33,$c6
	.dc.l	Lg3629e
	.dc.b	$52,$40,$1c,$18,$bc,$79
	.dc.l	Lg3629e
Lg2e0a2:
	.dc.b	$66,$08,$d7,$7c,$01,$97,$00,$08
	.dc.b	$60,$8b,$db,$3c,$00,$00,$67,$3c
* --- end of the obfuscated region ---

L2e0b2:
	clr.w   Lg3629c
	bsr.w   L2e2f2
	dbf     D5,L2dfb0
	dbf     D4,L2df94
	bsr.w   L2e276
	move.b  D0,D6
	cmpi.l  #0,Lg37404
	beq.s   L2e0e4
	move.l  Lg37410,-(SP)
	move.w  #$20,-(SP)
	trap    #$1
	addq.w  #$6,SP
L2e0e4:
	bsr.w   L2e258
	bsr.w   L2e222
	rts     
	bsr.w   L2e2f2
	bsr.w   L2e276
	cmpi.l  #0,Lg37404
	beq.s   L2e110
	move.l  Lg37410,-(SP)
	move.w  #$20,-(SP)
	trap    #$1
	addq.w  #$6,SP
L2e110:
	move.w  #$1,-(SP)
	move.w  #0,-(SP)
	move.w  #$4f,-(SP)
	move.w  Lg3629c,-(SP)
	move.w  Lg373ee,-(SP)
	clr.l   -(SP)
	lea     Lg37460,A0
	move.l  A0,-(SP)
	move.w  #$8,-(SP)
	trap    #$e
	adda.l  #$14,SP
	cmp.l   #0,D0
	beq.s   L2e14e
	andi.l  #$ffffff,D0
L2e14c:
	rts     
L2e14e:
	ori.l   #$37000000,D0
	move.l  #$1ff,D7
	lea     Lg37460,A0
	clr.w   D6
L2e162:
	move.b  (A0)+,D6
	cmp.w   Lg3629e,D6
	bne.s   L2e14c
	dbf     D7,L2e162
	ori.l   #$4f,D0
	bsr.w   L2e258
	bsr.w   L2e222
	rts     
L2e180:
	move.l  D7,Lg3740c
	lea     Lg37460,A0
	move.l  A0,Lg37414
	move.b  Lg37417,dmalow
	move.b  Lg37416,dmamid
	move.b  Lg37415,dmahigh
	move.l  #$680,D7
L2e1b6:
	clr.l   (A0)+
	dbf     D7,L2e1b6
	move.w  #$90,dmamode
	move.w  #$190,dmamode
	move.w  #$90,dmamode
	move.w  #$1f,D7
	bsr.w   L2e2d8
	move.w  #$80,dmamode
	move.w  #$e4,D7
	bsr.w   L2e2d8
	move.l  #$40000,D7
	move.b  #$ff,D6
L2e1f6:
	btst    #$5,gpip
	beq.s   L2e20a
	subq.l  #$1,D7
	bne.s   L2e1f6
	bsr.w   L2e3ea
	rts     
L2e20a:
	move.w  #$90,dmamode
	move.w  dmamode,D0
	btst    #0,D0
	beq.s   L2e220
	clr.b   D6
L2e220:
	rts     
L2e222:
	movea.l Lg3741c,A6
	movem.l (A6)+,D1-A5
	movea.l Lg37418,A6
	rts     
	move.l  #$1f0,D7
L2e23a:
	move.b  (A0)+,D6
	cmp.b   #$a1,D6
	bne.s   L2e24c
	move.b  (A0)+,D6
	cmp.b   #$a1,D6
	bne.s   L2e24c
	rts     
L2e24c:
	dbf     D7,L2e23a
	suba.l  A6,A6
	addq.w  #$4,SP
	bra.w   L2e0b2
L2e258:
	andi.l  #-$ffff01,D0
	clr.l   D7
	move.w  Lg3629e,D7
	rol.w   #$8,D7
	or.w    Lg3629c,D7
	rol.w   #$4,D7
	rol.l   #$8,D7
	or.l    D7,D0
	rts     
L2e276:
	movea.l Lg37408,A5
	move.w  Lg373f6,D7
	bsr.w   L2e404
L2e286:
	move.w  #$80,dmamode
	bsr.w   L2e3b0
	btst    #$7,D0
	bne.s   L2e286
	move.b  D2,D0
	move.b  #0,flock
	bsr.w   L2e38a
	move.l  Lg373f0,-(SP)
	lea     Lg36302,A0
	move.l  A0,-(SP)
	move.w  #$1,-(SP)
	clr.w   -(SP)
	trap    #$e
	adda.l  #$c,SP
	rts     
L2e2c4:
	addq.l  #$1,A0
	bsr.w   L2e44c
L2e2ca:
	subq.l  #$1,A0
	bsr.w   L2e450
L2e2d0:
	subq.l  #$1,A0
	bsr.w   L2e456
L2e2d6:
	rts     
L2e2d8:
	bsr.s   L2e2e0
	move.w  D7,diskctl
L2e2e0:
	move.w  SR,-(SP)
	move.w  D7,-(SP)
	move.w  #$20,D7
L2e2e8:
	dbf     D7,L2e2e8
	move.w  (SP)+,D7
	move.w  (SP)+,SR
	rts     
L2e2f2:
	bsr.s   L2e30a
	move.w  Lg373f4,SR
	rts     
L2e2fc:
	move.w  SR,Lg373f4
	ori.w   #$700,SR
	bsr.s   L2e30a
	rts     
L2e30a:
	move.w  SR,D7
	lsr.w   #$8,D7
	bset    #$6,D7
	bclr    #$4,D7
	bclr    #$3,D7
	lea     Lg3630f,A0
	lea     Lg2dfc6,A2
	bsr.s   L2e2c4
	addq.l  #$1,A0
	moveq   #$8,D0
	bsr.s   L2e37c
	lea     Lg3630f,A0
	lea     Lg2dfe4,A2
	bsr.w   L2e44c
	moveq   #$22,D0
	bsr.s   L2e37c
	lea     Lg3630f,A0
	lea     Lg2e03a,A2
	bsr.w   L2e450
	moveq   #$1a,D0
	bsr.s   L2e37c
	addq.l  #$5,A0
	lea     Lg2e080,A2
	moveq   #$4,D0
	bsr.s   L2e37c
	lea     Lg3630f,A6
	lea     Lg2e0a2,A2
	bsr.w   L2e2d0
	bsr.w   L2e456
	moveq   #$4,D0
	bsr.s   L2e37c
	rts     
L2e37c:
	clr.l   D6
	move.b  (A0)+,D6
	adda.l  D6,A2
	eor.b   D7,(A2)
	dbf     D0,L2e37c
	rts     
L2e38a:
	move.w  SR,-(SP)
	ori.w   #$700,SR
	move.b  #$e,giselect
	move.b  giselect,D1
	move.b  D1,D2
	and.b   #$f8,D1
	or.b    D0,D1
	move.b  D1,giwrite
	move.w  (SP)+,SR
	rts     
L2e3b0:
	bsr.w   L2e2e0
	move.w  diskctl,D0
	bra.w   L2e2e0
L2e3be:
	move.w  #$3,D7
	bsr.s   L2e428
L2e3c4:
	subq.l  #$1,D6
	beq.s   L2e3e4
	btst    #$5,gpip
	bne.s   L2e3c4
	clr.l   D6
	move.w  #$80,dmamode
	bsr.s   L2e3b0
	btst    #$2,D0
	bne.s   L2e3e8
L2e3e4:
	bsr.s   L2e3ea
	moveq   #$1,D6
L2e3e8:
	rts     
L2e3ea:
	move.w  #$80,dmamode
	move.w  #$d0,D7
	bsr.w   L2e2d8
	bsr.w   L2e2e0
	rts     
L2e400:
	move.w  #$4f,D7
L2e404:
	move.w  #$86,dmamode
	bsr.w   L2e2d8
	move.w  #$13,D7
	bsr.s   L2e428
L2e416:
	subq.l  #$1,D6
	beq.s   L2e3e4
	btst    #$5,gpip
	bne.s   L2e416
	clr.l   D6
	rts     
L2e428:
	move.l  #$40000,D6
	move.w  #$80,dmamode
	bsr.w   L2e3b0
	btst    #$7,D0
	bne.s   L2e446
	move.l  #$60000,D6
L2e446:
	bsr.w   L2e2d8
	rts     
L2e44c:
	bsr.w   L2e2ca
L2e450:
	addq.l  #$2,A0
	bsr.w   L2e2d0
L2e456:
	addq.l  #$2,A0
	bsr.w   L2e2d6
	rts     

* The copy protection's own data: 0x3629c..0x36348 in the image, the start
* of the data this file's text names by address.  Lg3629c and Lg3629e are
* two word variables; Lg362a0, Lg36302 and Lg3630f are the tables the
* routines above walk, carried as bytes (the $55,$55 after Lg362a0's
* sixteen six-byte records and the $00 closing Lg3630f are kept with them).
	.data
Lg3629c:	.dc.b	$00,$00
Lg3629e:	.dc.b	$00,$00
Lg362a0:	.dc.b	$01,$03,$3f,$0f,$ff,$ff
	.dc.b	$02,$06,$7c,$1f,$ff,$ff
	.dc.b	$04,$0c,$f8,$3f,$ff,$ff
	.dc.b	$08,$19,$f0,$7f,$ff,$ff
	.dc.b	$10,$33,$e0,$ff,$ff,$ff
	.dc.b	$20,$67,$c1,$ff,$ff,$ff
	.dc.b	$40,$cf,$83,$ff,$ff,$ff
	.dc.b	$80,$81,$9f,$07,$ff,$ff
	.dc.b	$5e,$5c,$40,$b0,$00,$00
	.dc.b	$bc,$b8,$81,$60,$00,$00
	.dc.b	$97,$10,$2c,$00,$00,$00
	.dc.b	$2f,$2e,$20,$58,$00,$00
	.dc.b	$e5,$c4,$0b,$00,$00,$00
	.dc.b	$cb,$88,$16,$00,$00,$00
	.dc.b	$79,$71,$02,$c0,$00,$00
	.dc.b	$f2,$e2,$05,$80,$00,$00
	.dc.b	$55,$55
Lg36302:	.dc.b	$00,$00,$01,$01,$01,$02,$04,$08
	.dc.b	$80,$40,$20,$10,$00
Lg3630f:	.dc.b	$03,$04,$01,$02,$03,$02,$01,$01
	.dc.b	$03,$02,$01,$02,$03,$01,$03,$02
	.dc.b	$03,$01,$02,$01,$01,$03,$02,$04
	.dc.b	$02,$02,$03,$01,$03,$02,$04,$01
	.dc.b	$07,$01,$02,$05,$01,$03,$02,$04
	.dc.b	$01,$03,$02,$01,$05,$02,$03,$01
	.dc.b	$03,$01,$01,$03,$02,$04,$02,$02
	.dc.b	$00

* The copy protection's own bss: 0x373ee..0x38e64 in the image.  These were
* externals resolved at their absolute addresses; defining them here makes the
* references local, and as68 lays them out in order.  Lg37415..Lg37417 are the
* low three bytes of the buffer pointer Lg37414, written to the DMA base
* address register.  Lg3741c keeps the save-area pointer for the registers
* pushed below Lg3745c; Lg37460 is the track buffer.  No C module reaches
* any of these.
	.bss
Lg373ee:	.ds.b	2
Lg373f0:	.ds.b	4
Lg373f4:	.ds.b	2
Lg373f6:	.ds.b	14
Lg37404:	.ds.b	4
Lg37408:	.ds.b	4
Lg3740c:	.ds.b	4
Lg37410:	.ds.b	4
Lg37414:	.ds.b	1
Lg37415:	.ds.b	1
Lg37416:	.ds.b	1
Lg37417:	.ds.b	1
Lg37418:	.ds.b	4
Lg3741c:	.ds.b	64
Lg3745c:	.ds.b	4
Lg37460:	.ds.b	6660
