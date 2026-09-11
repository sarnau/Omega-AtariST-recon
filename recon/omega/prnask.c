/*
 * PRNASK.C - the "OK to Print <what>?" confirmation box, at 0x23ce4.
 *
 * One function, 308 bytes, between the rts at 0x23ce2 and the frame at
 * 0x23e18.  Its .data is the 30 bytes at 0x34448, which fill exactly the
 * gap between the previous module's literals and prnwait.c's first string
 * at 0x34466 -- so this is the whole module.
 *
 * Five call sites, each passing a caption for the thing about to be
 * printed: "Battlefield" (0x1942), the current tank's name at 0x38f66
 * (0x9c92), "Capsule" (0x9ffc), "Evaluation" (0x1f68c) and "Simulation"
 * (0x1fc42).  Each does jsr / addq #4,sp / beq -- addq to sp leaves the
 * flags alone, so they branch on this function's answer: non-zero means
 * go ahead and print.
 *
 * It copies the shown page, draws resource 40 centred, stacks the three
 * caption rows, builds a two-button dialog and runs it until dlgrun
 * returns.  The item stream is dlgadd's tag language (see 0xd1ea): 8 with
 * a long is the key/idle hook, 1 with x, y and a long is a button, 37
 * sets the word at item+26, 38 the byte at item+31, 21 sets flag bit 5,
 * 32 the byte at item+29, 33 the byte at item+30, 0 ends the list.  The
 * type-8 hook is item 0, "Cancel" item 1 and "Print" item 2, which is why
 * the answer is dlgrun() == 2.
 *
 * "Print" appears twice in .data because Alcyon pools no literals and the
 * source names it twice -- once as a caption row, once as a button label.
 *
 * Flags: the prnt group's baseline plus -W, which keeps the ext.w on the
 * (BYTE) -1 handed to setshow().  -v is load-bearing too (the Scc that
 * turns the final relational into a value), but it is already in the
 * group baseline.  -@pea is not needed here even though teamsel.c, which
 * pushes literals the same way, does need it.
 */
#include "portab.h"

EXTERN VOID scrcopy();			/* 0x29e16 -- shown page to the other */
EXTERN VOID setshow();			/* 0x29eca -- pick the drawn page */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID pnltitl();			/* 0x2389e -- framed panel with a caption */
EXTERN VOID dlgnew();			/* 0xd1c2 -- start a fresh item list */
EXTERN VOID dlgadd();			/* 0xd1ea -- "To many dialog items" */
EXTERN VOID abtwait();			/* 0x1575a -- swallow a pending stroke */
EXTERN WORD dlgrun();			/* 0xd530 -- one pass of the dialog loop */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID tnkinfo();			/* 0x1d93a */

WORD prnask(what)
BYTE *what;
{
	WORD	item;

	scrcopy();
	setshow((BYTE) -1);
	Tdraw(12000, 12000, 0, 40);
	pnltitl(11988, 11956, 56, "OK to");
	pnltitl(11997, 11956, 56, "Print");
	pnltitl(12006, 11956, 56, "%s?", what);
	dlgnew();
	dlgadd(8, tnkinfo,
	       1, 12003, 12020, "Cancel", 37, 42, 38, 209, 21, 32, 35,
	       1, 11993, 12020, "Print", 37, 42, 38, 209, 21, 32, 112, 33, 64,
	       0);
	abtwait();
	item = dlgrun(0L, 0L);
	scrflip();
	return (item == 2);
}
