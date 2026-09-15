/*
 * TMOUSE.C - a tile as the mouse cursor, and a tile as the palette, at
 * 0x17970..0x17b0c.
 *
 * Two link a6 frames and no tail gap, 412 bytes: Tmouse 0x17970 (272) and
 * TPallette 0x17a80 (140), both tile-library code -- each looks its tile
 * up through the group table at 0x15e76 and returns early if it is not
 * loaded.  Directly above is 0x17b0c, a battle-screen dialog, which is a
 * different subsystem.
 *
 * NAMES.  Tmouse is committed mnurun.c's.  TPallette is ATTESTED twice
 * over: the binary's own string "Invalid TPallette call %d %d" (0x32bfe) is
 * referenced once in the whole image, from inside this function, and
 * committed credits.c already calls it by that spelling as
 * TPallette(0, 0, (BYTE)-1, 0).  The doubled l is the original's.
 *
 * THE TILE HEADER, as 0x15e76 hands it back: eight bytes -- WORD rows,
 * WORD x, WORD y, BYTE width, BYTE type -- followed by the tile's data.
 * 0x15e76 is called Tlocate here, PROVISIONALLY: no string attests it and
 * its own file is below this round.
 *
 * Tmouse copies the tile into a mouse form and hands it to moudef: the
 * header's x and y become the hotspot, width and height are fixed at 16,
 * the first 32 bytes are the mask and each further plane up to numplan()
 * is 32 bytes more.  A type with bit 0x80 set is a one-plane cursor: only
 * plane 0 is copied and the others are cleared.
 *
 * TPallette refuses any tile whose type's low nibble is not 10, copies its
 * 64-byte colour block and either sets it at once or fades to it through
 * newpal, as `set' says.
 *
 * tmform, tmmask and tmplane (0x36cdc, 0x36ce0, 0x36de0) have to be three
 * symbols: as one struct the mask is reached by lea and addq where the
 * original pushes the address outright.  Nothing else in the image touches
 * them, so the file that defines this 516-byte buffer is probably this one;
 * they are declared EXTERN until that is settled.
 *
 * BYTE-IDENTICAL: 412 bytes, 0 masked and 0 strong mismatches.  Each
 * function's masked skeleton, and the module's, occurs once in the text.
 *
 * FLAGS: the base plus -Y (move.b then and.w #255 with no ext.w, setpal.c's
 * reason), -X (numplan()'s result to d1 rather than pushing i), -K (move.b
 * #16) and -@bconst (cmpi.w #10).  Both early returns are braced.
 */
#include "portab.h"

typedef struct {
	WORD th_rows;
	WORD th_y;		/* hotspot row -- Trect subtracts it from y */
	WORD th_x;		/* hotspot column */
	BYTE th_width;
	BYTE th_type;
} TILEHDR;

EXTERN BYTE *Tlocate();			/* 0x15e76 */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN VOID setpal();			/* 0x29f42 */
EXTERN VOID newpal();			/* 0x29ff6 */
EXTERN WORD numplan();			/* 0x2a060 */
EXTERN VOID moudef();			/* 0x2bb80 */
EXTERN VOID memmove_src2dest();		/* 0x30894 */
EXTERN VOID memset();			/* 0x308d4 */

EXTERN BYTE tmform[];			/* 0x36cdc */
EXTERN BYTE tmmask[];			/* 0x36ce0 */
EXTERN BYTE tmplane[];			/* 0x36de0 */

VOID Tmouse(group, tile)
WORD group;
WORD tile;
{
	TILEHDR hdr;
	BYTE *p;
	WORD n;
	WORD i;
	WORD size;

	if (!(p = Tlocate(group, tile, &hdr)))
	{
		return;
	}
	tmform[0] = hdr.th_y;
	tmform[1] = hdr.th_x;
	tmform[2] = tmform[3] = 16;
	size = hdr.th_rows * (hdr.th_width & 0xff);
	n = 32;
	memmove_src2dest(p, tmmask, n);
	p += size;
	for (i = 0; i < numplan(); i++)
	{
		if (i == 0 || !((hdr.th_type & 0xff) & 0x80))
			memmove_src2dest(p, &tmplane[i * 64], n);
		else
			memset(&tmplane[i * 64], n, 0);
		p += size;
	}
	moudef(tmform);
}

VOID TPallette(group, tile, set, mode)
WORD group;
WORD tile;
BYTE set;
BYTE mode;
{
	TILEHDR hdr;
	BYTE *p;
	BYTE pal[64];

	if (!(p = Tlocate(group, tile, &hdr)))
	{
		return;
	}
	if (((hdr.th_type & 0xff) & 0x0f) != 10)
	{
		Error("Invalid TPallette call %d %d", group, tile);
		return;
	}
	memmove_src2dest(p, pal, 64);
	if (set)
		newpal(pal, mode);
	else
		setpal(pal);
}
