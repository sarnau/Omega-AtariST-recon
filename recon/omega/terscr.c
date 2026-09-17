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
#include "commons.h"
#include "coords.h"
#include "curpane.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgnul.h"
#include "dlgpoll.h"
#include "drwfld.h"
#include "fileact.h"
#include "kbwait.h"
#include "mapset.h"
#include "menu.h"
#include "mnubar.h"
#include "omega.h"
#include "optset.h"
#include "pnltitl.h"
#include "scrdiss.h"
#include "tdraw.h"
#include "teblock.h"
#include "tedctl.h"
#include "temode.h"
#include "tepalet.h"
#include "terscr.h"
#include "terundo.h"
#include "tlib.h"
#include "tload.h"
#include "tmlist.h"
#include "tsave.h"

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
	prtkind = PK_FIELD;
	TLoad(DISK_OPS, "DEBUG", TG_SCREEN);
	Tsetmap(tmapb);
	TLoad(DISK_OPS, "TERRAIN", TG_TERRAIN);
	Tsetmap(tmapa);
	TLoad(DISK_OPS, "TEREDIT", TG_PANEL);
	mapset(0, 0);
	tebsel = tefsel = otebsel = otefsel = 0;
	nxtscr = NX_STAY;
	do {
		setshow(0);
		Tdraw(AT(0), AT(0), TG_ALWAYS, AL_BACKDROP);
		Tdraw(AT(0), AT(0), TG_SCREEN, TL_BACKDROP);
		Tdraw(AT(0), AT(0), TG_PANEL,
		    temode == TEM_TILES ? TED_TILES : TED_BLOCKS);
		for (i = 0, x = AT(11); i < 5; i++, x += 7) {
			pnltitl(x, AT(100), 32, 0L);
			Tdraw(x + 1, AT(136), TG_ALWAYS, AL_SHORTFIELD);
		}
		mnubar(4, MNU_DESK, MNU_FIELD, MNU_BLOCK, MNU_FIELDEDIT);
		tereset();
		if (temode == TEM_TILES)
			temnuf();
		else
			temnub();
		dlgnew();
		dlgadd(DI_PROC, dlgnul, DS_EXIT,
		       DI_PROC, tnkinfo,
		       DI_PROC, tmlist, DA_POS, AT(90), AT(14),
		       DA_H, TE_MAPXLEN, DA_W, TE_NMAPPOS, DA_VAR, &mapx,
		       DA_CALL, ctlbump, DS_ALT,
		       DI_PROC, tmlist, DA_POS, AT(18), AT(84),
		       DA_H, TE_MAPYLEN, DA_W, TE_NMAPPOS, DA_VAR, &mapy,
		       DA_CALL, ctlbump, DA_END);
		dlgadd(DI_PROC, tmlist, DA_POS, AT(55), AT(148),
		       DA_H, TE_PALLEN,
		       DA_W, temode == TEM_TILES ? TE_NTILEROW : TE_NBLOCK,
		       DA_VAR, temode == TEM_TILES ? &tefsel : &tebsel,
		       DA_CALL, ctlbump,
		       DI_AREA, AT(13), AT(8), TE_MAPH, TE_MAPW,
		       DA_CALL, teclik, DA_KEY, ' ',
		       DI_AREA, AT(50), AT(100), TE_PALTILESW, TE_PALTILESW,
		       DA_CALL, teclik, DA_END);
		drwfld(teshblk, 0);
		telabls();
		tecell();
		tepalet((BYTE) -1);
		tefirst = -1;
		if (nxtscr < 0)
			abtwait();
		do {
			nxtscr = NX_STAY;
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
	Tfree(TG_SCREEN);
	Tfree(TG_PANEL);
	Tfree(TG_TERRAIN);
	prtkind = PK_NONE;
	optset(OPT_TERRED, 0);
	return (nxtscr);
}

BYTE teptile = 0;			/* 0x30c7e -- the tile the pen last laid */
BYTE tectlup = 0;			/* 0x30c80 -- route ctlbump's value through DLItem */
WORD tectmax[] = {			/* 0x30c82 */
	TE_NMAPPOS - 1, TE_NMAPPOS - 1, TE_NTILEROW - 1, TE_NBLOCK - 1
};
WORD tectstp[] = {			/* 0x30c8a -- the pages */
	MAPVIEW, MAPVIEW, TE_PALVIEW, TE_BLKVIEW
};
WORD *tectold[] = { &omapx, &omapy, &otefsel, &otebsel };	/* 0x30c92 */
WORD *tectvar[] = { &mapx, &mapy, &tefsel, &tebsel };	/* 0x30ca2 */
BYTE *tesvnam[] = { "Battlefield", "Blocks" };	/* 0x30cb2 */
BYTE *teinfnm[] = { telmx, telmy, telmap, teltile, telblk };	/* 0x30cba */
BYTE *teinfvl[] = { &curcol, &currow, &temapch, &tetile, &teblk1 };	/* 0x30cce */
