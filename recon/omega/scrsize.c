#include "portab.h"
#include "osbind.h"

EXTERN VOID setpal();			/* 0x29f42 -- 16 palette words from RGB triples */
EXTERN VOID scrflip();			/* 0x29d6c -- show the other screen buffer */

EXTERN BYTE ismono;				/* 0x38f8a -- high-resolution monochrome screen */

VOID newpal(pal, speed)
BYTE *pal;
WORD speed;
{
	Vsync();
	setpal(pal);
	scrflip();
}

WORD scrhigh()
{
	return (ismono ? 400 : 200);
}
