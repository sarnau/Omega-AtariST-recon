#include "portab.h"

EXTERN LONG _xbios();
EXTERN VOID setpal();			/* 16 palette words from RGB triples */
EXTERN VOID scrflip();			/* show the other screen buffer */

EXTERN BYTE ismono;				/* high-resolution monochrome screen */

VOID newpal(pal, speed)
BYTE *pal;
WORD speed;
{
	_xbios(37);
	setpal(pal);
	scrflip();
}

WORD scrhigh()
{
	return (ismono ? 400 : 200);
}
