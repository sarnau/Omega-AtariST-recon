/*
 * LDFONT.C - loading OMEGA.FON, at 0x290c4.
 *
 * The font is 128 characters of sixteen bytes, and it comes in two pieces:
 * the 96 printable ones the character plotter at 0x29172 reaches with
 * (c & 0x7f) - 32, and a further 32 that only exist if the file carried
 * them.  fontext records whether the second Fread succeeded, and the
 * plotter consults it for every code below 32; fontdat itself is
 * initialised data, so a font is present even when no file is read.
 *
 * rdfont is a file callback of the same family as wrtsim() and rdnsyn():
 * fileproc() opens the file, hands the handle over and closes it again.
 * ldfont only builds the name -- "omega" from the caller at 0x2c552,
 * "FON" appended here -- and the 0 is fileproc's open mode, read-only.
 *
 * Flags: the group baseline plus -K, -W and -1.  -K is the cmpi.w #imm,d0
 * at both Fread checks.  -W is the widened (BYTE) -1 argument to addext,
 * the same site btxres.c has.  -1 is rdfont's own (BYTE) -1 return, which
 * is a bare move.b: a BYTE function's return needs no promotion where an
 * argument pushed as a word does, and the two sit in one module here.
 */
#include "portab.h"

EXTERN WORD Fread();			/* 0x2f7c6 */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID addext();			/* 0x2fb44 */
EXTERN VOID fileproc();			/* 0x2cc86 */

EXTERN BYTE fontdat[];			/* 0x34ac2, 128 chars of 16 bytes */
EXTERN BYTE fontext;			/* 0x352e2, the upper 32 were read */

BYTE rdfont(fhandle)
WORD fhandle;
{
	if (Fread(fhandle, fontdat, 1536) != 1536)
		return (FALSE);
	if (Fread(fhandle, &fontdat[1536], 512) == 512)
		fontext = (BYTE) -1;
	return ((BYTE) -1);
}

VOID ldfont(disk, filename)
BYTE disk;
BYTE *filename;
{
	BYTE path[80];

	strcpy(path, filename);
	addext(path, "FON", (BYTE) -1);
	fileproc(disk, path, 0, rdfont);
}
