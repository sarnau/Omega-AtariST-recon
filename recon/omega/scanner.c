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

EXTERN LONG timrd();			/* 0x2b094 -- the tick count */
EXTERN WORD min();			/* 0x30840 */
EXTERN WORD max();			/* 0x30824 */
EXTERN VOID scalexy();			/* 0x2be24 -- logical corner -> pixel corner */
EXTERN VOID setshow();			/* 0x29eca -- pick the drawn page */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID fillrec();			/* 0x29626 -- fill a rectangle */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID ctrtext();			/* 0x23a5e */
EXTERN VOID scrcopy();			/* 0x29e16 -- shown page to the other */
EXTERN WORD kbchk();			/* 0x15732 */
EXTERN VOID scrfull();			/* 0x2c38e -- clip to the whole screen */
EXTERN VOID abtwait();			/* 0x1575a -- swallow a pending stroke */
EXTERN VOID Tclip();			/* 0x15f84 */
EXTERN VOID Tnoclip();			/* 0x15fa4 */
EXTERN VOID setclip();			/* 0x2c2ba */

/* 0x1378e: one focusing pass -- scan lines swept over the eye, row by row */
VOID scanlns(pass)
WORD	pass;
{
	WORD	y;
	WORD	x;
	LONG	t;

	setclip(0, 0, 0, 0);
	for (y = 8068; y < 8091 && !kbchk(); y++) {
		if (y & 1) {
			for (x = 8008; x < 8051; x += 4) {
				t = timrd() + 1;
				Tdraw(8068, 8008, 1, pass);
				setclip(y, x, y + 1, x + 4);
				fillrec(y, x + 1, y + 1, x + 3, 1);
				while (t > timrd())
					;
			}
		} else {
			for (x = 8047; x >= 8006; x -= 4) {
				t = timrd() + 1;
				Tdraw(8068, 8008, 1, pass);
				setclip(y, x, y + 1, x + 4);
				fillrec(y, x + 1, y + 1, x + 3, 1);
				while (t > timrd())
					;
			}
		}
	}
	Tdraw(8068, 8008, 1, pass);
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
	y = min(y, 8090);
	x = min(x, 8049);
	y = max(y, 8068);
	x = max(x, 8008);
	scalexy(y, x, &py, &px);
	setshow(0);
	Tdraw(8068, 8008, 1, 3);
	fillrec(8068, 8008, y, x, 129);
	fillrec(py - 1, 8008, py, 8050, 0);
	fillrec(py, 8008, py + 1, 8050, 2);
	fillrec(py + 1, 8008, py + 2, 8050, 0);
	fillrec(8068, px - 1, 8091, px, 0);
	fillrec(8068, px, 8091, px + 1, 2);
	fillrec(8068, px + 1, 8091, px + 2, 0);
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
	ctrtext(8081, 8057, 50, 16, " Scanning  ");
	scrcopy();
	for (y = 8068, x = 8008; y <= 8091 && !kbchk(); y++, x += 2)
		scanat(y, x);
	setshow((BYTE) -1);
	ctrtext(8081, 8057, 50, 16, " Verifying ");
	scrcopy();
	for (y = 8091, x = 8052; y >= 8068 && !kbchk(); y--, x -= 2)
		scanat(y, x);
	scrfull();
	Tdraw(8068, 8008, 1, 3);
	scrflip();
	setshow((BYTE) -1);
}

/* 0x13bda: the whole scan -- focus in three passes, scan, verify, switch off */
VOID scanner()
{
	ctrtext(8081, 8057, 50, 16, " Focusing  ");
	scanlns(1);
	if (!kbchk())
		scanlns(2);
	if (!kbchk())
		scanlns(3);
	if (!kbchk())
		scanvfy();
	abtwait();
	fillrec(8067, 8007, 8091, 8050, 0);
	ctrtext(8081, 8057, 50, 16, "    Off    ");
}

/* 0x13c86: restore the prompt strip from the screen's tile */
VOID idclear()
{
	Tclip(8027, 8008, 8037, 8108);
	Tdraw(8000, 8000, 1, 0);
	Tnoclip();
}
