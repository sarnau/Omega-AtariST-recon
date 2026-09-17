/*
 * MAINSCR.C - the main office screen, at 0x1ddba.
 *
 * One function, 686 bytes, one link a6,#-4 frame and no tail gap: 0x1ddb8 is
 * the rts of the function above and 0x1e068 is the next link.  Its .data is
 * the 46 bytes at 0x33070 through 0x3309d -- "mainscr", "messages" and seven
 * newline literals -- which is exactly what this file emits, in this order.
 *
 * It is the hub the screen dispatcher at 0x2c536 returns to.  Its single
 * caller is that dispatcher's case 2 (0x2c664), and case 2 is also where the
 * table's out-of-range arm lands, so an unrecognised screen code comes here
 * too.  The parameter is the screen the player came from, and 1 -- the title
 * screen at 0x14396, the table's case 1 -- is the only value that prints the
 * opening letter; every other arrival repaints the screen and goes straight
 * into the dialog loop.
 *
 * WHAT IT DRAWS.  The "mainscr" tile library into slot 2 and the MESSAGES.BTX
 * text resource into group 8, then the standard battle-screen furniture:
 * backdrop tile 41 out of slot 0, frame 0 out of slot 2, and mnubar(4, 0, 1,
 * 2, 3) -- the same five-item bar simstrt.c builds.  A clearance of 10 or more
 * enables menu 2's items 2 and 3.  The dialog list is the minimal one:
 * dlgadd(8, dlgnul, 20, 8, tnkinfo, 0), the same prefix simset.c opens with.
 *
 * THE LETTER.  Twenty blank lines scrolled through the pane with txtprt("\n")
 * and txtnopg() -- simstrt.c's own preamble -- then, on arrival from the title
 * screen, BTX messages 0, 1 and 2 one to a line, message 3 followed by
 * " %s,\n\n\n" with the employee's name, one of messages 5..7, two spaces,
 * message 4, one of messages 41..86, and a rule across the pane.  The `0 + i'
 * on the first block is in the original as written -- move #0,d0 / add -2(a6),
 * d0 -- and reads as the base of that message block spelled out beside the 3,
 * the 4, the 5 and the 41 of the ones below it.
 *
 * THE TICKER.  newstim is stamped with timrd() and newsdly set to 600 * (rand(5)
 * + 1) -- three to fifteen seconds of the 200 Hz clock -- and 0x1e068, the
 * procedure this screen hands dlgrun, prints another random message and
 * reseeds both whenever timrd() - newstim passes newsdly.  Coming from anywhere
 * but the title screen newsdly is zero, so the first idle call fires at once.
 *
 * THE OUTER LOOP.  nxtscr < 0 means "repaint and stay here": the do/while
 * sends control back to the setshow(0) at 0x1ddf0, past the resource loads and
 * past first, so the letter is printed once per visit and not once per repaint.
 *
 * NAMES.  Six coined here; the rest are committed.
 *   mainscr  0x1ddba  this function, after the resource it loads -- "mainscr"
 *                     at 0x33070, the game's MAINSCR.TLB.  That is the same
 *                     relation promo() has to "promo" and credits() to
 *                     "credits"; the name is a string in the image, not the
 *                     file's.
 *   txtmsg   0x3b02   print one BTX text into the scrolling pane: the resource
 *                     fetch at 0x2dd10 ("invalid text id (%d,%d/%d)", 0x35a20)
 *                     into a 330-byte frame buffer, strlen against 320 with
 *                     Error("String too long %d/%d") behind it, then the pane's
 *                     raw put at 0x396c.  Same txt* family as txtopen/txtprt.
 *   txtrule  0x3c56   the rule this letter ends on: scrback()/setshow((BYTE) -1)
 *                     around a newline when the pane is mid-line, the page-break
 *                     check at 0x3d6a, fillrec(y, x, y + 1, x + 4 * cols,
 *                     colour ^ 1) -- a full-width bar on the current line --
 *                     and one more newline.
 *   dlgend   0xd86a   the teardown twin of dlgnew: message 6 to every item
 *                     through the item walker at 0xd906, then the list's live
 *                     flag at 0x36a84 cleared.  It sits directly above DLItem
 *                     (0xd890) and has twelve call sites.
 *   newstim   0x36f2c  when the last ticker message was printed (LONG).
 *   newsdly   0x36f30  how long to wait for the next one (LONG).  This function
 *                     seeds both; 0x1e068 is the only other place either is
 *                     touched, and it compares timrd() - newstim against newsdly.
 *
 * prtnews 0x1e068 is PROVISIONAL: it had no committed name when this file
 * was written.
 * mainmnu 0x1f424 is the operations-menu handler opensim.c, prnsim.c and
 * resume.c all describe by address; the name is a prior round's report and is
 * not registered, so it too is provisional.  Neither reaches the bytes -- both
 * are relocated call targets.
 *
 * Flags: the region's base set plus four.
 *   -c  (c068) first is a char at the odd frame offset -3, packed against i.
 *   -X  the two `k + rand(n)' sums keep the call's result in d1 -- move.l
 *       d0,d1 / move.w #k,d0 / add.w d1,d0 -- instead of pushing and popping
 *       it.  Without it the module is 684 bytes with 4 unmasked mismatches.
 *   -n  keeps the ext.l after the muls: canon.c retypes INT2L(X*Y) long and
 *       drops the widening, and the original does not.  Without it, 31.
 *   -@mulvh  NEW, and the only new one: fr_mult's twin of -@bopvh.  See below.
 */
#include "portab.h"
#include "btxres.h"
#include "commons.h"
#include "colours.h"
#include "coords.h"
#include "curpane.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgnul.h"
#include "dlgpoll.h"
#include "fileact.h"
#include "mainmnu.h"
#include "mainscr.h"
#include "menu.h"
#include "mnubar.h"
#include "mnuitms.h"
#include "omega.h"
#include "rand.h"
#include "scrdiss.h"
#include "scrflip.h"
#include "tdraw.h"
#include "timrd.h"
#include "tload.h"
#include "tsave.h"
#include "txtpane.h"
#include "txtrule.h"
#include "user.h"

/*
 * This file's own bss (c068 -G), in the image's order: 0x36f2a..0x36f36.
 * The run's other users (rdtnk.c, ldtnk.c, simstrt.c,
 * rdbatl.c, resume.c) read it through mainscr.h.
 */
WORD tnkfnd;			/* 0x36f2a -- the tank the loaders are on */
LONG newstim;			/* 0x36f2c -- when the last one was printed */
LONG newsdly;			/* 0x36f30 -- how long until the next */
BYTE savclr;			/* 0x36f34 -- the clearance the file was saved at */

WORD mainscr(n)
WORD n;
{
	WORD	i;
	BYTE	first;

	TLoad(DISK_OPS, "mainscr", TG_PANEL);
	btx_load(DISK_OPS, "messages", BTX_TEXT);
	first = (BYTE) -1;
	do {
		setshow(0);
		Tdraw(AT(0), AT(0), TG_ALWAYS, AL_BACKDROP);
		Tdraw(AT(0), AT(0), TG_PANEL, TL_BACKDROP);
		mnubar(4, MNU_DESK, MNU_EMPLOYEE, MNU_SIMULATE, MNU_DESIGN);
		if (usrrec.ur_clr >= 10)
			mnuitms(MB_EMPLOYEE, EMP_EVAL, EMP_CONTINUE,
			    MA_DISABLE);
		scrflip();
		dlgnew();
		dlgadd(DI_PROC, dlgnul, DS_EXIT,
		       DI_PROC, tnkinfo, DA_END);
		if (first) {
			first = 0;
			txtopen(AT(14), AT(8), 20, 36, CLR_WHITE);
			for (i = 0; i < 20; i++) {
				txtprt("\n");
				txtnopg();
			}
			if (n == SCR_LOGIN) {
				for (i = 0; i < 3; i++) {
					txtmsg(BTX_TEXT, MS_BANNER + i);
					txtprt("\n");
				}
				txtprt("\n\n");
				txtmsg(BTX_TEXT, MS_HELLO);
				txtprt(" %s,\n\n\n", usrrec.ur_name);
				txtmsg(BTX_TEXT,
				    MS_GREETING + rand(MS_NGREETING));
				txtprt("  ");
				txtmsg(BTX_TEXT, MS_REMEMBER);
				txtprt("\n\n");
				txtmsg(BTX_TEXT, MS_MOTTO + rand(MS_NMOTTO));
				txtprt("\n\n");
				txtrule();
				newsdly = 600 * (rand(5) + 1);
			} else {
				newsdly = 0;
			}
			newstim = timrd();
		}
		nxtscr = NX_STAY;
		while (!nxtscr) {
			dlgrun(0L, prtnews);
			mainmnu();
		}
		dlgend();
	} while (nxtscr < 0);
	btx_release(8);
	Tfree(TG_PANEL);
	return (nxtscr);
}

/*
 * PRTNEWS.C - the news item the main screen prints while it waits, at
 * 0x1e068.
 *
 * One function, 200 bytes, link a6,#0 and no tail gap.  It is the idle
 * handler the dialog at 0x1ddba hands to dlgrun (0xd530): 0x1e018 is
 * `dlgrun(0L, prtnews)' and this is the only reference to the address, so
 * the whole of this module is reached from that one call.  0x1ddba is
 * still being reconstructed in parallel, so the name for it below is not
 * settled and is not used here.
 *
 * The two functions belong to one source file.  Their string literals run
 * without a gap -- 0x33070 "mainscr" through 0x3309a "\n\n" is 0x1ddba's,
 * 0x3309e "\n" and 0x330a0 "\n\n" are this one's, and the next literal,
 * 0x330a4 "Out of memory", is ldtnk's at 0x1e1fc -- so this function is
 * the last in its module and the module ends at 0x1e130, where rdsim2
 * begins.  Building it alone is what verifies here; it has to be appended
 * to 0x1ddba's file when that one lands.
 *
 * WHAT IT DOES.  Every eight to forty seconds of the 75 Hz clock it prints
 * one wire story or one OSI memo into the scrolling text pane and rules a
 * line under it.  The two id ranges are MESSAGES.BTX's own: 8..29 are the
 * datelined news items ("Austin, Texas (GJN) -- OSI announces...") and
 * 30..40 are the memos ("OSI Memo 11/3826: ..."), 22 and 11 entries, which
 * is exactly what rand(22) and rand(11) span.  Group 8 is "messages": the
 * caller opens it with btx_load(1, "messages", 8) at 0x1dde2 -- btxres.c's
 * signature -- and releases it with btx_release(8) at 0x1e04a.
 *
 * It always returns -1, in a word, so the dialog never stops on its
 * account; the caller ends on 0x390bc instead.
 *
 * NAMES.  Five are coined, none of them attested by a string in the image.
 *   prtnews  0x1e068  this function.  Not named for the screen it serves:
 *                     the file it shares is the main screen's, and 0x1ddba
 *                     is the screen.
 *   txtmsg   0x3b02   the text pane's second printf, four functions below
 *                     txtprt (0x3a9c) in the same module: it fetches text
 *                     (group, id) through 0x2dd10 -- whose error string at
 *                     0x35a20 is "invalid text id (%d,%d/%d)" -- into a
 *                     320-byte buffer, checks the length against 320 with
 *                     txtprt's own "String too long %d/%d" (0x30f36) and
 *                     hands the buffer to the pane's put-string at 0x396c.
 *                     So it is txtprt for a resource string rather than a
 *                     format, and takes (group, id).
 *   txtrule  0x3c56   in the same module, eight bytes past txtnopg.  It
 *                     saves the drawn page (0x29f0c), setshow(-1), and
 *                     fillrec(y, x, y + 1, x + w, colour ^ 1) with y the
 *                     pane's current line -- 0x364cc + 4 * 0x364d4 + 1 --
 *                     so it paints one scan line the width of the pane in
 *                     the inverse of the pane's colour: a rule under what
 *                     was just printed.  0x1ddba calls it after its banner
 *                     and this function after each item.
 *   newstim  0x36f2c  LONG, the tick the last item was printed at.  Next
 *                     to tnkfnd (0x36f2a), and written by 0x1e004 as well.
 *   newsdly  0x36f30  LONG, the ticks to wait for the next one.  0x1dffe
 *                     clears it to print immediately and 0x1dfee sets it
 *                     with the same expression this function does.
 * Both globals are written only by this function and by 0x1ddba, so in the
 * original they are almost certainly plain definitions in the shared file
 * rather than the EXTERNs this standalone build needs.  Either way the
 * instruction is an absolute long and the bytes are the same.
 *
 * FLAGS.  The region's base set with -X, -n and -@mulvh; -p, -v, -C, c068
 * -s, as68 -q and optimize -a are load-bearing too, and dropping any other
 * flag of the set leaves the 200 bytes unchanged.
 *   -X    `30 + rand(11)': the call's result is moved to d1 and the
 *         constant loaded into d0, where without it the result is pushed
 *         and popped.  Both arms need it.
 *   -n    the product is widened to long with an ext.l.  Without it c168
 *         treats the muls.w result as already long and stores it straight.
 *         drwmove.c is compiled -n for the same reason.
 *   -@mulvh  new, and described in the report: `600 * (rand(5) + 1)' keeps
 *         the call's result in d1 instead of on the stack.
 * The two sums are written constant-first -- `30 + rand(11)', not
 * `rand(11) + 30' -- and the product 600 * (...) likewise, or 600 becomes
 * the immediate of the muls.
 */

WORD prtnews()
{
	if (timrd() - newstim > newsdly) {
		txtnopg();
		txtprt("\n");
		if (rand(2))
			txtmsg(BTX_TEXT, MS_MEMO + rand(MS_NMEMO));
		else
			txtmsg(BTX_TEXT, MS_NEWS + rand(MS_NNEWS));
		txtprt("\n\n");
		txtrule();
		newstim = timrd();
		newsdly = 600 * (rand(5) + 1);
	}
	return (-1);
}
