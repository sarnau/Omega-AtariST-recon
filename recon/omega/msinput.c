/*
 * MSINPUT.C - the input-device forwarder layer, 0x1c96c..0x1c9f6.
 *
 * Seven functions, 138 bytes, each of them link a6,#0 / push the arguments
 * through unchanged / jsr one address / unlk / rts, with no gap anywhere in
 * the run and none at either end: 0x1c96a is wrtstat's rts and 0x1c9f6 is
 * rdbut's link (butinit.c).  They are named aliases of the kind clrtnks.c
 * documents, and clrtnks.c already lists the bottom four by address as its
 * own precedent.
 *
 * Every one wraps a routine of the mouse/keyboard group at 0x2b962..0x2c512,
 * and the layer is the only way in for two of them -- mouflag (0x2bb5e) and
 * stubc (0x2c512) have exactly one caller each in the whole image, and it is
 * the forwarder here.  Three clients use the layer: kbchk (0x15732),
 * abtwait (0x1575a) and the dialog event loop below dlgrun (0xd5aa), and
 * abtwait reaches keyget, kbd_stat and mouschk only through it, never
 * directly.  That is what makes the run one file rather than seven.
 *
 * msclick is not coined: committed slddrag.c and sldhit.c both declare
 * EXTERN BYTE msclick() and call msclick(&my, &mx).  The other six names are
 * coined for their role at the call sites rather than after the routine each
 * forwards to, because those names belong to the layer below.  joychk is the
 * weak one: the bytes prove only that kbchk counts a third input source
 * beside keyboard and mouse, that abtwait drains it last, and that on this
 * machine it is one of scrsave.c's do-nothing stubs.
 *
 * PINNING.  Each of these functions on its own is deeply ambiguous -- a
 * fourteen-byte forwarder's masked skeleton matches nine addresses in the
 * text, and a twenty-four-byte one matches three.  The 138-byte module is
 * unique.  Keeping them in one file is what makes the coverage check able to
 * place them at all; split into seven modules they would all need pinning.
 *
 * NOT DISTINGUISHABLE FROM THE OBJECT: VOID f() { g(); } assembles to the
 * same bytes as WORD f() { return (g()); } in every one of these.  The
 * return form is written where the callers demonstrably use the value.
 *
 * Flags: the group baseline.  Only c068 -s is load-bearing -- without it
 * every frame becomes link a6,#-4, the reserved (sp) argument slot -- except
 * that -k gives getmous its lea 10(sp),sp stack pop.
 */
#include "portab.h"

EXTERN WORD mouschk();			/* 0x2b962 -- take a pending click, else moupos */
EXTERN BYTE mouclik();			/* 0x2ba7e -- position, TRUE on a click */
EXTERN VOID moupos();			/* 0x2bb2e -- where the pointer is now */
EXTERN BOOLEAN mouflag();		/* 0x2bb5e -- a click flag is unconsumed */
EXTERN WORD kbd_stat();			/* 0x2bc8c -- Bconstat(2) after a VBL poll */
EXTERN WORD keyget();			/* 0x2bcb0 -- wait for a stroke, translate it */
EXTERN WORD stubc();			/* 0x2c512 -- return (0); */

WORD getmous(mask, yp, xp)
BYTE mask;
WORD *yp;
WORD *xp;
{
	return (mouschk(mask, yp, xp));
}

BYTE msclick(yp, xp)
WORD *yp;
WORD *xp;
{
	return (mouclik(yp, xp));
}

VOID mspos(yp, xp)
WORD *yp;
WORD *xp;
{
	moupos(yp, xp);
}

BOOLEAN mouchk()			/* 0x1c9be */
{
	return (mouflag());
}

WORD kbstat()				/* 0x1c9cc */
{
	return (kbd_stat());
}

WORD kbget()				/* 0x1c9da */
{
	return (keyget());
}

WORD joychk()				/* 0x1c9e8 */
{
	return (stubc());
}
