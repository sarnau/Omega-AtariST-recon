/*
 * SIMSET.C - the simulation setup screen, at 0x24baa.
 *
 * One function, 994 bytes, between the rts at 0x24ba8 and the frame at
 * 0x24f8c.  It is the sibling of teamsel.c one screen down: same shape --
 * TLoad, panels, mnubar, dlgnew/dlgadd varargs, then a dlgrun loop that ends
 * when the event handler writes a code into nxtscr.
 *
 * It is the screen with the four stacked panels Employee / Primary Tank /
 * Other Tanks / Battlefield.  The parameter is the reason the dispatcher
 * came here, and 2 means "new simulation": the 272 bytes from numtank
 * (0x38f90) through the end of tkteams are wiped before anything is drawn.
 *
 * The literal order in .data is the proof of the statement order: the eight
 * strings land at 0x34918, 0x34920, 0x3492a, 0x34938, 0x34944, 0x34950,
 * 0x34954 and 0x3495c, i.e. at string-pool offsets 0, 8, 0x12, 0x20, 0x2c,
 * 0x38, 0x3c and 0x44, which is exactly what this file emits.
 *
 * DATA.  The pool is preceded by the two roster-screen tables that open this
 * file's .data: lists[] at 0x348ea, the three 14-byte LIST rows teamsel.c
 * describes, and panes[] = {2, 1, 0} at 0x34914 (teamkey.c's COINED name).
 * They sit between dskok.c's "*.*" and the first string here, so the sim
 * setup file is the one that defines them; teamsel.c, lstdraw.c, tnkbutn.c
 * and teamkey.c keep their EXTERNs.  The fourth byte of panes is the pad in
 * front of the WORD-aligned strings.
 *
 * -W: setshow((BYTE) -1) keeps the ext.w that -b would otherwise drop, the
 * same flag teamsel.c and savesim.c need.  teamsel.c's -@pea is not wanted
 * here; adding it costs 18 words.
 */
#include "portab.h"

typedef struct {
	BYTE	ur_clr;			/* the clearance level, 1..10 */
	BYTE	ur_name[9];		/* the employee name, "Fred" */
	BYTE	ur_pass[10];		/* the password */
} USRREC;			/* the 20 bytes on the user ID disk */

EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID setshow();			/* 0x29eca -- pick the drawn page */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID pnltitl();			/* 0x2389e -- framed panel with a caption */
EXTERN VOID ctrtext();			/* 0x23a5e -- centred sprintf into a panel */
EXTERN VOID mnubar();			/* 0x237a8 -- build the menu bar (varargs) */
EXTERN VOID fixmenu();			/* 0x25d52 -- grey the items that do not apply */
EXTERN VOID dlgnew();			/* 0xd1c2 -- start a fresh item list */
EXTERN VOID dlgadd();			/* 0xd1ea -- "To many dialog items" */
EXTERN VOID dlgdraw();			/* 0xd4b4 -- draw every item once */
EXTERN VOID dlgrun();			/* 0xd530 -- one pass of the dialog loop */
EXTERN VOID DLItem();			/* 0xd890 -- "DLItem index %d/%d invalid" */
EXTERN VOID memset();			/* 0x308d4 -- mem.c */
EXTERN WORD tkslmax();			/* 0x24b84 -- scroll range of the Other Tanks list */
EXTERN BYTE *gtclear();			/* 0x2cad0 -- gtclear.c */
EXTERN VOID simdraw();			/* 0x25022 -- repaint one field of this screen */
EXTERN VOID fldbar();			/* 0x2591a -- move the selection bar to a field */
EXTERN VOID lsttitl();			/* 0x259d6 -- the caption over the file list */
EXTERN VOID simmenu();			/* 0x25a64 -- sets nxtscr */
EXTERN VOID simclik();			/* 0x25320 -- the file/tank pane handler */
EXTERN VOID fldbutn();			/* 0x25676 -- the two unlabelled buttons */
EXTERN VOID setcat();			/* 0x2596e -- clicking a panel selects it */
EXTERN VOID simscrl();			/* 0x2524e -- scroll the Other Tanks list */
EXTERN VOID tmlist();			/* 0x27e00 */
EXTERN VOID tnkpane();			/* 0x14cc4 -- the scrolling list pane */
EXTERN VOID tnkinfo();			/* 0x1d93a */
EXTERN VOID dlgnul();			/* 0x22860 */
EXTERN VOID dlgkey();			/* 0x25b5c */

EXTERN BYTE numtank;			/* 0x38f90, entries in tkteams */
EXTERN USRREC usrrec;			/* 0x357ce -- omega.c */
EXTERN WORD curlist;			/* 0x390c6 */
EXTERN WORD cursel;			/* 0x390c8 */
EXTERN WORD nxtscr;			/* 0x390bc -- why the loop ended */

/*
 * The simulation screen's bss, 0x36fb4..0x36fbc, laid out here in the
 * image's order by c068 -G; rdsim.c through selupd.c keep EXTERNs.
 */
WORD curteam;			/* 0x36fb4 -- the team being edited */
WORD curfld;			/* 0x36fb6 -- 9..11 */
WORD othtop;			/* 0x36fb8 -- first Other Tanks row shown */
WORD dstteam;			/* 0x36fba -- where the action button moves a tank to */

/*
 * One of the three list panels, fourteen bytes a row -- teamsel.c's LIST.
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

LIST lists[3] = {			/* 0x348ea */
	{ 9, 15, 8020, 8084, 36, 60, 0 },	/* the tank pool */
	{ 7, 7, 8020, 8012, 28, 60, 0 },	/* team 1 */
	{ 7, 7, 8065, 8012, 28, 60, 0 }		/* team 2 */
};

BYTE panes[] = { 2, 1, 0 };		/* 0x34914 -- pane -> list */

WORD simset(n)
WORD n;
{
	WORD	i;

	if (n == 2)
		memset(&numtank, 272, 0);
	TLoad(1, "simulat", 1);
	setshow(0);
	Tdraw(8000, 8000, 0, 41);
	Tdraw(8000, 8000, 1, 0);
	Tdraw(8040, 8008, 0, 47);
	Tdraw(8090, 8008, 0, 47);
	Tdraw(8013, 8084, 0, 47);
	pnltitl(8010, 8008, 60, "Employee");
	pnltitl(8031, 8008, 60, "Primary Tank");
	pnltitl(8048, 8008, 60, "Other Tanks");
	pnltitl(8081, 8008, 60, "Battlefield");
	mnubar(2, 0, 5);
	fixmenu();
	dlgnew();
	dlgadd(8, dlgnul, 20, 8, tnkinfo, 7, dlgkey, 0);
	tnkpane(8020, 8084, 8065, 8096, 8034, 8148, 8029, 8088, 6, 3);
	DLItem(6, 34, simclik);
	dlgadd(1, 8075, 8092, 0L, 34, fldbutn, 22, 38, 209,
	       1, 8084, 8092, 0L, 34, fldbutn, 22, 38, 209,
	       5, 8031, 8008, 6, 60, 34, setcat, 0);
	dlgadd(5, 8048, 8008, 6, 60, 34, setcat,
	       5, 8081, 8008, 6, 60, 34, setcat,
	       5, 8057, 8008, 20, 62, 34, simclik,
	       8, tmlist, 40, 8062, 8072, 42, 7, 36, tkslmax(), 35, &othtop,
	       34, simscrl, 0);
	ctrtext(8019, 8008, 60, 16, usrrec.ur_name);
	ctrtext(8023, 8008, 60, 16, "%s", gtclear());
	for (i = 9; i <= 11; i++)
		simdraw(i);
	curfld = 9;
	fldbar(9);
	lsttitl(9);
	curlist = 6;
	cursel = 0;
	DLItem(7, 39, "Select");
	DLItem(8, 39, "Category");
	dlgdraw(0);
	scrflip();
	setshow((BYTE) -1);
	nxtscr = 0;
	while (!nxtscr) {
		dlgrun(0L, 0L);
		simmenu();
	}
	Tfree(1);
	return (nxtscr);
}
