/*
 * RAND.C - the refusal tone, compass headings and the random numbers,
 * at 0x1584a..0x15a40.
 *
 * Seven link a6 frames and no tail gap, 502 bytes.  No .data, no .bss.
 *
 *   0x1584a  bonk     128  the refusal tone: click off, 5 ticks, 1 silent
 *   0x158ca  dirto    140  the eight-way heading from (y, x) to (ty, tx)
 *   0x15956  rndinit   20  seed the generator from XBIOS Random()
 *   0x1596a  rndterm    8  empty
 *   0x15972  rand     130  0..n-1
 *   0x159f4  clrscrn   46  fill the whole screen with one colour -- DEAD
 *   0x15a22  txtfgbg   30  text colour from foreground and background -- DEAD
 *
 * bonk turns the key click off through 0x15d9e, plays period 189 at volume
 * 127 on channel 2 for five ticks, silences it for one more, and turns the
 * click back on.  Its only reference is committed mnukey.c's.
 *
 * dirto compares signs only, exactly like cansee.c's calcdir: no slope is
 * measured, so it is monotone in both axes.  Row decreasing is north:
 * 8 N, 1 NE, 2 E, 3 SE, 4 S, 5 SW, 6 W, 7 NW, and -1 for the same square.
 *
 * rand is a 30-bit linear congruential generator,
 *	seed = seed * 27941 + 1, and the result (seed & 0x3fffffff) / lim
 * where lim = (0x3fffffff + n) / n, so the quotient is 0..n-1 (n <= 1 gives
 * 0).  The seed at 0x390c2 is set once from Random() by rndinit, which
 * sysinit calls; rndterm is its empty counterpart, called by systerm.
 *
 * clrscrn and txtfgbg have no reference of any kind: no absolute long at
 * either alignment in text or data, and no pc-relative jsr, jmp, lea, pea
 * or bsr of either width.  txtfgbg writes txtprnt.c's txtclr and txtgray
 * the way txtcolr does.
 *
 * NAMES.  bonk, dirto and rand are fixed by committed callers; rndinit,
 * rndterm, txtclr and txtgray by committed savechg.c and txtprnt.c.
 * clrscrn, txtfgbg and rseed are COINED.  sndclik 0x15d9e is committed
 * sndidle.c's; this file first declared it as clikset.
 *
 * BYTE-IDENTICAL: 502 bytes, 0 masked and 0 strong mismatches.
 *
 * FLAGS: the base plus -W (the ext.w on (BYTE) -1), -P (the 0x3fffffffL + n
 * add through d3) and -@divadr (NEW): Origin's divide helper at 0x30a82 is
 * always called with the dividend pushed first, even over an addressable
 * divisor, where the kit's ctldiv1 pushes the divisor first.
 */
#include "portab.h"

EXTERN LONG timrd();			/* 0x2b094 */
EXTERN VOID sndclik();			/* 0x15d9e -- key click on or off */
EXTERN VOID sndfrq();			/* 0x2aece */
EXTERN VOID idle_tick();		/* 0x15dd0 */
EXTERN LONG Random();			/* 0x2c19e */
EXTERN WORD scrwide();			/* 0x2a038 */
EXTERN WORD scrhigh();			/* 0x2a01c */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN LONG rseed;			/* 0x390c2 */

/*
 * The bss run 0x36cd4..0x36cdc, laid out here by c068 -G in the image's
 * order.  Its users are this file and txtprnt.c, which keeps EXTERNs.
 */
BYTE txtgray;			/* 0x36cd4 */
WORD txtclr;			/* 0x36cd6 */
WORD txtx;			/* 0x36cd8 */
WORD txty;			/* 0x36cda */

VOID bonk()
{
	LONG t;

	t = timrd();
	sndclik(0);
	sndfrq(2, 189, 127);
	while (timrd() < t + 5)
		idle_tick();
	sndfrq(2, 0, 0);
	while (timrd() < t + 6)
		idle_tick();
	sndclik((BYTE) -1);
}

WORD dirto(y, x, ty, tx)
WORD y, x, ty, tx;
{
	if (ty < y) {
		if (tx < x)
			return 7;
		if (tx > x)
			return 1;
		return 8;
	}
	if (ty > y) {
		if (tx < x)
			return 5;
		if (tx > x)
			return 3;
		return 4;
	}
	if (tx < x)
		return 6;
	if (tx > x)
		return 2;
	return -1;
}

VOID rndinit()
{
	rseed = Random();
}

VOID rndterm()
{
}

WORD rand(n)
WORD n;
{
	LONG lim;

	if (n <= 1)
		return 0;
	lim = 0x3fffffffL + n;
	lim = lim / n;
	rseed = rseed * 27941 + 1;
	return (rseed & 0x3fffffffL) / lim;
}

VOID clrscrn(colour)
BYTE colour;
{
	fillrec(0, 0, scrhigh(), scrwide(), colour);
}

VOID txtfgbg(fg, bg)
WORD fg, bg;
{
	txtclr = (bg << 4) + fg;
	txtgray = 0;
}
