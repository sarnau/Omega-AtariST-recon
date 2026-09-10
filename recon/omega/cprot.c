#include "portab.h"

EXTERN LONG _xbios();
EXTERN LONG _gemdos();
EXTERN LONG COPYPROT_ENTRY();
EXTERN VOID conout();
EXTERN VOID printf();
EXTERN BYTE gCopyProtCheckDone;

LONG Random()
{
	return (_xbios(17));
}

VOID Bell()
{
	conout(7);
}

VOID chkorig()
{
	if (gCopyProtCheckDone) {
		if ((_gemdos(0x19) & 0xf) > 1)
			_gemdos(0xe, 1);
		if (COPYPROT_ENTRY() != 0x3757fe4fL) {
			printf("This is not a valid original disk!\n");
			while ((BYTE) -1)
				;
		}
		gCopyProtCheckDone = FALSE;
	}
}
