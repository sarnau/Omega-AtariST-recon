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

#endif
