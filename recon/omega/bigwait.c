/*
 * BIGWAIT.C - the six-line message box that waits for a key, at 0x23c98.
 *
 * One function, 76 bytes, between the rts at 0x23c96 and the frame at
 * 0x23ce4.  It is the last of four box routines in a row:
 *
 *	0x23abc  msgbox (a,b,c,d)      four lines, 7 apart, 11976..11997
 *	0x23b68  msgwait(a,b,c,d)      msgbox + kbwait, the one everybody calls
 *	0x23bac  bigbox (a,b,c,d,e,f)  six lines, 5 apart, 11976..12001
 *	0x23c98  bigwait(a,b,c,d,e,f)  this file
 *
 * bigwait is a copy of msgwait widened to six lines, and the copy was never
 * finished: it still calls msgbox, not bigbox, so its fifth and sixth
 * strings are pushed and dropped.  Nothing ever noticed, because a scan of
 * text+data for the 32-bit value 0x23c98 and for 0x23bac finds no
 * occurrence of either - both six-line routines are dead code, while
 * msgwait has 13 call sites and msgbox 7.  That is why the bug survived,
 * and why this file reproduces the call to msgbox verbatim.
 *
 * kbwait is 0x15792: abtwait(); while (!kbchk()) vblwait(); abtwait();
 * built out of the two primitives prnwait.c already names, kbchk 0x15732
 * and abtwait 0x1575a.
 *
 * Flags: the group baseline plus -W, exactly the pairing prnwait.c and
 * teamsel.c document - -W is the ext.w on the (BYTE) -1 pushed to
 * setshow(), which -b would otherwise drop.  Without it the function is
 * 74 bytes.
 */
#include "portab.h"

EXTERN VOID scrcopy();			/* 0x29e16 -- copy the shown page to the other */
EXTERN VOID setshow();			/* 0x29eca -- pick the drawn page */
EXTERN VOID msgbox();			/* 0x23abc -- framed box of up to four lines */
EXTERN VOID kbwait();			/* 0x15792 -- drain, wait for a stroke, drain */
EXTERN VOID scrflip();			/* 0x29d6c */

VOID bigwait(l1, l2, l3, l4, l5, l6)
BYTE	*l1;
BYTE	*l2;
BYTE	*l3;
BYTE	*l4;
BYTE	*l5;
BYTE	*l6;
{
	scrcopy();
	setshow((BYTE) -1);
	msgbox(l1, l2, l3, l4, l5, l6);
	kbwait();
	scrflip();
}
