.globl __PSPVal
.globl __endgbl
.globl _EndExt
.text
_EndExt:
~~EndExt:
link R14,#-4
*line 14
move.l __endgbl,R0
bra L1
L1:unlk R14
rts
.globl __main
.text
__main:
~~_main:
link R14,#-4
*line 19
jsr _main
L2:unlk R14
rts
.globl _doset
.text
_doset:
~~doset:
link R14,#-8
~p=-4
*line 26
move.l #$420,-4(R14)
*line 27
move.l -4(R14),R8
move.l #$0,(R8)
L3:unlk R14
rts
.globl _main
.text
_main:
~~main:
link R14,#-4
*line 32
move.l #L5,(sp)
jsr _puts
*line 33
move.l #_doset,(sp)
move #38,-(sp)
jsr _trap14
addq.l #2,sp
*line 34
move.l #L6,(sp)
jsr _EndExt
move.l R0,-(sp)
add.l #$100,(sp)
jsr _Load
addq.l #4,sp
L4:unlk R14
rts
.globl __initar
.text
__initar:
~~_initar:
link R14,#-4
L7:unlk R14
rts
.globl _Load
.text
_Load:
~~Load:
~endadr=8
~filename=12
link R14,#-4
*line 45
*line 46
move.l R14,R0
add.l #8,R0
cmp.l 8(R14),R0
ble L9
*line 46
move.l 12(R14),(sp)
move.l 8(R14),-(sp)
jsr _Load
addq.l #4,sp
L9:
*line 47
*line 47
move.l 8(R14),R0
sub.l __PSPVal,R0
move.l R0,(sp)
move.l __PSPVal,-(sp)
clr -(sp)
move #74,-(sp)
jsr _trap
addq.l #8,sp
tst R0
bge L10
*line 48
move.l #L11,(sp)
jsr _puts
*line 49
clr R0
bra L8
*line 50
L10:
*line 51
*line 51
move.l __PSPVal,R8
move.l 44(R8),(sp)
move.l #L12,-(sp)
move.l 12(R14),-(sp)
clr -(sp)
move #75,-(sp)
jsr _trap
adda.l #12,sp
tst R0
bge L13
*line 52
move.l #L14,(sp)
jsr _puts
*line 53
clr R0
bra L8
*line 54
L13:
*line 55
move.l #L15,(sp)
jsr _puts
L18:
*line 56
L17:bra L18
L16:
*line 58
clr (sp)
move #76,-(sp)
jsr _trap
addq.l #2,sp
L8:unlk R14
rts
.globl _PTPut
.text
_PTPut:
~~PTPut:
~ch=9
link R14,#-4
*line 64
*line 65
cmp.b #10,9(R14)
bne L20
*line 65
move #13,(sp)
move #2,-(sp)
jsr _trap
addq.l #2,sp
L20:
*line 66
move.b 9(R14),R0
ext.w R0
move R0,(sp) 
move #2,-(sp)
jsr _trap
addq.l #2,sp
L19:unlk R14
rts
.globl _puts
.text
_puts:
~~puts:
~sp=8
link R14,#-4
*line 72
bra L24
L23:
*line 73
move.l 8(R14),R8
move.b (R8),R0
ext.w R0
move R0,(sp)
jsr _PTPut
*line 74
add.l #1,8(R14)
L24:
*line 75
move.l 8(R14),R8
tst.b (R8)
bne L23
L22:L21:unlk R14
rts
.globl _putchar
.text
_putchar:
~~putchar:
~ch=9
link R14,#-4
*line 81
move.b 9(R14),R0
ext.w R0
move R0,(sp) 
jsr _PTPut
L25:unlk R14
rts
.data
L5:.dc.b $4C,$6F,$61,$64,$69,$6E,$67,$2E,$2E,$2E,$A,$0
L6:.dc.b $4F,$4D,$45,$47,$41,$2E,$50,$52,$47,$0
L11:.dc.b $43,$61,$6E,$27,$74,$20,$66,$72,$65,$65,$20,$6D,$65,$6D,$6F,$72,$79,$A,$0
L12:.dc.b $20,$0
L14:.dc.b $55,$6E,$61,$62,$6C,$65,$20,$74,$6F,$20,$65,$78,$65,$63,$A,$0
L15:.dc.b $1B,$48,$1B,$4A,$50,$6C,$65,$61,$73,$65,$20,$72,$65,$2D,$62,$6F,$6F,$74,$20,$79,$6F,$75,$72,$20,$73,$79,$73,$74,$65,$6D
.dc.b $2E,$0
