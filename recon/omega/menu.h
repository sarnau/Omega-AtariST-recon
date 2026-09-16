/*
 * MENU.H - the menu system's descriptor and item records.
 *
 * mnubar.c defines the program's menus (mnutab and the tables it points
 * at); fsinit.c defines the file selector's drive menus.  mnuadd.c hangs a
 * menu on the bar, mnudraw.c drops it down, mnutrak.c and mnuhit.c track
 * the pointer over it, mnukey.c matches a keystroke, mnuwid.c lays it out,
 * mnuset.c reads and writes single attributes, and mnuproc.c shows one as a
 * pop-up dialog item.
 */

/*
 * One menu line, eight bytes.  The text is a printf format that takes
 * mi_val as its one argument; a null text is an empty line.
 */
typedef struct {
	BYTE	*mi_text;		/* 0 -- the line's format, 0 for a gap */
	WORD	mi_val;			/* 4 -- its one argument */
	BYTE	mi_key;			/* 6 -- keyboard equivalent, 0 for none
					   (mnukey.c) */
	BYTE	mi_flag;		/* 7 -- 0x02: not an entry at all, the
					   pointer passes over it; 0x81: an entry
					   that cannot be picked (mnuhit.c);
					   mnuset.c sets and clears the bits by
					   attribute number */
} MITEM;

/*
 * A menu, twenty bytes.
 */
typedef struct {
	BYTE	*mn_text;		/* 0 -- the title on the menu bar */
	MITEM	*mn_item;		/* 4 -- the lines */
	WORD	mn_y;			/* 8 -- where the menu drops down: logical row */
	WORD	mn_x;			/* 10 -- and column; mnubtrk.c sets it just
					   before the drop */
	BYTE	mn_nitem;		/* 12 -- how many lines */
	BYTE	mn_flags;		/* 13 -- 0x01 enabled, 0x02 centred, 0x08
					   shift, 0x10 raised (five units high);
					   0x04 is set by mnuadd.c on every bar
					   menu and by mnuproc.c on a pop-up */
	WORD	mn_img;			/* 14 -- an image pair mnuline draws at both
					   ends of each line, (img >> 7, img & 127),
					   or 0 */
	WORD	mn_top;			/* 16 -- the row of the first line: mnudraw
					   writes it, mnuhit and mnutrak read it */
	WORD	mn_wide;		/* 18 -- the width in characters, cached by
					   mnuwid */
} MENU;
