/*
 * BUTBACK.C - take the last field back out of the instruction being built,
 * at 0x1cd48, 146 bytes.
 *
 * One link a6,#0 frame between the rts at 0x1cd46 and ButDigit's link at
 * 0x1cdda, and no tail gap: 0x1cd48..0x1cdd8 is one function.
 *
 * It is the exact mirror of butadd (0x1ce1a): butadd asks butlevl (0x1ccda)
 * how many of butword's fields are filled and ORs the pressed word into the
 * next one up, and this switches on the same butlevl and masks the last one
 * back off.  The field layout is butadd's -- bits 15..12, then 11..9, then
 * 8..5, then 4..2, with 1..0 the tag butmode is taken from -- so keeping the
 * top 4 bits leaves one field, the top 7 leaves two, the top 11 leaves
 * three.  One field or none is not worth unwinding a field at a time, so the
 * default arm resets the whole word with butclr (0x1caa2); it is reached by
 * jmp because the switch has a default in the source (c068 -j).  Both halves
 * then recompute butmode from butword, and both pass butword to a helper
 * that ignores the argument and reads the global -- buttop.c says the same
 * of butfld's four call sites.
 *
 * The one caller is the button panel's click handler at 0x0ebc6, which sends
 * button code 100 here and every other code to butadd.
 *
 * `butword >> 4 >> 8' is the source's own shape and not a split of >> 12 the
 * compiler made: a shift count above 8 is not a shift immediate, and c168
 * puts it in d3 instead (-S).  All six adjacent-immediate shift pairs in
 * OMEGA.PRG are in this function and butadd, and the image's one dynamic
 * constant shift -- moveq #16,d1 / asr.l d1,d0 at 0x2ffd0 -- shows the
 * compiler does not split one of its own accord.  butadd writes its own
 * left shifts `n << 4 << 8' the same way.
 *
 * Flags: the group baseline, c068 -j for the switch default, and as68 -x.
 * Without -x all four case breaks shorten and the function is 138 bytes;
 * with it, the jmp to the default arm pins that label and the three breaks
 * plus the head branch that span it stay word, while the default's own
 * break -- which spans nothing but the compare chain's label, named only by
 * a branch -- still shortens.  No displacement bound separates them: ASTRACE
 * puts the four at 80, 80, 56 and 36 and the one that shortens at 26.
 */
#include "portab.h"

EXTERN UWORD butword;			/* 0x36f22, the instruction being built */
EXTERN WORD butmode;			/* 0x36f28, butword & 3, the operand tag */

EXTERN WORD butlevl();			/* 0x1ccda, how many fields are filled */
EXTERN WORD butfld();			/* 0x1cad4, butword & 3 */
EXTERN VOID butclr();			/* 0x1caa2, clear butword and butmode */

VOID butback()
{
	switch (butlevl(butword)) {
	case 2:
		butword = butword >> 4 >> 8 << 4 << 8;
		break;
	case 3:
		butword = butword >> 1 >> 8 << 1 << 8;
		break;
	case 4:
		butword = butword >> 5 << 5;
		break;
	default:
		butclr();
	}
	butmode = butfld(butword);
}
