/*
 * BUTSKIP.C - how many extra program bytes one command-button line covers,
 * at 0x1d394.
 *
 * The command pane renders one line of the tank program per grid cell.  The
 * routine at 0x1d1c0 turns the byte at a given offset of the program text
 * (reached through the pointer at 0x392a2) into the string that cell shows,
 * and it consumes a variable number of bytes doing it: one for a bare
 * opcode, three when an operand follows, five for the two-operand 0xfb form.
 * Nothing is handed back to say how many, so the caller asks this routine
 * instead.  Each operand appended by 0x1cfc0 -- ButCatWord, which names
 * itself in the "ButCatWord: Too Long" it passes to the alert at 0x15be4 --
 * is separated from what precedes it by a single space, so the separators in
 * the finished string count the operands, and each operand is two bytes.
 *
 * Both call sites use it exactly that way: 0x0e98c, the pane redraw, once
 * per grid cell, and 0x1d7b0, the cursor step, each do
 *
 *	i += butskip(<the line built for i>);
 *	i++;
 *
 * so the value returned is the instruction's length less its opcode byte.
 * A line with no separator is a one-byte instruction and gives 0.  The zero
 * case is written out rather than left to the shift, which would give 0
 * anyway; the original tests first, and the ?: is what puts the nop before
 * the unlk.  Spelling it as an if/else with two returns costs a second,
 * dead, bra.
 *
 * The strcpy() sits inside the loop rather than above it.  That is where the
 * original has it: hoisting it keeps the size at 104 but moves the call in
 * front of the two clr.w's, so the bytes differ from 0x1d39c on.
 *
 * The loop runs to i <= strlen(s), so it also reads the terminating NUL;
 * harmless, since only ' ' is counted.
 */
#include "portab.h"

EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN WORD strlen();			/* 0x2fd64 */

WORD butskip(s)
BYTE *s;
{
	WORD i;
	WORD n;
	BYTE buf[32];

	n = 0;
	for (i = 0; i <= strlen(s); i++) {
		strcpy(buf, s);
		if (buf[i] == ' ')
			n++;
	}
	return (n == 0 ? 0 : n * 2);
}
