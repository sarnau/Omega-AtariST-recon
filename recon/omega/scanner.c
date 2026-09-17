/*
 * SCANNER.C - the identification disk's retinal scanner animation, at
 * 0x1378e..0x13cc2.
 *
 * Five link a6 frames and no tail gap, 1332 bytes, and 48 bytes of .data at
 * 0x326de: " Scanning  ", " Verifying ", " Focusing  " and "    Off    ".
 * The data ends exactly where retscan.c's begins.
 *
 *   0x1378e  scanlns  406  one focusing pass: dashes swept across the eye,
 *                          row by row, alternating direction
 *   0x13924  scanat   418  one frame: the eye lit up to (y, x), cross hairs
 *   0x13ac6  scanvfy  276  sweep the cross hairs down, "Scanning", and back
 *                          up, "Verifying"; any key stops either sweep
 *   0x13bda  scanner  172  the whole sequence: focus in three passes, scan,
 *                          verify, switch the scanner off
 *   0x13c86  idclear   60  redraw the prompt strip from the screen tile
 *
 * The scan is pure theatre -- nothing is measured.  It animates a sweep of
 * cross hairs across a picture of an eye while the strip reads Focusing,
 * Scanning and Verifying, and a keypress skips straight to the end.
 *
 * scanlns was registered here after the rest: its only three references in
 * the whole image are scanner's three calls, which makes it this file's
 * private helper, and the two concatenate byte-identically under this file's
 * flags -- scanlns is indifferent to -W.  It has no .data, so the data layout
 * cannot argue either way.
 *
 * NAMES.  All COINED from Ghidra leads and what the code does.  retscan.c
 * first declared scanner and idclear as scanseq and scanclr, and now
 * follows this file.
 *
 * BYTE-IDENTICAL: 1332 bytes of text, 0 masked and 0 strong mismatches, and
 * 48 bytes of data identical to the image.  scanat, scanvfy, scanner and
 * the module each match once in the text; idclear alone, a 60-byte call
 * sequence, would match 65 addresses and need a pin.
 *
 * FLAGS: the base plus -W, the ext.w on (BYTE) -1.  as68 -k is load-bearing:
 * scanat's empty wait loop keeps its nop.
 */
#include "portab.h"
#include "colours.h"
#include "coords.h"
#include "ctrtext.h"
#include "dialog.h"
#include "fillrec.h"
#include "kbwait.h"
#include "keyget.h"
#include "login.h"
#include "scanner.h"
#include "scrcopy.h"
#include "scrdiss.h"
#include "scrflip.h"
#include "scrrect.h"
#include "setclip.h"
#include "stdlib.h"
#include "tdraw.h"
#include "tile.h"
#include "timrd.h"
#include "tlib.h"

/* 0x1378e: one focusing pass -- scan lines swept over the eye, row by row */
VOID scanlns(pass)
WORD	pass;
{
	WORD	y;
	WORD	x;
	LONG	t;

	setclip(0, 0, 0, 0);
	for (y = AT(68); y < AT(91) && !kbchk(); y++) {
		if (y & 1) {
			for (x = AT(8); x < AT(51); x += 4) {
				t = timrd() + 1;
				Tdraw(AT(68), AT(8), TG_SCREEN, pass);
				setclip(y, x, y + 1, x + 4);
				fillrec(y, x + 1, y + 1, x + 3, CLR_WHITE);
				while (t > timrd())
					;
			}
		} else {
			for (x = AT(47); x >= AT(6); x -= 4) {
				t = timrd() + 1;
				Tdraw(AT(68), AT(8), TG_SCREEN, pass);
				setclip(y, x, y + 1, x + 4);
				fillrec(y, x + 1, y + 1, x + 3, CLR_WHITE);
				while (t > timrd())
					;
			}
		}
	}
	Tdraw(AT(68), AT(8), TG_SCREEN, pass);
	scrfull();
}

/* 0x13924: one frame -- the eye lit up to (y, x), cross hairs at that point */
VOID scanat(y, x)
WORD	y;
WORD	x;
{
	LONG	t;
	WORD	py;
	WORD	px;

	t = timrd() + 5;
	y = min(y, AT(90));
	x = min(x, AT(49));
	y = max(y, AT(68));
	x = max(x, AT(8));
	scalexy(y, x, &py, &px);
	setshow(0);
	Tdraw(AT(68), AT(8), TG_SCREEN, ST_RETINA);
	fillrec(AT(68), AT(8), y, x, CLR_INVERT);
	fillrec(py - 1, AT(8), py, AT(50), CLR_BLACK);
	fillrec(py, AT(8), py + 1, AT(50), CLR_RED);
	fillrec(py + 1, AT(8), py + 2, AT(50), CLR_BLACK);
	fillrec(AT(68), px - 1, AT(91), px, CLR_BLACK);
	fillrec(AT(68), px, AT(91), px + 1, CLR_RED);
	fillrec(AT(68), px + 1, AT(91), px + 2, CLR_BLACK);
	scrflip();
	while (t > timrd())
		;
}

/* 0x13ac6: sweep the cross hairs down ("Scanning") and back up ("Verifying") */
VOID scanvfy()
{
	WORD	y;
	WORD	x;

	setshow((BYTE) -1);
	ctrtext(AT(81), AT(57), 50, INK_TEXT, " Scanning  ");
	scrcopy();
	for (y = AT(68), x = AT(8); y <= AT(91) && !kbchk(); y++, x += 2)
		scanat(y, x);
	setshow((BYTE) -1);
	ctrtext(AT(81), AT(57), 50, INK_TEXT, " Verifying ");
	scrcopy();
	for (y = AT(91), x = AT(52); y >= AT(68) && !kbchk(); y--, x -= 2)
		scanat(y, x);
	scrfull();
	Tdraw(AT(68), AT(8), TG_SCREEN, ST_RETINA);
	scrflip();
	setshow((BYTE) -1);
}

/* 0x13bda: the whole scan -- focus in three passes, scan, verify, switch off */
VOID scanner()
{
	ctrtext(AT(81), AT(57), 50, INK_TEXT, " Focusing  ");
	scanlns(ST_EYE);
	if (!kbchk())
		scanlns(ST_FOCUS);
	if (!kbchk())
		scanlns(ST_RETINA);
	if (!kbchk())
		scanvfy();
	abtwait();
	fillrec(AT(67), AT(7), AT(91), AT(50), CLR_BLACK);
	ctrtext(AT(81), AT(57), 50, INK_TEXT, "    Off    ");
}

/* 0x13c86: restore the prompt strip from the screen's tile */
VOID idclear()
{
	Tclip(AT(27), AT(8), AT(37), AT(108));
	Tdraw(AT(0), AT(0), TG_SCREEN, TL_BACKDROP);
	Tnoclip();
}
