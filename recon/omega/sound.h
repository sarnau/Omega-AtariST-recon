/*
 * SOUND.H - a sound slot.
 */
#ifndef SOUND_H
#define SOUND_H

typedef struct {
	LONG	size;		/* nonzero while the slot is playing */
	BYTE	pad[10];
} SNDSLOT;

#endif
