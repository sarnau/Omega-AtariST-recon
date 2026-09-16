/*
 * PARSINIT.C - the parser's character classes, at 0x2d79a.
 *
 * Everything below '!' is illegal and the rest of the printable range starts
 * as "other"; the letter, digit, sign and comparison ranges are then laid over
 * that, and '_', '.' and ':' join the letters so they can appear inside a
 * name.  memset here takes (pointer, count, value), not the C library's order,
 * and both scalars are words.
 *
 * Ghidra calls these parser_startup and parser_check_all_labels, and the one
 * called from the first parser_variables_setup.  Alcyon keeps eight characters
 * of a symbol including the leading underscore, so parser_startup and
 * parser_variables_setup would both become _parser_ and collide; the
 * identifiers here are shorter for that reason.
 *
 * Flags: as txtres.c.
 */
#include "portab.h"

#define TK_ILLEGAL	0
#define TK_ALPHA	1
#define TK_DIGITS	2
#define TK_COMPARE	3
#define TK_SIGN		4
#define TK_OTHER	5

EXTERN BYTE gParserTokenTable[];			/* 0x3736c */
EXTERN VOID pvarsetup();			/* 0x2d19a */
EXTERN VOID memset();			/* 0x308d4 */
EXTERN WORD pundef();			/* 0x07caa -- plabfix.c */

VOID parsinit()
{
	pvarsetup();
	memset(gParserTokenTable, 0x21, TK_ILLEGAL);
	memset(gParserTokenTable + 0x21, 0x5e, TK_OTHER);
	memset(gParserTokenTable + 0x61, 26, TK_ALPHA);
	memset(gParserTokenTable + 0x41, 26, TK_ALPHA);
	memset(gParserTokenTable + 0x30, 10, TK_DIGITS);
	gParserTokenTable[0x5f] = TK_ALPHA;
	gParserTokenTable[0x2e] = TK_ALPHA;
	gParserTokenTable[0x3a] = TK_ALPHA;
	gParserTokenTable[0x2b] = TK_SIGN;
	gParserTokenTable[0x2d] = TK_SIGN;
	gParserTokenTable[0x3c] = TK_COMPARE;
	gParserTokenTable[0x3e] = TK_COMPARE;
	gParserTokenTable[0x3d] = TK_COMPARE;
}

WORD chklbls()
{
	return (pundef());
}
