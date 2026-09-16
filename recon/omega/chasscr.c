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
 * spitem.pt_title plus "Specifications", all handled by dsnpage; eleven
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
 * Flags: c168 base plus -@memarra -@eqopidx -@idx2dld (crdok.c's set).
 */
#include "portab.h"
#include "menu.h"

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

EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID pnltitl();			/* 0x2389e */
EXTERN VOID mnubar();			/* 0x237a8 */
EXTERN VOID mnuitem();			/* 0x2271a */
EXTERN VOID mnuitms();			/* 0x22778 */
EXTERN VOID edreset();			/* 0x914e */
EXTERN VOID menucmd();			/* 0x9ad0 */
EXTERN VOID dlgnew();			/* 0xd1c2 */
EXTERN VOID dlgadd();			/* 0xd1ea */
EXTERN VOID dlgdraw();			/* 0xd4b4 */
EXTERN VOID dlgrun();			/* 0xd530 */
EXTERN VOID tnkinfo();			/* 0x1d93a */
EXTERN VOID dlgnul();			/* 0x22860 */
EXTERN VOID dsnpage();			/* 0xa5a6 */
EXTERN VOID crdline();			/* 0xaa9c */
EXTERN VOID dsnpick();			/* 0xaae2 */

EXTERN PART parts[];			/* 0x31340 */
EXTERN PART spitem;			/* 0x314bc */
EXTERN USRREC usrrec;			/* 0x357ce -- omega.c */
EXTERN WORD crdleft;			/* 0x3677e */
EXTERN BYTE cybname[];			/* 0x38f66 */
EXTERN BYTE cybpart[];			/* 0x38f6f */
EXTERN BYTE cybspcl[];			/* 0x38f74 */
EXTERN WORD nxtscr;			/* 0x390bc */

WORD chasscr(n)
WORD n;
{
	WORD	i;

	TLoad(1, "chassis", 1);
	do {
		if (usrrec.ur_clr >= 10)
			crdleft = 15000;
		else
			crdleft = usrrec.ur_clr * 1000;
		for (i = 0; i < 5; i++)
			crdleft -= parts[i].pt_cost[cybpart[i]];
		for (i = 0; i < 9; i++) {
			if (cybspcl[i])
				crdleft -= spitem.pt_cost[i];
		}
		setshow(0);
		Tdraw(8000, 8000, 0, 41);
		Tdraw(8000, 8000, 1, 0);
		Tdraw(8077, 12012, 0, 15);
		Tdraw(8086, 12012, 0, 15);
		mnubar(4, 0, 6, 7, 8);
		edreset();
		mnuitem(2, 5, MA_DISABLE);
		mnuitms(3, 1, 10, MA_DISABLE);
		mnuitem(4, 7, MA_DISABLE);
		mnuitms(4, 3, 5, MA_DISABLE);
		dlgnew();
		dlgadd(1, 8023, 12012, parts[0].pt_title, 34, dsnpage, 22, 38, 209, 42, 210,
		       1, 8032, 12012, parts[1].pt_title, 34, dsnpage, 22, 38, 209, 42, 210,
		       1, 8041, 12012, parts[2].pt_title, 34, dsnpage, 22, 38, 209, 42, 210,
		       1, 8050, 12012, parts[3].pt_title, 34, dsnpage, 22, 38, 209, 42, 210,
		       0);
		dlgadd(1, 8059, 12012, parts[4].pt_title, 34, dsnpage, 22, 38, 209, 42, 210,
		       1, 8068, 12012, spitem.pt_title, 34, dsnpage, 22, 38, 209, 42, 210,
		       1, 8014, 12012, "Specifications", 34, dsnpage, 22, 38, 209, 42, 210,
		       0);
		dlgadd(2, 11,
		       3, 8031, 8010, 0L, 34, dsnpick, 17,
		       3, 8035, 8010, 0L, 34, dsnpick, 17,
		       3, 8039, 8010, 0L, 34, dsnpick, 17,
		       3, 8043, 8010, 0L, 34, dsnpick, 17,
		       3, 8047, 8010, 0L, 34, dsnpick, 17,
		       0);
		dlgadd(3, 8051, 8010, 0L, 34, dsnpick, 17,
		       3, 8055, 8010, 0L, 34, dsnpick, 17,
		       3, 8059, 8010, 0L, 34, dsnpick, 17,
		       3, 8063, 8010, 0L, 34, dsnpick, 17,
		       3, 8067, 8010, 0L, 34, dsnpick, 17,
		       3, 8071, 8010, 0L, 34, dsnpick, 17,
		       8, dlgnul, 20, 8, tnkinfo, 0);
		pnltitl(8010, 8012, 64, cybname);
		pnltitl(8081, 8012, 64, "CREDITS");
		crdline();
		dsnpage(6);
		dlgdraw(0);
		scrflip();
		nxtscr = 0;
		while (!nxtscr) {
			dlgrun(0L, 0L);
			menucmd(8);
		}
	} while (nxtscr < 0);
	Tfree(1);
	return (nxtscr);
}
