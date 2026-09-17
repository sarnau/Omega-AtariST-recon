#include "portab.h"
#include "copyprot.h"
#include "cprot.h"
#include "kclick.h"
#include "osbind.h"
#include "parse.h"
#include "stdio.h"

LONG Random()
{
	return (xbios(17));
}

VOID Bell()
{
	conout(7);
}

VOID chkorig()
{
	if (gCopyProtCheckDone) {
		if ((gemdos(0x19) & 0xf) > 1)	/* Dgetdrv(), without the kit macro's (int) cast */
			Dsetdrv(1);
		if (COPYPROT_ENTRY() != 0x3757fe4fL) {
			printf("This is not a valid original disk!\n");
			while ((BYTE) -1)
				;
		}
		gCopyProtCheckDone = FALSE;
	}
}
