/*
 * BTLSCR.C - the battle simulation's setup screen and its restart query,
 * at 0x07e88..0x08346 (1214 bytes), and 108 bytes of .data at 0x3124e.
 * Three link a6 frames, no tail gap.
 *
 *   0x07e88  saveqry  284  "Save the new positions and restart, OR Resume
 *                          the current battle." -- 0 Resume ('r'), 1 Save ('s')
 *   0x07fa4  btlopts   92  default display options, menu 2 item 4
 *   0x08000  btlscr   838  the screen: DEBUG/TERRAIN/POSIT/TANKS, dialog, loop
 *
 * saveqry is btllist.c's placeholder fn7e88, called only from btlmenu's
 * menu 2/1 arm (0x8b88).  btlopts is called only from btlscr (0x81f4).
 * btlscr is reached only from the screen dispatcher (jsr at 0x2c730).
 *
 * NAMES.  All COINED: saveqry, btlopts, btlscr.  PROVISIONAL, defined
 * outside this range: btlkey 0x8346 (the dialog's item-7 key procedure),
 * fn85c8, btlclik 0x865c (posgrid's compass-button procedure; tnkstep.c
 * calls it the direction-key handler), btlmode 0x36770 (tnkstep.c's
 * "panel mode word").  tmapa 0x357f2 and tmapb 0x35802 are posset.c's,
 * whose TLoad/Tsetmap pairs push the same two addresses.
 *
 * FLAGS: the base plus c168 -W (ext.w on a (BYTE) -1 argument) and
 * -@bconst (tnkicon = mnuopt6 = (BYTE) -1 loads d0 with move.b, no ext).
 */
#include "portab.h"

EXTERN VOID btlkey();			/* 0x8346 */
EXTERN VOID fn84e4();			/* 0x84e4 */
EXTERN VOID fn85c8();			/* 0x85c8 */
EXTERN VOID btlclik();			/* 0x865c */
EXTERN VOID drwlist();			/* 0x8786 */
EXTERN VOID tnkclik();			/* 0x8896 */
EXTERN VOID lstscrl();			/* 0x898c */
EXTERN VOID optmenu();			/* 0x8a3c */
EXTERN VOID btlmenu();			/* 0x8b4c */
EXTERN VOID dlgnew();			/* 0xd1c2 */
EXTERN VOID dlgadd();			/* 0xd1ea */
EXTERN WORD dlgrun();			/* 0xd530 */
EXTERN VOID dlgend();			/* 0xd86a */
EXTERN VOID Tsetmap();			/* 0x15fe6 */
EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID posgrid();			/* 0x17ebe */
EXTERN VOID tnkinfo();			/* 0x1d93a */
EXTERN VOID optset();			/* 0x202f4 */
EXTERN VOID drwdisp();			/* 0x2167c */
EXTERN VOID mapset();			/* 0x21d16 */
EXTERN VOID mnuitem();			/* 0x2271a */
EXTERN WORD mnuqry();			/* 0x227ae */
EXTERN VOID dlgnul();			/* 0x22860 */
EXTERN VOID mnubar();			/* 0x237a8 */
EXTERN VOID pnltitl();			/* 0x2389e */
EXTERN VOID tmlist();			/* 0x27e00 */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID scrcopy();			/* 0x29e16 */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN WORD INVGet();			/* 0x2cdde */
EXTERN WORD max();			/* 0x30824 */

EXTERN BYTE tmapa[];			/* 0x357f2 */
EXTERN BYTE tmapb[];			/* 0x35802 */
EXTERN WORD btlmode;			/* 0x36770 */
EXTERN WORD lsttop;			/* 0x36772 */
EXTERN BYTE mnuopt6;			/* 0x36774 */
EXTERN WORD prevtop;			/* 0x36776 */
EXTERN BYTE mnuopt7;			/* 0x36778 */
EXTERN BYTE tnkicon;			/* 0x3677a */
EXTERN BYTE numtank;			/* 0x38f90 */
EXTERN WORD nxtscr;			/* 0x390bc */
EXTERN BYTE curtank;			/* 0x390da */
EXTERN BYTE currow;			/* 0x390e2 */
EXTERN BYTE curcol;			/* 0x39142 */

BOOLEAN saveqry()
{
	WORD	item;

	scrcopy();
	setshow((BYTE) -1);
	Tdraw(11990, 12000, 0, 40);
	pnltitl(11976, 11952, 96, "Save the new positions");
	pnltitl(11982, 11952, 96, "and restart, OR Resume");
	pnltitl(11988, 11952, 96, "the current battle.");
	dlgnew();
	dlgadd(8, tnkinfo,
	       1, 11998, 12020, "Resume", 37, 42, 38, 209, 21, 32, 114,
	       1, 11998, 11956, "Save", 37, 42, 38, 209, 21, 32, 115,
	       0);
	item = dlgrun(0L, 0L);
	scrflip();
	return (item - 1);
}

VOID btlopts()
{
	tnkicon = mnuopt6 = (BYTE) -1;
	optset(2, 0);
	optset(1, 0);
	optset(64, (BYTE) -1);
	mnuitem(2, 4, 26);
}

WORD btlscr(n)
WORD n;
{
	TLoad(1, "DEBUG", 1);
	Tsetmap(tmapb);
	TLoad(1, "TERRAIN", 3);
	Tsetmap(tmapa);
	TLoad(1, "POSIT", 2);
	TLoad(1, "TANKS", 4);
	setshow(0);
	Tdraw(8000, 8000, 0, 41);
	Tdraw(8000, 8000, 1, 0);
	Tdraw(8000, 8000, 2, 0);
	mnubar(2, 0, 13);
	mnuitem(2, 2, 16);
	mnuitem(2, 3, 16);
	mnuitem(2, 6, 16);
	mnuitem(2, 8, 16);
	dlgnew();
	dlgadd(8, dlgnul, 20, 8, tnkinfo, 0);
	dlgadd(7, btlkey, 0);
	posgrid((BYTE) -1, btlclik);
	dlgadd(8, tmlist, 40, 8074, 8153, 42, 11, 36, max(numtank - 5 + 1, 0),
	       35, &lsttop, 34, lstscrl,
	       5, 8069, 8086, 25, 68, 34, tnkclik, 0);
	btlopts();
	mnuopt7 = mnuqry(2, 7, 18);
	optmenu();
	curtank = 0;
	lsttop = prevtop = 0;
	currow = INVGet(curtank, 23);
	curcol = INVGet(curtank, 22);
	mapset(curcol - 1, currow - 1);
	btlmode = 1;
	fn85c8();
	drwlist();
	fn84e4();
	drwdisp();
	nxtscr = 0;
	while (!nxtscr) {
		dlgrun(0L, 0L);
		btlmenu();
	}
	dlgend();
	Tfree(4);
	Tfree(3);
	Tfree(1);
	Tfree(2);
	mnuitem(2, 2, 24);
	mnuitem(2, 3, 24);
	mnuitem(2, 8, 24);
	return (nxtscr);
}
