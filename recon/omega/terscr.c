/*
 * TERSCR.C - the terrain editor screen (screen 12), at 0x00ba6..0x00fc0
 * (1050 bytes); its literals "DEBUG", "TERRAIN", "TEREDIT" at 0x30ce2.
 *
 * Carves the undo buffers out of mempool (blkbuf, undoblk, undomap, 1000
 * bytes apart), loads the three picture libraries, then the dialog loop:
 * two dlgadd lists (the map scroll pair on ctlbump, the palette/block
 * selector and the two click areas on teclik), abtwait, and on a positive
 * exit tesavck.  Returns nxtscr.
 *
 * Probably the first function of the terrain editor's file, which runs on
 * to txtpane.c's undocpy 0x3704.  It defines the editor's table block
 * 0x30c1c..0x30ce1 after terscr(), so that tesvnam's "Battlefield" and
 * "Blocks" pool after this function's three literals (0x30cf8, 0x30d04).
 * teinfnm's five labels lie after tefile.c's literals (0x30d82), outside
 * this module's pool, so they are teblock.c's named arrays.
 *
 * NAMES.  COINED: terscr; PROVISIONAL for the file's other functions (their
 * definer decides): teinit 0x105c, teclik 0x12ac, temnuf 0x1534, temnub
 * 0x15c4, tesavck 0x2162, temenu 0x21ac, teblkin 0x23b6, telabls 0x2816,
 * tecell 0x2862, tepalet 0x2c32, tereset 0x34d4; data tefirst 0x30c7c,
 * temode 0x3649e (0 map, 1 blocks), tefsel 0x364a2 / tebsel 0x364a0 with
 * their write-only shadows otefsel 0x36498 / otebsel 0x364b8 (mapset.c),
 * teshblk 0x364a6 (drwfld.c's display-blocks flag).  The table names are
 * the COINED ones of their users: teprchr 0x30c1c (tefile.c), teptile
 * 0x30c7e (temode.c), tectlup, tectmax, tectstp, tectold, tectvar, tesvnam
 * 0x30c80..0x30cb2 (tedctl.c), teinfnm, teinfvl 0x30cba, 0x30cce
 * (teblock.c); telmx .. telblk 0x30d82.. are teblock.c's.
 *
 * FLAGS: c068 -s; c168 base plus -W -Q; as68 -j -k -q -r -m -g (-q needed).
 */
#include "portab.h"

EXTERN VOID teinit();			/* 0x0105c -- PROVISIONAL */
EXTERN VOID ctlbump();			/* 0x010d0 -- tnkstep.c */
EXTERN VOID teclik();			/* 0x012ac -- PROVISIONAL */
EXTERN VOID temnuf();			/* 0x01534 -- PROVISIONAL */
EXTERN VOID temnub();			/* 0x015c4 -- PROVISIONAL */
EXTERN VOID tesavck();			/* 0x02162 -- PROVISIONAL */
EXTERN VOID temenu();			/* 0x021ac -- PROVISIONAL */
EXTERN VOID teblkin();			/* 0x023b6 -- PROVISIONAL */
EXTERN VOID telabls();			/* 0x02816 -- PROVISIONAL */
EXTERN VOID tecell();			/* 0x02862 -- PROVISIONAL */
EXTERN VOID tepalet();			/* 0x02c32 -- PROVISIONAL */
EXTERN VOID tereset();			/* 0x034d4 -- PROVISIONAL */
EXTERN VOID dlgnew();			/* 0x0d1c2 */
EXTERN VOID dlgadd();			/* 0x0d1ea */
EXTERN WORD dlgrun();			/* 0x0d530 */
EXTERN VOID dlgend();			/* 0x0d86a */
EXTERN VOID abtwait();			/* 0x1575a */
EXTERN VOID Tsetmap();			/* 0x15fe6 */
EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID tnkinfo();			/* 0x1d93a */
EXTERN VOID optset();			/* 0x202f4 */
EXTERN VOID drwfld();			/* 0x2059e */
EXTERN VOID mapset();			/* 0x21d16 */
EXTERN VOID dlgnul();			/* 0x22860 */
EXTERN VOID mnubar();			/* 0x237a8 */
EXTERN VOID pnltitl();			/* 0x2389e */
EXTERN VOID tmlist();			/* 0x27e00 */
EXTERN VOID setshow();			/* 0x29eca */

EXTERN BYTE tmapa[];			/* 0x357f2 */
EXTERN BYTE tmapb[];			/* 0x35802 */
EXTERN BYTE simname[];			/* 0x38eb2 */
EXTERN WORD omapx;			/* 0x38f16 */
EXTERN WORD mapx;			/* 0x38f1a */
EXTERN BYTE currow;			/* 0x390e2 */
EXTERN BYTE curcol;			/* 0x39142 */
EXTERN WORD prtkind;			/* 0x38f8e */
EXTERN LONG mempool;			/* 0x390b2 */
EXTERN WORD nxtscr;			/* 0x390bc */
EXTERN WORD mapy;			/* 0x390d4 */
EXTERN WORD omapy;			/* 0x39efc */
EXTERN BYTE telmx[];			/* 0x30d82 -- teblock.c */
EXTERN BYTE telmy[];			/* 0x30d88 -- teblock.c */
EXTERN BYTE telmap[];			/* 0x30d8e -- teblock.c */
EXTERN BYTE teltile[];			/* 0x30d94 -- teblock.c */
EXTERN BYTE telblk[];			/* 0x30d9a -- teblock.c */

/*
 * This file's own bss (c068 -G), in the image's order: 0x36492..0x36748.
 */
BYTE *undomap;			/* 0x36492 */
BYTE te6496;			/* 0x36496 */
WORD otefsel;			/* 0x36498 */
BYTE tetile;			/* 0x3649a */
BYTE teuplop;			/* 0x3649c */
BYTE temode;			/* 0x3649e */
WORD tebsel;			/* 0x364a0 */
WORD tefsel;			/* 0x364a2 */
BYTE tebdirt;			/* 0x364a4 */
BYTE teshblk;			/* 0x364a6 */
BYTE tefdirt;			/* 0x364a8 */
BYTE teuop;			/* 0x364aa */
BYTE *blkbuf;			/* 0x364ac */
BYTE teblkno;			/* 0x364b0 */
BYTE teumode;			/* 0x364b2 */
BYTE teredo;			/* 0x364b4 */
BYTE teplop;			/* 0x364b6 */
WORD otebsel;			/* 0x364b8 */
BYTE *undoblk;			/* 0x364ba */
BYTE teblk1;			/* 0x364be */
BYTE temapch;			/* 0x364c0 */
BYTE teulast;			/* 0x364c2 */
WORD teuy;			/* 0x364c4 */
WORD teux;			/* 0x364c6 */
BYTE teucol;			/* 0x364c8 */
BYTE teurow;			/* 0x364ca */
WORD pntop;			/* 0x364cc */
WORD pncols;			/* 0x364ce */
WORD pnrows;			/* 0x364d0 */
WORD pncol;			/* 0x364d2 */
WORD pnrow;			/* 0x364d4 */
WORD pnwrap;			/* 0x364d6 */
WORD pnorows;			/* 0x364d8 */
WORD pnlines;			/* 0x364da */
WORD pnleft;			/* 0x364dc */
WORD pnbg;			/* 0x364de */
WORD pnink;			/* 0x364e0 */
WORD pnlog;			/* 0x364e2 */
BYTE grpname[30][14];			/* 0x364e4 */
BYTE grplru[30];			/* 0x36688 */
BYTE *grpend;			/* 0x366a6 */
BYTE *grpaddr[31];			/* 0x366aa */
WORD wrslot;			/* 0x36726 */
BYTE grpslot[30];			/* 0x36728 */
WORD grpnum;			/* 0x36746 */

/*
 * The editor's table block, 0x30c1c..0x30ce1: its first two entries here,
 * the rest after terscr(), behind this function's literals.
 */
BYTE teprchr[96] = {			/* 0x30c1c -- print character per terrain code */
	' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ',
	' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ',
	' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ',
	' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', '=', '=', '=', '=',
	'=', '=', '=', '=', '=', '.', '+', ' ', ' ', ' ', ' ', ' ',
	' ', '#', '#', '#', '#', '#', '#', '#', '#', '.', '=', '=',
	'#', '#', '#', '#', '+', ':', '.', 'X', 'X', 'X', '*', 'X',
	'X', '#', '#', '#', '^', ':', ' ', ' ', '#', '+', ' ', ' '
};
BYTE tefirst = -1;			/* 0x30c7c */

WORD terscr(n)
WORD n;
{
	WORD i;
	WORD x;

	blkbuf = mempool;
	undoblk = blkbuf + 1000;
	undomap = undoblk + 1000;
	teinit();
	teblkin();
	simname[0] = 0;
	prtkind = 3;
	TLoad(1, "DEBUG", 1);
	Tsetmap(tmapb);
	TLoad(1, "TERRAIN", 3);
	Tsetmap(tmapa);
	TLoad(1, "TEREDIT", 2);
	mapset(0, 0);
	tebsel = tefsel = otebsel = otefsel = 0;
	nxtscr = 0;
	do {
		setshow(0);
		Tdraw(8000, 8000, 0, 41);
		Tdraw(8000, 8000, 1, 0);
		Tdraw(8000, 8000, 2, temode == 0 ? 0 : 1);
		for (i = 0, x = 8011; i < 5; i++, x += 7) {
			pnltitl(x, 8100, 32, 0L);
			Tdraw(x + 1, 8136, 0, 46);
		}
		mnubar(4, 0, 10, 11, 12);
		tereset();
		if (temode == 0)
			temnuf();
		else
			temnub();
		dlgnew();
		dlgadd(8, dlgnul, 20, 8, tnkinfo,
			8, tmlist, 40, 8090, 8014, 42, 56, 36, 62, 35, &mapx, 34, ctlbump,
			22, 8, tmlist, 40, 8018, 8084, 42, 58, 36, 62, 35, &mapy, 34,
			ctlbump, 0);
		dlgadd(8, tmlist, 40, 8055, 8148, 42, 30, 36,
			temode == 0 ? 24 : 40, 35,
			temode == 0 ? &tefsel : &tebsel, 34, ctlbump,
			5, 8013, 8008, 72, 72, 34, teclik, 32, 32,
			5, 8050, 8100, 44, 44, 34, teclik, 0);
		drwfld(teshblk, 0);
		telabls();
		tecell();
		tepalet((BYTE) -1);
		tefirst = -1;
		if (nxtscr < 0)
			abtwait();
		do {
			nxtscr = 0;
			omapx = mapx;
			omapy = mapy;
			otebsel = tebsel;
			otefsel = tefsel;
			dlgrun(0L, 0L);
			temenu();
		} while (!nxtscr);
		if (nxtscr > 0)
			tesavck();
		abtwait();
		dlgend();
	} while (nxtscr < 0);
	Tfree(1);
	Tfree(2);
	Tfree(3);
	prtkind = 0;
	optset(4, 0);
	return (nxtscr);
}

BYTE teptile = 0;			/* 0x30c7e -- the tile the pen last laid */
BYTE tectlup = 0;			/* 0x30c80 -- route ctlbump's value through DLItem */
WORD tectmax[] = { 61, 61, 23, 39 };	/* 0x30c82 */
WORD tectstp[] = { 9, 9, 4, 1 };	/* 0x30c8a */
WORD *tectold[] = { &omapx, &omapy, &otefsel, &otebsel };	/* 0x30c92 */
WORD *tectvar[] = { &mapx, &mapy, &tefsel, &tebsel };	/* 0x30ca2 */
BYTE *tesvnam[] = { "Battlefield", "Blocks" };	/* 0x30cb2 */
BYTE *teinfnm[] = { telmx, telmy, telmap, teltile, telblk };	/* 0x30cba */
BYTE *teinfvl[] = { &curcol, &currow, &temapch, &tetile, &teblk1 };	/* 0x30cce */
