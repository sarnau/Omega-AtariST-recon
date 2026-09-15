/*
 * TRENDER.C - draw one tile body by its type, clipped, at 0x16b72..0x16fe6.
 *
 * One link a6 frame, 1140 bytes -- the tile library's renderer.  Its only
 * outside caller is the renderer dispatcher at 0x16fe6, directly above;
 * its other four references are calls to itself.
 *
 * It returns at once for a tile wholly outside the window, takes one plane
 * for a type with bit 0x80 and numplan() otherwise, then goes by the low
 * nibble of the type:
 *   14  a tall tile -- drawn as two, the last 36 rows separately;
 *   15  a split tile -- a masked top and a plain bottom of 42 or 24 rows,
 *       42 only for a one-plane tile at the widest pixel shift;
 *    7  run-length packed -- a two-word header, then rleplot per plane;
 *    5  handed to Trle;
 *   any other type is clipped top, left and right and handed to Tplane.
 *
 * NAMES.  Trender is COINED; no string attests it, and the loader's
 * strings (TDecode, table.dec, "Can't load Huff") belong to code further
 * down.  Tplane and Trle are committed tplane.c's -- this file's agent
 * declared them as Tplanes and Tpacked, which are different symbols and
 * would have linked to nothing; reconciled.  Trlehdr 0x15eca is
 * PROVISIONAL and follows whatever its own file calls it.
 *
 * A FOURTH SHIFT MISCOMPILE, fixed unconditionally in c168.
 * `(x + (width << pixshft()) - cliprgt) >> pixshft()' shifts a value that
 * makes a call by a count that is a call.  Both existing bodies were wrong
 * for it: ctshf05c put the count first and the value's call destroyed it,
 * ctshf02 put the value first and the count's call destroyed that.  The
 * original saves the value on the stack across the call; ctshf05s does
 * the same, and ctshf05c now refuses a value that makes a call.  Every
 * committed module, the corpus and COMMAND.PRG rebuild identically.
 *
 * BYTE-IDENTICAL: 1140 bytes, 0 masked and 0 strong mismatches.  The masked
 * skeleton occurs once in the text.  No .data.
 *
 * FLAGS: the base plus -Y -K -@relmask -@bopnrv -P -@right -@rightnr, with
 * as68 -c for the two word-length branches around the switch's case labels.
 */
#include "portab.h"

EXTERN BYTE *Trlehdr();			/* 0x15eca */
EXTERN VOID Tplane();			/* 0x1683a */
EXTERN VOID Trle();			/* 0x16a3a */
EXTERN BYTE scrback();			/* 0x29f0c */
EXTERN WORD pixshft();			/* 0x2a054 */
EXTERN WORD numplan();			/* 0x2a060 */
EXTERN VOID setplan();			/* 0x2a08a */
EXTERN VOID drwmove();			/* 0x2a0e6 */
EXTERN VOID rleplot();			/* 0x2a4c8 */
EXTERN VOID mouhide();			/* 0x2b7e4 */
EXTERN VOID moudraw();			/* 0x2b886 */
EXTERN WORD max();			/* 0x30824 */

EXTERN WORD clipbot;			/* 0x38f1e */
EXTERN WORD cliplft;			/* 0x38f86 */
EXTERN WORD cliptop;			/* 0x39144 */
EXTERN WORD cliprgt;			/* 0x392a8 */

VOID Trender(data, rows, width, y, x, type)
BYTE	*data;
WORD	rows;
WORD	width;
WORD	y;
WORD	x;
BYTE	type;
{
	BYTE	*rle;
	WORD	top;
	WORD	skipl;
	WORD	skipr;
	WORD	i;
	WORD	planes;
	UWORD	size;
	UWORD	hdr;

	if (y >= clipbot || y + rows <= cliptop || x >= cliprgt ||
	    x + (width << pixshft()) <= cliplft) {
		return;
	}
	planes = ((type & 0xff) & 128) ? 1 : numplan();
	type &= 15;
	if ((type & 0xff) == 14) {
		if (rows > 36)
			Trender(data, rows - 36, width, y, x, 130);
		Trender(data + 2 * width * (rows - 36), 36, width, y + rows - 36, x, 128);
		return;
	}
	if ((type & 0xff) == 15) {
		switch (planes) {
		case 1:
			if (pixshft() == 3)
				top = 42;
			else
				top = 24;
			size = 2 * width * (rows - top);
			i = 128;
			break;
		case 4:
			top = 24;
			i = 0;
			size = 5 * width * (rows - top);
			break;
		}
		if (rows > top)
			Trender(data, rows - top, width, y, x, 2 + i);
		Trender(data + size, top, width, y + rows - top, x, 0 + i);
		return;
	}
	size = rows * width;
	if (y < cliptop)
		top = cliptop - y;
	else
		top = 0;
	if (y + rows > clipbot)
		rows = clipbot - y;
	if (x < cliplft)
		skipl = (cliplft - x) >> pixshft();
	else
		skipl = 0;
	if (x + (width << pixshft()) > cliprgt)
		skipr = (x + (width << pixshft()) - cliprgt) >> pixshft();
	else
		skipr = 0;
	y += top;
	x = max(x, cliplft);
	rows -= top;
	if ((type & 0xff) == 7) {
		rle = Trlehdr(data, &hdr, &size);
		data = rle + hdr;
		if (scrback())
			mouhide(y, x, y + rows, x + ((width - skipl - skipr) << pixshft()));
		for (i = 0; i < planes; i++) {
			setplan(i);
			drwmove(y, x);
			rleplot(top, rows, skipl, width - skipl - skipr, rle, data);
			data += size;
		}
		if (scrback())
			moudraw();
		return;
	}
	if ((type & 0xff) == 5) {
		Trle(y, x, rows, width, planes, top, skipl, skipr, data);
		return;
	}
	data += top * width + skipl;
	skipr += skipl;
	width -= skipr;
	if (rows <= 0 || width <= 0) {
		return;
	}
	Tplane(data, y, x, size, rows, width, planes, skipr, type & 0xff);
}
