/*
 * PVARSET.C - the parser's variable and label tables, at 0x2d19a.
 *
 * Ghidra calls this parser_variables_setup; parsinit.c calls it.  Alcyon keeps
 * eight characters of a symbol including the leading underscore, so every
 * parser_* name collides at _parser_ and the identifiers here are shorter.
 * memset takes (pointer, count, value), not the C library's order.
 *
 * NAMES.  Every global is the tree's name for its address.  numlbl holds
 * the user-variable count and varofs a p-code offset per label, the other
 * way round from what the two names say; rdsym.c explains.
 *
 * With the argument order above, memset(varofs, 0xe0, 0x80) writes 224
 * bytes of 0x80 -- the 112 WORDs of varofs, each 0x8080, i.e. negative: no
 * offset -- and memset(varmap, 0x70, -1) writes 112 bytes of 0xff.
 *
 * Flags: as txtres.c.
 */
#include "portab.h"
#include "commons.h"
#include "cyberr.h"
#include "pvarset.h"
#include "string.h"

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
