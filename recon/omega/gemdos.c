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
 * Fopen is left out of this module deliberately.  Its frame is link #-84 --
 * eighty bytes of name[] plus the four-byte argument slot -- and it delivers
 * all three of its calls through that slot.  Our c068 will not reserve one for
 * a frame that has locals, so we produce eighty bytes of locals and no slot
 * and push instead.  That is the last unresolved flag; see OMEGA.md.  Ghidra's
 * lVar1 there is a decompiler temporary, not a local: the original returns the
 * _gemdos result directly, which is why its frame is 84 and not 88.
 */
