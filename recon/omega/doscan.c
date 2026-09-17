/*
 * DOSCAN.C - the sweep engine behind SCAN FOR and DETECT OBSTRUCTION, at
 * 0x18e22..0x19484.
 *
 * One link a6,#-32 frame, 1634 bytes, no leaf and no tail gap: committed
 * oprot.c ends at 0x18e22 and committed dofire.c starts at 0x19484.
 *
 * doscan(what, lastreg): what 1 closest object, 2 enemy tank, 3 enemy HQ,
 * 4/5/6 obstruction at an operand heading / the hull heading / the scanner
 * heading.  It records what in tr_reg[R_SCANMODE], charges 4 cycles for a detect or
 * clears the lock (tr_reg[R_SCANLOCK]) and charges 8 for a scan, clears the four
 * answer registers lastreg..lastreg-3 (lastreg itself survives an HQ scan),
 * burns fuel, and for a scan refuses when the scanner is wrecked
 * (tr_reg[R_SCANDAMAGE] >= 100), unbought (tr_part[4]) or out of fuel.  Range comes
 * from tr_reg[R_SCANANGLE] and the ray count from tr_reg[R_SCANRANGE], halved by the shield
 * (tr_reg[R_SHIELDUP]) and doubled on a diagonal heading.  Rays come from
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
#include "cansee.h"
#include "commons.h"
#include "doscan.h"
#include "drwstep.h"
#include "operand.h"
#include "stdlib.h"
#include "tnkrec.h"
#include "tnkrot.h"
#include "usefuel.h"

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

	curtnk->tr_reg[R_SCANMODE] = what;
	if (what >= SK_OBSDIR)
		curtnk->tr_wait = CY_DETECT;
	else {
		curtnk->tr_reg[R_SCANLOCK] = 0;
		curtnk->tr_wait = CY_SCAN;
	}
	if (what != SK_HQ)
		curtnk->tr_reg[lastreg] = 0;
	curtnk->tr_reg[lastreg - 1] = 0;
	curtnk->tr_reg[lastreg - 2] = 0;
	curtnk->tr_reg[lastreg - 3] = 0;
	if (simcur == curtank && what < SK_OBSDIR)
		simstat.delrow = simstat.delcol = 0;
	usefuel();
	dir = curtnk->tr_reg[R_SCANDIR];
	if (what >= SK_OBSDIR) {
		if (what == SK_OBSDIR)
			dir = opval() & DIR_MASK;
		else if (what == SK_OBSTANK)
			dir = curtnk->tr_reg[R_TANKDIR];
		range = 0;
		n = 3;
	} else {
		if (curtnk->tr_reg[R_SCANDAMAGE] >= DMG_MAX
		    || !curtnk->tr_part[PART_SCANNER]
		    || !curtnk->tr_reg[R_FUELLEVEL]) {
			return;
		}
		range = curtnk->tr_reg[R_SCANANGLE];
		n = curtnk->tr_reg[R_SCANRANGE];
		if (curtnk->tr_reg[R_SHIELDUP])
			n = n >> 1;
		if (dir & DIR_DIAG)
			n = n << 1;
	}
	tnkrot(simcur, dir);
	drwstep(simcur);
	base = p = scantbl + 80 + *(WORD *)((range << 4) + scantbl + (dir << 1));
	sr = r1 = (BYTE) (r2 = curtnk->tr_reg[R_TANKY]);
	sc = c1 = (BYTE) (c2 = curtnk->tr_reg[R_TANKX]);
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
			if ((BYTE) (t = fldmap[r][c]) & FM_TANK) {
				if (what != SK_HQ) {
					t = tnkhere(r, c);
					if (t >= 0 && t != simcur) {
						if (what >= SK_OBSDIR
						    || !simcpu.tkteams[simcur]
						    || TEAMOF(t)
						    != TEAMOF(simcur)) {
							if (what != SK_ENEMY
							    || cansee(sr, sc,
							    r, c)) {
								curtnk->tr_reg[lastreg] = what >= SK_OBSDIR ? OB_TANK : t + FT_TANK;
								goto found;
							}
						}
					}
				}
			} else if (what != SK_ENEMY) {
				switch (what) {
				case SK_OBJECT:
					t = terrtyp[t];
					if (t >= TT_DEBRIS) {
						curtnk->tr_reg[lastreg] = t;
						goto found;
					}
					break;
				case SK_HQ:
					if (t == TR_HQ) {
						t = TEAMOF(simcur);
						if (!t || (simcpu.strty[2 - t] == r && simcpu.strtx[2 - t] == c)) {
							if (cansee(sr, sc, r, c)) {
								goto found;
							}
						}
					}
					break;
				case SK_OBSDIR:
				case SK_OBSTANK:
				case SK_OBSSCAN:
					t = terrtyp[t];
					if (t >= TT_WATER) {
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
		if ((!r1 && !r2) || (!c1 && !c2)
		    || (r1 >= MAPLAST && r2 >= MAPLAST)
		    || (c1 >= MAPLAST && c2 >= MAPLAST)) {
			break;
		}
	}
	return;
found:
	curtnk->tr_reg[lastreg - 1] = max(abs(sr - r), abs(sc - c));
	curtnk->tr_reg[lastreg - 2] = r;
	curtnk->tr_reg[lastreg - 3] = c;
	if (simcur == curtank && what < SK_OBSDIR) {
		simstat.delrow = r - sr;
		simstat.delcol = c - sc;
	}
}
