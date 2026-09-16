/*
 * PVARSET.C - the parser's variable and label tables, at 0x2d19a.
 *
 * Ghidra calls this parser_variables_setup; parsinit.c calls it.  Alcyon keeps
 * eight characters of a symbol including the leading underscore, so every
 * parser_* name collides at _parser_ and the identifiers here are shorter.
 * memset takes (pointer, count, value), not the C library's order.
 *
 * NAMES.  Every global is the tree's name for its address.  varofs is cleared to 0xe0e0, i.e. negative: no offset.
 *
 * Flags: as txtres.c.
 */
#include "portab.h"

EXTERN LONG mempool;			/* 0x390b2 -- the 15376-byte Malloc pool */
EXTERN BYTE *symtab;			/* 0x390a4 -- the symbol table */
EXTERN BYTE gCurLbl[];			/* 0x39efe -- ptokinp.c's */
EXTERN WORD nlabels;			/* 0x373ec -- cyberr.c's */
EXTERN WORD varofs[];			/* 0x3914a -- one offset per variable */
EXTERN BYTE varmap[];			/* 0x3af0e -- label -> user variable */
EXTERN BYTE numlbl;			/* 0x392da -- labels in the table */

EXTERN VOID memmove_src2dest();		/* 0x30894 -- (src, dest, n) */
EXTERN VOID memset();			/* 0x308d4 -- (p, n, c) */

VOID pvarsetup()
{
	symtab = mempool + 0x2800;
	memmove_src2dest("AI ", gCurLbl, 4);
	nlabels = 0;
	memset(varofs, 0xe0, 0x80);
	memset(varmap, 0x70, -1);
	memset(symtab, 0x620, 0);
	numlbl = 0;
}
