/*
 * MNUBDRW.C - paint the assembled menu bar, at 0x22682.
 *
 * One function, 152 bytes, the whole span between the rts at 0x22680 and the
 * frame at 0x2271a (mnuitem).  One link a6 frame, no tail gap.
 *
 * The name is committed: omega/mnubar.c declares `EXTERN VOID mnubdrw()' at
 * this address as "paint the assembled bar" and is the only caller -- the
 * tail of mnubar (0x23828), after mnunew/mnuadd/mnuitms/mnuqry have built the
 * live bar.  It takes no arguments and the call pushes none.  Note it is NOT
 * mnudraw (0x22954): that one paints a menu that has been dropped down, this
 * one paints the row of titles across the top.
 *
 * The live bar is the eight-byte table at 0x36f46 that mnuadd fills in, with
 * the entry count in the byte just below it at 0x36f44.  A slot holds the
 * descriptor pointer and then x and width in quarter-character units -- the
 * quarter is what the asr.w #2 at 0x226de undoes, since mnuline takes a width
 * in whole characters and multiplies it back by four itself.  omega/mnuget.c
 * documents the same field from the other end: attribute 45 answers the menu
 * width multiplied by four out of this table.
 *
 * The eight parameters are mnuline's own (omega/mnuline.c): y is the constant
 * 8000, the logical top of the screen that scalexy() maps to row zero; x and
 * wid come from the bar slot; str is the descriptor's title; key is zero, so
 * a bar title never draws an accelerator; iflag is bit 0 of the descriptor's
 * flag byte, which is mnuline's enabled/greyed colour bit; img is the word at
 * offset 14, the icon pair -- mnuwid widens a menu by two columns at 0x23034
 * exactly when it is set, which is the two columns mnuline reserves for the
 * same field; and mflag is that flag byte with bit 1 forced on, mnuline's
 * "centre the text" bit, so every title is centred in its slot no matter what
 * the descriptor says.  Bit 4 is left alone, so the bar is one flat fill and
 * the raised rule stays the drop-down title's.
 *
 * The descriptor is hoisted into a local of its own -- four separate
 * move.l -4(a6),a0 in the argument list, but only one indexed load -- while
 * the two words that come out of the bar slot recompute the i * 8 index each
 * time, because each is its own argument expression and c168 CSEs neither.
 * The local is declared before the counter: the long sits at -4, hard against
 * the frame pointer, and the counter below it at -6.
 *
 * Flags: the menu group's baseline and nothing else.  152 bytes, no unmasked
 * mismatch, and no branch-width residual -- the forward bra at 0x2268a is
 * short in both and the loop's backward blt is at -136, past short range.
 */
#include "portab.h"

typedef struct {
	BYTE	cnt;			/* menus on the bar */
	BYTE	flag;			/* 0x10: the bar is five units high */
} MNUSTAT;
EXTERN MNUSTAT mnustat;		/* 0x36f44 -- mnunew.c */

EXTERN VOID mnuline();			/* 0x23474 -- draw one menu or panel line */

/*
 * The menu descriptor, twenty bytes; the layout is omega/mnuget.c's.  Only
 * the title, the flag byte and the icon word are touched here.  Offset 14 is
 * the icon: mnuline hands it to Tdraw as (img >> 7, img & 127).
 */
typedef struct {
	LONG	mn_text;			/* 0  the title */
	LONG	mn_item;			/* 4  the item list */
	WORD	mn_nline;			/* 8 */
	WORD	mn_xpos;			/* 10 */
	BYTE	mn_nitem;			/* 12 */
	BYTE	mn_flag;			/* 13 bit 0 enabled, bit 1 centred */
	WORD	mn_img;				/* 14 icon pair, or zero */
	WORD	mn_high;			/* 16 */
	WORD	mn_wide;			/* 18 */
} MENU;

/*
 * One slot of the live bar, eight bytes: the stride is asl.w #3 at 0x22690,
 * 0x226d2 and 0x226e6, and mnuadd builds it.  x and width are in quarter
 * characters.
 */
typedef struct {
	MENU	*mb_menu;			/* 0  the descriptor mnuadd installed */
	WORD	mb_x;				/* 4  left edge, quarter characters */
	WORD	mb_wide;			/* 6  width, quarter characters */
} MBAR;

EXTERN MBAR	mnubtab[];		/* 0x36f46 -- the live bar */

VOID mnubdrw()
{
	MENU	*mn;
	WORD	i;

	for (i = 0; i < mnustat.cnt; i++) {
		mn = mnubtab[i].mb_menu;
		mnuline(8000, mnubtab[i].mb_x, mnubtab[i].mb_wide >> 2,
			mn->mn_text, 0, mn->mn_flag & 1, mn->mn_img,
			mn->mn_flag | 2);
	}
}
