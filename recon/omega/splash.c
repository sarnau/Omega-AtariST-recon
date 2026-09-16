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

EXTERN BOOLEAN kbchk();			/* 0x15732 */
EXTERN VOID Tsetmap();			/* 0x15fe6 */
EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID Trect();			/* 0x1764e */
EXTERN VOID TPallette();		/* 0x17a80 */
EXTERN VOID splanim();			/* 0x284a6 */
EXTERN VOID splchar();			/* 0x28934 */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID scrcopy();			/* 0x29e16 */
EXTERN VOID scrdiss();			/* 0x29e84 */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN LONG timrd();			/* 0x2b094 */

EXTERN BYTE splmap[];			/* 0x35822 */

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
	TLoad(0, "SPLASH", 1);
	if (kbchk()) {
		Tfree(1);
		return;
	}
	TLoad(0, "OMEGA", 0);
	if (kbchk()) {
		Tfree(0);
		Tfree(1);
		return;
	}
	while (quit > timrd() && !kbchk())
		;
	setshow(0);
	if (!kbchk()) {
		fillrec(8000, 8000, 10000, 10000, 0);
		Tdraw(8000, 8000, 1, 1);
		TPallette(1, 0, (BYTE) -1, (BYTE) -1);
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
		Tdraw(12000, 12000, 0, 0);
		scrdiss();
		for (i = 0; i < 12; i++)
			splchar(0, (BYTE) -1);
		for (i = 1; i <= 7; i++)
			splchar(i, (BYTE) -1);
		for (i = 0; i < 2; i++)
			splchar(i, (BYTE) -1);
		for (i = 0; i < 12; i++)
			splchar(2, (BYTE) -1);
		for (i = 1; i >= 0; i--)
			splchar(i, (BYTE) -1);
		for (i = 7; i > 2; i--)
			splchar(i, (BYTE) -1);
		for (i = 0; i < 12; i++)
			splchar(2, (BYTE) -1);
		for (i = 3; i <= 7; i++)
			splchar(i, (BYTE) -1);
		for (i = 0; i < 3; i++)
			splchar(i, i != 2);
		if (kbchk()) {
			break;
		}
		splchar(-2, 0);
		scrdiss();
		for (i = 0; i < 100; i++)
			splchar(-1, (BYTE) -1);
		splchar(-1, 0);
		Trect(11997, 12000, 0, 8, &y1, &x1, &y2, &x2);
		fillrec(y1, x1, y2, x2, 0);
	}
	Tfree(1);
	Tfree(0);
}
