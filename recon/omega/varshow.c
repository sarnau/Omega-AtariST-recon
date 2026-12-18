/*
 * VARSHOW.C - the simulator register page's value column, at
 * 0x0b342..0x0b974 (1586 bytes); .data 0x31e98..0x31f60 (eight strings,
 * then varrange's 59-word jump table).
 *
 *   0x0b342  varshow   1464  draw the register page's changed values
 *   0x0b8fa  varrange   122  the legal lo..hi of one register
 *
 * VARSHOW walks varlist[varpage] (a -1 terminated byte list, varproc.c's)
 * one row at a time, y from 8014 in steps of 4, and redraws a row only when
 * its value differs from lastval[n].  A register number >= 0 prints "%3d"
 * (blank on pages 6 and up when a tank other than 0 is followed); the
 * negative codes are special rows: -1 ends the list, -2 is a gap, -3/-4/-5
 * the Shield (reg 60), Scanner Lock (reg 59) and Listener (does any tank's
 * reg 59 low nibble name this one) states as NA/DN/UP and NA/NO/YES,
 * -6 the tank's name, -7 the name of the program LABEL its pc is in
 * (varofs[] brackets the pc, and symtab's labels start at numlbl)
 * (blank for any tank but 0).  n skips slot 6.  With full set it first
 * rebuilds the label pages: lblreg1/lblreg2 are varlist[6] + 2 and
 * varlist[7] + 2, registers 66.. and 82.. for as many USER VARIABLES as
 * there are -- numlbl counts those, not labels, and R_USER is 66.
 * Callers: 0x608e varshow(0) and 0xb336 varshow((BYTE) -1).
 *
 * VARRANGE is a dense c068 -T switch (clamp to 1..58, word table in .data);
 * its callers are 0xb966's own table and varproc (0xbca0).  c068 -L puts
 * that table into the string file, so it follows the eight strings in .data
 * as it does in the image; without -L it comes first and the module cannot
 * be placed.
 *
 * FLAGS: c068 -s -T -L -c; c168 -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H
 * -S -O -R -I -@idxreg -@idxstore -K -P -@leaidx -Q -@right -@relext
 * -@idxfree -@submem -@vextcc -@relzasg -@asgext -@lmulidx -@ptrbase -9;
 * as68 -j -k -q -r -m -g -D; optimize -r -x -a.  Every non-base flag is
 * load-bearing (drop-one).  -@submem -@vextcc -@relzasg -@lmulidx are NEW
 * (see the report).  numedit.c above cannot take -@right or -@asgext: a flag
 * conflict at 0xb974.
 * COINED: varshow, pcvar (0xade6), lastval (0x38f04), lblreg1 (0x31c8e),
 * lblreg2 (0x31ca2).  varrange, varlist and varpage are
 * varproc.c's.
 */
#include "portab.h"
#include "commons.h"
#include "coords.h"
#include "dialog.h"
#include "invget.h"
#include "prntat.h"
#include "shwcode.h"
#include "tnkrec.h"
#include "txtprnt.h"
#include "varshow.h"

VOID varshow(full)
BYTE full;
{
	WORD y;
	WORD n;
	WORD i;
	WORD v;
	WORD pc;
	BYTE *p;
	BYTE c;

	if (full)
		for (i = 0; i < 16; i++) {
			lblreg1[i] = i < numlbl ? R_USER + i : VL_END;
			lblreg2[i] = i + 16 < numlbl
			    ? R_USER + 16 + i : VL_END;
		}
	p = varlist[varpage];
	for (y = AT(14), n = 0; (BYTE) -1; y += CHR) {
		if ((c = *p++) < 0) {
			switch (c) {
			case VL_END:
				return;
			case VL_GAP:
				break;
			case VL_SHLD:
				if (tnkptr[curtank]->tr_spcl[SI_SHIELD])
					c = INVGet(curtank, R_SHIELDUP) ? 2 : 1;
				else
					c = 0;
				if (lastval[n] != c) {
					lastval[n] = c;
					prntat(y, AT_FAR(-16), TX_INVERSE,
					    "%[NA%;DN%;UP%]", c);
				}
				if (++n == LV_TANK)
					n++;
				break;
			case VL_LOCK:
				if (tnkptr[curtank]->tr_spcl[SI_LOCK])
					c = INVGet(curtank, R_SCANLOCK) ? 2 : 1;
				else
					c = 0;
				if (lastval[n] != c) {
					lastval[n] = c;
					prntat(y, AT_FAR(-20), TX_INVERSE,
					    "%[ NA%; NO%:YES%]", c);
				}
				if (++n == LV_TANK)
					n++;
				break;
			case VL_LSTN:
				if (tnkptr[curtank]->tr_spcl[SI_LISTENER]) {
					c = 1;
					for (i = 0; i < simcpu.numtank; i++)
						if ((v = INVGet(i, R_SCANLOCK))
						    && (v & FT_WHO)
						    == curtank) {
							c = 2;
							break;
						}
				} else
					c = 0;
				if (lastval[n] != c) {
					lastval[n] = c;
					prntat(y, AT_FAR(-20), TX_INVERSE,
					    "%[ NA%; NO%;YES%]", c);
				}
				if (++n == LV_TANK)
					n++;
				break;
			case VL_NAME:
				if (lastval[n] != curtank) {
					lastval[n] = curtank;
					prntat(y, AT_MID(32), TX_INVERSE,
					    "%8s", simcpu.tanknam[curtank]);
				}
				n++;
				break;
			case VL_PROC:
				if (curtank) {
					if (lastval[n] >= 0) {
						prntat(y, AT_MID(32),
						    TX_INVERSE, "          ");
						lastval[n] = -1;
					}
				} else {
					pc = tnkptr[curtank]->tr_pc - tnkptr[curtank]->tr_mem;
					if ((BYTE) (v = lastval[n]) == LV_UNSET
					    || v < 0 || pc < varofs[v]
					    || (&varofs[1])[v] <= pc) {
						v = pcvar(pc);
						lastval[n] = v;
						symtab[(LONG) (v + numlbl) * 14 + 10] = 0;
						prntat(y, AT_MID(32),
						    TX_INVERSE, "%10s",
						    (LONG) (v + numlbl)
						    * 14 + symtab);
					}
				}
				n++;
				break;
			}
		} else {
			if (varpage >= 6 && curtank)
				v = -1;
			else
				v = INVGet(curtank, c) & 255;
			c = v;
			if (lastval[n] != c) {
				lastval[n] = c;
				prntat(y, AT_FAR(-20), TX_INVERSE,
				    v < 0 ? "   " : "%3d", v);
			}
			if (++n == LV_TANK)
				n++;
		}
	}
}

VOID varrange(reg, lo, hi)
WORD reg;
WORD *lo;
WORD *hi;
{
	switch (reg) {
	case R_KITSLEFT:
	case R_REMOTESLEFT:
		*lo = 0;
		*hi = 4;
		break;
	case R_SCANDIR:
	case R_OBJTYPE:
	case R_OBSTACLETYPE:
	case R_TANKDIR:
	case R_ALLYENEMYDIR:
	case R_COPYENEMYDIR:
		*lo = 0;
		*hi = 7;
		break;
	case R_OBJX:
	case R_OBJY:
	case R_ENEMYX:
	case R_ENEMYY:
	case R_OBSTACLEX:
	case R_OBSTACLEY:
	case R_TANKX:
	case R_TANKY:
	case R_ALLYX:
	case R_ALLYY:
	case R_ALLYENEMYX:
	case R_ALLYENEMYY:
	case R_ENEMYHQX:
	case R_ENEMYHQY:
	case R_COPYENEMYX:
	case R_COPYENEMYY:
	case R_ALLYHQX:
	case R_ALLYHQY:
		*lo = 1;
		*hi = 62;
		break;
	default:
		*lo = 0;
		*hi = 100;
		break;
	}
}
