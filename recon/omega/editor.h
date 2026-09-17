/*
 * EDITOR.H - the text editor's marks, buffers and windows (edbswap.c).
 *
 * dupmode.c holds the editor's bss, edbufs[4] and edwins[2].
 */
#ifndef EDITOR_H
#define EDITOR_H

/*
 * The four edit buffers edbinit() carves out of mempool, and edsel()'s
 * argument.  Buffer 2 serves three owners: it is the text's undo copy,
 * the file pane's list, and the ID dialog's second field.
 */
#define EB_NONE		-1	/* winset(): the window shows nothing */
#define EB_TEXT		0	/* the program or capsule being edited */
#define EB_CLIP		1	/* the clipboard; INCLUDE loads here too */
#define EB_UNDO		2
#define EB_LIST		2
#define EB_ALTFIELD	2
#define EB_FIELD	3	/* the one-line entry field */
#define EB_TEXTSIZE	5120	/* buffers 0..2 */
#define EB_FIELDSIZE	15

/*
 * The two text windows, winset()'s first argument.
 */
#define WIN_PANE	0	/* the text, the file list or a field */
#define WIN_LINE	1	/* a one-line field */

/*
 * A buffer's six marks (edmark, edsetmk, edmkpos, delrgn, copyrgn).
 */
#define MK_START	0
#define MK_END		1	/* the text's length; edsetmk() refuses it */
#define MK_POINT	2	/* the point, while another buffer is used */
#define MK_TOP		3	/* the window's top line */
#define MK_ANCHOR	4	/* the selection's other end */
#define MK_TEMP		5

/*
 * edfmt(filter, length): what may be typed and how much.  Filtered text
 * takes no newline, tab, undo or re-wrap.
 */
#define EF_TEXT		0	/* program text */
#define EF_SPACES	2	/* a name that may hold spaces (unused) */
#define EF_FIELD	3	/* any printable character */
#define EF_NAME		((BYTE) -1)	/* a name: no spaces or punctuation */
#define EDLEN_TEXT	5120
#define EDLEN_CAPSULE	4096
#define EDLEN_FIELD	12
#define EDLEN_NAME	8

/*
 * A re-wrapped line breaks with a newline and two ED_WRAP bytes, each shown
 * as a four-column gap like a tab.
 */
#define ED_WRAP		1

struct edmark {
	WORD mk_pos;
	WORD mk_line;
};

struct edwin {
	WORD ew_0;		/* +0 the edit buffer shown */
	WORD ew_top;		/* +2 */
	WORD ew_left;		/* +4 */
	WORD ew_rows;		/* +6 */
	WORD ew_cols;		/* +8 */
	WORD ew_row;		/* +10 cursor row */
	WORD ew_col;		/* +12 cursor column */
	WORD ew_14;		/* +14 the line flagged by ew_18 */
	BYTE ew_sel;		/* +16 selection shown */
	BYTE ew_17;		/* +17 redraw the whole window */
	BYTE ew_18;		/* +18 redraw line ew_14 */
	BYTE ew_curon;		/* +19 cursor block drawn */
	BYTE ew_blink;		/* +20 cursor blinking */
};

struct edbuf {
	BYTE *eb_text;			/* +0 */
	WORD eb_size;			/* +4 capacity */
	struct edmark eb_mk[6];		/* +6 mark 1 is the length, 2 the point */
};

#endif
