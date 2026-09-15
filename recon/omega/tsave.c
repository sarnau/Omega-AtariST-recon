/*
 * TSAVE.C - writing a tile library back to disk, and three small group
 * accessors, at 0x1663e..0x1683a.
 *
 * Five link a6 frames and no tail gap, 508 bytes; committed tplane.c starts
 * at 0x1683a.
 *
 *   0x1663e  Twrite   306  fileproc() callback: header, offsets, tile data
 *   0x16770  TSave    132  "name" + .TLB, written through Twrite
 *   0x167f4  Tfree     24  release a group
 *   0x1680c  Tdrop     20  release the groups loaded from a file (0 = all)
 *   0x16820  Tcount    26  the tile count of a group
 *
 * TSave(disk, name, group) is TLoad's inverse: the .TLB file is the TLBHDR
 * ("TLBR", file length, tile count), count + 1 long offsets out of
 * toffset[group], then the tile bodies from group memory in 16384-byte
 * Fwrites -- the same layout CREDITS.TLB has on the disk.
 *
 * DEAD CODE.  TSave and Tcount have no reference of any kind: no absolute
 * long in text or data, no pc-relative bsr, jsr, lea or pea.  Twrite's only
 * reference is TSave's own pea, so it is dead with it.  The editor that
 * wrote tile libraries is not in the game.  Tfree has 35 callers; Tdrop one,
 * the jsr at 0x15e26 with a 0L argument.
 *
 * NAMES.  Tfree is credits.c's and mainscr.c's; grpfree sndfree.c's;
 * group_get_ptr btxres.c's; toffset tlib.c's; Fwrite, fileproc, addext,
 * strcpy and Error committed spellings.  TSave (after TLoad), Twrite,
 * Tdrop, Tcount, grpdrop 0x4468 and tsavgrp 0x36ee2 (read and written only
 * here) are COINED; tlbhdr and TLBHDR are uncommitted tlbread.c's, field for
 * field; "No such group (%d) '%s'" is TSave's own string.
 *
 * SOURCE FORMS.  `(BYTE) (tsavgrp = group) < 0' is the ext.w after the store
 * (doscan.c and dofire.c have the same cast); plain `sizeof' against
 * Fwrite's result with c068 -S is the bcc -- `(UWORD) Fwrite(...)' without
 * -S builds identically.
 *
 * FLAGS: base plus -W -U -1 -@relzext -@idx2dr, c068 -S.  -W widens the
 * (BYTE) -1 argument to addext; -1 keeps Twrite's (BYTE) -1 return a
 * move.b.  -U: without it `toffset[tsavgrp][...]' overwrites the row address.
 * NEW FLAG -@relzext: a computed char against zero is ext.w / tst.w
 * (0x1677e, and 0xbc6e -- the only two in the image).  NEW FLAG -@idx2dr:
 * a[i][j] with a hard column index computes the column first, as a word,
 * then the row address into d1, then ext.l and add (0x166d6).  Each forced
 * onto every one of the 314 objects `make omega' builds: 0 change.
 *
 * BYTE-IDENTICAL: 508 bytes, 0 masked and 0 strong mismatches.  The masked
 * skeleton occurs once for the module and for each function except Tfree,
 * which also matches 0x14f4e.  The 28 bytes of .data occur once, at
 * 0x32be2: after TLoad's "TLB" and before tmouse.c's "Invalid TPallette".
 *
 * BOUNDARY.  Concatenated with committed tplane.c (0x1683a) under the union
 * of both flag sets the pair builds 1332 bytes with 0 and 0 -- no conflict,
 * which is weak evidence either way.
 */
#include "portab.h"

typedef struct {
	LONG	tl_magic;			/* "TLBR" */
	LONG	tl_size;			/* file length */
	WORD	tl_count;			/* tiles in the group */
} TLBHDR;

EXTERN BYTE *group_get_ptr();		/* 0x0458e -- btxres.c's name */
EXTERN VOID grpfree();			/* 0x04450 */
EXTERN VOID grpdrop();			/* 0x04468 */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN VOID fileproc();			/* 0x2cc86 */
EXTERN WORD Fwrite();			/* 0x2f7e8 */
EXTERN VOID addext();			/* 0x2fb44 */
EXTERN VOID strcpy();			/* 0x2fd3e */

EXTERN WORD tsavgrp;			/* 0x36ee2 -- the group TSave hands to Twrite */
EXTERN TLBHDR tlbhdr[];			/* 0x390e4 */
EXTERN LONG toffset[][97];		/* 0x392dc */

BYTE Twrite(fd)
WORD	fd;
{
	BYTE	*data;
	WORD	n;
	LONG	total;
	LONG	left;

	if (Fwrite(fd, &tlbhdr[tsavgrp], sizeof(TLBHDR)) < sizeof(TLBHDR))
		return (FALSE);
	n = (tlbhdr[tsavgrp].tl_count + 1) * 4;
	if (Fwrite(fd, toffset[tsavgrp], n) < n)
		return (FALSE);
	total = toffset[tsavgrp][tlbhdr[tsavgrp].tl_count];
	data = group_get_ptr(tsavgrp);
	for (left = total; left > 0; left -= n) {
		if (left >= 16384)
			n = 16384;
		else
			n = left;
		if (Fwrite(fd, data, n) < n)
			return (FALSE);
		data += n;
	}
	return ((BYTE) -1);
}

VOID TSave(disk, name, group)
BYTE	disk;
BYTE	*name;
BYTE	group;
{
	BYTE	path[80];

	if ((BYTE) (tsavgrp = group) < 0) {
		Error("No such group (%d) '%s'", group, name);
	} else {
		strcpy(path, name);
		addext(path, "TLB", (BYTE) -1);
		fileproc(disk, path, 1, Twrite);
	}
}

VOID Tfree(group)
BYTE	group;
{
	grpfree(group);
}

VOID Tdrop(name)
BYTE	*name;
{
	grpdrop(name);
}

WORD Tcount(group)
WORD	group;
{
	return (tlbhdr[group].tl_count);
}
