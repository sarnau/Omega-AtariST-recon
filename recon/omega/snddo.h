/*
 * SNDDO.H - what snddo.c defines for the other modules.
 */
#ifndef SNDDO_H
#define SNDDO_H

EXTERN VOID snd_do_playback();		/* 0x2e546 */
EXTERN BYTE *snd_data;			/* 0x38e64 */
EXTERN WORD nflops;			/* 0x38e68 */
EXTERN ULONG snd_size;			/* 0x38e6a */
EXTERN BYTE snd_period;			/* 0x38e6e */

#endif
