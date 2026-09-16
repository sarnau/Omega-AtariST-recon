/*
 * SETBATL.C - the "Set number of battles" dialog and the battle-status
 * panel's three drawing helpers, at 0x05b20..0x06024 (1284 bytes).
 *
 *   0x05b20  nbatkey  154  the dialog's key handler: -/_/260 and +/=/264
 *                          step the count through DLItem(4, 32, n)
 *   0x05bba  setbatl  454  the dialog; OK (3) restarts the battle series
 *   0x05d80  drwlamp  154  a 3x3 lamp: compass point 1..8 by table, or
 *                          one of the side lamps for n < 0
 *   0x05e1a  scnblip  266  the radar blip at a compressed dx,dy
 *   0x05f24  drwgaug  256  a two-part bar gauge, full scale 100 or 70
 *
 * .data: the three literals, 36 bytes at 0x3119c, directly after the
 * strings 0x5a92 pushes (0x31194, 0x31198) and directly before statdrw's
 * "%s-%d" at 0x311c0.  lampx/lampy are initialised tables at 0x31052 and
 * 0x31064, between gaugreg (0x3104c) and runsim's literals (0x31076); they
 * are declared EXTERN here because they sit outside this module's literals.
 *
 * NAMES.  setbatl is batmenu.c's name for 0x5bba.  drwlamp, scnblip and
 * drwgaug are statdrw.c's names, kept.  COINED: nbatkey 0x5b20, nbatshw
 * 0x5a92 (draws the count, defined below this range), nbatval 0x36748 (the
 * count being edited, 0..99, one less than the battles), lampx 0x31052,
 * lampy 0x31064.
 *
 * FLAGS: c068 -s; c168 the base (with -q) plus -@idxreg -W -K -Q -@bopvh
 * -@bopvhk -@rightnr.  FLAG CONFLICT with statdrw.c: drwlamp needs -q
 * (12035 + 12 * (-1 - n) computes the product first), statdrw.c fails under
 * -q unless -@leftmd is added, and -@leftmd breaks drwlamp.
 */
#include "portab.h"

EXTERN VOID nbatshw();			/* 0x05a92 */
EXTERN VOID rstbatl();			/* 0x06632 */
EXTERN VOID dlgnew();			/* 0xd1c2 */
EXTERN VOID dlgadd();			/* 0xd1ea */
EXTERN WORD dlgrun();			/* 0xd530 */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID tnkinfo();			/* 0x1d93a */
EXTERN VOID pnltitl();			/* 0x2389e */
EXTERN VOID tmlist();			/* 0x27e00 */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID scrcopy();			/* 0x29e16 */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN VOID scalexy();			/* 0x2be24 */
EXTERN VOID INVSet();			/* 0x2ce54 */
EXTERN WORD max();			/* 0x30824 */
EXTERN WORD min();			/* 0x30840 */

EXTERN WORD lampx[];			/* 0x31052 */
EXTERN WORD lampy[];			/* 0x31064 */
EXTERN WORD nbatval;			/* 0x36748 */
EXTERN BYTE numtank;			/* 0x38f90 */
EXTERN WORD nbattle;			/* 0x390dc */
EXTERN WORD batlcur;			/* 0x39134 */
EXTERN WORD batltot;			/* 0x39140 */

WORD nbatkey(item, key)
WORD item, key;
{
	if ((key == 260 || key == '-' || key == '_') && nbatval > 0)
		DLItem(4, 32, nbatval - 1);
	else if ((key == 264 || key == '+' || key == '=') && nbatval < 99)
		DLItem(4, 32, nbatval + 1);
	else
		return (0);
	nbatshw(0, 0);
	return ((BYTE) -1);
}

VOID setbatl()
{
	WORD i;

	scrcopy();
	setshow((BYTE) -1);
	Tdraw(12000, 12000, 0, 40);
	Tdraw(12000, 12000, 2, 1);
	pnltitl(11986, 11952, 96, "Set number of battles.");
	Tdraw(11995, 11996, 2, 2);
	nbatval = batltot - 1;
	nbatshw(0, 0);
	dlgnew();
	dlgadd(8, tnkinfo, 7, nbatkey,
	       1, 12009, 11958, "Cancel", 37, 42, 38, 209, 21, 32, 35,
	       1, 12009, 12022, "OK", 37, 42, 38, 209, 21, 32, 111, 33,
	       64, 8, tmlist, 40, 12002, 11970, 42, 56, 36, 100, 35, &nbatval,
	       34, nbatshw, 22,
	       0);
	if (dlgrun(0L, 0L) == 3) {
		batlcur = 0;
		nbattle = batltot = nbatval + 1;
		rstbatl();
		for (i = 0; i < numtank; i++)
			INVSet(i, 40, 0);
	}
	scrflip();
}

VOID drwlamp(n, color)
WORD n, color;
{
	WORD row, col;

	if (!n || n >= 127) {
		return;
	}
	if (n < 0) {
		row = 8061;
		col = 12035 + 12 * (-1 - n);
	} else {
		row = 8058 + lampy[n];
		col = 12018 + lampx[n];
	}
	fillrec(row, col, row + 2, col + 2, color);
}

VOID scnblip(x, y, color)
WORD x, y, color;
{
	if (!x && !y || x >= 127 || y >= 127) {
		return;
	}
	if (x < -4)
		x = max(-20, x + 5) / 3 - 6;
	else if (x > 4)
		x = 6 + min(x - 5, 20) / 3;
	if (y < -4)
		y = max(-20, y + 5) / 3 - 6;
	else if (y > 4)
		y = 6 + min(y - 5, 20) / 3;
	x += 8079;
	y += 12024;
	fillrec(x, y, x + 1, y + 1, color);
}

VOID drwgaug(row, v, big)
WORD row, v;
BYTE big;
{
	WORD left, right, len;

	scalexy(row, 12034, &len, &left);
	scalexy(row, 12059, &len, &right);
	if (big) {
		if (v == 99)
			v = 98;
		len = ((right - left) * v + 99) / 100;
	} else {
		if (v == 69)
			v = 68;
		len = ((right - left) * v + 69) / 70;
	}
	fillrec(row, left, row + 3, left + len, big ? 2 : 12);
	fillrec(row, left + len, row + 3, right, big ? 12 : 2);
}
