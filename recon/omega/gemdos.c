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

/*
 * Fopen belongs here, immediately after Pterm at 0x2f744, and its source is
 * known -- Ghidra's lVar1 is a decompiler temporary rather than a local, so the
 * original returns the _gemdos result directly and its frame is 84, not 88:
 *
 *	WORD Fopen(fname, mode)
 *	BYTE *fname;
 *	WORD mode;
 *	{
 *		BYTE name[80];
 *
 *		strcpy(name, fname);
 *		strupper(name);
 *		return ((WORD) _gemdos(0x3d, name, mode));
 *	}
 *
 * It is left out because we cannot yet compile it correctly.  Its 84 bytes are
 * 80 of name[] plus the 4-byte argument slot, and all three calls go through
 * that slot; our c068 refuses a slot to any frame with locals and pushes
 * instead.  Reinstate it when that condition is settled -- see OMEGA.md.
 */
