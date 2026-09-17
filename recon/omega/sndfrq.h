/*
 * SNDFRQ.H - what sndfrq.c defines for the other modules.
 */
#ifndef SNDFRQ_H
#define SNDFRQ_H

/*
 * sndfrq(voice, period, volume).  The period is the YM2149's: on the ST's
 * 2 MHz clock a tone of f Hz has period 125000 / f.
 */
#define SV_A		0	/* tone voices A, B, C */
#define SV_B		1
#define SV_C		2
#define SV_NOISE	3
#define SND_OFF		0	/* volume: silent */
#define SND_FULL	127	/* volume: loudest */
#define NOTE_A3		568	/* 220 Hz */
#define NOTE_A5		142	/* 880 Hz */

EXTERN VOID sndfrq();			/* 0x2aece */

#endif
