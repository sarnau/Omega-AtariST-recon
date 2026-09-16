/*
 * FSREPL.C - appending a filename to a directory path, at 0x2e5c4.
 *
 * The first of the fs_ family, which runs from here up to path.c.  Walks to
 * the end of the path, adds a separator unless one is already there, and
 * copies the name on.  A path of length zero gets no separator, so a bare
 * name stays bare.
 *
 * The second function is a forwarder with no other purpose; it is in the
 * binary and is called from elsewhere, so it is here.
 *
 * Flags: the newer-cluster set, as strfind.c.
 */
#include "portab.h"

EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN WORD strlen();			/* 0x2fd64 */

VOID fs_replace_filename(path, name)
register BYTE *path;
register BYTE *name;
{
	BYTE *p;

	p = path + strlen(path);
	if (p > path && p[-1] != '/' && p[-1] != '\\')
		*p++ = '\\';
	strcpy(p, name);
}

VOID fs_internal_replace_filename(path, name)
BYTE *path;
BYTE *name;
{
	fs_replace_filename(path, name);
}
