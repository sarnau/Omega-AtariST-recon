/*
 * SNDFX.H - what sndfx.c defines for the other modules.
 */
#ifndef SNDFX_H
#define SNDFX_H

EXTERN BYTE sndfx();			/* 0x20080 -- play one of the tank effects */
EXTERN BYTE nostart[12];		/* 0x337ea -- terrain no tank may start on */
EXTERN BYTE terrcol[96];		/* 0x337f6 -- terrain code to colour */
EXTERN WORD shotpic[3];			/* 0x33856 */
EXTERN WORD shtdcol[8];			/* 0x3385c */
EXTERN WORD shtdrow[8];			/* 0x3386c */
EXTERN BYTE *simtxt[4];			/* 0x3387c */
EXTERN BYTE noenter[20];		/* 0x3388c -- terrain no tank may enter */
EXTERN WORD stplo[3];			/* 0x338a0 -- lowest square, sndfx.c */
EXTERN WORD stphi[3];			/* 0x338a6 -- highest square, sndfx.c */
EXTERN WORD stpdcol[8];			/* 0x338ac -- column step, sndfx.c */
EXTERN WORD stpdrow[8];			/* 0x338bc -- row step, sndfx.c */

#endif
