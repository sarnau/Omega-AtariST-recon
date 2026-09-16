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
 * handed a zero width, computes strlen(text) + (mn_img ? 2 : 0) + 2 +
 * (key && !islower(key) ? 2 : 0) for its one line, which is term for term
 * what the loop below accumulates over all of them.  So mn_img is the
 * two-column mark gutter, and a key equivalent that is not a lower-case
 * letter costs two more columns -- mnukey() at 0x23064 is the other half of
 * that convention: it masks an upper-case equivalent with 31, so a
 * non-lower-case key is a control character and draws as "^X".
 *
 * mn_flags bit 2 is set by mnuproc.c when a pop-up adopts the descriptor,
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
#include "menu.h"

EXTERN VOID sprintf();			/* 0x300e4 */
EXTERN WORD strlen();			/* 0x2fd64 */
EXTERN WORD islower();			/* 0x2f42a */
EXTERN WORD max();			/* 0x30824 */

WORD mnuwid(md)
MENU *md;
{
	MITEM *mi;
	WORD wid;
	WORD i;
	WORD n;
	BYTE buf[80];

	if (md->mn_flags & 4)
		wid = 0;
	else
		wid = strlen(md->mn_text);
	mi = md->mn_item;
	for (i = 0; i < md->mn_nitem; i++, mi++) {
		if (mi->mi_flag & 2)
			continue;
		sprintf(buf, mi->mi_text, mi->mi_val);
		n = strlen(buf);
		if (mi->mi_key && !islower(mi->mi_key))
			n += 2;
		wid = max(wid, n);
	}
	if (md->mn_img)
		wid += 2;
	wid += 2;
	md->mn_wide = wid;
	return (wid);
}
