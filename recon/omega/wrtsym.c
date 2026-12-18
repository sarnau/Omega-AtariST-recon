/*
 * WRTSYM.C - the .SYM write callback, at 0x2d88a.
 *
 * 694 bytes, one link a6,#-356 frame, no tail gap: 0x2d888 is the rts of
 * parsinit.c and 0x2db40 is ptokinp.c's link.  The only reference is the
 * `pea' at 0x4ea inside authscr.c, which already has it as
 * fileact(2, name, 4, wrtsym, (BYTE) -1) -- so the signature is the file
 * callback's, BOOLEAN f(WORD fh), and the name is authscr.c's.
 *
 * It writes what rdsym.c reads back: a two-byte header (USER-VARIABLE
 * count, then the LABEL count), (count + 1) words of label offsets and then
 * fourteen-byte symbol names -- the user variables first, through varmap,
 * and then the labels in offset order.  Both globals are named the other
 * way round; rdsym.c explains why they are left that way.  Origin's own
 * text settles the first group: the Error below reads "User var not found".
 *
 * The labels are sorted here.  varofs[] holds a p-code offset for each of
 * the 112 entries of the parser's name table, negative when that name is
 * not a label; every pass of the selection picks the smallest offset still
 * above the last one, and order[] remembers whose it was.  A label at
 * offset 0 comes first, and when no label has one the program's entry takes
 * slot 0 with the name "START".  The closing offset is the length of the
 * p-code.
 *
 * Returns 0 on a short write (move.w #0,d0: this compiler does not narrow
 * a BYTE function's return without c168 -1) and (BYTE) -1 on success.
 *
 * Flags: as txtres.c plus -K -@idxtst -@idxstore -@relcasg.
 *   -K          cmpi.w #2/#14 against Fwrite's result (drop: 3 words).
 *   -@idxtst    tst.w 0(a0,d0.w) for `varofs[i] >= 0' (drop: as68 fails on
 *               an address register clobbered by its own lea).
 *   -@idxstore  move.w ...,0(a0,d0.w) for `offs[i] = ...' (drop: the same).
 *   -@relcasg   cmp.w #112,d0 on the char assignment's value at 0x2d8de
 *               (drop: 1 word).
 */
#include "portab.h"
#include "commons.h"
#include "mem.h"
#include "osbind.h"
#include "prntat.h"
#include "string.h"
#include "wrtsym.h"

BYTE wrtsym(fh)
WORD fh;
{
	WORD i;
	WORD count;
	WORD last;
	WORD len;
	WORD best;
	WORD bestval;
	BYTE hdr[2];
	BYTE order[112];
	BYTE *name;
	WORD offs[113];

	hdr[0] = numlbl;
	for (i = count = 0; i < 112; i++)
		if (varofs[i] >= 0)
			count++;
	if ((order[0] = findshort(varofs, 112, 0)) >= 112) {
		order[0] = -1;
		count++;
	}
	offs[0] = 0;
	last = 0;
	for (i = 1; i < count; ) {
		best = -1;
		bestval = 9000;
		for (len = 0; len < 112; len++)
			if (varofs[len] > last && varofs[len] < bestval) {
				best = len;
				bestval = varofs[len];
			}
		if (best < 0)
			count = i;
		else {
			last = bestval;
			order[i] = best;
			offs[i] = last;
			i++;
		}
	}
	hdr[1] = count;
	if (Fwrite(fh, hdr, sizeof(hdr)) != sizeof(hdr))
		return (0);
	offs[i] = pcend - pcbase;
	len = (hdr[1] + 1) * 2;
	if (Fwrite(fh, offs, len) != len)
		return (0);
	for (i = 0; i < numlbl; i++) {
		last = memchr(varmap, 112, i);
		if (last >= 112)
			Error("User var not found %d/%d", i, numlbl);
		if (Fwrite(fh, (LONG) last * 14 + symtab, 14) != 14)
			return (0);
	}
	for (i = 0; i < hdr[1]; i++) {
		if (order[i] < 0)
			name = "START";
		else
			name = (LONG) order[i] * 14 + symtab;
		if (Fwrite(fh, name, 14) != 14)
			return (0);
	}
	return ((BYTE) -1);
}
