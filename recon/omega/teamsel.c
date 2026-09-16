/*
 * TEAMSEL.C - the team / tank selection screen, at 0x25e32.
 *
 * One function, 818 bytes, between the rts at 0x25e30 and the frame at
 * 0x26164.  It is reached from the screen dispatcher's jump table at
 * 0x2c6a4, which pushes a word and stores d0 -- every arm of that table has
 * the same shape -- so the parameter is declared and never used.
 *
 * It loads the "team" resource group, paints the three panels, builds the
 * menu and the dialog item list, then sits in the event loop until the
 * handler at 0x26fe6 writes a non-zero code into nxtscr.
 *
 * -W: setshow((BYTE) -1) keeps the ext.w that -b would otherwise drop.  This
 * is the same flag savesim.c needs for its fileact(..., (BYTE) -1).
 */
#include "portab.h"
#include "menu.h"

EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID setshow();			/* 0x29eca -- pick the drawn page */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID pnltitl();			/* 0x2389e -- framed panel with a caption */
EXTERN VOID mnubar();			/* 0x237a8 -- build the menu bar (varargs) */
EXTERN VOID mnuitem();			/* 0x2271a -- "Invalid menu num (%d)" */
EXTERN VOID dlgnew();			/* 0xd1c2 -- start a fresh item list */
EXTERN VOID dlgadd();			/* 0xd1ea -- "To many dialog items" */
EXTERN VOID dlgrun();			/* 0xd530 -- one pass of the dialog loop */
EXTERN VOID lstdraw();			/* 0x26164 -- lstdraw.c: paint one list panel */
EXTERN VOID selbar();			/* 0x26aba -- lstdraw.c */
EXTERN VOID selupd();			/* 0x26c42 */
EXTERN VOID simevnt();			/* 0x26fe6 -- sets nxtscr */
EXTERN VOID tnkbutn();			/* 0x26afe -- the three buttons' handler */
EXTERN WORD tkscrol();			/* 0x26a00 -- lstdraw.c */
EXTERN VOID tmlist();			/* 0x27e00 */
EXTERN VOID lstclik();			/* 0x26468 -- lstdraw.c: the five panes' click handler */
EXTERN VOID listkey();			/* 0x26dd2 */
EXTERN VOID tnkinfo();			/* 0x1d93a */
EXTERN VOID dlgnul();			/* 0x22860 */

EXTERN BYTE fldname;			/* 0x3902a -- "SMALL"/"HOUSTON"/"AUSTIN" */
EXTERN WORD curlist;			/* 0x390c6 */
EXTERN WORD cursel;			/* 0x390c8 */
EXTERN WORD curteam;			/* 0x36fb4 */
EXTERN WORD nxtscr;			/* 0x390bc -- why the loop ended */

/*
 * One of the three list panels at 0x348ea, fourteen bytes a row.  The three
 * rows are {9,15,8020,8084,36,60,0}, {7,7,8020,8012,28,60,0} and
 * {7,7,8065,8012,28,60,0} -- the Tanks panel and the two team panels.
 */
typedef struct {
	WORD	l_rows;				/* slots across; l_w is l_rows * 4 */
	WORD	l_max;				/* most entries the list may hold */
	WORD	l_x;				/* logical corner */
	WORD	l_y;
	WORD	l_w;				/* pixel size */
	WORD	l_h;
	WORD	l_top;				/* first entry shown */
} LIST;

EXTERN LIST lists[];			/* 0x348ea */

WORD teamsel(n)
WORD n;
{
	WORD	i;

	TLoad(1, "team", 1);
	setshow(0);
	Tdraw(8000, 8000, 0, 41);
	Tdraw(8000, 8000, 1, 0);
	pnltitl(8011, 8012, 60, "Team 1");
	pnltitl(8056, 8012, 60, "Team 2");
	pnltitl(8011, 8084, 60, "Tanks");
	mnubar(2, 0, 5);
	scrflip();
	setshow((BYTE) -1);
	mnuitem(2, 2, MA_DISABLE);
	mnuitem(2, 4, MA_DISABLE);
	if (fldname == 0) {
		mnuitem(2, 3, MA_DISABLE);
		mnuitem(2, 5, MA_DISABLE);
	}
	dlgnew();
	dlgadd(1, 8067, 8088, "Select Tank", 34, tnkbutn, 22, 38, 209,
	       1, 8076, 8088, "Switch Team", 34, tnkbutn, 22, 38, 209,
	       1, 8085, 8088, "Init Team", 34, tnkbutn, 22, 38, 209,
	       8, tmlist, 40, 8025, 8148, 42, 23, 36, 1, 35, &lists[0].l_top,
	       34, tkscrol, 0);
	dlgadd(5, 8020, 8084, 36, 62, 34, lstclik,
	       5, 8020, 8012, 28, 62, 34, lstclik,
	       5, 8065, 8012, 28, 62, 34, lstclik,
	       5, 8011, 8012, 8, 60, 34, lstclik,
	       5, 8056, 8012, 8, 60, 34, lstclik,
	       8, dlgnul, 20, 8, tnkinfo, 7, listkey, 0);
	curlist = 0;
	cursel = 0;
	for (i = 0; i <= 2; i++)
		lstdraw(i);
	curteam = 1;
	selbar(1);
	selupd();
	nxtscr = 0;
	while (!nxtscr) {
		dlgrun(0L, 0L);
		simevnt();
	}
	Tfree(1);
	return (nxtscr);
}
