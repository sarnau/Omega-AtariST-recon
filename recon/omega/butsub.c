/*
 * BUTSUB.C - "is a command part-built?", at 0x1d738.
 *
 * The AI editor's button panel assembles one tank-program instruction a
 * field at a time: every button press ORs its field into butword (0x36f22)
 * -- 0x1cf1e, 0x1cf38, 0x1cf52 and 0x1cf6a are the four OR-in sites -- and
 * the reset at 0x1caa2 clears it again.  ButCatWord (0x1cfc0, named by its
 * own fatal-error string "ButCatWord: Too Long") is what finally turns such
 * a word into text, which is where the "but...word" vocabulary comes from.
 *
 * butsub answers "is a word part-built", i.e. is the panel showing a
 * sub-menu rather than the top level.  Its three callers all read it that
 * way: 0xe736 sets the panel's vertical offset to 6 rather than 0, 0xe8e6
 * draws the partial command's title line (0xe570), and 0xe9e8 gates the
 * click handler at 0xe5cc.  0x1cab6 is the complement -- same global, arms
 * the other way round, and it loads instead of testing in place because it
 * is written as a truth test and not as `== 0'.
 *
 * The whole body is one conditional expression.  The trailing nop is its
 * signature; an if/else with two returns adds a dead bra (32 bytes) and a
 * bare `if (x == 0) return (FALSE); return ((BYTE) -1);' loses the nop
 * (28 bytes).  `== 0' rather than `!butword' is what puts tst.w in place of
 * a move.w load, and the (BYTE) -1 is the -W widening: move.b #-1,d0
 * followed by ext.w d0, against plain move.w #1,d0 for a bare relational.
 *
 * Flags: the group baseline plus -W.
 */
#include "portab.h"

EXTERN UWORD butword;			/* 0x36f22, the instruction being built */

BOOLEAN butsub()
{
	return (butword == 0 ? FALSE : (BYTE) -1);
}
