/*
 * PFINDTOK.C - finding the next token on a line of AI source, at 0x2d37e.
 *
 * 410 bytes, one link a6,#-6 frame, no tail gap: 0x2d37c is the rts of
 * plabelb.c and 0x2d518 is pcmdsrc.c's link.  The only reference is the jsr
 * at 0x2db7c in ptokinp.c, which already calls it pfindtok(str, &tokenStart,
 * len); Ghidra has parser_find_token.
 *
 * Leading characters of class TK_ILLEGAL (everything below '!', as
 * parsinit.c lays out gParserTokenTable) are skipped and their count goes
 * back through startp.  The answer is the token's length: a sign is one
 * character; a comparison is one, or two when another comparison follows it
 * ("<=", "<>"); a run of digits stops at the end of the line, and otherwise
 * carries on as a name, so "2nd" is one token; a name takes letters, digits,
 * "other" punctuation, and anything after a '-' it has already taken.  A
 * line that is all blanks falls off the end with no return.
 *
 * The case bodies are in source order (sign, comparison, digits, name) and
 * the comparison chain ascending, as c168 always renders a switch; the digit
 * run falls through into the name loop.
 *
 * `(BYTE) (cls = ...)' is what re-extends the stored class before the first
 * comparison (move.w d0,-6(a6) / ext.w d0 at 0x2d4b4), and `str[-1]' is what
 * works the address out in d0 before the movea.
 *
 * Flags: as txtres.c plus -K and -@relext.
 *   -K        cmpi.w #45,d0 at 0x2d4e0, not cmp.w (drop: 2 words).
 *   -@relext  cmpi.w #1,d0 at 0x2d4ba, the re-promoted char (drop: 1 word).
 */
#include "portab.h"

#define TK_ILLEGAL	0
#define TK_ALPHA	1
#define TK_DIGITS	2
#define TK_COMPARE	3
#define TK_SIGN		4
#define TK_OTHER	5

EXTERN BYTE gParserTokenTable[];	/* 0x3736c */

WORD pfindtok(str, startp, len)
BYTE *str;
WORD *startp;
WORD len;
{
	WORD n;
	WORD start;
	WORD cls;

	n = start = 0;
	for (; start < len && gParserTokenTable[*str & 0x7f] == TK_ILLEGAL; str++, start++)
		;
	*startp = start;
	if (start < len) {
		switch (gParserTokenTable[*str & 0x7f]) {
		case TK_SIGN:
			return (1);
		case TK_COMPARE:
			if (start + 1 <= len && gParserTokenTable[*++str & 0x7f] == TK_COMPARE)
				return (2);
			else
				return (1);
		case TK_DIGITS:
			for (; start + n < len && gParserTokenTable[*str & 0x7f] == TK_DIGITS; n++, str++)
				;
			if (start + n >= len)
				return (n);
		case TK_ALPHA:
		case TK_OTHER:
			for (; start + n < len && ((BYTE)(cls = gParserTokenTable[*str++ & 0x7f]) == TK_ALPHA
			    || cls == TK_DIGITS || cls == TK_OTHER || (str[-1] & 0x7f) == '-'); n++)
				;
			return (n);
		}
	}
}
