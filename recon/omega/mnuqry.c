/*
 * MNUQRY.C - read one attribute back out of the menu bar, at 0x227ae.
 *
 * One function, 178 bytes, a single link a6 frame and no tail gap: it fills
 * the whole span between the rts at 0x227ac (mnuitms) and the frame at
 * 0x22860.  It is the by-number reader that pairs with mnuitem (0x2271a),
 * the by-number writer directly above it -- the two share a body almost line
 * for line, down to the same guard and the same complaint.  Both carry the
 * text "Invalid menu num (%d)", mnuitem's at 0x3395e and this one's at
 * 0x33974: the same string stored twice, which is the module's own proof
 * that Alcyon pools no literals, so the source writes it twice too.
 *
 * mnubar.c fixes the shape of the call: mnuqry(i + 1, 0, 36) reads menu i's
 * item count.  Menus are one-based to the caller, hence the leading num--,
 * done in place on the parameter exactly as mnuitem does it.  The guard is
 * the one difference between the two: mnuitem rejects anything below 0 with
 * a bare tst, while this one compares against -1 and lets it through,
 * because menu number 0 -- -1 after the decrement -- is the question "how
 * many menus are on the bar?" and is answered from the counter itself.
 *
 * Everything else is delegated.  With an item number of 0 or more the call
 * goes straight to mnuget (0x23348) with the descriptor pulled out of the
 * live bar table, so every attribute mnuget knows is reachable by number.
 * A negative item asks about the bar slot rather than the menu, and only two
 * attributes live there: 40, the title's x, and 45, its width -- the same
 * two fields mnubdrw hands to mnuline at 0x226ee and 0x226da, where the
 * width is divided by four, so both are held in quarter-character units.
 * Anything else answers 0.
 *
 * Names coined here: mnucnt for the byte at 0x36f44 (mnunew clears it,
 * mnuadd refuses a thirteenth menu on it, and mnuitem and mnubdrw both
 * bound their loops with it) and mnubtab for the eight-byte-a-slot bar table
 * at 0x36f46, with mb_menu/mb_xpos/mb_wide for its three fields; the offsets
 * are the binary's.  mnuqry itself is settled by mnubar.c, and mnuget by
 * the reconstruction at 0x23348.
 *
 * Flags: the menu group's baseline exactly, nothing added.
 */
#include "portab.h"

typedef struct {
	BYTE	cnt;			/* menus on the bar */
	BYTE	flag;			/* 0x10: the bar is five units high */
} MNUSTAT;
EXTERN MNUSTAT mnustat;		/* 0x36f44 -- mnunew.c */

EXTERN VOID Error();			/* 0x15be4 */
EXTERN WORD mnuget();			/* 0x23348 -- one attribute of a menu */

/*
 * One slot of the menu bar: the descriptor, and where the title sits.  x and
 * width are in quarter-character units -- 0x226da shifts the width down by
 * two before drawing with it.
 */
typedef struct {
	BYTE	*mb_menu;			/* 0  the menu descriptor */
	WORD	mb_xpos;			/* 4  attribute 40 */
	WORD	mb_wide;			/* 6  attribute 45 */
} MBAR;

EXTERN MBAR mnubtab[];			/* 0x36f46 -- twelve slots */

WORD mnuqry(num, item, attr)
WORD num;
WORD item;
WORD attr;
{
	num--;
	if (num < -1 || num >= mnustat.cnt)
		Error("Invalid menu num (%d)", num);
	if (num < 0)
		return (mnustat.cnt);
	if (item >= 0)
		return (mnuget(mnubtab[num].mb_menu, item, attr));
	switch (attr) {
	case 40:
		return (mnubtab[num].mb_xpos);
	case 45:
		return (mnubtab[num].mb_wide);
	}
	return (0);
}
