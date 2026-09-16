/*
 * TLIB.C - the head of the tile library, at 0x15e38..0x1600a.
 *
 * Twelve link a6 frames and no tail gap, 466 bytes, and 132 bytes of .data
 * at 0x32b06:
 *
 *   0x15e38  DBInit    48  allocate the tile database
 *   0x15e68  DBaddr    14  its base
 *   0x15e76  Tlocate   84  a tile's header and data within its group
 *   0x15eca  Tdim      52  two words off the front of a packed tile
 *   0x15efe  TDecode   98  read the Huffman decode table
 *   0x15f60  Ttable    36  open table.dec and run TDecode on it
 *   0x15f84  Tclip     32  set the clip window
 *   0x15fa4  Tnoclip   14  clip to the whole screen
 *   0x15fb2  Tsvclip   38  save the clip window and set a new one
 *   0x15fd8  Trsclip   14  restore it
 *   0x15fe6  Tsetmap    8  empty
 *   0x15fee  Tconv     28  empty -- a per-platform conversion hook
 *
 * NAMES.  DBInit and TDecode are ATTESTED by the binary's own strings,
 * "Out of memory in DBInit" and "Out of memory on TDecode".  Tlocate is the
 * committed tile files' and Tsetmap credits.c's.  group_get_ptr 0x458e is
 * committed btxres.c's.  Everything else is COINED.
 *
 * THE HUFFMAN PATH IS DEAD IN THIS BUILD.  DBInit, DBaddr, Ttable, Tsvclip
 * and Trsclip have no reference of any kind -- no absolute long, bsr or
 * pc-relative jsr, lea or pea -- and TDecode is referenced only from the
 * pea inside the dead Ttable.  So dbbase and tdtable, the Huffman
 * database and decode table, are never set.  The loader at 0x16102 reports
 * "Can't load Huff" when dbbase is zero: in the shipped game that path
 * either always fails or is never taken.  Tlocate, for what it is worth,
 * has no null check at all -- it cannot return zero.
 *
 * ONE FILE, BY ITS DATA.  The object's 132 bytes of .data -- dbbase, the
 * three mask tables committed tblit.c and tdraw.c declare, and the three
 * strings -- match the image only at 0x32b06: directly after 0x15be4's
 * "Error: %r" and directly before 0x16102's "Can't load Huff".  So the mask
 * tables belong to this file, and the file begins at 0x15e38.
 *
 * BYTE-IDENTICAL: 466 bytes of text with 0 masked and 0 strong mismatches,
 * and 132 bytes of data identical to the image.  The module's masked
 * skeleton occurs once in the text.  Split out on their own, DBaddr would
 * match 4 addresses, Tnoclip and Trsclip 9 each and Tsetmap 19 -- every one
 * of them a forwarder or an empty body.
 *
 * FLAGS: the base plus -U -K -@bopindl -@idx2d -@memval.  -U is not style:
 * without it Tlocate builds the table address in d0 and overwrites
 * group_get_ptr()'s result.
 */
#include "portab.h"

typedef struct {
	WORD th_rows;
	WORD th_y;
	WORD th_x;
	BYTE th_width;
	BYTE th_type;
} TILEHDR;

EXTERN BYTE *lalloc();			/* 0x0404c */
EXTERN BYTE *group_get_ptr();		/* 0x0458e -- btxres.c's name */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN VOID setclip();			/* 0x2c2ba */
EXTERN VOID scrfull();			/* 0x2c38e */
EXTERN VOID scrrect();			/* 0x2c3be */
EXTERN VOID savrect();			/* 0x2c492 */
EXTERN VOID resrect();			/* 0x2c4c2 */
EXTERN VOID fileproc();			/* 0x2cc86 */
EXTERN WORD Fread();			/* 0x2f7c6 */
EXTERN BYTE *alloc();			/* 0x2f940 */
EXTERN LONG Fsize();			/* 0x2faee */
EXTERN VOID memmove_src2dest();		/* 0x30894 */

EXTERN LONG toffset[][97];		/* 0x392dc */

/*
 * This file's own bss (c068 -G), in the image's order: 0x36cdc..0x36ee8.
 * The run's other users (thuffrd.c, tlbread.c, tsave.c,
 * tmouse.c) keep EXTERN declarations.
 */
BYTE tmform[4];			/* 0x36cdc -- tmouse.c's mouse form header */
BYTE tmmask[256];		/* 0x36ce0 -- its mask */
BYTE tmplane[256];		/* 0x36de0 -- its four 64-byte planes */
WORD tcurgrp;			/* 0x36ee0 */
WORD tsavgrp;			/* 0x36ee2 */
BYTE *tdtable;			/* 0x36ee4 */

BYTE *dbbase = 0;

WORD lftmask[] = {
	0xffff, 0x7fff, 0x3fff, 0x1fff, 0x0fff, 0x07ff, 0x03ff, 0x01ff,
	0x00ff, 0x007f, 0x003f, 0x001f, 0x000f, 0x0007, 0x0003, 0x0001
};

WORD rgtmask[] = {
	0xffff, 0xfffe, 0xfffc, 0xfff8, 0xfff0, 0xffe0, 0xffc0, 0xff80,
	0xff00, 0xfe00, 0xfc00, 0xf800, 0xf000, 0xe000, 0xc000, 0x8000
};

BYTE pixmask[] = { 1, 3, 7, 15 };

VOID DBInit(size)
LONG size;
{
	dbbase = lalloc(size);
	if (!dbbase)
		Error("Out of memory in DBInit");
}

BYTE *DBaddr()
{
	return (dbbase);
}

BYTE *Tlocate(group, tile, hdr)
WORD group;
WORD tile;
TILEHDR *hdr;
{
	BYTE *p;

	p = group_get_ptr(group) + toffset[group][tile];
	memmove_src2dest(p, hdr, 8);
	return (p + 8);
}

BYTE *Tdim(p, a, b)
BYTE *p;
WORD *a;
WORD *b;
{
	WORD w[2];

	memmove_src2dest(p, w, 4);
	*a = w[0];
	*b = w[1];
	return (p + 4);
}

BOOLEAN TDecode(fd)
WORD fd;
{
	if (!tdtable)
	{
		if (!(tdtable = alloc((WORD) Fsize(fd))))
		{
			Error("Out of memory on TDecode");
			return (0);
		}
	}
	return (Fread(fd, tdtable, 3072) >= 512);
}

VOID Ttable()
{
	fileproc(65, "table.dec", 0, TDecode);
}

VOID Tclip(a, b, c, d)
WORD a, b, c, d;
{
	setclip(a, b, c, d);
}

VOID Tnoclip()
{
	scrfull();
}

VOID Tsvclip(a, b, c, d)
WORD a, b, c, d;
{
	savrect();
	scrrect(a, b, c, d);
}

VOID Trsclip()
{
	resrect();
}

VOID Tsetmap(map)
BYTE *map;
{
}

VOID Tconv(src, dst, n)
register BYTE *src;
register BYTE *dst;
register WORD n;
{
}
