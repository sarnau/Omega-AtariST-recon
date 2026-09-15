/*
 * EDCURSOR.C - the text editor's selection highlight, blinking cursor and
 * typed-character filter, at 0x12674..0x12a46.
 *
 * Five link a6 frames and no tail gap, 978 bytes, and 18 bytes of .data at
 * 0x324c8 -- the filename filter's character set -- between EdGetSPos's
 * string and EdBuffSwap's.
 *
 *   0x12674  edhilit  344  invert the span between two (row, col) points in at
 *                          most three blocks: rest of the first row, the
 *                          middle rows, start of the last
 *   0x127cc  edcxor   142  XOR the cursor block at the cursor cell
 *   0x1285a  edchide   58  erase the cursor if it is drawn on this row
 *   0x12894  edctick  218  the blink tick: off after 18 ticks, on after 54
 *   0x1296e  edtype   216  take one typed character
 *
 * EDTYPE IS THE FILENAME FILTER.  The mode edfmt() sets decides what may be
 * typed: 0, the program editor, and 3 accept anything; 2 also takes a
 * space; every other mode refuses a control character, anything above '~',
 * and the GEMDOS-illegal characters :.;,=+<>|/"[]\*? -- which is how the
 * ID disk's name and password fields and the "Save As:" field keep a
 * filename legal.  In mode 0 an accepted character first takes an undo
 * snapshot and afterwards marks the program modified.
 *
 * THE WINDOW RECORD at edwin, as far as these functions read it: top and
 * left at +2 and +4, rows and columns at +6 and +8, the cursor's row and
 * column at +10 and +12, and flags for "selection shown", "cursor drawn" and
 * "cursor blinks" at +16, +19 and +20.
 *
 * NAMES.  All five functions and the helpers edinvr 0x12490, eddelsl
 * 0x11a7e, EdInsChr 0x101a4 and the globals edwin, edfilt, edmaxln and
 * edbtime are COINED.  EdSaveUndo, EdShowPnt, edempty, edcmd and edchg are
 * committed spellings.
 *
 * BYTE-IDENTICAL: 978 bytes of text, 0 masked and 0 strong mismatches, and
 * 18 bytes of data identical to the image.  Every function alone, and the
 * module, matches once in the text.
 *
 * FLAGS: the base plus -J and -@vextop, which supplies the ext.w before
 * strchr's push that c168 otherwise drops.
 */
#include "portab.h"

EXTERN VOID edinvr();			/* 0x12490 -- XOR a block of character cells */
EXTERN VOID eddelsl();			/* 0x11a7e -- delete the selection, if any */
EXTERN WORD EdInsChr();			/* 0x101a4 -- insert one character */
EXTERN WORD edempty();			/* 0x1082c */
EXTERN VOID EdSaveUndo();		/* 0x918e -- snapshot for undo */
EXTERN VOID EdShowPnt();		/* 0x11784 -- scroll the point into view */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN LONG timrd();			/* 0x2b094 */
EXTERN VOID scalexy();			/* 0x2be24 */
EXTERN VOID scalrel();			/* 0x2c0ba */
EXTERN VOID beep();			/* 0x2cfac */
EXTERN BYTE *strchr();			/* 0x2fd8a */

struct edwin {
	WORD ew_0;
	WORD ew_top;		/* +2 */
	WORD ew_left;		/* +4 */
	WORD ew_rows;		/* +6 */
	WORD ew_cols;		/* +8 */
	WORD ew_row;		/* +10 cursor row */
	WORD ew_col;		/* +12 cursor column */
	WORD ew_14;
	BYTE ew_sel;		/* +16 selection shown */
	BYTE ew_17;
	BYTE ew_18;
	BYTE ew_curon;		/* +19 cursor block drawn */
	BYTE ew_blink;		/* +20 cursor blinking */
};

EXTERN struct edwin *edwin;		/* 0x36baa -- the current text window */
EXTERN BYTE edfilt;			/* 0x36be4 -- edfmt's input filter */
EXTERN WORD edmaxln;			/* 0x36b22 -- edfmt's length limit */
EXTERN LONG edbtime;			/* 0x36be6 -- next cursor blink tick */
EXTERN BYTE edcmd;			/* 0x38f8c -- the edit command code */
EXTERN BYTE edchg;			/* 0x390ba -- the program text is modified */

VOID edhilit(r1, c1, r2, c2)
WORD r1, c1, r2, c2;
{
	WORD t;

	if (r1 < 0)
		r1 = c1 = 0;
	if (r2 < 0)
		r2 = c2 = 0;
	if (r1 >= edwin->ew_rows) {
		r1 = edwin->ew_rows;
		c1 = 0;
	}
	if (r2 >= edwin->ew_rows) {
		r2 = edwin->ew_rows;
		c2 = 0;
	}
	if (c1 > edwin->ew_cols)
		c1 = edwin->ew_cols;
	if (c2 > edwin->ew_cols)
		c2 = edwin->ew_cols;
	if (r2 < r1 || r2 == r1 && c2 < c1) {
		t = r1;
		r1 = r2;
		r2 = t;
		t = c1;
		c1 = c2;
		c2 = t;
	}
	if (r1 < r2) {
		if (c1 > 0) {
			edinvr(r1, c1, r1 + 1, edwin->ew_cols);
			r1++;
		}
		edinvr(r1, 0, r2, edwin->ew_cols);
		c1 = 0;
	}
	edinvr(r2, c1, r2 + 1, c2);
}

VOID edcxor()
{
	WORD top, left, bot, rgt;

	scalexy(edwin->ew_top + edwin->ew_row * 4,
		edwin->ew_left + edwin->ew_col * 4, &top, &left);
	scalrel(top, left, 4004, 4001, &bot, &rgt);
	fillrec(top, left, bot, rgt, 129);
}

VOID edchide(row)
WORD row;
{
	if (edwin->ew_curon) {
		if (row < 0 || row == edwin->ew_row) {
			edcxor();
			edwin->ew_curon = 0;
		}
	}
}

VOID edctick()
{
	if (edwin->ew_sel) {
		return;
	}
	if (edwin->ew_curon) {
		if (timrd() >= edbtime) {
			edcxor();
			edwin->ew_curon = 0;
			edbtime = timrd() + 18;
		}
	} else if (edwin->ew_blink && timrd() >= edbtime &&
		   edwin->ew_row >= 0 && edwin->ew_row < edwin->ew_rows &&
		   edwin->ew_col >= 0 && edwin->ew_col <= edwin->ew_cols) {
		edcxor();
		edwin->ew_curon = -1;
		edbtime = timrd() + 54;
	}
}

BYTE edtype(c)
BYTE c;
{
	if (edfilt && edfilt != 3 && (edfilt != 2 || c != ' ') &&
	    (c <= ' ' || c > '~' || *strchr(":.;,=+<>|/\"[]\\*?", c))) {
		return 0;
	} else {
		if (!edfilt) {
			edcmd = 4;
			EdSaveUndo();
		}
		eddelsl();
		if (edempty() >= edmaxln)
			beep();
		else {
			if (!EdInsChr(c))
				beep();
			if (!edfilt) {
				edchg = -1;
				EdShowPnt();
			}
		}
	}
	return (BYTE) -1;
}
