#include "portab.h"

EXTERN VOID setcurs();
EXTERN VOID edtext();
EXTERN BOOLEAN fileact();
EXTERN BOOLEAN wrtdsn();

EXTERN BYTE simname[];
EXTERN BYTE loadok;

VOID newsim()
{
	setcurs(0, 3);
	edtext(0);
	if (fileact(2, simname, 4, wrtdsn, (BYTE)-1))
		loadok = FALSE;
}
