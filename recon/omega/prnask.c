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
#include "coords.h"
#include "curpane.h"
#include "dialog.h"
#include "dlglist.h"
#include "kbwait.h"
#include "pnltitl.h"
#include "prnask.h"
#include "scrcopy.h"
#include "scrdiss.h"
#include "scrflip.h"
#include "tdraw.h"
#include "tile.h"

WORD prnask(what)
BYTE *what;
{
	WORD	item;

	scrcopy();
	setshow((BYTE) -1);
	Tdraw(AT_MID(0), AT_MID(0), TG_ALWAYS, AL_BOX);
	pnltitl(AT_MID(-12), AT_MID(-44), 56, "OK to");
	pnltitl(AT_MID(-3), AT_MID(-44), 56, "Print");
	pnltitl(AT_MID(6), AT_MID(-44), 56, "%s?", what);
	dlgnew();
	dlgadd(DI_PROC, tnkinfo,
	       DI_BUTTON, AT_MID(3), AT_MID(20), "Cancel", DA_IMG, IMG_SHORT,
	       DA_COLOR, INK_LABEL, DS_CLOSE, DA_KEY, DK_ESC,
	       DI_BUTTON, AT_MID(-7), AT_MID(20), "Print", DA_IMG, IMG_SHORT,
	       DA_COLOR, INK_LABEL, DS_CLOSE, DA_KEY, 'p', DA_KEY2, DK_RETURN,
	       DA_END);
	abtwait();
	item = dlgrun(0L, 0L);
	scrflip();
	return (item == PA_PRINT);
}
