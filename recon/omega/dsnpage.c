/*
 * DSNPAGE.C - the chassis designer's page and credit line, at
 * 0x0a5a6..0x0aae2 (1340 bytes), two link a6 frames, no tail gap.
 *
 * dsnpage 0xa5a6 (1270 bytes) is the dialog procedure of the seven page
 * buttons chasscr.c adds -- parts[0..5].pt_title and
 * "Specifications" -- and chasscr calls it itself with 6 to open on the
 * specifications page.  It releases the previous page's button (dsnlast) and
 * presses the new one, clears the list area, and then either
 *   page 6: prints each of the five choices' caption and the name chosen;
 *   page 0..4: the category's caption centred, its one-line description,
 *     "Cost", one radio row per entry (the current choice checked), and a
 *     price cell per row through dsnpick.c's costshw, flagged "over" when
 *     choosing it would overspend -- not for the current choice, not "None";
 *   page 5, the special items: a check row per item, ticked when the
 *     design has it, the price flagged when an unticked item is too dear.
 * crdline 0xaa9c prints the credits left, or "NO LIMIT" from clearance ten.
 *
 * Names: dsnpage, crdline, crdleft, cybpart, cybspcl as chasscr.c spells
 * them, costshw 0xad62 as dsnpick.c defines it.  COINED HERE: dsnlast
 * 0x31530, the page shown last -- a data-section word read on the way in and
 * written on the way out, referenced nowhere else.
 *
 * The literals "%s:", "Cost", "NO LIMIT", "  %d    " at 0x31a3c sit between
 * chasscr.c's pool and dsnpick.c's "%4d".  chasscr.c + this + dsnpick.c build
 * as one 3420-byte file under the union of the three flag sets, byte-identical
 * and strong-clean: no flag conflicts on either side.
 *
 * Flags: c168 base plus -@memarra -@leftmd -@idx2dm -@bopvh -@right -@idxreg
 * -@rightnr -Q -M -@cvtbop -@vextop -@bopidx -@idxnest, dsnpick.c's set bar
 * -W and -@idxchar (inert here), and three new ones: -@idx2dmr (the column
 * of parts[i].pt_name[cybpart[i]] first), -@vzchar (`cybspcl[i] == 0' inside
 * && widened and compared) and -@bopvhk (8048 - strlen(s) * 2).
 */
#include "portab.h"
#include "chasscr.h"
#include "commons.h"
#include "colours.h"
#include "coords.h"
#include "design.h"
#include "dialog.h"
#include "dlgpoll.h"
#include "dsgscr.h"
#include "dsnpage.h"
#include "dsnpick.h"
#include "fillrec.h"
#include "omega.h"
#include "prntat.h"
#include "string.h"
#include "user.h"

VOID
dsnpage(page)
WORD	page;
{
	WORD	i;

	DLItem(CH_GROUP, DS_HIDDEN);
	DLItem(CH_GROUP, DC_DISABLED);
	dlgeach(CH_ROW, CH_ROWLAST, DA_TYPE, DI_RADIO);
	dlgeach(CH_ROW, CH_ROWLAST, DC_ON);
	DLItem(dsnlast, DC_DISABLED);
	DLItem(page, DS_DISABLED);
	fillrec(AT(20), AT(8), AT(76), AT(80), CLR_WHITE);
	if (page == 6) {
		for (i = 0; i < 5; i++) {
			prntat(AT(21) + 11 * i, AT(12), INK_HEADING, "%s:",
			    parts[i].pt_title);
			prntat(AT(26) + 11 * i, AT(20), INK_TEXT,
			    parts[i].pt_name[cybdsgn.cybpart[i]]);
		}
	} else {
		prntat(AT(20), AT(48) - strlen(parts[page].pt_title) * 2,
		    INK_HEADING, parts[page].pt_title);
		prntat(AT(25), AT(16), INK_HEADING, parts[page].pt_abbr);
		prntat(AT(25), AT(64), INK_HEADING, "Cost");
		if (page != 5) {
			DLItem(CH_GROUP, DM_RUN, cybdsgn.cybpart[page] + 1);
			for (i = 0; i < parts[page].pt_cnt; i++) {
				DLItem(CH_GROUP + i + 1, DA_TEXT,
				    parts[page].pt_name[i]);
				DLItem(CH_GROUP + i + 1, DA_PAD,
				    CH_LABELW
				    - strlen(parts[page].pt_name[i]));
				costshw(page, i, crdleft + parts[page].pt_cost[cybdsgn.cybpart[page]] - parts[page].pt_cost[i] < 0 && i && cybdsgn.cybpart[page] != i);
			}
			dlgeach(CH_ROW, CH_GROUP + parts[page].pt_cnt,
			    DC_HIDDEN);
		} else {
			dlgeach(CH_ROW, CH_ROWLAST, DA_TYPE, DI_CHECK);
			for (i = 0; i < parts[page].pt_cnt; i++) {
				DLItem(CH_GROUP + i + 1, DA_TEXT,
				    parts[page].pt_name[i]);
				DLItem(CH_GROUP + i + 1, DA_PAD,
				    CH_LABELW
				    - strlen(parts[page].pt_name[i]));
				if (cybdsgn.cybspcl[i])
					DLItem(CH_GROUP + i + 1, DS_ON);
				costshw(page, i, crdleft - parts[page].pt_cost[i] < 0 && cybdsgn.cybspcl[i] == 0);
			}
			dlgeach(CH_ROW, CH_GROUP + parts[page].pt_cnt,
			    DC_HIDDEN);
		}
	}
	dsnlast = page;
}

VOID
crdline()
{
	prntat(AT(90), AT(29), INK_TEXT,
	    usrrec.ur_clr >= 10 ? "NO LIMIT" : "  %d    ", crdleft);
}
