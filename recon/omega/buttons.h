/*
 * BUTTONS.H - BUTTONS.DAT, the program editor's button panel.
 *
 * The file is BT_SIZE bytes, read to just behind NEW_SYN.DAT's image: an
 * index of BT_NINDEX four-byte entries, {UWORD code; UWORD off;}, and then
 * the records' text from BT_TEXT.  A record runs from text[off[i]] to
 * text[off[i + 1]].  code is a butword: the menu path to the record.
 */
#ifndef BUTTONS_H
#define BUTTONS_H

#define BT_SIZE		2048		/* the file */
#define BT_NINDEX	226		/* index entries */
#define BT_TEXT		904		/* where the records begin: 226 * 4 */

/*
 * A record's first byte is its type and the second its argument (syntype
 * and synarg).  Any other type is a panel of buttons, type rows by
 * argument columns, whose labels follow.
 */
#define BT_VARLIST	60		/* a variable page: its title from byte 1 */
#define BT_TEMPLATE	70		/* show NEW_SYN.DAT statement synarg */
#define BT_CMD		252		/* enter NEW_SYN.DAT statement synarg */

/*
 * The bytes of a label or title run.  0..BT_LASTDIGIT are digits, the
 * values up to NTOKEN words (tokens.h), SY_OPTIONAL marks an optional word,
 * and SY_CONST8..BT_LASTARG, but for SY_THENLAB, stand for the operand the
 * panel has read.
 */
#define BT_LASTDIGIT	9		/* the highest literal digit */
#define BT_LASTARG	182		/* the highest operand placeholder */
#define BT_PHRASE	0xfb		/* a word and one or two operands follow */
#define BT_TITLEEND	0xfe		/* ends a record's title */

/*
 * butword, the instruction the panel is assembling: four fields, filled in
 * order, and a two-bit field counter.  A button value is shifted in by 12,
 * 9, 5 or 2 bits.
 */
#define BW_LEVEL1	0xf000		/* bits 12..15 */
#define BW_LEVEL2	0x0e00		/* bits 9..11 */
#define BW_LEVEL3	0x01e0		/* bits 5..8 */
#define BW_LEVEL4	0x001c		/* bits 2..4 */
#define BW_FIELD	3		/* the field counter, butmode */
#define BW_NONE		0x7cc0		/* nothing selected */
#define BW_ADDLO	0x84a0		/* between these two a button value is */
#define BW_ADDHI	0x84ba		/*   added to butword, not shifted in */

/*
 * butmode, the field counter: what the panel on screen collects.
 */
#define BM_NUMBER	1		/* the 2 x 4 pad: 1..7, then VAR */
#define BM_DIR		2		/* the 3 x 3 compass pad, VAR in the middle */
#define BM_VAR		3		/* a variable page */

/*
 * A button's value, its 1-based position on the panel (butpanl).  On the
 * number pad buttons 1..BN_NUMMAX give their own value and BN_NUMVAR is
 * VAR.  On the compass pad a direction is typed as a digit (butadd.c's
 * opdigs, NW N NE / W - E / SW S SE) and folded in as BN_CONST;
 * BN_DIRVAR, the middle, is VAR and is folded in as BN_DIRVARREC.
 */
#define BN_CONST	1		/* the record that takes the typed value */
#define BN_NUMMAX	7		/* the highest number-pad value */
#define BN_NUMVAR	8		/* the number pad's VAR */
#define BN_DIRVAR	5		/* the compass pad's VAR, its middle */
#define BN_DIRVARREC	9		/* the record the compass VAR leads to */
#define BN_DIRLAST	10		/* the highest compass value butadd accepts */
#define BN_SEARCH	12		/* the top panel's SEARCH */
#define BN_TITLE	100		/* the panel's title: back one level */

#endif
