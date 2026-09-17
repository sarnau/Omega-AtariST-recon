/*
 * SNDDO.C - starting the sample player, at 0x2e546.
 *
 * The C half of the pair: sndplay2.s below it is the playback loop itself,
 * hand-written because it drives the sound chip with movep, and this reaches
 * it through Supexec.  Everything here goes out through the XBIOS stub at
 * 0x64, the same wrapper crunts1.s calls _trap14.
 *
 *   Giaccess(255, 135)  writes $ff to YM register 7, the mixer, silencing
 *                       tone and noise before the sample starts
 *   Xbtimer(0, 1, ...)  sets timer A to the sample period
 *   Supexec(...)        runs the loop once per repeat, in supervisor mode
 *
 * The three globals are what the loop reads: the buffer, its length and the
 * timer period.  Flags: the newer-cluster set, as strfind.c.
 */
#include "portab.h"
#include "osbind.h"
#include "snddo.h"
#include "sndplay2.h"
#include "ym.h"

/*
 * This file's own bss (c068 -G), in the image's order: 0x38e64..0x38e70.
 * sndplay2.s, linked just before this file, reads snd_data, snd_size and
 * snd_period by these names; drvavail.c's nflops sits among them in the
 * image, so it is defined here too and drvavail.c reads it through snddo.h.
 */
BYTE *snd_data;			/* 0x38e64 -- buffer the loop walks */
WORD nflops;			/* 0x38e68 -- drvavail.c: floppies TOS found */
ULONG snd_size;			/* 0x38e6a -- how many bytes of it */
BYTE snd_period;		/* 0x38e6e -- timer value the loop waits on */

VOID snd_do_playback(data, size, speed, count)
BYTE *data;
UWORD size;
WORD speed;
WORD count;
{
	LONG unused[2];			/* the frame reserves eight bytes nothing reads */

	Giaccess(MIX_OFF, YM_WR(YM_MIXER));
	Xbtimer(0, 1, speed, -1L);
	snd_data = data;
	snd_size = size;
	snd_period = speed >> 1;
	while (--count >= 0)
		Supexec(snd_playback);
}
