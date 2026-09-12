/*
 * BUTADD.C - fold one word-button press into the instruction being built,
 * at 0x1ce1a, 422 bytes.
 *
 * The tank-program editor assembles one instruction a field at a time in
 * butword (0x36f22).  The word is packed opcode in bits 12-15, then 9-11,
 * then 5-8, then 2-4, with bits 0-1 a tag; 0x1ccda answers how many of those
 * fields are already filled and this routine ORs the pressed word into the
 * next one.  0x1cd48, directly below, is the exact mirror: it switches on the
 * same 0x1ccda and masks the last field back off again.  Both end by
 * recomputing butmode from butword, and 0x1caa2 clears the pair.
 *
 * The two callers pass the word's 1-based position in the syntax menu:
 * 0x0ebd2 hands over the clicked item (0x0ebc4 routes item 100 to the undo at
 * 0x1cd48 instead) and 0x0f96e passes a hard 1.
 *
 * butmode (0x36f28) is butword & 3, the tag that says what kind of operand
 * the panel is collecting, and it is what the leading switch reads.  Tag 1
 * takes the press as a literal digit; tag 2 remaps it through opdigs, whose
 * fifth slot is the unreachable 'Z' because 5 is handled separately as 9 --
 * the walk excludes it before indexing.  Both write the digit into butnum
 * (0x32ffa), the one-character operand buffer that ButCatWord (0x1cfc0) later
 * concatenates; 0x1cdda is what puts a single digit there.
 *
 * `else if (n == 8) break;' in the first arm is the original's, redundant
 * though it is: without it the case has one bra to the break label, and the
 * image has two.  Case 2's arms are unbraced past the else, so the trailing
 * bra at 0x1cec4 is the switch body's own jump over the compare chain.
 *
 * The shifts are written as two steps because c168 has no immediate shift
 * past 8: `n << 12' sends the count through a register, which appears nowhere
 * in OMEGA.PRG, while the image has asl #4 / asl #8.  All eight split shift
 * pairs in the text are of this shape and there is not one constant shift
 * count in a register, so this may equally be a codegen rule rather than the
 * source's own; the bytes cannot tell them apart.
 *
 * Flags: the region's baseline plus c068 -Z -j and as68 -X, with as68 -r
 * dropped.  -j gives the second switch's `jmp' to its real default, -X then
 * stops pass1a shortening any branch that spans the label that jmp names --
 * which is exactly the five word-encoded bra's at 0x1cf1a, 0x1cf34, 0x1cf4e,
 * 0x1cf66 and 0x1cf7e, while the default's own break at 0x1cf88 sits past
 * that label and stays short.  -Z makes the zero case compare like the rest.
 */
#include "portab.h"

EXTERN UWORD butword;			/* 0x36f22, the instruction being built */
EXTERN WORD butmode;			/* 0x36f28, butword & 3, the operand tag */
EXTERN BYTE butnum[];			/* 0x32ffa, the operand's digit text */
EXTERN VOID butclr();			/* 0x1caa2, clear butword and butmode */
EXTERN WORD butfld();			/* 0x1cad4, butword & 3 */
EXTERN WORD butlevl();			/* 0x1ccda, how many fields are filled */
EXTERN VOID ButDigit();			/* 0x1cdda, put one digit in a buffer */

static BYTE opdigs[] = "7016Z2543";	/* 0x33026 */

VOID butadd(n)
WORD n;
{
	switch (butmode) {
	case 1:
		if (n >= 1 && n <= 7)
			ButDigit(butnum, n);
		else if (n == 8) {
			break;
		}
		break;
	case 2:
		if (n >= 1 && n <= 10 && n != 5) {
			ButDigit(butnum, opdigs[n - 1] - '0');
			n = 1;
		} else if (n == 5) {
			n = 9;
			ButDigit(butnum, n);
		}
		break;
	}
	if (butword > 0x84A0 && butword < 0x84BA) {
		butword = butword + n;
	} else {
		butword = butword >> 2 << 2;
		switch (butlevl(butword)) {
		case 0:
			butword = butword | (n << 4 << 8);
			break;
		case 1:
			butword = butword | (n << 1 << 8);
			break;
		case 2:
			butword = butword | (n << 5);
			break;
		case 3:
			butword = butword | (n << 2);
			break;
		default:
			butclr();
		}
	}
	butmode = butfld(butword);
}
