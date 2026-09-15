/*
 * TLOAD.C - load a .TLB tile library into a group slot, at 0x164e2..0x1663e.
 *
 * One link a6 frame, no tail gap, 348 bytes, and 4 bytes of .data -- "TLB"
 * -- at 0x32bde: directly after Tlbread's two strings (0x32b9a..0x32bdd)
 * and directly before "No such group (%d) '%s'" (0x32be2, 0x16770's).  So
 * the data order agrees with Tlbread, TLoad and 0x16770 being in text order.
 *
 * The shape is btx_load's (btxres.c): append the extension, reserve the
 * group, and read the file through fileproc with Tlbread as the callback
 * when the reservation says so.  The other arm finds the library already in
 * group memory: it copies the table of n + 1 words stored at its head back
 * out and rebuilds toffset[group] from it -- the first tile starts behind
 * that table, and each next one a tile length further on.
 *
 * NAMES.  TLoad is credits.c's, grpresrv btxres.c's, group_get_ptr
 * btxres.c's, Tlbread, tcurgrp, tlbhdr and toffset tlbread.c's and tlib.c's.
 * Tconvgrp (0x1600a, which walks every tile of the group through Tlocate
 * once it is read) is committed thuffrd.c's; this file's agent first
 * called it by a coined name of its own.
 *
 * BYTE-IDENTICAL: 348 bytes, 0 masked and 0 strong mismatches.  FLAGS: the
 * base plus c168 -W -@idx2d -U -3 -@scridx -@asguext, and one c168 change:
 * -R's store into an indexed member whose assignment is itself a value
 * (ctasg04i, n = tlbhdr[group].tl_count = sizes[0]) otherwise builds the
 * destination address in the register holding the value.
 */
#include "portab.h"

typedef struct {
	LONG tl_magic;			/* 'TLBR' */
	LONG tl_size;			/* the file's length */
	WORD tl_count;			/* tiles; negative for a Huffman library */
} TLBHDR;

EXTERN BOOLEAN grpresrv();		/* 0x04182 -- btxres.c's name */
EXTERN BYTE *group_get_ptr();		/* 0x0458e -- btxres.c's name */
EXTERN VOID Tconvgrp();			/* 0x1600a */
EXTERN BYTE Tlbread();			/* 0x1628e -- tlbread.c */
EXTERN VOID fileproc();			/* 0x2cc86 */
EXTERN VOID addext();			/* 0x2fb44 */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID memmove_src2dest();		/* 0x30894 */

EXTERN WORD tcurgrp;			/* 0x36ee0 */
EXTERN TLBHDR tlbhdr[];			/* 0x390e4 */
EXTERN LONG toffset[][97];		/* 0x392dc */

VOID TLoad(disk, filename, group)
BYTE disk;
BYTE *filename;
BYTE group;
{
	UWORD sizes[97];
	WORD i;
	WORD n;
	BYTE path[80];

	strcpy(path, filename);
	addext(path, "TLB", (BYTE) -1);
	if (!grpresrv(path, group)) {
		tcurgrp = group;
		fileproc(disk, path, 0, Tlbread);
		Tconvgrp(group);
		return;
	}
	memmove_src2dest(group_get_ptr(group), sizes, 194);
	n = tlbhdr[group].tl_count = sizes[0];
	toffset[group][0] = (UWORD)((n + 1) * 2);
	for (i = 1; i <= n; i++)
		toffset[group][i] = toffset[group][i - 1] + sizes[i];
}
