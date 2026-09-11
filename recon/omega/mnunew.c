#include "portab.h"

EXTERN BYTE	mnucnt;			/* 0x36f44 -- menus in the bar */
EXTERN BYTE	mnuflag;		/* 0x36f45 -- bar-wide flag bits */

VOID mnunew()
{
	mnucnt = 0;
	mnuflag = 0;
}
