/*
 * TXTPRNT.C - text drawn into the page through doprnt, at 0x15a40..0x15ba8.
 *
 * Seven link a6 frames and no tail gap, 360 bytes, and 4 bytes of .data --
 * "vka" -- at 0x32af4, between the save-changes query's strings and
 * prntat.c's "%r".
 *
 *   0x15a40  txtcolr  114  pick the text colour: -1 normal, -2 inverse,
 *                          -3 half-tone, anything else literally
 *   0x15ab2  txtpos    38  set the text pen from a logical position
 *   0x15ad8  fmtrow    36  %Nv: move the pen to logical row N
 *   0x15afc  fmtcol    36  %Nk: move it to logical column N
 *   0x15b20  fmtclr    20  %Na: set colour N
 *   0x15b34  txtputc   60  the character sink: plot a glyph, advance the pen
 *   0x15b70  txtprnt   56  doprnt to the screen with the three extras
 *
 * "vka" IS A PARSE TABLE, not a file name.  Committed doprint.c's doprnt
 * looks the format letter up in the table it is given and calls the
 * matching entry of the pointer list pushed after it: txtprnt pushes "vka"
 * then fmtrow, fmtcol and fmtclr, so every string prntat and Error print
 * can move the pen and change colour inline with %v, %k and %a.
 *
 * The colour byte is foreground plus background shifted four -- the one
 * other writer of these globals, the unreferenced 0x15a22, builds it that
 * way -- which is what makes -2 inverse.
 *
 * NAMES.  All COINED; no string attests any of them.  prntat.c and
 * savechg.c were committed first with provisional spellings for 0x15a40
 * and 0x15b70 and now follow this file.  txtgray, txtclr, txtx and txty
 * (0x36cd4..0x36cda) are COINED.
 *
 * BYTE-IDENTICAL: 360 bytes of text, 0 masked and 0 strong mismatches, and
 * 4 bytes of data identical to the image.  Every function alone, and the
 * module, matches exactly once in the text.
 *
 * FLAGS: the base, with c068 -j and as68 -x for the switch's jmp default.
 */
#include "portab.h"

EXTERN WORD drwchar();			/* 0x29172 -- plot a glyph, return its advance */
EXTERN VOID scalexy();			/* 0x2be24 -- logical to physical pixels */
EXTERN VOID doprnt();			/* 0x30156 -- the formatter */

EXTERN BYTE txtgray;			/* 0x36cd4 */
EXTERN WORD txtclr;			/* 0x36cd6 */
EXTERN WORD txtx;			/* 0x36cd8 */
EXTERN WORD txty;			/* 0x36cda */

VOID txtcolr(c)
WORD c;
{
	switch (c) {
	case -1:
		txtclr = 1;
		txtgray = 0;
		break;
	case -2:
		txtclr = 16;
		txtgray = 0;
		break;
	case -3:
		txtclr = 1;
		txtgray = -1;
		break;
	default:
		txtclr = c;
		txtgray = 0;
		break;
	}
}

VOID txtpos(y, x)
WORD y;
WORD x;
{
	scalexy(y, x, &txty, &txtx);
}

VOID fmtrow(arg, width)
WORD arg;
WORD width;
{
	scalexy(width, arg, &txty, &arg);
}

VOID fmtcol(arg, width)
WORD arg;
WORD width;
{
	scalexy(arg, width, &arg, &txtx);
}

VOID fmtclr(arg, width)
WORD arg;
WORD width;
{
	txtcolr(width);
}

VOID txtputc(c)
BYTE c;
{
	txtx += drwchar(txty, txtx, c, txtclr, txtgray);
}

VOID txtprnt(fmt)
BYTE *fmt;
{
	doprnt(fmt, &fmt + 1, txtputc, "vka", fmtrow, fmtcol, fmtclr);
}
