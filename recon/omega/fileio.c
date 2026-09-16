/*
 * FILEIO.C - path searching and filename helpers, at 0x2f98e.
 *
 * A separate module from gemdos.c: it reaches Fopen with jsr, but its own
 * appendsep with bsr.  Recovered from Ghidra's typed decompilation, checked
 * against the disassembly for argument order, widths and local layout.
 *
 * Only Fsize is reachable in the shipped game; the other three are dead code
 * the linker kept because they share the module.
 */
#include "portab.h"

EXTERN LONG trap();			/* 0x00044 -- crunts1.s: GEMDOS, trap #1 */
EXTERN WORD Fopen();			/* 0x2f744 */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID strcat();			/* 0x2fcc8 */
EXTERN WORD strlen();			/* 0x2fd64 */

/*
 * Which separator this TOS answers with, 0x36386.  fsdrive.c and fsvalid.c
 * set it the first time one is seen; appendsep() writes it.  It is defined
 * here, not in fsdrive.c: its byte sits after path.c's and startup.c's data
 * and directly in front of this file's string pool.
 */
BYTE fs_sep = '\\';

VOID appendsep();

WORD fopensearch(filename, mode, type, resolved)
BYTE *filename;
WORD mode;
BYTE type;
BYTE *resolved;
{
	BYTE name[80];
	BYTE paths[256];
	BYTE *q;
	WORD h;

	if ((h = Fopen(filename, mode)) >= 0) {
		if (resolved)
			strcpy(resolved, filename);
		return (h);
	}
	paths[0] = '\0';
	strcpy(paths, "A:");
	for (q = paths; *q; q++)
		if (*q == ';')
			*q = '\0';
	if (type == 1) {
		strcpy(++q, "\\etc");
		q += 4;
	} else if (type == 2) {
		strcpy(++q, "\\bin");
		q += 4;
	}
	q[1] = '\0';
	for (q = paths; *q; ) {
		strcpy(name, q);
		appendsep(name);
		strcat(name, filename);
		if ((h = Fopen(name, mode)) >= 0) {
			if (resolved)
				strcpy(resolved, name);
			return (h);
		}
		while (*q++)
			;
	}
	return (-1);
}

LONG Fsize(handle)
WORD handle;
{
	LONG cpos;
	LONG epos;

	cpos = trap(0x42, 0L, handle, 1);
	epos = trap(0x42, 0L, handle, 2);
	trap(0x42, cpos, handle, 0);
	return (epos);
}

VOID addext(path, ext, force)
BYTE *path;
BYTE *ext;
BYTE force;
{
	BYTE *p;
	BYTE *end;

	p = end = path + strlen(path);
	for (; p > path && *p != '.' && *p != '/' && *p != '\\'; p--)
		;
	if (*p != '.')
		p = end;
	if (force || *p == '\0') {
		*p = '.';
		p++;
		strcpy(p, ext);
	}
}

VOID appendsep(path)
BYTE *path;
{
	BYTE *p;

	p = path + strlen(path) - 1;
	if (*p != '/' && *p != '\\') {
		p++;
		*p = fs_sep;
		p++;
		*p = '\0';
	}
}
