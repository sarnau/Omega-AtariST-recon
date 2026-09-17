#include "portab.h"
#include "copyprot.h"
#include "cprot.h"
#include "kclick.h"
#include "osbind.h"
#include "parse.h"
#include "stdio.h"

LONG Random()
{
	return (xbios(X_RANDOM));
}

VOID Bell()
{
	conout(7);
}

VOID chkorig()
{
	if (gCopyProtCheckDone) {
		/* Dgetdrv(), without the kit macro's (int) cast */
		if ((gemdos(G_DGETDRV) & 0xf) > 1)
			Dsetdrv(1);
		if (COPYPROT_ENTRY() != 0x3757fe4fL) {
			printf("This is not a valid original disk!\n");
			while ((BYTE) -1)
				;
		}
		gCopyProtCheckDone = FALSE;
	}
}
