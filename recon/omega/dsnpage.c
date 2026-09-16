/*
 * DSNPAGE.C - the chassis designer's page and credit line, at
 * 0x0a5a6..0x0aae2 (1340 bytes), two link a6 frames, no tail gap.
 *
 * dsnpage 0xa5a6 (1270 bytes) is the dialog procedure of the seven page
 * buttons chasscr.c adds -- parts[0..4].pt_title, spitem.pt_title and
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

typedef struct {
	BYTE	ur_clr;			/* the clearance level, 1..10 */
	BYTE	ur_name[9];		/* the employee name, "Fred" */
	BYTE	ur_pass[10];		/* the password */
} USRREC;			/* the 20 bytes on the user ID disk */

typedef struct {
	LONG	pt_title;			/* 0  "Tank Class", "Special Items" */
	LONG	pt_abbr;			/* 4  the one-line caption */
	BYTE	pt_cnt;				/* 8  live entries in pt_name and pt_cost */
	BYTE	pt_pad9;
	LONG	pt_name[11];		/* 10 "None", "Cougar X", ... */
	WORD	pt_cost[11];		/* 54 what each one costs in credits */
} PART;

EXTERN PART parts[];			/* 0x31340 */
EXTERN WORD dsnlast;			/* 0x31530 */
EXTERN USRREC usrrec;			/* 0x357ce -- omega.c */
EXTERN WORD crdleft;			/* 0x3677e */
EXTERN BYTE cybpart[];			/* 0x38f6f */
EXTERN BYTE cybspcl[];			/* 0x38f74 */
EXTERN VOID costshw();			/* 0xad62 */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN VOID dlgeach();			/* 0xd906 */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN WORD strlen();			/* 0x2fd64 */

VOID
dsnpage(page)
WORD	page;
{
	WORD	i;

	DLItem(7, 17);
	DLItem(7, 24);
	dlgeach(8, 18, 43, 3);
	dlgeach(8, 18, 26);
	DLItem(dsnlast, 24);
	DLItem(page, 16);
	fillrec(8020, 8008, 8076, 8080, 1);
	if (page == 6) {
		for (i = 0; i < 5; i++) {
			prntat(8021 + 11 * i, 8012, 22, "%s:", parts[i].pt_title);
			prntat(8026 + 11 * i, 8020, 16, parts[i].pt_name[cybpart[i]]);
		}
	} else {
		prntat(8020, 8048 - strlen(parts[page].pt_title) * 2, 22, parts[page].pt_title);
		prntat(8025, 8016, 22, parts[page].pt_abbr);
		prntat(8025, 8064, 22, "Cost");
		if (page != 5) {
			DLItem(7, 4, cybpart[page] + 1);
			for (i = 0; i < parts[page].pt_cnt; i++) {
				DLItem(7 + i + 1, 39, parts[page].pt_name[i]);
				DLItem(7 + i + 1, 42, 16 - strlen(parts[page].pt_name[i]));
				costshw(page, i, crdleft + parts[page].pt_cost[cybpart[page]] - parts[page].pt_cost[i] < 0 && i && cybpart[page] != i);
			}
			dlgeach(8, 7 + parts[page].pt_cnt, 25);
		} else {
			dlgeach(8, 18, 43, 4);
			for (i = 0; i < parts[page].pt_cnt; i++) {
				DLItem(7 + i + 1, 39, parts[page].pt_name[i]);
				DLItem(7 + i + 1, 42, 16 - strlen(parts[page].pt_name[i]));
				if (cybspcl[i])
					DLItem(7 + i + 1, 18);
				costshw(page, i, crdleft - parts[page].pt_cost[i] < 0 && cybspcl[i] == 0);
			}
			dlgeach(8, 7 + parts[page].pt_cnt, 25);
		}
	}
	dsnlast = page;
}

VOID
crdline()
{
	prntat(8090, 8029, 16, usrrec.ur_clr >= 10 ? "NO LIMIT" : "  %d    ", crdleft);
}
