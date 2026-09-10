/*
 * PVARSET.C - the parser's variable and label tables, at 0x2d19a.
 *
 * Ghidra calls this parser_variables_setup; parsinit.c calls it.  Alcyon keeps
 * eight characters of a symbol including the leading underscore, so every
 * parser_* name collides at _parser_ and the identifiers here are shorter.
 * memset takes (pointer, count, value), not the C library's order.
 *
 * Flags: as txtres.c.
 */
#include "portab.h"

EXTERN BYTE *gBigBuf;
EXTERN BYTE *gLabelBuffer;
EXTERN BYTE gCurLineLabelStr[];
EXTERN WORD gNumDefinedLabels;
EXTERN BYTE gLabelOffsetStore[];
EXTERN BYTE gVarName[];
EXTERN BYTE gVarCount;

EXTERN VOID memmove_src2dest();
EXTERN VOID memset();

VOID pvarsetup()
{
	gLabelBuffer = gBigBuf + 0x2800;
	memmove_src2dest("AI ", gCurLineLabelStr, 4);
	gNumDefinedLabels = 0;
	memset(gLabelOffsetStore, 0xe0, 0x80);
	memset(gVarName, 0x70, -1);
	memset(gLabelBuffer, 0x620, 0);
	gVarCount = 0;
}
