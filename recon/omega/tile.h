/*
 * TILE.H - the tile library's file header.
 */
#ifndef TILE_H
#define TILE_H

typedef struct {
	LONG tl_magic;			/* 'TLBR' */
	LONG tl_size;			/* the file's length */
	WORD tl_count;			/* tiles; negative for a Huffman library */
} TLBHDR;

typedef struct {
	WORD	th_rows;			/* height, in pixels */
	WORD	th_y;			/* hot spot, y */
	WORD	th_x;			/* hot spot, x */
	BYTE	th_width;			/* width, before pixshft() */
	BYTE	th_type;
} TILEHDR;

/*
 * th_type: the format in the low nibble, TY_MONO for a one-plane body.
 * Tdrawp() sends TY_COMP6 and the TY_COMP family (the type masked with
 * TY_COMPMASK) to the composite renderers; Trender() draws the rest,
 * splitting TY_TALL and TY_SPLIT bodies in two and handing the plain
 * formats 0..3 to Tplane().  The libraries use 0..3, 5, 7, 9 and 10.
 */
#define TY_COPY		0	/* planes, copied a word at a time */
#define TY_COPYB	1	/* planes, copied a byte at a time */
#define TY_MASK		2	/* a mask plane first, then the planes */
#define TY_MASKB	3	/* the same, a byte at a time */
#define TY_RLE		5	/* run-length rows (Trle) */
#define TY_PACKED	7	/* a packed header, then rleplot per plane */
#define TY_COMP		8	/* composite, 4-byte records (Tdraw8) */
#define TY_COMPMASK	10
#define TY_COMP6	13	/* composite, 6-byte records (Tdraw13) */
#define TY_TALL		14	/* a masked body over a plain last 36 rows */
#define TY_SPLIT	15	/* a masked top over a plain bottom */
#define TY_KIND		15
#define TY_MONO		0x80

/*
 * The tile groups, TLoad(disk, name, group) and Tfree(group).  A group is a
 * slot, and every screen fills the slots the same way.  IMG()'s set and
 * Tdraw()'s group are these numbers.
 */
#define TG_ALWAYS	0	/* ALWAYS.TLB, the dialogs' tiles; the splash
				   and credits screens load theirs here */
#define TG_SCREEN	1	/* the screen's own library: START, EDIT,
				   CHASSIS, DUP, DEBUG, SPLASH, ... */
#define TG_PANEL	2	/* its panels: MAINSCR, COMBAT, POSIT or
				   TEREDIT */
#define TG_TERRAIN	3	/* TERRAIN.TLB, the battlefield's squares */
#define TG_TANKS	4	/* TANKS.TLB */
#define TG_IOBOX	5	/* IOBOX.TLB, loaded for the whole run */

/*
 * Tile 0 of every screen and panel library is its backdrop, drawn at
 * AT(0), AT(0) over ALWAYS.TLB's plate.
 */
#define TL_BACKDROP	0

/*
 * ALWAYS.TLB's screen furniture (TG_ALWAYS); dialog.h names its buttons
 * and scroll bar tiles.
 */
#define AL_PLATE	15	/* a 128-pixel plate for a line of figures */
#define AL_TITLEL	36	/* a title bar's left end (pnltitl) */
#define AL_TITLER	37	/* and its right end */
#define AL_BOX		40	/* a message box's plate */
#define AL_BACKDROP	41	/* the plate under every screen */
#define AL_SHORTFIELD	46	/* a 40-pixel text field */
#define AL_FIELD	47	/* a 136-pixel text field */

/*
 * TANKS.TLB (TG_TANKS): each run holds the eight compass directions.
 */
#define TNK_BODY	0	/* a tank's hull */
#define TNK_TURRET	8	/* its turret */
#define TNK_SCAN	16	/* its scanner arc */
#define TNK_SHOT	24	/* the shots: TNK_SHOT + pic (drwshot) */
#define TNK_BLAST	44	/* the big explosion */

/*
 * TERRAIN.TLB's squares (TG_TERRAIN) are fldmap's codes.  The ones the
 * simulation writes itself:
 */
#define TR_CRATER	79	/* what a destroyed building leaves */
#define TR_STUMPS	80	/* flattened trees */
#define TR_BLAST	81	/* an explosion */
#define TR_EDGE		82	/* the brick wall round the map */
#define TR_HQ		83	/* a team's headquarters */
#define TR_HQRUIN	84	/* a destroyed headquarters */

/*
 * terrtyp[] sorts the codes into classes.  From TT_DEBRIS up a square
 * stops shots, from TT_TREES up it blocks sight too.
 */
#define TT_ROAD		0	/* open road */
#define TT_GROUND	1	/* grass, verges, rubble */
#define TT_WATER	2	/* only amphibious hulls cross it */
#define TT_DEBRIS	3	/* fire and wreckage */
#define TT_TREES	4	/* knocked flat to TR_STUMPS */
#define TT_HOUSE	5	/* knocked down to TR_CRATER */
#define TT_WALL		6	/* walls and large buildings */

/*
 * The mouse pointers, Tmouse(TG_ALWAYS, n).  A dialog item may set its own
 * in di_cursor (DA_CURSOR); a negative one restores the system arrow.  In
 * the ST's ALWAYS.TLB the first two are the same pointing hand.
 */
#define PTR_ITEM	1	/* over a dialog item or menu entry */
#define PTR_IDLE	2	/* over nothing */
#define PTR_BUSY	3	/* the hourglass, while the disk works */
#define PTR_BLANK	4	/* none: a message box is up */

#endif
