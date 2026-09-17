/*
 * SNDNOTE.C - the note player and the 200Hz clock read, at 0x2af98.
 *
 * sndnote() turns a note number into a YM2149 tone divisor: the low twelve
 * notes are a table of divisors for the octave the table was written in, and
 * every other octave is that divisor shifted.  note / 12 - 5 is the octave
 * offset from the table's own, negative below it and positive above.
 *
 * The two shifts are not the same shift: the left one is asl and the right
 * one lsr, so the value is signed where it is shifted up and unsigned where
 * it is shifted down -- the cast is in the source, not an artefact.  The
 * clamp on the left shift is max(-oct, -3), which never bites, since -oct is
 * positive in that arm; it is in the original all the same.
 *
 * shz200() is the Supexec callback that reads _hz_200 at 0x4ba.  0x4ba is a
 * system address, so it assembles as a plain absolute short, not a relocation.
 */
#include "portab.h"
#include "kclick.h"
#include "sndfrq.h"
#include "sndnote.h"
#include "stdlib.h"
#include "sysvars.h"

VOID sndnote(chan, note, vol)
BYTE chan;
BYTE note;
BYTE vol;
{
	WORD freq;

	freq = notefrq[note % 12];
	note = note / 12 - 5;
	if (note < 0)
		freq <<= max(-note, -3);
	else if (note)
		freq = (UWORD) freq >> note;
	sndfrq(chan, freq, vol);
}

LONG shz200()
{
	return (HZ_200);
}
