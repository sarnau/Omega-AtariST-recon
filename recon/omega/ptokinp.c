/*
 * PTOKINP.C - tokenizing one line of AI source, at 0x2db40.
 *
 * Walks the line handing each token to the tokenizer and writing the packed
 * id-plus-offset into the caller's list.  A line beginning with '*' is a
 * comment and produces nothing.  Only the first token on a line may be a
 * label, so once anything has been emitted a token still flagged as
 * line-start is the error at 0x2dbb2; and a label token is copied aside into
 * gCurrentLineLabelStr for whoever resolves it later.
 *
 * Ghidra calls this parser_tokenize_input, and the two it calls
 * parser_find_token and parser_tokenize.  All three share their first eight
 * characters, which is all Alcyon keeps, so the identifiers here are shorter.
 *
 * Flags: c068 -c (the BYTE line-start flag is one byte of frame, at -11, with
 * the pointer padded down to -16), and c168 -M and -Y on top of txtres.c's
 * set.  -M is what makes `if ((len = len - tokenStart) <= 0)' reload and test
 * rather than trust the store's flags; -Y is what leaves `*str & 0xFF' a bare
 * move.b, the mask making the sign extension pointless.
 */
#include "portab.h"

EXTERN WORD pfindtok();			/* 0x2d37e */
EXTERN VOID ptokniz();			/* 0x2d5ba */
EXTERN VOID memmove_src2dest();			/* 0x30894 */
EXTERN VOID preserr();			/* 0x00722 */

EXTERN BYTE gCurLbl[];			/* 0x39efe */

WORD ptokinp(str, len, tokenList)
BYTE *str;
WORD len;
WORD *tokenList;
{
	WORD tokenLen;
	WORD tokenId;
	WORD tokenOffset;
	WORD tokenCount;
	WORD tokenStart;
	BYTE isLineStart;
	BYTE *sp;

	sp = str;
	if ((*str & 0xFF) == '*')
		return (0);
	tokenCount = 0;
	isLineStart = -1;
	while (len > 0) {
		tokenLen = pfindtok(str, &tokenStart, len);
		str += tokenStart;
		if ((len = len - tokenStart) <= 0) {
			break;
		}
		if (isLineStart && tokenCount > 0) {
			preserr(11, FALSE, sp, 0);
			break;
		}
		if (tokenStart)
			isLineStart = FALSE;
		ptokniz(str, tokenLen, &tokenId, &tokenOffset, isLineStart);
		if (isLineStart && tokenId == 0x4000)
			memmove_src2dest(str, gCurLbl, tokenLen + 1);
		str += tokenLen;
		*tokenList++ = tokenId + tokenOffset;
		tokenCount += 1;
		len -= tokenLen;
	}
	return (tokenCount);
}
