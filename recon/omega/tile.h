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
 * The mouse pointers, Tmouse(TG_ALWAYS, n).  A dialog item may set its own
 * in di_cursor (DA_CURSOR); a negative one restores the system arrow.  In
 * the ST's ALWAYS.TLB the first two are the same pointing hand.
 */
#define PTR_ITEM	1	/* over a dialog item or menu entry */
#define PTR_IDLE	2	/* over nothing */
#define PTR_BUSY	3	/* the hourglass, while the disk works */
#define PTR_BLANK	4	/* none: a message box is up */

#endif
