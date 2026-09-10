/*
 * PLABELA.C - add a label to the parser's table, at 0x2d0b2.
 *
 * Ghidra calls this parser_create_label; it is the other half of the pair
 * whose search side is pisvlab.c, and both walk the same fourteen-byte
 * records based at gLabelBuffer.  Every parser_* name truncates to the same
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

EXTERN WORD	gNumberOfDefinedLabels;
EXTERN BYTE	*gLabelBuffer;

EXTERN WORD	min();
EXTERN VOID	memmove_src2dest();

WORD plabeladd(str, len)
BYTE *str;
WORD len;
{
	if (gNumberOfDefinedLabels >= MAXLABELS)
		return -1;
	len = min(LABELSIZE - 1, len);
	memmove_src2dest(str, (LONG)gNumberOfDefinedLabels * LABELSIZE + gLabelBuffer, len);
	((LONG)gNumberOfDefinedLabels * LABELSIZE + gLabelBuffer)[len] = '\0';
	gNumberOfDefinedLabels++;
	return gNumberOfDefinedLabels - 1;
}
