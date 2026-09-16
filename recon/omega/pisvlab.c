/*
 * PISVLAB.C - find a label by name, at 0x2d21a.
 *
 * Ghidra calls this parser_is_valid_label; its comment says the function
 * validates a label's syntax, which it does not -- it is a linear search of
 * the label table, answering with the index or -1.  Every parser_* name
 * truncates to the same _parser_, which is all Alcyon keeps, so the
 * identifier here is shorter.
 *
 * The records are fourteen bytes apart, so the address goes through the
 * runtime long multiply.  The scaled index has to be the left operand of the
 * +, which is what puts the helper's result in the register the base is then
 * added to.
 *
 * Flags: as txtres.c.
 */
#include "portab.h"

#define	LABELSIZE	14

EXTERN WORD	nlabels;		/* 0x373ec -- cyberr.c's */
EXTERN BYTE	*symtab;		/* 0x390a4 -- the symbol table */
EXTERN WORD	stricmp();		/* 0x2f526 */

WORD pisvlab(p)
BYTE *p;
{
	WORD index;

	index = 0;
	while (index < nlabels
		   && !stricmp(p, (LONG)index * LABELSIZE + symtab))
		index++;
	if (index >= nlabels)
		index = -1;
	return index;
}
