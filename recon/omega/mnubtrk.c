/*
 * MNUBTRK.C - run the menu bar, at 0x22418.
 *
 * One function, 618 bytes, the whole span between the rts at 0x22416 and the
 * frame at 0x22682 (mnubdrw): one link a6 frame, no tail gap.
 *
 * One call site, 0x228be, inside dlgnul at 0x22860 -- the dialog callback
 * registered fourteen times.  dlgnul's message 3 is a press, and its arm
 * here is `rc = mnubtrk(y, x); return (rc > 0)', with rc kept in the word at
 * 0x36fa6 that the reader at 0x2293a hands back and clears.  So the answer
 * is the encoded selection (menu + 1) << 8 | item, the same encoding the
 * keyboard matcher at 0x223c0 builds from the same two halves.
 *
 * The loop is the bar's whole behaviour.  Each round unscales the pointer
 * against the logical origin 8000,8000 -- the call rewrites y and x in
 * place, which is why the two parameters have their addresses taken -- and
 * if the pointer is in the title row, finds which menu it is over by walking
 * the live bar array at 0x36f46.  mnuadd (0x222b2) fills that array: eight
 * bytes a slot, the descriptor, the left edge in quarter-character units
 * biased by 8000, and the width strlen(title) * 4 + 8.  A menu number that
 * differs from the one showing closes the old menu -- scrflip back to the
 * clean page, scrcopy it forward again -- and opens the new one: mnuwid()
 * measures it, its corner is pinned so a wide menu at the right-hand end
 * still fits the 160 quarter-characters of screen, the title is inverted
 * with an exclusive-or fill and mnudraw() paints the body.
 *
 * With a menu open the pointer belongs to mnutrak (0x22d6a), which returns
 * -1 while the button is still down inside the menu.  Anything else ends the
 * round trip: the page is restored and the item returned, 0 for "nothing
 * chosen" and the encoded pair otherwise.  With no menu open the bar just
 * polls: a click anywhere else gives up with 0, and dohook() runs the menu
 * system's per-poll hook between polls.
 *
 * The vertical numbers are the bar's geometry and are written out rather
 * than derived.  The title row is four logical units high, five when
 * mnuflag carries 0x10 -- the bit mnuadd copies out of the first menu whose
 * descriptor has it, and the same bit mnutrak.c documents as mn_flags 0x10.
 * The fill's top edge is a pixel, not a logical unit, because the bar sits
 * at the top of the screen where scalexy() would return 0 anyway; the one or
 * two pixels added to it are the same nudge mnutrak() applies by hand to a
 * highlighted row on a tall screen.  Hence `0 + (...)': the 0 is the pixel
 * origin and it survives into the code as a move.w #0.
 *
 * sel does double duty.  Before the fill it is the inset the title's
 * highlight would be drawn with -- added to the left edge, taken off the
 * right, and never anything but zero, exactly like mnutrak()'s ind -- and
 * after it, it is the item mnutrak() came back with.  One frame slot, -12,
 * carries both.
 *
 * Flags: the menu group's baseline plus
 *   -M          `if ((sel = mnutrak(mp)) >= 0)' tests the register, tst.w d0.
 *   -Q          the two ?: on mnuflag are built in a register and used once.
 *   -W          setshow((BYTE) -1) keeps the ext.w, as in mnurun.
 *   -K          cmpi.w #300 against the register scrhigh() returned.
 *   -@ccbconst  and its companion: `while ((BYTE) -1)' must not pick up the
 *               ext.w -W would otherwise give the byte constant.
 *   -@bopnr     `8160 - mnuwid(mp) * 4' compiles the call-bearing operand
 *               straight into NR -- move.l d0,d1 / asl.w #2,d1.
 *   -@relvh     and scrhigh()'s result moves out of d0 the same way rather
 *               than lending d0 to the ?: hung off it.
 *   -@idxreg    mnubtab[i].mb_wide is indexed from d0 like every other field
 *               access here, not added up by hand.
 *   -@bopidx    and mb_x + mb_wide folds the second one into the add.
 *   -@right     `x <= mx + mnubtab[i].mb_wide' computes the sum first and
 *               loads x after it.  See the report: the flag needed two
 *               corrections to say this, both inert without it.
 */
#include "portab.h"

typedef struct {
	BYTE	cnt;			/* menus on the bar */
	BYTE	flag;			/* 0x10: the bar is five units high */
} MNUSTAT;
EXTERN MNUSTAT mnustat;		/* 0x36f44 -- mnunew.c */

EXTERN VOID setshow();			/* 0x29eca -- pick the drawn page */
EXTERN VOID scrcopy();			/* 0x29e16 -- shown page to the other */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID unscale();			/* 0x2c002 -- pixels to logical units */
EXTERN WORD mnuwid();			/* 0x22f64 -- lay the items out, width back */
EXTERN WORD min();			/* 0x30840 */
EXTERN WORD scrhigh();			/* 0x2a01c -- screen height in pixels */
EXTERN VOID fillrec();			/* 0x29626 -- clipped rectangle fill */
EXTERN VOID mnudraw();			/* 0x22954 -- paint a dropped-down menu */
EXTERN WORD mnutrak();			/* 0x22d6a -- track the press, -1 while busy */
EXTERN VOID moupos();			/* 0x2bb2e -- where the pointer is now */
EXTERN BYTE mouclik();			/* 0x2ba7e -- position, TRUE on a click */
EXTERN VOID dohook();			/* 0x22d52 -- the menu system's poll hook */

/*
 * The menu descriptor, named as mnuwid.c names it; only md_x is touched
 * here.  mnuadd sets md_y, and the corner is finished off below.
 */
typedef struct {
	LONG	md_titl;			/* the menu bar caption */
	LONG	md_item;			/* the entry array */
	WORD	md_y;				/* where the menu is placed */
	WORD	md_x;
	BYTE	md_nitem;			/* how many entries */
	BYTE	md_flags;
	WORD	md_mark;
	WORD	md_pad16;
	WORD	md_wid;				/* the width, cached by mnuwid */
} MENU;

/*
 * One slot of the live menu bar, eight bytes, as mnuadd fills it.
 */
typedef struct {
	MENU	*mb_menu;			/* the descriptor mnutab handed over */
	WORD	mb_x;				/* left edge, quarter characters from 8000 */
	WORD	mb_wide;			/* strlen(title) * 4 + 8 */
} MBAR;

EXTERN MBAR mnubtab[];			/* 0x36f46 */

WORD mnubtrk(y, x)
WORD y;
WORD x;
{
	MENU	*mp;				/* the menu showing */
	WORD	cur;				/* which one, -1 for none */
	WORD	i;
	WORD	mx;				/* a menu's left edge, unbiased */
	WORD	sel;				/* the title's inset, then the item */

	cur = -1;
	setshow((BYTE) -1);
	scrcopy();
	while ((BYTE) -1) {
		unscale(8000, 8000, y, x, &y, &x);
		if (y < ((mnustat.flag & 0x10) ? 5 : 4)) {
			for (i = 0; i < mnustat.cnt; i++) {
				mx = mnubtab[i].mb_x - 8000;
				if (x >= mx && x <= mx + mnubtab[i].mb_wide) {
					break;
				}
			}
			if (i >= mnustat.cnt)
				i = -1;
			if (cur != i) {
				if (cur >= 0) {
					scrflip();
					scrcopy();
				}
				if (i >= 0) {
					mp = mnubtab[i].mb_menu;
					mp->md_x = min(mnubtab[i].mb_x, 8160 - mnuwid(mp) * 4);
					sel = 0;
					fillrec(0 + (scrhigh() >= 300 ? 2 : 1),
						mnubtab[i].mb_x + sel,
						8000 + ((mnustat.flag & 0x10) ? 5 : 4),
						mnubtab[i].mb_x + mnubtab[i].mb_wide - sel,
						129);
					mnudraw(mp);
				}
				cur = i;
			}
		}
		if (cur >= 0) {
			if ((sel = mnutrak(mp)) >= 0) {
				scrflip();
				scrcopy();
				if (sel)
					return (((cur + 1) << 8) + sel);
				else
					return (0);
			} else
				moupos(&y, &x);
		} else {
			if (mouclik(&y, &x))
				return (0);
			dohook();
		}
	}
}
