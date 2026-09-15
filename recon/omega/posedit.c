/*
 * POSEDIT.C - 0x08346..0x08786 (1088 bytes): the position editor of the battle setup
 * screen -- which tank, where it stands and which way it faces.  Five link
 * a6 frames, no tail gap.
 *
 *   0x08346  pedkey   414  dialog key proc (its pointer is at 0x8154):
 *                          Return toggles the edit mode, -/+ and 0..9 !@#$%
 *                          pick a tank, and the list is scrolled to it
 *   0x084e4  posinfo  228  the panel: tank name, "X,Y" and "Dir"
 *   0x085c8  posmtgl  100  toggle posmode, repaint "Select Location/Direction"
 *   0x0862c  posshow   48  repaint the tank sprite if icons shown, then panel
 *   0x0865c  posdir   298  direction key (key - 3 is the compass 0..7; key 11
 *                          toggles the mode): turn, or step with tnkstep()
 *
 * Every name here is COINED (pedkey, not poskey: posset.c has poskey at
 * 0x17e72), including poskeys 0x31236 (16 bytes,
 * "1234567890!@#$%"), posmnam 0x31246 ({"Location", "Direction"}) and
 * posmode 0x36770.  Both tables sit in data BEFORE the strings of the code
 * at 0x7e88..0x8346, so they are declared extern here.
 *
 * BOUNDARY with btllist.c at 0x08786: no flag conflict -- the two concatenate
 * byte-identically under the union of their flags (with -@usizeof), and
 * sizeof(poskeys) is the one spelling of the memchr bound that fits both.
 *
 * FLAGS: base, plus c068 -c -S and c168 -W.
 */
#include "portab.h"

EXTERN VOID picktank();			/* 0x886e -- btllist.c */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN WORD curpane();			/* 0x1d92e */
EXTERN VOID shwtank();			/* 0x2174c */
EXTERN VOID tnkstep();			/* 0x21b20 */
EXTERN VOID ctrtext();			/* 0x23a5e */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN WORD INVGet();			/* 0x2cdde */
EXTERN VOID INVSet();			/* 0x2ce54 */
EXTERN VOID beep();			/* 0x2cfac */
EXTERN WORD max();			/* 0x30824 */
EXTERN WORD min();			/* 0x30840 */
EXTERN WORD memchr();			/* 0x308fe */

EXTERN BYTE poskeys[16];		/* 0x31236 -- "1234567890!@#$%" */
EXTERN BYTE *posmnam[];			/* 0x31246 -- "Location", "Direction" */
EXTERN WORD posmode;			/* 0x36770 -- 0 moves the tank, 1 turns it */
EXTERN WORD lsttop;			/* 0x36772 */
EXTERN BYTE mnuopt6;			/* 0x36774 */
EXTERN BYTE tnkicon;			/* 0x3677a */
EXTERN BYTE numtank;			/* 0x38f90 */
EXTERN BYTE tanknam[][9];		/* 0x38f94 */
EXTERN BYTE curtank;			/* 0x390da */

VOID posinfo();
VOID posmtgl();

WORD pedkey(item, key)
WORD item;
WORD key;
{
	WORD	idx;
	WORD	t;
	WORD	rows;
	WORD	newtop;
	WORD	oldtop;
	BYTE	done;

	done = 0;
	rows = !curpane() ? 7 : 5;
	if (key == 13 || key == 256) {
		posmtgl();
		done = -1;
	} else if (rows == 5 && key > 126) {
		return (0);
	} else {
		t = -1;
		if (key == 264 || key == '-' || key == '_')
			t = curtank - 1;
		else if (key == 260 || key == '+' || key == '=')
			t = curtank + 1;
		else if ((idx = memchr(poskeys, sizeof(poskeys), (BYTE) key)) < sizeof(poskeys))
			t = idx;
		if (t < 0)
			t = 0;
		else if (t >= numtank)
			t = numtank - 1;
		done = -1;
		if (t != curtank) {
			oldtop = lsttop;
			lsttop = min(lsttop, t);
			lsttop = max(lsttop, t - 5 + 1);
			picktank(t);
			newtop = lsttop;
			lsttop = oldtop;
			DLItem(12, 32, newtop);
		}
	}
	if (!done)
		beep();
	return ((BYTE) -1);
}

VOID posinfo()
{
	fillrec(8013, 8086, 8029, 8154, 1);
	ctrtext(8014, 8086, 68, 16, tanknam[curtank]);
	prntat(8020, 8088, 16, "X,Y: %2d,%2d", INVGet(curtank, 22), INVGet(curtank, 23));
	prntat(8024, 8088, 16, "Dir: %d\036", INVGet(curtank, 19) * 45 % 360);
}

VOID posmtgl()
{
	posmode = 1 - posmode;
	fillrec(8059, 8086, 8063, 8154, 1);
	prntat(8059, 8088, 16, "Select %s", posmnam[posmode]);
}

VOID posshow()
{
	if (tnkicon && mnuopt6)
		shwtank(curtank);
	posinfo();
}

VOID posdir(key)
WORD key;
{
	WORD	dir;

	dir = key - 3;
	if (key == 11) {
		posmtgl();
		return;
	}
	if (posmode == 1) {
		if (INVGet(curtank, 19) != dir || INVGet(curtank, 62) != dir) {
			INVSet(curtank, 19, dir);
			INVSet(curtank, 62, dir);
			posshow();
		}
	} else if (!INVGet(curtank, 61)) {
		tnkstep(dir);
		INVSet(curtank, 21, INVGet(curtank, 23));
		INVSet(curtank, 20, INVGet(curtank, 22));
	}
	posinfo();
}
