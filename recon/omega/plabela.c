/*
 * PLABELA.C - add a label to the parser's table, at 0x2d0b2.
 *
 * Ghidra calls this parser_create_label; it is the other half of the pair
 * whose search side is pisvlab.c, and both walk the same fourteen-byte
 * records based at symtab.  Every parser_* name truncates to the same
 * _parser_, which is all Alcyon keeps, so the identifier here is shorter.
 *
 * The record's address is the scaled index plus the base, in that order: the
 * index has to be the left operand of the +, which is what puts the long
 * multiply's result in the register the base is then added to.
 *
 * Flags: as txtres.c.
 */
#include "portab.h"

#define	MAXLABELS	112
#define	LABELSIZE	14

EXTERN WORD	nlabels;		/* 0x373ec -- cyberr.c's */
EXTERN BYTE	*symtab;		/* 0x390a4 -- the symbol table */

EXTERN WORD	min();			/* 0x30840 */
EXTERN VOID	memmove_src2dest();	/* 0x30894 */

WORD plabeladd(str, len)
BYTE *str;
WORD len;
{
	if (nlabels >= MAXLABELS)
		return -1;
	len = min(LABELSIZE - 1, len);
	memmove_src2dest(str, (LONG)nlabels * LABELSIZE + symtab, len);
	((LONG)nlabels * LABELSIZE + symtab)[len] = '\0';
	nlabels++;
	return nlabels - 1;
}
