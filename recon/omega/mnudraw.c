/*
 * MNUDRAW.C - paint a dropped-down menu, at 0x22954.
 *
 * One function, 646 bytes, the whole span: a single link a6 frame, no tail
 * gap and no hand-written assembly.  omega/mnurun.c already names it --
 * `EXTERN VOID mnudraw();  /_ 0x22954 -- paint the menu _/' -- and calls it
 * with the descriptor right after mnuwid() has cached the width.  The other
 * two callers are 0x225f4, inside the menu-bar routine at 0x22418, and
 * 0x272a8 in the pop-up code; all three push one pointer.
 *
 * It walks the descriptor once and hands every line to mnuline() at 0x23474,
 * whose eight parameters (y, x, wid, str, key, iflag, img, mflag) fix the
 * argument order here: the title goes out with a key and an iflag of zero and
 * with md_flags | 2 -- bit 1 is mnuline's "centre the text" -- and each item
 * with its own mi_key and mi_flag.  md_mark rides along as mnuline's img, the
 * two-column mark gutter mnuwid() measured.
 *
 * The line pitch is 4, or 5 when md_flags bit 4 asks for mnuline's raised
 * line.  md_flags bit 3 shifts the whole menu down by one pitch for every
 * entry the loop below will skip, which keeps a menu whose dead entries have
 * been switched off hanging from the same place; bit 2 is mnuproc.c's
 * "adopted by a pop-up", and suppresses the caption exactly as it does in
 * mnuwid().
 *
 * The y the item loop starts from is written back to md_top before anything
 * is drawn, because mnuhit() at 0x22bda reads that field and md_x as the
 * origin it hands unscale(), then divides the offset by the same 4 or 5 to
 * name the item under the mouse.  That is the one field this module and
 * mnuhit share, and it is why the store comes before mourest().
 *
 * An entry with a null mi_fmt prints as an empty line -- buf[0] = 0 rather
 * than a sprintf -- which is how a separator is drawn.
 *
 * The tail is the drop shadow.  The running y is the logical row just past
 * the last line, so scalexy() turns (y, x+1) into pixels in place and a
 * second scalexy() turns the descriptor's own top-right corner into top and
 * rgt; y then steps down one pixel, two on the tall screen, and the two
 * fillrec() calls lay a colour-0 rule under the menu and another down its
 * right-hand side.  scrhigh() >= 300 is the same tall-screen test mnuline(),
 * fillrec(), slddraw(), pnltitl() and selmark() make.
 *
 * Flags: -K for the cmpi.w against the height scrhigh() returned, the same
 * one those five modules take.  -@bopnr, because `1 + (... ? 1 : 0)' has its
 * hard operand on the right of the add and the original compiles it straight
 * into NR -- the stock row pushes and pops, and add.w (sp)+,Dn occurs nowhere
 * in the image.  -@relvh, because inside that operand the call's result does
 * not lend its register to the rest of the tree: the original writes move.l
 * d0,d1 and compares d1, where the adoption rule would have gone on working
 * in d0.  -Q is NOT needed: the one other ?: here is assigned to a variable,
 * not pushed, so it never reaches the argument rule.
 */
#include "portab.h"

EXTERN VOID sprintf();			/* 0x300e4 */
EXTERN VOID mourest();			/* 0x2b16c -- lift the cursor, as scrdiss does */
EXTERN VOID moudraw();			/* 0x2b886 -- put it back */
EXTERN VOID mnuline();			/* 0x23474 -- draw one menu line */
EXTERN VOID scalexy();			/* 0x2be24 -- logical corner -> pixel corner */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN WORD scrhigh();			/* 0x2a01c -- physical screen height */

/*
 * One menu entry, eight bytes; mnuwid.c at 0x22f64 names these fields and
 * this module reads all four of them.
 */
typedef struct {
	LONG	mi_fmt;				/* printf format for the line, 0 for a gap */
	WORD	mi_val;				/* its one argument */
	BYTE	mi_key;				/* keyboard equivalent, 0 for none */
	BYTE	mi_flag;			/* 0x02: not a real entry */
} MITEM;

/*
 * The menu descriptor.  mnuwid.c calls +16 md_pad16 and mnset.c mn_pad16;
 * this module writes it and mnuhit() at 0x22bda reads it, so it is named for
 * that here: the logical row the first item line occupies.
 */
typedef struct {
	LONG	md_titl;			/* the menu bar caption */
	MITEM	*md_item;			/* the entry array */
	WORD	md_y;				/* where the menu is placed */
	WORD	md_x;
	BYTE	md_nitem;			/* how many entries */
	BYTE	md_flags;			/* 0x04 no caption, 0x08 shift, 0x10 raised */
	WORD	md_mark;			/* the two-column mark gutter */
	WORD	md_top;				/* the first item's row, for mnuhit() */
	WORD	md_wid;				/* the width mnuwid() cached */
} MENU;

VOID mnudraw(md)
MENU *md;
{
	MITEM	*mi;
	WORD	y;
	WORD	x;
	WORD	top;
	WORD	rgt;
	WORD	wid;
	WORD	i;
	WORD	n;
	WORD	hgt;
	BYTE	buf[80];

	y = md->md_y;
	x = md->md_x;
	wid = md->md_wid;
	hgt = (md->md_flags & 16) ? 5 : 4;
	if (md->md_flags & 8) {
		n = 0;
		for (i = 0, mi = md->md_item; i < md->md_nitem; i++, mi++)
			if (mi->mi_flag & 2)
				n++;
		y += n * 4;
		if (md->md_flags & 16)
			y += n;
	}
	md->md_top = y;
	mourest();
	if (!(md->md_flags & 4))
		mnuline(y - hgt, x, wid, md->md_titl, 0, 0, md->md_mark,
			md->md_flags | 2);
	for (i = 0, mi = md->md_item; i < md->md_nitem; i++, mi++) {
		if (mi->mi_flag & 2)
			continue;
		if (mi->mi_fmt)
			sprintf(buf, mi->mi_fmt, mi->mi_val);
		else
			buf[0] = 0;
		mnuline(y, x, wid, buf, mi->mi_key, mi->mi_flag, md->md_mark,
			md->md_flags);
		y += hgt;
	}
	scalexy(y, x + 1, &y, &x);
	scalexy(md->md_y + 1, md->md_x + wid * 4, &top, &rgt);
	y += 1 + (scrhigh() >= 300 ? 1 : 0);
	fillrec(y, x, y + 1, rgt + 1, 0);
	fillrec(top, rgt, y, rgt + 1, 0);
	moudraw();
}
