/*
 * FLDCLR.C - clear every tank-occupancy bit from the battlefield, at
 * 0x2041a.
 *
 * One function, 48 bytes, one link a6 frame and no tail gap: 0x20416/
 * 0x20418 are onmap's unlk/rts and 0x2044a is drwshow's link.
 *
 * The battlefield is the 64x64 byte grid at 0x39f0e that fldocc.c
 * describes: bit 7 of a cell says a tank stands there, bits 0..6 are the
 * terrain code.  This walks all 4096 cells with andi.b #127, so it is the
 * bulk inverse of fldocc (0x221e4) -- it wipes the tanks off the map and
 * leaves the terrain alone.
 *
 * It does NOT use the *(col + fldmap[row]) idiom that fldocc and every
 * other cell access in those modules share.  The frame is six bytes, two
 * locals, and the first one (nearest the frame pointer, at -4) is a long:
 * lea 0x39f0e,a0 / move.l a0,-4(a6) sets up a flat BYTE * and the body is
 * movea.l -4(a6),a0 / andi.b #127,(a0).  The second local, the WORD at -6,
 * is only a trip counter -- cmpi.w #4096,-6(a6) / blt, the 4096 that
 * fldocc.c predicted.  So there is no row/column arithmetic at all and
 * the module needs neither -@right nor any of the index flags.
 *
 * Both locals are advanced in the loop's third clause, and in that order:
 * the body is exactly the andi.b, then addq.l #1 on the pointer, then
 * addq.w #1 on the counter, then the test.  Writing the walk as
 * "*p++ &= 127" instead puts the pointer increment BEFORE the andi.b
 * (verified: 4 mismatched bytes at 0x20432..0x20439), so the increment is
 * not part of the dereference.  "p = fldmap[0]; for (i = 0; i < 4096;
 * i++) { *p &= 127; p++; }" is byte-identical to the comma form below and
 * cannot be told apart from the object.
 *
 * Nine call sites -- a scan of the whole text for "4eb9 0002 041a" finds
 * 0x1060, 0x17fa, 0x1832, 0x1dcc, 0x1e02, 0x206e, 0x30a0, 0x202a2 and
 * 0x21dc4, and there is no jmp to it.  Two of them are the "new field"
 * sequence committed ldfld.c already spells out: 0x17fa and 0x21dc4 clear
 * the map, set 0x39142 = 0x390e2 = 1 and then place the viewport.
 * 0x2029e is a bare forwarder -- link a6,#0 / jsr here / unlk / rts, four
 * instructions and nothing else.
 *
 * No string literals, no other externals: the object's only relocation is
 * the lea's operand, and the image has 0x00039f0e there.
 *
 * Flags: the baseline, unchanged.
 */
#include "portab.h"

EXTERN BYTE fldmap[][64];		/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */

VOID fldclr()
{
	BYTE *p;
	WORD i;

	for (p = fldmap[0], i = 0; i < 4096; p++, i++)
		*p &= 127;
}
