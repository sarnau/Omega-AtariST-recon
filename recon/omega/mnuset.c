/*
 * MNUSET.C - set and read one attribute of a menu descriptor, at
 * 0x23210..0x23474.
 *
 * Two link a6 frames and no tail gap, 612 bytes: mnuset 0x23210 (312) and
 * mnuget 0x23348 (300).  Between committed mnurun.c (dead, 0x23118) and
 * mnuline.c (0x23474).
 *
 * NAMES.  Both are the committed callers': fspane.c and mnuitem.c declare
 * mnuset at 0x23210, mnuqry.c and mnuproc.c declare mnuget at 0x23348.  The
 * binary's own "Invalid menu item num (%d)" (0x3398e) is mnuset's range
 * check and agrees with the menu-item reading.  No name is coined here.
 *
 * mnuset(mn, item, tag, v) is the pointer-taking setter mnuitem forwards to
 * (and fspane calls directly to set the drive menu's entry count).  Item 0
 * is the menu itself: tag 39 its title, 36 its entry count, 45 its width.
 * Items 1..n are range-checked -- Error() reports and execution carries on,
 * exactly as in mnuitem -- and then take tags 16..18 and 23 (set flag bit
 * tag-16), 24..26 and 31 (clear bit tag-24), 32 the accelerator, 42 the
 * value word and 39 the label.  The fourth parameter is the union mnuitms.c
 * and mnuitem.c describe: a long for tag 39, the high word otherwise --
 * written the way dlgproc.c writes the same union.
 *
 * mnuget(mn, item, attr) is the reader.  Item < 1: bits 16, 17, 19, 20 of
 * the menu's flag byte as (BYTE) -1 / 0, 40 the x, 45 the width times four,
 * 36 the count.  Items: bits 16..18 and 23 of the item flag, 32 the key and
 * 42 the value.  Anything else is 0.  mnuqry (0x22812) and mnuproc (0x270e4)
 * call it; mnuproc's mnuget(md, 0, 36) is the count.
 *
 * The item's switch in mnuset is c068 -T's word table (the dispatch head at
 * 0x23322 is one of the ten the -T note in icode.c lists).  Its default slot
 * points at the switch's closing bra, not at the unlk, which is what
 * `default: ;' as the last label gives; that label also sits between the
 * last case's break and the end label, which is why that break stays word
 * under as68 -D.  The table follows the literal in .data (c068 -L).
 *
 * BYTE-IDENTICAL: 612 bytes, 0 masked and 0 strong mismatches, .data 84
 * bytes identical to 0x3398e.  Each function's masked skeleton, and the
 * module's, occurs once in the text.
 *
 * FLAGS: c068 -s -T -L; as68 -j -k -q -r -m -g -c -D; c168 base plus
 * -U -W -@eqopnr -@rightvh -@rightsc -@rightnr.  Nothing new.
 *   -U, -@eqopnr   ip->mi_flag |= 1 << (tag - 16): mask in d1, count in d0.
 *   -W             the ext.w on the flag byte.
 *   -@rightvh      mnuget's `flag & (1 << (attr - 16))': the shift first.
 *   -@rightsc      but `mn->mn_item + item' loads the pointer first --
 *                  mnuproc.c's rule, the same shape one module over.
 *   -@rightnr      the shift's scratch is d0, not d2.
 * -L puts the jump table after the literal; without it .data differs.
 */
#include "portab.h"

/* An item, eight bytes (mnuadd.c). */
typedef struct {
	LONG	mi_text;			/* 0  the label, tag 39 */
	WORD	mi_val;				/* 4  tag 42 */
	BYTE	mi_key;				/* 6  accelerator, tag 32 */
	BYTE	mi_flag;			/* 7  tags 16..23 set, 24..31 clear */
} MITEM;

/* The descriptor, twenty bytes (mnuadd.c). */
typedef struct {
	LONG	mn_text;			/* 0  the title, tag 39 */
	MITEM	*mn_item;			/* 4 */
	WORD	mn_ypos;			/* 8 */
	WORD	mn_xpos;			/* 10 attribute 40 */
	BYTE	mn_nitem;			/* 12 tag 36 */
	BYTE	mn_flag;			/* 13 */
	WORD	mn_ncol;			/* 14 */
	WORD	mn_high;			/* 16 */
	WORD	mn_wide;			/* 18 tag 45 */
} MENU;

EXTERN VOID Error();			/* 0x15be4 */

VOID mnuset(mn, item, tag, v)
MENU *mn;
WORD item;
WORD tag;
union {
	struct { WORD hi, lo; } w;
	LONG l;
} v;
{
	MITEM	*ip;

	if (!item) {
		switch (tag) {
		case 39:
			mn->mn_text = v.l;
			break;
		case 36:
			mn->mn_nitem = v.w.hi;
			break;
		case 45:
			mn->mn_wide = v.w.hi;
			break;
		}
	} else {
		item--;
		if (item < 0 || item >= mn->mn_nitem)
			Error("Invalid menu item num (%d)", item);
		ip = mn->mn_item + item;
		switch (tag) {
		case 16:
		case 17:
		case 18:
		case 23:
			ip->mi_flag |= 1 << (tag - 16);
			break;
		case 24:
		case 25:
		case 26:
		case 31:
			ip->mi_flag &= ~(1 << (tag - 24));
			break;
		case 32:
			ip->mi_key = v.w.hi;
			break;
		case 42:
			ip->mi_val = v.w.hi;
			break;
		case 39:
			ip->mi_text = v.l;
			break;
		default:
			;
		}
	}
}

WORD mnuget(mn, item, attr)
MENU *mn;
WORD item;
WORD attr;
{
	MITEM	*ip;

	if (item < 1) {
		switch (attr) {
		case 16:
		case 17:
		case 19:
		case 20:
			return ((mn->mn_flag & (1 << (attr - 16))) ? (BYTE) -1 : 0);
		case 40:
			return (mn->mn_xpos);
		case 45:
			return (mn->mn_wide << 2);
		case 36:
			return (mn->mn_nitem);
		}
	} else {
		ip = mn->mn_item + item - 1;
		switch (attr) {
		case 16:
		case 17:
		case 18:
		case 23:
			return ((ip->mi_flag & (1 << (attr - 16))) ? (BYTE) -1 : 0);
		case 32:
			return (ip->mi_key);
		case 42:
			return (ip->mi_val);
		}
	}
	return (0);
}
