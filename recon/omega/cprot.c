#include "portab.h"

EXTERN LONG trap14();			/* 0x00064 -- crunts1.s: XBIOS, trap #14 */
EXTERN LONG trap();			/* 0x00044 -- crunts1.s: GEMDOS, trap #1 */
EXTERN LONG COPYPROT_ENTRY();
EXTERN VOID conout();
EXTERN VOID printf();
EXTERN BYTE gCopyProtCheckDone;

LONG Random()
{
	return (trap14(17));
}

VOID Bell()
{
	conout(7);
}

VOID chkorig()
{
	if (gCopyProtCheckDone) {
		if ((trap(0x19) & 0xf) > 1)
			trap(0xe, 1);
		if (COPYPROT_ENTRY() != 0x3757fe4fL) {
			printf("This is not a valid original disk!\n");
			while ((BYTE) -1)
				;
		}
		gCopyProtCheckDone = FALSE;
	}
}
