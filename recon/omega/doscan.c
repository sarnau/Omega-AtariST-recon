/*
 * DOSCAN.C - the sweep engine behind SCAN FOR and DETECT OBSTRUCTION, at
 * 0x18e22..0x19484.
 *
 * One link a6,#-32 frame, 1634 bytes, no leaf and no tail gap: committed
 * oprot.c ends at 0x18e22 and committed dofire.c starts at 0x19484.
 *
 * doscan(what, lastreg): what 1 closest object, 2 enemy tank, 3 enemy HQ,
 * 4/5/6 obstruction at an operand heading / the hull heading / the scanner
 * heading.  It records what in tr_reg[63], charges 4 cycles for a detect or
 * clears the lock (tr_reg[59]) and charges 8 for a scan, clears the four
 * answer registers lastreg..lastreg-3 (lastreg itself survives an HQ scan),
 * burns fuel, and for a scan refuses when the scanner is wrecked
 * (tr_reg[4] >= 100), unbought (tr_part[4]) or out of fuel.  Range comes
 * from tr_reg[3] and the ray count from tr_reg[2], halved by the shield
 * (tr_reg[60]) and doubled on a diagonal heading.  Rays come from
 * scantbl.dat (the 1024 bytes 0x5a5a reads into the pointer at 0x390ca):
 * 40 WORD offsets, range x heading, then 4-byte deltas from 80 on -- a
 * first byte 0x8n restarts the stream n bytes in.  Each ray is clipped and
 * walked square by square; the first hit writes found/distance/row/column
 * and, for a scan by the tank on display, delrow/delcol.
 *
 * NAMES: doscan is scnfor.c's; scantbl is coined from the file name string
 * at 0x31076.  Every other name is a committed module's spelling.
 *
 * SHAPES: the two (BYTE) casts on chained assignments and on the fldmap load
 * are the ext.w the image has after the first store (0x19042, 0x19060,
 * 0x1913a); no flag gives them.  `n = n >> 1' not `n >>= 1' (move/asr/move).
 * The cansee and step exits are braced (skip + bra).
 *
 * FLAGS: base plus -@leaidx -@memarra -@idx2d -@idxchar -K -M -@idxreg
 * -@adrmem -@rightma, as68 -c.  -@rightma is NEW (private c168 copy): the
 * right-operand-first skeleton for `scantbl + 80 + <word load>'.
 * BOUNDARY: 0x18e22 is a flag conflict -- oprot.c needs -W, which puts an
 * ext.w into this file's `while ((BYTE) -1)'.
 */
#include "portab.h"

EXTERN WORD opval();			/* 0x18392 -- one p-code operand */
EXTERN VOID usefuel();			/* 0x185b4 -- burn one unit of fuel */
EXTERN VOID fldclip();			/* 0x18986 -- clamp a square to the board */
EXTERN BOOLEAN cansee();		/* 0x18b90 -- line of sight */
EXTERN WORD tnkhere();			/* 0x18c3a -- the tank on a square */
EXTERN VOID tnkrot();			/* 0x20f16 -- animate the turret round */
EXTERN VOID drwstep();			/* 0x21110 -- the step animation */
EXTERN WORD abs();			/* 0x3080a */
EXTERN WORD max();			/* 0x30824 */

struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 */
	BYTE	tr_spcl[9];		/* 14 */
	BYTE	tr_pad23[9];		/* 23 */
	LONG	tr_pc;			/* 32 */
	LONG	tr_seg[8];		/* 36 */
	BYTE	tr_wait;		/* 68 */
	BYTE	tr_depth;		/* 69 */
	BYTE	tr_reg[98];		/* 70 */
	BYTE	tr_mem[2];		/* 168 */
};


EXTERN BYTE terrtyp[];			/* 0x32f1e -- terrain code to class */
EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the tank being run */
EXTERN WORD simcur;			/* 0x36f02 -- its number */
EXTERN BYTE tkteams[];			/* 0x3901b, team and place, a nibble each */
EXTERN BYTE strty[];			/* 0x39033 -- the two teams' start rows */
EXTERN BYTE strtx[];			/* 0x39035 -- and their start columns */
EXTERN BYTE *scantbl;			/* 0x390ca -- scantbl.dat, read into the pool */
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */
EXTERN WORD delrow;			/* 0x392b4 */
EXTERN WORD delcol;			/* 0x392b6 */
EXTERN BYTE fldmap[][64];		/* 0x39f0e */

VOID doscan(what, lastreg)
WORD	what;
WORD	lastreg;
{
	WORD	sr;
	WORD	sc;
	WORD	r;
	WORD	c;
	WORD	r1;
	WORD	c1;
	WORD	r2;
	WORD	c2;
	WORD	range;
	WORD	dir;
	WORD	n;
	WORD	t;
	BYTE	*base;
	BYTE	*p;

	curtnk->tr_reg[63] = what;
	if (what >= 4)
		curtnk->tr_wait = 4;
	else {
		curtnk->tr_reg[59] = 0;
		curtnk->tr_wait = 8;
	}
	if (what != 3)
		curtnk->tr_reg[lastreg] = 0;
	curtnk->tr_reg[lastreg - 1] = 0;
	curtnk->tr_reg[lastreg - 2] = 0;
	curtnk->tr_reg[lastreg - 3] = 0;
	if (simcur == curtank && what < 4)
		delrow = delcol = 0;
	usefuel();
	dir = curtnk->tr_reg[1];
	if (what >= 4) {
		if (what == 4)
			dir = opval() & 7;
		else if (what == 5)
			dir = curtnk->tr_reg[19];
		range = 0;
		n = 3;
	} else {
		if (curtnk->tr_reg[4] >= 100 || !curtnk->tr_part[4]
		    || !curtnk->tr_reg[18]) {
			return;
		}
		range = curtnk->tr_reg[3];
		n = curtnk->tr_reg[2];
		if (curtnk->tr_reg[60])
			n = n >> 1;
		if (dir & 1)
			n = n << 1;
	}
	tnkrot(simcur, dir);
	drwstep(simcur);
	base = p = scantbl + 80 + *(WORD *)((range << 4) + scantbl + (dir << 1));
	sr = r1 = (BYTE) (r2 = curtnk->tr_reg[23]);
	sc = c1 = (BYTE) (c2 = curtnk->tr_reg[22]);
	while (--n >= 0) {
		t = *p++;
		if ((t & 240) == 128) {
			p = base + (t & 15);
			t = *p++;
		}
		r1 += t;
		c1 += *p++;
		r2 += *p++;
		c2 += *p++;
		fldclip(&r1, &c1);
		fldclip(&r2, &c2);
		r = r1;
		c = c1;
		while ((BYTE) -1) {
			if ((BYTE) (t = fldmap[r][c]) & 128) {
				if (what != 3) {
					t = tnkhere(r, c);
					if (t >= 0 && t != simcur) {
						if (what >= 4 || !tkteams[simcur]
						    || (tkteams[t] & 15) != (tkteams[simcur] & 15)) {
							if (what != 2 || cansee(sr, sc, r, c)) {
								curtnk->tr_reg[lastreg] = what >= 4 ? 7 : t + 128;
								goto found;
							}
						}
					}
				}
			} else if (what != 2) {
				switch (what) {
				case 1:
					t = terrtyp[t];
					if (t >= 3) {
						curtnk->tr_reg[lastreg] = t;
						goto found;
					}
					break;
				case 3:
					if (t == 83) {
						t = tkteams[simcur] & 15;
						if (!t || (strty[2 - t] == r && strtx[2 - t] == c)) {
							if (cansee(sr, sc, r, c)) {
								goto found;
							}
						}
					}
					break;
				case 4:
				case 5:
				case 6:
					t = terrtyp[t];
					if (t >= 2) {
						curtnk->tr_reg[lastreg] = t;
						goto found;
					}
					break;
				}
			}
			if (r < r2)
				r++;
			else if (r > r2)
				r--;
			else if (c == c2) {
				break;
			}
			if (c < c2)
				c++;
			else if (c > c2)
				c--;
		}
		if ((!r1 && !r2) || (!c1 && !c2) || (r1 >= 63 && r2 >= 63)
		    || (c1 >= 63 && c2 >= 63)) {
			break;
		}
	}
	return;
found:
	curtnk->tr_reg[lastreg - 1] = max(abs(sr - r), abs(sc - c));
	curtnk->tr_reg[lastreg - 2] = r;
	curtnk->tr_reg[lastreg - 3] = c;
	if (simcur == curtank && what < 4) {
		delrow = r - sr;
		delcol = c - sc;
	}
}
