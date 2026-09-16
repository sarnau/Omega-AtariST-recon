/*
 * PCMDVAL.C - is a command index in this table, at 0x2d27c.
 *
 * Ghidra calls this parser_is_cmd_valid; every parser_* name truncates
 * to the same _parser_, so the identifier here is shorter.  memchr answers with the position or
 * with n when the byte is not there, so a result at or past the length is the
 * miss and comes back -1.  Its arguments are (pointer, count, value).
 *
 * Flags: as txtres.c.
 */
#include "portab.h"
#include "pcmdval.h"
#include "string.h"

WORD pcmdval(ch, str, len)
UWORD ch;
BYTE *str;
WORD len;
{
	WORD pos;

	pos = memchr(str, len, ch);
	return (pos >= len) ? -1 : pos;
}
