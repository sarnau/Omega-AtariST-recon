/*
 * GEMDOS.C - OS bindings as OMEGA.PRG carries them.
 *
 * COMMAND.PRG reaches the OS through macros (see command/osbind.h), so
 * Pterm(0) expands to trap(0x4c,0) at the call site.  OMEGA.PRG instead has
 * real functions, recovered from Ghidra's typed decompilation of the region
 * around 0x2f72c.  The trap wrapper itself is the same code at 0x44 that
 * crunts1.s calls _trap; here it goes by _gemdos.
 */
#include "portab.h"

EXTERN LONG _gemdos();
EXTERN VOID strcpy();
EXTERN VOID strupper();

VOID Pterm(retcode)
UWORD retcode;
{
	_gemdos(0x4c, retcode);
}

WORD Fopen(fname, mode)
BYTE *fname;
WORD mode;
{
	BYTE name[80];

	strcpy(name, fname);
	strupper(name);
	return ((WORD) _gemdos(0x3d, name, mode));
}
