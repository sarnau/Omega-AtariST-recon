#include "portab.h"

EXTERN VOID setcurs();
EXTERN VOID edsel();
EXTERN BOOLEAN fileact();
EXTERN BOOLEAN wrtdsn();

EXTERN BYTE simname[];
EXTERN BYTE edchg;			/* 0x390ba -- the design is modified */

VOID newsim()
{
	setcurs(0, 3);
	edsel(0);
	if (fileact(2, simname, 4, wrtdsn, (BYTE)-1))
		edchg = FALSE;
}
