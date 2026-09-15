/*
 * THUFFRD.C - convert a loaded tile group, and load a Huffman-compressed
 * one, at 0x1600a..0x1628e.
 *
 * Two link a6 frames and no tail gap, 644 bytes: Tconvgrp 0x1600a (248) and
 * Thuffrd 0x16102 (396).  Committed tlib.c ends at 0x1600a; 0x1628e, the
 * .TLB file callback, is directly above.
 *
 * Tconvgrp(group) walks every tile of a group through Tlocate and hands the
 * planar body of types 2, 3 and 14 to Tconv (tlib.c's empty per-platform
 * hook): rows * width bytes past the data for 2 and 3, and (rows - 36) *
 * width for 14 -- the same 36-row split trender.c makes for that type.  Its
 * one reference is TLoad at 0x1655a, right after fileproc() has read the
 * library.
 *
 * Thuffrd(fd) is the compressed branch of the .TLB callback at 0x1628e,
 * taken when the header's count is negative (its one reference, 0x16352).
 * It reads a WORD compressed size per tile, then for each tile reads the
 * block into the top of the 16000-byte dbbase buffer, unhuff()s it to the
 * front of that buffer (the block's first WORD is the decoded length),
 * pads to even and appends it to group memory, building the group's LONG
 * offset table as it goes.  The first offset skips the (count + 1)-word
 * size table 0x1628e has already reserved.  "Can't load Huff" is its error
 * when dbbase was never allocated -- and, as tlib.c says, nothing in the
 * image allocates it.  No shipped .TLB is compressed either: all 19 in
 * Omega_Python/disk have a positive count, so this function is dead in
 * practice.  There is no table.dec on any disk in the tree.
 *
 * THE LIBRARY HEADER: 10 bytes, LONG "TLBR", LONG file length (ALWAYS.TLB:
 * 7012, its size), WORD tile count; then count + 1 LONG offsets relative to
 * the end of that table, the first 0 and the last the data length (6746 in
 * ALWAYS.TLB), each tile an 8-byte TILEHDR plus data.
 *
 * NAMES.  Tconv, dbbase, tdtable and toffset are tlib.c's; Thuffrd,
 * tcurgrp, TLBHDR and tlbhdr are tlbread.c's (all coined there); unhuff is
 * gfxasm.s's; group_add_to_group_memory 0x435a is Ghidra's name, spelled
 * after btxres.c's group_* family.  Tconvgrp is COINED.
 *
 * BYTE-IDENTICAL: 644 bytes, 0 masked and 0 strong mismatches -- with a
 * patched c168 (see FLAGS).
 *
 * FLAGS: c068 -s -S (sizeof is unsigned: muls becomes mulu); as68 -c (the
 * case-2 break stays word across the case-14 label); c168 base plus
 * -Y -@idxreg -@right -U -@idx2d -3 -P and the new -@asguext.
 */
#include "portab.h"

typedef struct {
	WORD th_rows;
	WORD th_y;
	WORD th_x;
	BYTE th_width;
	BYTE th_type;
} TILEHDR;

typedef struct {
	LONG	tl_magic;		/* "TLBR" */
	LONG	tl_size;		/* file length */
	WORD	tl_count;		/* tiles; negative when compressed */
} TLBHDR;

EXTERN VOID Error();			/* 0x15be4 */
EXTERN BYTE *Tlocate();			/* 0x15e76 */
EXTERN VOID Tconv();			/* 0x15fee -- tlib.c */
EXTERN VOID unhuff();			/* 0x2ac0a -- gfxasm.s */
EXTERN WORD Fread();			/* 0x2f7c6 */
EXTERN BOOLEAN group_add_to_group_memory();	/* 0x0435a */

EXTERN BYTE *dbbase;			/* 0x32b06 -- tlib.c */
EXTERN WORD tcurgrp;			/* 0x36ee0 */
EXTERN BYTE *tdtable;			/* 0x36ee4 -- tlib.c */
EXTERN TLBHDR tlbhdr[];			/* 0x390e4 */
EXTERN LONG toffset[][97];		/* 0x392dc -- tlib.c */

VOID Tconvgrp(group)
WORD	group;
{
	TILEHDR	hdr;
	BYTE	*data;
	BYTE	*p;
	WORD	i;
	WORD	n;
	WORD	rows;

	for (i = 0; i < tlbhdr[group].tl_count; i++) {
		if (!(data = Tlocate(group, i, &hdr))) {
			return;
		}
		rows = hdr.th_rows;
		switch ((hdr.th_type & 0xff) & 15) {
		case 2:
		case 3:
			p = data;
			data += rows * (hdr.th_width & 0xff);
			Tconv(data, p, rows * (hdr.th_width & 0xff));
			break;
		case 14:
			p = data;
			n = (rows - 36) * (hdr.th_width & 0xff);
			data += n;
			Tconv(data, p, n);
		}
	}
}

BYTE Thuffrd(fd)
WORD	fd;
{
	WORD	cnt;
	WORD	len;
	WORD	i;
	WORD	lens[97];
	BYTE	*src;

	if (!dbbase)
		Error("Can't load Huff");
	cnt = tlbhdr[tcurgrp].tl_count;
	len = sizeof(WORD) * cnt;
	if (Fread(fd, lens, len) < len)
		return 0;
	toffset[tcurgrp][0] = (UWORD)len + 2;
	for (i = 0; i < cnt; i++) {
		len = lens[i];
		src = dbbase + 16000L - len;
		if (Fread(fd, src, len) < len)
			return 0;
		len = *(WORD *)src;
		unhuff(src + 2L, dbbase, len, tdtable);
		if (len & 1)
			len++;
		if (!group_add_to_group_memory(dbbase, len))
			return 0;
		*(toffset[tcurgrp] + i + 1) = toffset[tcurgrp][i] + (UWORD)len;
	}
	return (BYTE)-1;
}
