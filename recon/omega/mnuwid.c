/*
 * MNUWID.C - measure a menu and cache the width it needs, at 0x22f64.
 *
 * One function, 240 bytes, the whole span: a single link a6 frame and no
 * tail gap.  It walks a menu descriptor's entries, formats each one the way
 * the line painter will, and leaves the widest result -- plus the two
 * columns of border, plus two more for the mark column -- in the
 * descriptor's own width field, returning it as well.
 *
 * Its three callers all take the returned value: 0x2252e measures the menu
 * bar's nth menu before opening it, 0x2315c re-measures before mnuline()
 * paints, and 0x271a2 is mnuproc.c's draw arm, `if (mnuwid(md) <
 * ob->sl_len)', which widens a pop-up to its object.  That last one is what
 * fixes the argument order and the return type.
 *
 * The layout arithmetic is mnuline()'s at 0x23474 repeated: that routine,
 * handed a zero width, computes strlen(text) + (md_mark ? 2 : 0) + 2 +
 * (key && !islower(key) ? 2 : 0) for its one line, which is term for term
 * what the loop below accumulates over all of them.  So md_mark is the
 * two-column mark gutter, and a key equivalent that is not a lower-case
 * letter costs two more columns -- mnukey() at 0x23064 is the other half of
 * that convention: it masks an upper-case equivalent with 31, so a
 * non-lower-case key is a control character and draws as "^X".
 *
 * md_flags bit 2 is set by mnuproc.c when a pop-up adopts the descriptor,
 * and it is exactly the bit that suppresses the title here -- a menu hanging
 * off a dialog item has no menu-bar caption to make room for.  mi_flag bit 1
 * skips an entry entirely; the same bit is handed to mnuline() as its
 * seventh argument and picks the line's colours.
 *
 * Exact on the baseline flags, nothing added and nothing dropped.  The five
 * masked words are the operands of the five external calls and each one
 * resolves to a settled address: strlen 0x2fd64 twice, sprintf 0x300e4,
 * islower 0x2f42a, max 0x30824.  Every other byte matches.
 */
#include "portab.h"

EXTERN VOID sprintf();			/* 0x300e4 */
EXTERN WORD strlen();			/* 0x2fd64 */
EXTERN WORD islower();			/* 0x2f42a */
EXTERN WORD max();			/* 0x30824 */

/*
 * One menu entry, eight bytes.  mnuproc.c names the last two mi_fg/mi_bg;
 * mnukey() at 0x23064 reads +6 as the keyboard equivalent and this module
 * reads +7 as a flag word, so they are named for that here.
 */
typedef struct {
	LONG	mi_fmt;				/* printf format for the line */
	WORD	mi_val;				/* its one argument */
	BYTE	mi_key;				/* keyboard equivalent, 0 for none */
	BYTE	mi_flag;			/* 0x02: not a real entry */
} MITEM;

/*
 * The menu descriptor.  mnuproc.c calls +0 md_pad0, +12 md_pad12 and +14
 * md_w14; this module is the one that reads all three.
 */
typedef struct {
	LONG	md_titl;			/* the menu bar caption */
	MITEM	*md_item;			/* the entry array */
	WORD	md_y;				/* where the menu is placed */
	WORD	md_x;
	BYTE	md_nitem;			/* how many entries */
	BYTE	md_flags;			/* 0x04: adopted by a pop-up, no caption */
	WORD	md_mark;			/* reserve the two-column mark gutter */
	WORD	md_pad16;
	WORD	md_wid;				/* the width, cached here */
} MENU;

WORD mnuwid(md)
MENU *md;
{
	MITEM *mi;
	WORD wid;
	WORD i;
	WORD n;
	BYTE buf[80];

	if (md->md_flags & 4)
		wid = 0;
	else
		wid = strlen(md->md_titl);
	mi = md->md_item;
	for (i = 0; i < md->md_nitem; i++, mi++) {
		if (mi->mi_flag & 2)
			continue;
		sprintf(buf, mi->mi_fmt, mi->mi_val);
		n = strlen(buf);
		if (mi->mi_key && !islower(mi->mi_key))
			n += 2;
		wid = max(wid, n);
	}
	if (md->md_mark)
		wid += 2;
	wid += 2;
	md->md_wid = wid;
	return (wid);
}
