/*
 * PCVAR.C - the listing's operand helpers, at 0x0ade6..0x0af0e (296 bytes).
 *
 *   0x0ade6  pcvar    108  the variable a code offset lies in
 *   0x0ae52  shwvar   188  print one operand of a statement
 *
 * PCVAR returns the i - 1 of the first varofs[i] above off, scanning
 * varofs[0..numvar]; past the end it reports "Offset %d/%d not found" and
 * returns 0.  SHWVAR prints a plain operand as "%d"; with bit 7 set, the low
 * seven bits below 48 name a user variable (its symtab entry for tank 0,
 * "UserVar%d" for any other) and 48 and up a system register, through
 * varword[v - 48] into cmdtab.
 *
 * FLAGS: shwcode.c's exactly.  Standalone, -Y and -@idxnest are the two
 * load-bearing ones.  This text followed by omega/shwcode.c is byte-identical
 * at 0xade6..0xb342 under shwcode.c's command line.
 *
 * It concatenates byte-identically with shwcode.c under shwcode.c's exact
 * flags, and its literals stand directly before shwcode's: most likely the
 * head of shwcode.c's file.  Kept as its own module for now.
 */
#include "portab.h"

EXTERN VOID txtprt();			/* 0x3a9c -- its printf, through "%r" */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN BYTE *cmdtab[];			/* 0x35a3c, the 172 command words */
EXTERN BYTE varword[];			/* 0x35d54 -- system register -> cmdtab index */
EXTERN BYTE *symtab;			/* 0x390a4 -- the symbol table */
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */
EXTERN WORD varofs[];			/* 0x3914a -- one offset per variable */
EXTERN BYTE numvar;				/* 0x39276, variables in it */

WORD
pcvar(off)
WORD off;
{
	WORD i;

	for (i = 0; i < numvar + 1; i++)
		if (varofs[i] > off)
			return (i - 1);
	Error("Offset %d/%d not found", off, varofs[numvar]);
	return (0);
}

VOID
shwvar(v)
WORD v;
{
	if (v & 128) {
		v = v & 127;
		if (v < 48) {
			if (!curtank)
				txtprt("%s", (LONG) v * 14 + symtab);
			else
				txtprt("UserVar%d", v);
		} else
			txtprt("%s", cmdtab[varword[v - 48] & 255]);
	} else
		txtprt("%d", v);
}
