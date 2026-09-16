/*
 * GEMDOS.C - OS bindings as OMEGA.PRG carries them.
 *
 * COMMAND.PRG reaches the OS through macros (see command/osbind.h), so
 * Pterm(0) expands to trap(0x4c,0) at the call site.  OMEGA.PRG instead has
 * real functions, recovered from Ghidra's typed decompilation of the region
 * around 0x2f72c.  They call the same trap wrapper at 0x44, _trap, the
 * name COMMAND.PRG's symbol table gives it (crunts1.s).
 */
#include "portab.h"

EXTERN LONG trap();			/* 0x00044 -- crunts1.s: GEMDOS, trap #1 */
EXTERN LONG _endgbl;			/* 0x30b98 -- end of BSS, set by crunts1.s */
EXTERN BYTE *_allocTop;			/* 0x36380 -- startup.c's: bump pointer for alloc() below */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID strupper();			/* 0x2f4f0 */

VOID Pterm(retcode)
UWORD retcode;
{
	trap(0x4c, retcode);
}

WORD Fopen(fname, mode)
BYTE *fname;
WORD mode;
{
	BYTE name[80];

	strcpy(name, fname);
	strupper(name);
	return ((WORD) trap(0x3d, name, mode));
}

WORD Fcreate(fname)
BYTE *fname;
{
	BYTE name[80];

	strcpy(name, fname);
	strupper(name);
	return ((WORD) trap(0x3c, name, 0));
}

WORD Fread(handle, buf, count)
WORD handle;
BYTE *buf;
WORD count;
{
	return ((WORD) trap(0x3f, handle, (LONG) count, buf));
}

WORD Fwrite(handle, buf, count)
WORD handle;
BYTE *buf;
WORD count;
{
	return ((WORD) trap(0x40, handle, (LONG) count, buf));
}

WORD Fclose(handle)
WORD handle;
{
	return ((WORD) trap(0x3e, handle));
}

WORD Fdelete(fname)
BYTE *fname;
{
	BYTE name[80];

	strcpy(name, fname);
	strupper(name);
	return ((WORD) trap(0x41, name));
}

WORD Frename(oldname, newname)
BYTE *oldname;
BYTE *newname;
{
	BYTE name1[80];
	BYTE name2[80];

	strcpy(name1, oldname);
	strupper(name1);
	strcpy(name2, newname);
	strupper(name2);
	return ((WORD) trap(0x56, 0, name1, name2));
}

LONG Fseek(handle, offset, mode)
WORD handle;
LONG offset;
WORD mode;
{
	return (trap(0x42, offset, handle, mode));
}

/*
 * Unused in the shipped game, but present: a Fseek in 128-byte units.
 */
WORD Fseek128(handle, position)
WORD handle;
UWORD position;
{
	LONG l;

	l = position;
	l = l << 7;
	if (trap(0x42, l, handle, 0) < 0L)
		return (-1);
	return (0);
}

/*
 * A bump allocator taking memory from the end of BSS upward, stopping short of
 * the stack.  get_BSS_top and the probe below are its two helpers; the probe is
 * unused in the shipped game.
 */
BYTE *get_BSS_top()
{
	return ((BYTE *) _endgbl);
}

BYTE *stackprobe()
{
	BYTE here[2];

	return (here);
}

BYTE *alloc(size)
WORD size;
{
	BYTE *p;

	if (_allocTop == (BYTE *) 0)
		_allocTop = get_BSS_top();
	if (_allocTop + size > (BYTE *) &p - 2036)
		return ((BYTE *) 0);
	p = _allocTop;
	_allocTop += size;
	return (p);
}
