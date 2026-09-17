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
#ifndef MENU_H
#define MENU_H

/*
 * One menu line, eight bytes.  The text is a printf format that takes
 * mi_val as its one argument; a null text is an empty line.
 */
typedef struct {
	BYTE	*mi_text;		/* 0 -- the line's format, 0 for a gap */
	WORD	mi_val;			/* 4 -- its one argument */
	BYTE	mi_key;			/* 6 -- keyboard equivalent, 0 for none
					   (mnukey.c) */
	BYTE	mi_flag;		/* 7 -- MI_ bits below */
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
	BYTE	mn_flags;		/* 13 -- MN_ bits below */
	WORD	mn_img;			/* 14 -- an image pair mnuline draws at both
					   ends of each line, (img >> 7, img & 127),
					   or 0 */
	WORD	mn_top;			/* 16 -- the row of the first line: mnudraw
					   writes it, mnuhit and mnutrak read it */
	WORD	mn_wide;		/* 18 -- the width in characters, cached by
					   mnuwid */
} MENU;

/* mi_flag: one menu line */
#define MI_DISABLED	0x01		/* grey, and the pointer cannot pick it */
#define MI_HIDDEN	0x02		/* not drawn and not counted at all */
#define MI_CHECKED	0x04		/* a tick at the left */
#define MI_RULE		0x80		/* a separator line ("(-"): drawn, never picked */

/* mn_flags: a whole menu; mnuline() gets them as its line flags */
#define MN_DISABLED	0x01		/* the title is grey */
#define MN_CENTRED	0x02		/* the text is centred on its line */
#define MN_ATTACHED	0x04		/* hangs from the bar (mnuadd.c) or a dialog
					   item (mnuproc.c): no title line of its own
					   when dropped down, and ESC is the owner's */
#define MN_SHIFT	0x08		/* dropped down past its hidden lines */
#define MN_TALL		0x10		/* five-unit rows instead of four; the bar
					   becomes tall too (mnustat.flag) */

/*
 * The attribute tags mnuitem() and mnuset() write and mnuqry() and mnuget()
 * read.  MA_FLAG + n sets (or tests) flag bit n, MA_UNFLAG + n clears it;
 * item 0 means the menu itself, whose flag bits are the MN_ ones.
 */
#define MA_FLAG		16
#define MA_UNFLAG	24
#define MA_DISABLE	(MA_FLAG + 0)	/* MI_DISABLED */
#define MA_HIDE		(MA_FLAG + 1)	/* MI_HIDDEN */
#define MA_CHECK	(MA_FLAG + 2)	/* MI_CHECKED */
#define MA_RULE		(MA_FLAG + 7)	/* MI_RULE */
#define MA_ENABLE	(MA_UNFLAG + 0)
#define MA_SHOW		(MA_UNFLAG + 1)
#define MA_UNCHECK	(MA_UNFLAG + 2)
#define MA_UNRULE	(MA_UNFLAG + 7)
#define MA_KEY		32		/* an item's keyboard equivalent */
#define MA_COUNT	36		/* a menu's number of lines */
#define MA_TEXT		39		/* a line's text, or a menu's title */
#define MA_X		40		/* a menu's column */

/*
 * The menus mnubar() puts up, by their index in mnubar.c's mnutab[].
 */
#define MNU_DESK	0		/* the Omega menu */
#define MNU_EMPLOYEE	1
#define MNU_SIMULATE	2
#define MNU_DESIGN	3
#define MNU_EVAL	4		/* Evaluation */
#define MNU_SETUP	5		/* the simulation setup's Design */
#define MNU_CYBERTANK	6
#define MNU_CAPEDIT	7		/* the capsule editor's Edit */
#define MNU_CAPSULE	8
#define MNU_DEBUG	9		/* Debugger */
#define MNU_FIELD	10		/* Battlefield */
#define MNU_BLOCK	11
#define MNU_FIELDEDIT	12		/* the battlefield editor's Edit */
#define MNU_SIM		13		/* Simulation */
#define MNU_DUP		14		/* Duplication */

/*
 * Where a menu sits on the bar, as mnusel() >> 8 and mnuitem()'s first
 * argument report it.  The desk menu is always first; the rest depend on
 * the screen's mnubar() call.  (The simulation screens' menu is RS_MENU,
 * runsim.h, with its items.)
 */
#define MB_DESK		1
#define MB_EMPLOYEE	2		/* the main screen */
#define MB_SIMULATE	3
#define MB_DESIGN	4
#define MB_CYBERTANK	2		/* the design screens */
#define MB_CAPEDIT	3
#define MB_CAPSULE	4
#define MB_SETUP	2		/* the simulation setup screens */
#define MB_DUP		2		/* the duplicator */
#define MB_FIELD	2		/* the battlefield editor */
#define MB_BLOCK	3
#define MB_FIELDEDIT	4

/*
 * The items, numbered from 1 as mnubar.c lists them; the gaps are rules.
 */
#define DSK_ABOUT	1		/* desk */
#define DSK_KEYBOARD	3
#define DSK_MOUSE	4
#define DSK_JOYSTICK	5
#define EMP_NEW		1		/* Employee */
#define EMP_EVAL	2
#define EMP_CONTINUE	3
#define EMP_DELETE	4
#define EMP_QUIT	5		/* "Call it a day." */
#define SMT_START	1		/* Simulate */
#define SMT_CONTINUE	2
#define SMT_DESIGN	3
#define SMT_PRINT	4
#define SMT_DELDESIGN	5
#define SMT_DELSAVED	6
#define DGN_TANK	1		/* Design */
#define DGN_TEST	2
#define DGN_FIELD	3
#define DGN_DUP		4
#define DGN_DELETE	5
#define STP_TANK	1		/* Design (setup) */
#define STP_TEAMS	2
#define STP_POSITION	3
#define STP_LOAD	4
#define STP_SAVE	5
#define STP_EXIT	6
#define CYB_NEW		1		/* Cybertank */
#define CYB_LOAD	2
#define CYB_SAVE	3
#define CYB_SAVEAS	4
#define CYB_CHASSIS	5
#define CYB_AI		6
#define CYB_AUTHORIZE	7
#define CYB_PRINT	8
#define CYB_DELETE	9
#define CYB_EXIT	10
#define CED_UNDO	1		/* Edit (capsule) */
#define CED_CUT		3
#define CED_COPY	4
#define CED_PASTE	5
#define CED_CLEAR	6
#define CED_SELALL	8
#define CED_EXPAND	10		/* Expanded text */
#define CAP_NEW		1		/* Capsule */
#define CAP_LOAD	2
#define CAP_INCLUDE	3
#define CAP_SAVE	4
#define CAP_VERIFY	5
#define CAP_DELETE	6
#define CAP_PRINT	7
#define BFD_LOAD	1		/* Battlefield */
#define BFD_SAVE	2
#define BFD_DELETE	3
#define BFD_PRINT	4
#define BFD_SATVIEW	6
#define BFD_FILLMAP	8
#define BFD_FILLSCR	9
#define BFD_CLEAR	10
#define BFD_EXIT	11
#define BLK_LOAD	1		/* Block */
#define BLK_SAVE	2
#define BLK_DELETE	3
#define BLK_CLEAR	5
#define BLK_CLEARCOPY	6
#define BED_UNDO	1		/* Edit (battlefield) */
#define BED_TILES	3
#define BED_BLOCKS	4
#define BED_PEN		6		/* Pen Down */
#define BED_PLOP	7		/* Plop mode on */
#define BED_COPY	8		/* Copy mode on */
#define DPL_EXIT	1		/* Duplication */
#define MA_VALUE	42		/* an item's value */
#define MA_WIDTH	45		/* a menu's width */

/*
 * One slot of the menu bar, eight bytes: mnubtab (0x36f46, twelve slots,
 * mnunew.c) is indexed with asl.w #3 on the menu count.  mnuadd.c fills a
 * slot; x and width are in quarter-characters, x counted from 8000.
 */
typedef struct {
	MENU	*mb_menu;		/* 0 -- the menu on this slot */
	WORD	mb_x;			/* 4 -- its left edge on the bar */
	WORD	mb_wide;		/* 6 -- its width: strlen(title) * 4 + 8 */
} MBAR;

/*
 * The bar's count and flags, mnustat (0x36f44, mnunew.c): one two-byte
 * record, since the flags sit at an odd address, which c068 never gives a
 * definition of its own.
 */
typedef struct {
	BYTE	cnt;			/* menus on the bar */
	BYTE	flag;			/* 0x10: the bar is five units high */
} MNUSTAT;

#endif
