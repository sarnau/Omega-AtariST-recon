/*
 * SNDFX.H - what sndfx.c defines for the other modules.
 */
#ifndef SNDFX_H
#define SNDFX_H

/*
 * sndfx()'s effects.  A projectile's is SFX_SHOT plus the weapon kind.
 */
#define SFX_TURRET	0	/* the turret turning */
#define SFX_TURN	1	/* the hull turning */
#define SFX_MOVE	2	/* a step forward */
#define SFX_CRASH	3	/* driving into an obstacle */
#define SFX_BLAST	4	/* a hit */
#define SFX_SHOT	5	/* weapon kinds 0, 1 and 2 */
#define SFX_BEAM	8	/* weapon kind 3, drawn as a line */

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
