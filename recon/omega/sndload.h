/*
 * SNDLOAD.H - what sndload.c defines for the other modules.
 */
#ifndef SNDLOAD_H
#define SNDLOAD_H

/*
 * The digitised effects, each in a file group of its own (grpload).
 */
#define SG_TERMINAL	9	/* termina.ibm */
#define SG_COLLIDE	10	/* collide.ibm */
#define SG_EXPLODE	11	/* expl_2.ibm */
#define SG_ENGINE	12	/* engine.ibm */
#define SG_LASER1	13	/* laser1.ibm */
#define SG_LASER2	14	/* laser2.ibm */
#define SG_WINLOOP	15	/* win_loop.ibm */

/*
 * The splash animation's four phase counters and where each wraps.  A wave
 * table is as long as its counter's cycle, and wavea WAVE_LEAD longer: the
 * blue lamp column reads it up to that many phases ahead of phasec.
 * A slower piece shifts its counter right: PH_HALF moves it on a frame
 * every two phases, PH_QUARTER every four.
 */
#define NPHASEA		10
#define NPHASEB		8
#define NPHASEC		7
#define NPHASED		16
#define WAVE_LEAD	3
#define PH_HALF		1
#define PH_QUARTER	2

EXTERN VOID sndload();			/* 0x283aa */
EXTERN BYTE wavea[NPHASEC + WAVE_LEAD];	/* 0x34a20 */
EXTERN BYTE waveb[NPHASEA];		/* 0x34a2a */
EXTERN BYTE wavec[NPHASED >> PH_QUARTER];	/* 0x34a34 */
EXTERN BYTE waved[NPHASED >> PH_HALF];	/* 0x34a38 */
EXTERN BYTE wavee[NPHASEB];		/* 0x34a40 */
EXTERN WORD phasea;			/* 0x34a48 */
EXTERN WORD phaseb;			/* 0x34a4a */
EXTERN WORD phasec;			/* 0x34a4c */
EXTERN WORD phased;			/* 0x34a4e */
EXTERN WORD splicon;			/* 0x34a50 */

#endif
