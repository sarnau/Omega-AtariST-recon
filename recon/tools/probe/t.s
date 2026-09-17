.globl _msg
.comm _msg,4
.globl _isok
.text
_isok:
link R14,#-4
*line 7
*line 8
cmp #5,8(R14)
ble L2
*line 8
move #1,R0
bra L1
L2:
*line 9
clr R0
bra L1
L1:unlk R14
rts
.globl _demo
.text
_demo:
link R14,#-14
*line 19
clr -2(R14)
bra L6
L7:
*line 20
move.l R14,R8
move -2(R14),R9
add.l R9,R8
move.l 8(R14),R9
move -2(R14),R10
add.l R10,R9
move.b (R9),-10(R8)
L5:
*line 19
add #1,-2(R14)
L6:
*line 19
move -2(R14),R0
cmp 12(R14),R0
blt L7
L4:
*line 21
*line 22
move 12(R14),(sp)
jsr _isok
tst R0
beq L8
*line 22
move -2(R14),_g
L8:
*line 23
move #3,(sp)
move 12(R14),-(sp)
pea -10(R14)
jsr _put
addq.l #6,sp
L3:unlk R14
rts
.data
