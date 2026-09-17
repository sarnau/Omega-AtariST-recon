/*
 * SPLASH.C - the title sequence, at 0x28a38 (880 bytes).
 *
 * One function, called only by opening() after the credits.  It loads the
 * SPLASH and OMEGA resource files into groups 1 and 0 under their own
 * colour map, waits out the deadline opening() computed, fades the title
 * in, and then loops the animation -- splchar() draws one icon of the
 * sequence per call and clicks -- until a key is pressed.  Every step
 * checks kbchk() first so a key cuts the whole thing short, and both
 * groups are released on the way out.
 *
 * quit is a WORD: the deadline is read with move.w 8(a6) and ext.l.
 * opening() pushes a LONG (timrd() + 720), so the wait compares the
 * deadline's high word against the clock and in practice never waits.
 * That is what the bytes say, not a reconstruction choice.
 *
 * NAMES.  splash is opening.c's name.  splmap 0x35822 is COINED, after
 * credits.c's credmap 0x35812 -- the next 16-byte map in the same run as
 * btlscr.c's tmapa 0x357f2 and tmapb 0x35802.  TPallette is spelled as in
 * the binary's own error string.
 *
 * DATA: "SPLASH" and "OMEGA", 14 bytes, identical to the image at 0x34ab0,
 * after credits.c's "credits" and before scrgem 0x34abe.
 *
 * FLAGS: c068 -s; c168 base plus -W -@ccbconst -5; as68 -j -k -q -r -m
 * (-g inert).  -W widens the (BYTE)-1 arguments; -@ccbconst keeps
 * while ((BYTE) -1) a byte test; -5 puts timrd()'s result in d1 rather than
 * on the stack; as68 -k turns the empty wait loop's branch into a nop.
 */
#include "portab.h"
#include "colours.h"
#include "coords.h"
#include "fileact.h"
#include "fillrec.h"
#include "kbwait.h"
#include "omega.h"
#include "scrcopy.h"
#include "scrdiss.h"
#include "scrflip.h"
#include "splanim.h"
#include "splash.h"
#include "splchar.h"
#include "tdraw.h"
#include "tile.h"
#include "timrd.h"
#include "tlib.h"
#include "tload.h"
#include "tmouse.h"
#include "trect.h"
#include "tsave.h"

VOID splash(quit)
WORD quit;
{
	WORD	i;
	WORD	y1;
	WORD	x1;
	WORD	y2;
	WORD	x2;

	if (kbchk()) {
		return;
	}
	Tsetmap(splmap);
	TLoad(DISK_SYSTEM, "SPLASH", TG_SCREEN);
	if (kbchk()) {
		Tfree(TG_SCREEN);
		return;
	}
	TLoad(DISK_SYSTEM, "OMEGA", TG_ALWAYS);
	if (kbchk()) {
		Tfree(TG_ALWAYS);
		Tfree(TG_SCREEN);
		return;
	}
	while (quit > timrd() && !kbchk())
		;
	setshow(0);
	if (!kbchk()) {
		fillrec(AT(0), AT(0), AT_FAR(0), AT_FAR(0), CLR_BLACK);
		Tdraw(AT(0), AT(0), TG_SCREEN, SPL_BACKDROP);
		TPallette(TG_SCREEN, 0, (BYTE) -1, (BYTE) -1);
		scrcopy();
	}
	if (!kbchk()) {
		splanim(0);
		scrflip();
	}
	while ((BYTE) -1) {
		if (kbchk()) {
			break;
		}
		splanim((BYTE) -1);
		Tdraw(AT_MID(0), AT_MID(0), TG_ALWAYS, OM_TANK);
		scrdiss();
		for (i = 0; i < OM_HOLD; i++)
			splchar(OM_FRONT, (BYTE) -1);
		for (i = OM_FRONT + 1; i <= OM_NVIEW - 1; i++)
			splchar(i, (BYTE) -1);
		for (i = OM_FRONT; i < OM_PROFILE; i++)
			splchar(i, (BYTE) -1);
		for (i = 0; i < OM_HOLD; i++)
			splchar(OM_PROFILE, (BYTE) -1);
		for (i = OM_PROFILE - 1; i >= OM_FRONT; i--)
			splchar(i, (BYTE) -1);
		for (i = OM_NVIEW - 1; i > OM_PROFILE; i--)
			splchar(i, (BYTE) -1);
		for (i = 0; i < OM_HOLD; i++)
			splchar(OM_PROFILE, (BYTE) -1);
		for (i = OM_PROFILE + 1; i <= OM_NVIEW - 1; i++)
			splchar(i, (BYTE) -1);
		for (i = OM_FRONT; i < OM_PROFILE + 1; i++)
			splchar(i, i != OM_PROFILE);
		if (kbchk()) {
			break;
		}
		splchar(OM_DRAWLOGO, 0);
		scrdiss();
		for (i = 0; i < OM_LOGOHOLD; i++)
			splchar(OM_SHOWLOGO, (BYTE) -1);
		splchar(OM_SHOWLOGO, 0);
		Trect(AT_MID(-3), AT_MID(0), TG_ALWAYS, OM_LOGO,
		    &y1, &x1, &y2, &x2);
		fillrec(y1, x1, y2, x2, CLR_BLACK);
	}
	Tfree(TG_SCREEN);
	Tfree(TG_ALWAYS);
}
