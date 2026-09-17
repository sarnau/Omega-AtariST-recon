/*
 * SNDPLAY.H - what sndplay.c defines for the other modules.
 */
#ifndef SNDPLAY_H
#define SNDPLAY_H

/*
 * play_sound_effect(count, group, offset, duration, voices, ..., SND_END)
 */
#define SND_END		-1

EXTERN VOID play_sound_effect();	/* 0x2f15e */

#endif
