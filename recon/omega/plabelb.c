/*
 * PLABELB.C - a one-character label, at 0x2d330.
 *
 * Ghidra calls this parser_create_label_b; every parser_* name truncates
 * to the same _parser_, so the identifier here is shorter.  The character becomes the token
 * with its top bit set, and the answer says whether it really was a single
 * printable one.  Ghidra renders the tail as an inversion; it is not -- the
 * and.w #1 after the Scc chain normalises the byte.
 *
 * Flags: as txtres.c.  This is the function that showed -H was emitting its
 * sne unconditionally: where both arms of the && already leave a byte, the
 * original re-establishes the flags with the tst.b alone.
 */
#include "portab.h"
#include "plabelb.h"

BOOLEAN plabelb(inputStr, size, token)
BYTE *inputStr;
WORD size;
UWORD *token;
{
	*token = *inputStr | 0x80;
	return size == 1 && *inputStr > 32 && *inputStr < 127;
}
