.globl __PSPVal
.globl __endgbl
.globl _PTPut
.text
_PTPut:
~~PTPut:
~ch=9
link R14,#-4
*line 16
*line 17
cmp.b #10,9(R14)
bne L2
*line 17
move #13,(sp)
move #2,-(sp)
jsr _trap
addq.l #2,sp
L2:
*line 18
move.b 9(R14),R0
ext.w R0
move R0,(sp) 
move #2,-(sp)
jsr _trap
addq.l #2,sp
L1:unlk R14
rts
.globl _puts
.text
_puts:
~~puts:
~sp=8
link R14,#-4
*line 24
bra L6
L5:
*line 25
move.l 8(R14),R8
move.b (R8),R0
ext.w R0
move R0,(sp)
jsr _PTPut
*line 26
add.l #1,8(R14)
L6:
*line 27
move.l 8(R14),R8
tst.b (R8)
bne L5
L4:L3:unlk R14
rts
.globl _putchar
.text
_putchar:
~~putchar:
~ch=9
link R14,#-4
*line 33
move.b 9(R14),R0
ext.w R0
move R0,(sp) 
jsr _PTPut
L7:unlk R14
rts
.data
