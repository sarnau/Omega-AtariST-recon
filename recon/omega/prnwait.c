/*
 * PRNWAIT.C - the printer-not-ready prompt, at 0x23f14.
 *
 * One function, 198 bytes, between the rts at 0x23f12 and the frame at
 * 0x23fdc.  It belongs to the prnt module that starts at 0x23ea8: that
 * function calls prninit(), zeroes the page and line counters at 0x36fb0
 * and 0x36fb2 and clears this file's prnquit, so prnquit is the flag that
 * says the user has already cancelled this prnt job.
 *
 * Both call sites are in the string printer at 0x24124, which walks a
 * buffer with
 *
 *	while (*p && prnwait())
 *		prnout(*p++);
 *	if (prnwait())
 *		prnout('\n');
 *
 * so a FALSE answer stops the job and a TRUE one means the printer took
 * the character.  That is the whole contract: poll prnready() for 3.6
 * seconds (720 ticks of timrd(), the same unit opening.c counts), and if
 * it never comes ready put the box up and wait for either the printer or
 * a keystroke.  Once the user strikes a key prnquit latches, and every
 * later call returns FALSE without asking again.
 *
 * The three strings are the module's whole .data: 50 bytes that land at
 * 0x34466, 0x34476 and 0x34482, which is exactly the order and padding
 * this file emits.  The third argument to msgbox is the box's third line,
 * left blank so "Any stroke to cancel." sits on the fourth.
 *
 * Flags: the group baseline plus -W and -1, the pairing ldfont.c already
 * documents.  -W is the ext.w on the (BYTE) -1 pushed to setshow(); -1 is
 * the three (BYTE) -1 returns, which are a bare move.b because a BYTE
 * function's return value needs no promotion.  Either flag alone misses
 * half the sites.
 */
#include "portab.h"
#include "kbwait.h"
#include "msgbox.h"
#include "prnopen.h"
#include "prnwait.h"
#include "scrcopy.h"
#include "scrdiss.h"
#include "scrflip.h"
#include "strlib.h"
#include "timrd.h"

BYTE prnwait()
{
	LONG	quitat;

	if (prnquit)
		return (FALSE);
	if (!prnready()) {
		quitat = timrd() + 720;
		while (quitat >= timrd())
			if (prnready())
				return ((BYTE) -1);
		scrcopy();
		setshow((BYTE) -1);
		msgbox("The printer is", "not ready!", 0L,
		       "Any stroke to cancel.");
		while (!kbchk() && !prnready())
			;
		abtwait();
		scrflip();
		if (prnready())
			return ((BYTE) -1);
		prnquit = (BYTE) -1;
		return (FALSE);
	}
	return ((BYTE) -1);
}
