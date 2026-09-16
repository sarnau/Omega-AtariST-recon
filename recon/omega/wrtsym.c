/*
 * WRTSYM.C - the .SYM write callback, at 0x2d88a.
 *
 * 694 bytes, one link a6,#-356 frame, no tail gap: 0x2d888 is the rts of
 * parsinit.c and 0x2db40 is ptokinp.c's link.  The only reference is the
 * `pea' at 0x4ea inside authscr.c, which already has it as
 * fileact(2, name, 4, wrtsym, (BYTE) -1) -- so the signature is the file
 * callback's, BOOLEAN f(WORD fh), and the name is authscr.c's.
 *
 * It writes what rdsym.c reads back: a two-byte header (label count, then
 * the variable count), (count + 1) words of variable offsets and then
 * fourteen-byte symbol names -- the labels first, through varmap, and then
 * the variables in offset order.
 *
 * The variables are sorted here.  varofs[] holds an offset for each of the
 * 112 user variables, negative when the variable is unused; every pass of
 * the selection picks the smallest offset still above the last one, and
 * order[] remembers whose it was.  A variable at offset 0 comes first, and
 * when no variable has one the program's entry takes slot 0 with the name
 * "START".  The closing offset is the length of the p-code.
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

EXTERN VOID Error();			/* 0x15be4 -- fatal alert */
EXTERN WORD Fwrite();			/* 0x2f7e8 */
EXTERN WORD memchr();			/* 0x308fe -- (p, n, c): an index */
EXTERN WORD findshort();		/* 0x3092a -- mem.c */

EXTERN BYTE *symtab;			/* 0x390a4 -- the symbol table */
EXTERN BYTE *pcend;			/* 0x390ae */
EXTERN WORD varofs[];			/* 0x3914a -- one offset per variable */
EXTERN BYTE numlbl;			/* 0x392da -- labels in the table */
EXTERN BYTE varmap[];			/* 0x3af0e -- label -> user variable */
EXTERN BYTE *pcbase;			/* 0x3afec */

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
	if (Fwrite(fh, hdr, 2) != 2)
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
