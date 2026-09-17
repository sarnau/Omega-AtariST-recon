/*
 * SETBATL.C - the "Set number of battles" dialog and the battle-status
 * panel's three drawing helpers, at 0x05b20..0x06024 (1284 bytes).
 *
 *   0x05b20  nbatkey  154  the dialog's key handler: -/_/K_DOWN and +/=/K_UP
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
 * 0x31064, between gaugreg (0x3104c) and runsim's literals (0x31076); this
 * file reads them through runsim.h because they sit outside its literals.
 *
 * NAMES.  setbatl is batmenu.c's name for 0x5bba.  drwlamp, scnblip and
 * drwgaug are statdrw.c's names, kept.  COINED: nbatkey 0x5b20.  batladj
 * 0x5a92 (draws the count) and batlsel 0x36748 are rdscan.c's (the
 * count being edited, 0..99, one less than the battles), lampx 0x31052,
 * lampy 0x31064.
 *
 * FLAGS: c068 -s; c168 the base (with -q) plus -@idxreg -W -K -Q -@bopvh
 * -@bopvhk -@rightnr.  FLAG CONFLICT with statdrw.c: drwlamp needs -q
 * (12035 + 12 * (-1 - n) computes the product first), statdrw.c fails under
 * -q unless -@leftmd is added, and -@leftmd breaks drwlamp.
 */
#include "portab.h"
#include "commons.h"
#include "colours.h"
#include "coords.h"
#include "curpane.h"
#include "dialog.h"
#include "dlglist.h"
#include "dlgpoll.h"
#include "fillrec.h"
#include "invget.h"
#include "keyget.h"
#include "pnltitl.h"
#include "rdscan.h"
#include "rstbatl.h"
#include "runsim.h"
#include "scrcopy.h"
#include "scrdiss.h"
#include "scrflip.h"
#include "setbatl.h"
#include "slider.h"
#include "stdlib.h"
#include "tdraw.h"
#include "tmlist.h"
#include "tnkrec.h"

WORD nbatkey(item, key)
WORD item, key;
{
	if ((key == K_DOWN || key == '-' || key == '_') && batlsel > 0)
		DLItem(SB_SCROLL, DA_VALUE, batlsel - 1);
	else if ((key == K_UP || key == '+' || key == '=')
	    && batlsel < SB_NBATTLE - 1)
		DLItem(SB_SCROLL, DA_VALUE, batlsel + 1);
	else
		return (0);
	batladj(0, SL_NOSTEP);
	return ((BYTE) -1);
}

VOID setbatl()
{
	WORD i;

	scrcopy();
	setshow((BYTE) -1);
	Tdraw(AT_MID(0), AT_MID(0), TG_ALWAYS, AL_BOX);
	Tdraw(AT_MID(0), AT_MID(0), TG_PANEL, CB_BARPLATE);
	pnltitl(AT_MID(-14), AT_MID(-48), 96, "Set number of battles.");
	Tdraw(AT_MID(-5), AT_MID(-4), TG_PANEL, CB_NUMBOX);
	batlsel = batltot - 1;
	batladj(0, SL_NOSTEP);
	dlgnew();
	dlgadd(DI_PROC, tnkinfo,
	       DI_KEY, nbatkey,
	       DI_BUTTON, AT_MID(9), AT_MID(-42), "Cancel", DA_IMG, IMG_SHORT,
	       DA_COLOR, INK_LABEL, DS_CLOSE, DA_KEY, DK_ESC,
	       DI_BUTTON, AT_MID(9), AT_MID(22), "OK", DA_IMG, IMG_SHORT,
	       DA_COLOR, INK_LABEL, DS_CLOSE, DA_KEY, 'o', DA_KEY2, DK_RETURN,
	       DI_PROC, tmlist, DA_POS, AT_MID(2), AT_MID(-30),
	       DA_H, SB_BARLEN, DA_W, SB_NBATTLE, DA_VAR, &batlsel,
	       DA_CALL, batladj, DS_ALT, DA_END);
	if (dlgrun(0L, 0L) == SB_OK) {
		batlcur = 0;
		nbattle = batltot = batlsel + 1;
		rstbatl();
		for (i = 0; i < simcpu.numtank; i++)
			INVSet(i, R_WINS, 0);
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
		row = AT(61);
		col = AT_MID(35) + 12 * (-1 - n);
	} else {
		row = AT(58) + lampy[n];
		col = AT_MID(18) + lampx[n];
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
	x += AT(79);
	y += AT_MID(24);
	fillrec(x, y, x + 1, y + 1, color);
}

VOID drwgaug(row, v, big)
WORD row, v;
BYTE big;
{
	WORD left, right, len;

	scalexy(row, AT_MID(34), &len, &left);
	scalexy(row, AT_MID(59), &len, &right);
	if (big) {
		if (v == 99)
			v = 98;
		len = ((right - left) * v + 99) / 100;
	} else {
		if (v == 69)
			v = 68;
		len = ((right - left) * v + 69) / 70;
	}
	fillrec(row, left, row + 3, left + len, big ? CLR_RED : CLR_GREEN);
	fillrec(row, left + len, row + 3, right, big ? CLR_GREEN : CLR_RED);
}
