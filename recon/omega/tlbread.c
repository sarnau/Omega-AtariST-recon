/*
 * TLBREAD.C - the per-file callback that reads a .TLB tile library, at
 * 0x1628e..0x164e2.
 *
 * One link a6 frame, no tail gap, 596 bytes, and 68 bytes of .data -- the
 * two strings -- at 0x32b9a.  Its only reference is the pea 0x1628e inside
 * TLoad (0x16534), which hands it to fileproc as the callback, the same
 * shape btxres.c uses for txt_resource.
 *
 * THE FORMAT, checked against CREDITS.TLB: a ten-byte header -- 'TLBR',
 * the file's own length as a long (11564 for CREDITS.TLB, which is its
 * size), and a word count n -- then n + 1 longs of offsets measured from
 * the end of that table, the last being the end of the file (0, 0x48,
 * 0x2d16 for CREDITS.TLB, and 0x2d16 bytes follow).  A negative count
 * marks a Huffman-packed library: the real count follows as a word and
 * 0x16102 ("Can't load Huff") reads the body.  Otherwise the body goes
 * into group memory behind a table of n + 1 words that is reserved first
 * and filled last -- the count, then each tile's length -- so every
 * offset is moved up by the size of that table.
 *
 * NAMES.  toffset is committed tlib.c's, group_get_ptr btxres.c's and
 * grpappf txtres.c's (0x044f2, by its object's own relocation).  COINED:
 * Tlbread, grpskip (0x043dc: advance the current group's fill by n bytes,
 * compacting once if it does not fit), Thuffrd (0x16102), tcurgrp
 * (0x36ee0, the group TLoad sets before calling fileproc) and tlbhdr
 * (0x390e4, the ten-byte headers).
 *
 * DATA.  The object's .data occurs once in the image, at 0x32b9a: directly
 * after "Can't load Huff" (0x32b8a, 0x16102's), which itself directly
 * follows committed tlib.c's data, and directly before "TLB" (0x32bde,
 * TLoad's).  So the data order agrees with 0x16102, this function and
 * TLoad being in text order, as one file or three; it cannot tell which.
 *
 * BYTE-IDENTICAL: 596 bytes, 0 masked and 0 strong mismatches.
 *
 * FLAGS: the base plus c068 -c -S and c168 -@idxstore -@idxtst
 * -1 -U -@idx2d -@bopindl -3 and the new -@eqscrl.  Needs three c168
 * changes: -@idx2d extended to a scaled word subscript (toffset[g][i]),
 * the new -@eqscrl row for toffset[g][i] += (UWORD) nbytes, and -I with
 * -@idxtst compares a long immediate in place against an indexed element.
 */
#include "portab.h"

typedef struct {
	LONG tl_magic;			/* 'TLBR' */
	LONG tl_size;			/* the file's length */
	WORD tl_count;			/* tiles; negative for a Huffman library */
} TLBHDR;

EXTERN BOOLEAN grpskip();		/* 0x043dc */
EXTERN BOOLEAN grpappf();		/* 0x044f2 -- txtres.c's name */
EXTERN BYTE *group_get_ptr();		/* 0x0458e -- btxres.c's name */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN BYTE Thuffrd();			/* 0x16102 */
EXTERN WORD Fread();			/* 0x2f7c6 */
EXTERN VOID memmove_src2dest();		/* 0x30894 */

EXTERN WORD tcurgrp;			/* 0x36ee0 */
EXTERN TLBHDR tlbhdr[];			/* 0x390e4 */
EXTERN LONG toffset[][97];		/* 0x392dc -- tlib.c's */

BYTE Tlbread(fd)
WORD fd;
{
	WORD nbytes;
	WORD i;
	WORD sizes[97];
	WORD n;
	BYTE ok;

	if (Fread(fd, &tlbhdr[tcurgrp], sizeof(TLBHDR)) < sizeof(TLBHDR)
	    || tlbhdr[tcurgrp].tl_magic != 0x544c4252L) {
		Error("Tile library invalid at header.");
		return 0;
	}
	if (tlbhdr[tcurgrp].tl_count < 0) {
		if (Fread(fd, &n, sizeof(n)) < sizeof(n))
			return 0;
		tlbhdr[tcurgrp].tl_count = n;
		grpskip((n + 1) * 2);
		ok = Thuffrd(fd);
	} else {
		nbytes = (tlbhdr[tcurgrp].tl_count + 1) * 4;
		if (Fread(fd, toffset[tcurgrp], nbytes) < nbytes) {
			Error("Tile library read error on offsets");
			return 0;
		}
		n = tlbhdr[tcurgrp].tl_count;
		nbytes = (n + 1) * 2;
		grpskip(nbytes);
		for (i = 0; i <= n; i++)
			toffset[tcurgrp][i] += (UWORD)nbytes;
		ok = grpappf(fd);
	}
	sizes[0] = n;
	for (i = 1; i <= n; i++)
		sizes[i] = toffset[tcurgrp][i] - toffset[tcurgrp][i - 1];
	memmove_src2dest(sizes, group_get_ptr(tcurgrp), (n + 1) * 2);
	return ok;
}
