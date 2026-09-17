/*
 * TERSCR.H - what terscr.c defines for the other modules.
 */
#ifndef TERSCR_H
#define TERSCR_H

/*
 * TEREDIT.TLB (TG_PANEL): the palette's frame for tiles or for blocks,
 * and the mark on the chosen tile and the frame that clears it.
 */
#define TED_TILES	0
#define TED_BLOCKS	1
#define TED_MARK	6
#define TED_UNMARK	7

/*
 * The terrain editor's items, counted from 0.  ctlbump() takes the scroll
 * bars' numbers, and TE_MAPX / TE_MAPY double as its column and row axes.
 */
#define TE_MAPX		2	/* the map's column scroll bar */
#define TE_MAPY		3	/* its row scroll bar */
#define TE_PALSCR	4	/* the palette's scroll bar */
#define TE_MAP		5	/* the map (teclik) */
#define TE_PALETTE	6	/* the palette (teclik) */

/*
 * The scroll bars' lengths and ranges, the map's size, and the palette's
 * width: sixteen terrain tiles in 24 rows, or one of 40 blocks.  tectmax[]
 * is each range less one.
 */
#define TE_MAPXLEN	56
#define TE_MAPYLEN	58
#define TE_PALLEN	30
#define TE_NMAPPOS	62		/* map positions on either axis */
#define TE_NTILEROW	24		/* terrain palette rows */
#define TE_NBLOCK	40		/* blocks */

/*
 * temode, the Terrain menu's choice, and teplop, the Edit menu's tool (the
 * option bits OPT_BLOCKS and OPT_PLOP keep them).
 */
#define TEM_TILES	0	/* editing the map's tiles */
#define TEM_BLOCKS	1	/* editing with 5x5 blocks */
#define TEP_COPY	0	/* Copy mode */
#define TEP_PLOP	1	/* Plop mode */

/*
 * The undoable operations teuop records, named after the Edit menu's
 * "Undo ..." labels; UO_UNDONE is added once the operation is undone, and
 * the menu then offers to redo it.
 */
#define UO_NONE		0
#define UO_FILLMAP	2
#define UO_CLEARMAP	3
#define UO_FILLSCR	4
#define UO_TILEPLOP	5
#define UO_PEN		6	/* Pen Down: the map pen's run of tiles */
#define UO_BLOCKPLOP	7
#define UO_CLEARBLK	9
#define UO_COPYBLK	10
#define UO_UNDONE	20
#define TE_MAPH		72		/* the map */
#define TE_PALVIEW	4		/* palette rows shown */
#define TE_BLKVIEW	1		/* blocks shown */
#define TE_MAPW		72
#define TE_PALTILESW	44		/* the palette with terrain tiles */
#define TE_PALBLOCKW	48		/* the palette with a block */

EXTERN WORD terscr();			/* 0x00ba6 */
EXTERN BYTE teprchr[96];		/* 0x30c1c -- COINED, terscr.c: print character per terrain code */
EXTERN BYTE tefirst;			/* 0x30c7c */
EXTERN BYTE teptile;			/* 0x30c7e -- temode.c: the tile the pen last laid */
EXTERN BYTE tectlup;			/* 0x30c80 -- COINED, terscr.c */
EXTERN WORD tectmax[];			/* 0x30c82 */
EXTERN WORD tectstp[];			/* 0x30c8a */
EXTERN WORD *tectold[];			/* 0x30c92 */
EXTERN WORD *tectvar[];			/* 0x30ca2 */
EXTERN BYTE *tesvnam[];			/* 0x30cb2 */
EXTERN BYTE *teinfnm[];			/* 0x30cba -- COINED, "MAP X" .. "BLOCK#" */
EXTERN BYTE *teinfvl[];			/* 0x30cce -- COINED, &curcol .. &teblk1 */
EXTERN BYTE *undomap;			/* 0x36492 -- the map editor's undo copy of fldmap */
EXTERN BYTE te6496;			/* 0x36496 -- tedctl.c: the palette's top row */
EXTERN WORD otefsel;			/* 0x36498 */
EXTERN BYTE tetile;			/* 0x3649a -- temode.c: the current tile */
EXTERN BYTE teuplop;			/* 0x3649c -- COINED, teplop when recorded */
EXTERN BYTE temode;			/* 0x3649e -- 0 map, 1 blocks */
EXTERN WORD tebsel;			/* 0x364a0 */
EXTERN WORD tefsel;			/* 0x364a2 */
EXTERN BYTE tebdirt;			/* 0x364a4 -- temode.c: blocks changed */
EXTERN BYTE teshblk;			/* 0x364a6 -- display blocks */
EXTERN BYTE tefdirt;			/* 0x364a8 -- temode.c: the map is dirty */
EXTERN BYTE teuop;			/* 0x364aa -- COINED, last undoable op, +20 undone */
EXTERN BYTE *blkbuf;			/* 0x364ac -- forty 25-byte terrain blocks */
EXTERN BYTE teblkno;			/* 0x364b0 -- tedctl.c: the current block */
EXTERN BYTE teumode;			/* 0x364b2 -- COINED, temode when recorded */
EXTERN BYTE teredo;			/* 0x364b4 -- COINED, redo toggle */
EXTERN BYTE teplop;			/* 0x364b6 -- terundo.c: the editing tool */
EXTERN WORD otebsel;			/* 0x364b8 */
EXTERN BYTE *undoblk;			/* 0x364ba -- the undo copy of blkbuf */
EXTERN BYTE teblk1;			/* 0x364be -- COINED, teblkno + 1, "BLOCK#" */
EXTERN BYTE temapch;			/* 0x364c0 -- COINED, the square's terrain, "MAP#" */
EXTERN BYTE teulast;			/* 0x364c2 -- COINED, op teumark recorded */
EXTERN WORD teuy;			/* 0x364c4 -- COINED, saved mapy */
EXTERN WORD teux;			/* 0x364c6 -- COINED, saved mapx */
EXTERN BYTE teucol;			/* 0x364c8 -- COINED, saved curcol */
EXTERN BYTE teurow;			/* 0x364ca -- COINED, saved currow */
EXTERN WORD pntop;			/* 0x364cc -- pane top, logical */
EXTERN WORD pncols;			/* 0x364ce -- pane width in characters */
EXTERN WORD pnrows;			/* 0x364d0 -- pane height in lines */
EXTERN WORD pncol;			/* 0x364d2 -- pen column */
EXTERN WORD pnrow;			/* 0x364d4 -- pen line */
EXTERN WORD pnwrap;			/* 0x364d6 -- column a wrapped line resumes at */
EXTERN WORD pnorows;			/* 0x364d8 -- height as opened (write-only) */
EXTERN WORD pnlines;			/* 0x364da -- lines since the last --more-- */
EXTERN WORD pnleft;			/* 0x364dc -- pane left, logical */
EXTERN WORD pnbg;			/* 0x364de -- paper colour */
EXTERN WORD pnink;			/* 0x364e0 -- ink colour, prntat's */
EXTERN WORD pnlog;			/* 0x364e2 -- log file handle, -1 none */
EXTERN BYTE grpname[30][14];		/* 0x364e4 */
EXTERN BYTE grplru[30];			/* 0x36688 */
EXTERN BYTE *grpend;			/* 0x366a6 */
EXTERN BYTE *grpaddr[31];		/* 0x366aa */
EXTERN WORD wrslot;			/* 0x36726 */
EXTERN BYTE grpslot[30];		/* 0x36728 */
EXTERN WORD grpnum;			/* 0x36746 */

#endif
