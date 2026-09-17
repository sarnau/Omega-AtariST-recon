/*
 * CHASSCR.C - the cybertank chassis designer screen, at
 * 0x0a08a..0x0a5a6 (1308 bytes), one link a6,#-2 frame, no tail gap.
 *
 * Reached only through the screen dispatcher's longword at 0x2c6ce; same
 * contract as dupscr/editscr (previous screen in, nxtscr out; the parameter
 * is never read).  Loads the "chassis" tile library, and per round
 * recomputes the credits left (crdok.c's budget: 1000 per clearance level,
 * 15000 from level ten, less the price of each of the five choices and of
 * each special item switched on), paints the screen, builds the dialog --
 * six category buttons captioned with parts[0..4].pt_title and
 * parts[5].pt_title plus "Specifications", all handled by dsnpage; eleven
 * list rows handled by dsnpick; the tank-info pane -- and runs menu 8.
 *
 * Data: 32 bytes at 0x31a1c, "chassis", "Specifications", "CREDITS".  The
 * pool goes on at 0x31a3c with "%s:", "Cost", "NO LIMIT", "  %d    ", "%4d",
 * which dsnpage 0xa5a6 and crdline 0xaa9c push: the file continues past
 * this function.
 *
 * The handlers dsnpage, crdline (dsnpage.c) and dsnpick (dsnpick.c) kept the
 * names coined here.  chasscr.c, dsnpage.c and dsnpick.c build as one file
 * under the union of their flags: probably one source file, in three pieces.
 *
 * COINED HERE: chasscr, dsnpage 0xa5a6, crdline 0xaa9c, dsnpick 0xaae2,
 * crdleft 0x3677e, cybpart 0x38f6f, cybspcl 0x38f74 (the design record at
 * cybname 0x38f66 with crdok.c's tr_part/tr_spcl offsets 9 and 14 -- the
 * image leas those addresses directly, so they are declared as arrays).
 *
 * Flags: c168 base plus -@memarra -@eqopidx -@idx2dld (crdok.c's set),
 * -@memchr for cybdsgn and -9 -@fold1 for parts[5].
 */
#include "portab.h"
#include "chasscr.h"
#include "commons.h"
#include "coords.h"
#include "curpane.h"
#include "design.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgnul.h"
#include "dsgscr.h"
#include "dsnpage.h"
#include "dsnpick.h"
#include "edcmds.h"
#include "fileact.h"
#include "menu.h"
#include "menucmd.h"
#include "mnubar.h"
#include "mnuitem.h"
#include "mnuitms.h"
#include "omega.h"
#include "pnltitl.h"
#include "scrdiss.h"
#include "scrflip.h"
#include "tdraw.h"
#include "tload.h"
#include "tsave.h"
#include "user.h"

WORD chasscr(n)
WORD n;
{
	WORD	i;

	TLoad(DISK_OPS, "chassis", TG_SCREEN);
	do {
		if (usrrec.ur_clr >= 10)
			crdleft = 15000;
		else
			crdleft = usrrec.ur_clr * 1000;
		for (i = 0; i < 5; i++)
			crdleft -= parts[i].pt_cost[cybdsgn.cybpart[i]];
		for (i = 0; i < 9; i++) {
			if (cybdsgn.cybspcl[i])
				crdleft -= parts[PART_SPECIAL].pt_cost[i];
		}
		setshow(0);
		Tdraw(AT(0), AT(0), TG_ALWAYS, AL_BACKDROP);
		Tdraw(AT(0), AT(0), TG_SCREEN, TL_BACKDROP);
		Tdraw(AT(77), AT_MID(12), TG_ALWAYS, AL_PLATE);
		Tdraw(AT(86), AT_MID(12), TG_ALWAYS, AL_PLATE);
		mnubar(4, MNU_DESK, MNU_CYBERTANK, MNU_CAPEDIT, MNU_CAPSULE);
		edreset();
		mnuitem(MB_CYBERTANK, CYB_CHASSIS, MA_DISABLE);
		mnuitms(MB_CAPEDIT, CED_UNDO, CED_EXPAND, MA_DISABLE);
		mnuitem(MB_CAPSULE, CAP_PRINT, MA_DISABLE);
		mnuitms(MB_CAPSULE, CAP_INCLUDE, CAP_VERIFY, MA_DISABLE);
		dlgnew();
		dlgadd(DI_BUTTON, AT(23), AT_MID(12),
		       parts[PART_CLASS].pt_title, DA_CALL, dsnpage, DS_ALT,
		       DA_COLOR, INK_LABEL, DA_CHOSEN, INK_CHOSEN,
		       DI_BUTTON, AT(32), AT_MID(12),
		       parts[PART_FUEL].pt_title, DA_CALL, dsnpage, DS_ALT,
		       DA_COLOR, INK_LABEL, DA_CHOSEN, INK_CHOSEN,
		       DI_BUTTON, AT(41), AT_MID(12),
		       parts[PART_DRIVE].pt_title, DA_CALL, dsnpage, DS_ALT,
		       DA_COLOR, INK_LABEL, DA_CHOSEN, INK_CHOSEN,
		       DI_BUTTON, AT(50), AT_MID(12),
		       parts[PART_WEAPON].pt_title, DA_CALL, dsnpage, DS_ALT,
		       DA_COLOR, INK_LABEL, DA_CHOSEN, INK_CHOSEN, DA_END);
		dlgadd(DI_BUTTON, AT(59), AT_MID(12),
		       parts[PART_SCANNER].pt_title, DA_CALL, dsnpage, DS_ALT,
		       DA_COLOR, INK_LABEL, DA_CHOSEN, INK_CHOSEN,
		       DI_BUTTON, AT(68), AT_MID(12),
		       parts[PART_SPECIAL].pt_title, DA_CALL, dsnpage, DS_ALT,
		       DA_COLOR, INK_LABEL, DA_CHOSEN, INK_CHOSEN,
		       DI_BUTTON, AT(14), AT_MID(12), "Specifications",
		       DA_CALL, dsnpage, DS_ALT, DA_COLOR, INK_LABEL,
		       DA_CHOSEN, INK_CHOSEN, DA_END);
		dlgadd(DI_RADIOGRP, 11,
		       DI_RADIO, AT(31), AT(10), 0L, DA_CALL, dsnpick,
		       DS_HIDDEN,
		       DI_RADIO, AT(35), AT(10), 0L, DA_CALL, dsnpick,
		       DS_HIDDEN,
		       DI_RADIO, AT(39), AT(10), 0L, DA_CALL, dsnpick,
		       DS_HIDDEN,
		       DI_RADIO, AT(43), AT(10), 0L, DA_CALL, dsnpick,
		       DS_HIDDEN,
		       DI_RADIO, AT(47), AT(10), 0L, DA_CALL, dsnpick,
		       DS_HIDDEN, DA_END);
		dlgadd(DI_RADIO, AT(51), AT(10), 0L, DA_CALL, dsnpick,
		       DS_HIDDEN,
		       DI_RADIO, AT(55), AT(10), 0L, DA_CALL, dsnpick,
		       DS_HIDDEN,
		       DI_RADIO, AT(59), AT(10), 0L, DA_CALL, dsnpick,
		       DS_HIDDEN,
		       DI_RADIO, AT(63), AT(10), 0L, DA_CALL, dsnpick,
		       DS_HIDDEN,
		       DI_RADIO, AT(67), AT(10), 0L, DA_CALL, dsnpick,
		       DS_HIDDEN,
		       DI_RADIO, AT(71), AT(10), 0L, DA_CALL, dsnpick,
		       DS_HIDDEN,
		       DI_PROC, dlgnul, DS_EXIT,
		       DI_PROC, tnkinfo, DA_END);
		pnltitl(AT(10), AT(12), 64, cybdsgn.cybname);
		pnltitl(AT(81), AT(12), 64, "CREDITS");
		crdline();
		dsnpage(6);
		dlgdraw(0);
		scrflip();
		nxtscr = NX_STAY;
		while (!nxtscr) {
			dlgrun(0L, 0L);
			menucmd(SCR_CHASSIS);
		}
	} while (nxtscr < 0);
	Tfree(TG_SCREEN);
	return (nxtscr);
}
