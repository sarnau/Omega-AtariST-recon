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
 * -6 the tank's name, -7 the name of the program variable its pc is in
 * (blank for any tank but 0).  n skips slot 6.  With full set it first
 * rebuilds the label pages: lblreg1/lblreg2 are varlist[6] + 2 and
 * varlist[7] + 2, registers 66.. and 82.. for as many labels as there are.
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
 * -@idxfree -@submem -@vextcc -@relzasg -@asgext -@lmulidx -@ptrbase;
 * as68 -j -k -q -r -m -g -D; optimize -r -x -a.  Every non-base flag is
 * load-bearing (drop-one).  -@submem -@vextcc -@relzasg -@lmulidx are NEW
 * (see the report).  numedit.c above cannot take -@right or -@asgext: a flag
 * conflict at 0xb974.
 * COINED: varshow, pcvar (0xade6), lastval (0x38f04), lblreg1 (0x31c8e),
 * lblreg2 (0x31ca2), varend (0x3914c).  varrange, varlist and varpage are
 * varproc.c's.
 */
#include "portab.h"

EXTERN WORD INVGet();			/* 0x2cdde -- read a tank's register */
EXTERN VOID prntat();			/* 0x15ba8 -- printf at a logical position */
EXTERN WORD pcvar();			/* 0x0ade6 -- the variable a code offset lies in */

struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 */
	BYTE	tr_spcl[9];		/* 14 -- one flag per special item */
	BYTE	tr_pad23[9];		/* 23 */
	LONG	tr_pc;			/* 32 */
	LONG	tr_seg[8];		/* 36 */
	BYTE	tr_pad[2];		/* 68 */
	BYTE	tr_reg[98];		/* 70 */
	BYTE	tr_mem[2];		/* 168 */
};

EXTERN BYTE *varlist[];			/* 0x31a9a -- one item list per display mode */
EXTERN BYTE lblreg1[];			/* 0x31c8e */
EXTERN BYTE lblreg2[];			/* 0x31ca2 */
EXTERN BYTE lastval[];			/* 0x38f04 -- the value last drawn per item */
EXTERN BYTE numtank;			/* 0x38f90 -- entries in the roster */
EXTERN BYTE tanknam[][9];		/* 0x38f94 -- the roster */
EXTERN BYTE *symtab;			/* 0x390a4 -- the symbol table */
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */
EXTERN WORD varofs[];			/* 0x3914a -- one offset per variable */
EXTERN WORD varend[];			/* 0x3914c */
EXTERN struct tnkrec *tnkptr[];		/* 0x39230 -- each tank's block */
EXTERN BYTE numlbl;			/* 0x392da -- labels in it */
EXTERN WORD varpage;			/* 0x39f0c */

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
			lblreg1[i] = i < numlbl ? 66 + i : -1;
			lblreg2[i] = i + 16 < numlbl ? 82 + i : -1;
		}
	p = varlist[varpage];
	for (y = 8014, n = 0; (BYTE) -1; y += 4) {
		if ((c = *p++) < 0) {
			switch (c) {
			case -1:
				return;
			case -2:
				break;
			case -3:
				if (tnkptr[curtank]->tr_spcl[7])
					c = INVGet(curtank, 60) ? 2 : 1;
				else
					c = 0;
				if (lastval[n] != c) {
					lastval[n] = c;
					prntat(y, 9984, -2, "%[NA%;DN%;UP%]", c);
				}
				if (++n == 6)
					n++;
				break;
			case -4:
				if (tnkptr[curtank]->tr_spcl[3])
					c = INVGet(curtank, 59) ? 2 : 1;
				else
					c = 0;
				if (lastval[n] != c) {
					lastval[n] = c;
					prntat(y, 9980, -2, "%[ NA%; NO%:YES%]", c);
				}
				if (++n == 6)
					n++;
				break;
			case -5:
				if (tnkptr[curtank]->tr_spcl[4]) {
					c = 1;
					for (i = 0; i < numtank; i++)
						if ((v = INVGet(i, 59)) && (v & 15) == curtank) {
							c = 2;
							break;
						}
				} else
					c = 0;
				if (lastval[n] != c) {
					lastval[n] = c;
					prntat(y, 9980, -2, "%[ NA%; NO%;YES%]", c);
				}
				if (++n == 6)
					n++;
				break;
			case -6:
				if (lastval[n] != curtank) {
					lastval[n] = curtank;
					prntat(y, 12032, -2, "%8s", tanknam[curtank]);
				}
				n++;
				break;
			case -7:
				if (curtank) {
					if (lastval[n] >= 0) {
						prntat(y, 12032, -2, "          ");
						lastval[n] = -1;
					}
				} else {
					pc = tnkptr[curtank]->tr_pc - tnkptr[curtank]->tr_mem;
					if ((BYTE) (v = lastval[n]) == 127 || v < 0 || pc < varofs[v]
					    || varend[v] <= pc) {
						v = pcvar(pc);
						lastval[n] = v;
						symtab[(LONG) (v + numlbl) * 14 + 10] = 0;
						prntat(y, 12032, -2, "%10s", (LONG) (v + numlbl) * 14 + symtab);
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
				prntat(y, 9980, -2, v < 0 ? "   " : "%3d", v);
			}
			if (++n == 6)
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
	case 37:
	case 38:
		*lo = 0;
		*hi = 4;
		break;
	case 1:
	case 8:
	case 16:
	case 19:
	case 36:
	case 55:
		*lo = 0;
		*hi = 7;
		break;
	case 5: case 6: case 9: case 10: case 13: case 14: case 22: case 23:
	case 29: case 30: case 33: case 34: case 42: case 43: case 52: case 53:
	case 57: case 58:
		*lo = 1;
		*hi = 62;
		break;
	default:
		*lo = 0;
		*hi = 100;
		break;
	}
}
