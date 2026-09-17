/*
 * DLGTONE.C - the failure tones and the disk.cfg byte, at 0x2cf78.
 *
 * Four functions the copy-protection dialogs lean on: a stub that answers
 * -1, the one-byte read of DISK.CFG that decides whether the file selector
 * is used, a short beep, and the descending tone the retina-scan box plays
 * while it waits for a key.
 *
 * Ghidra calls them func_return_n1, fileio_read_disk_config, play_beep_sound
 * and Dlg_play_descending_tone_and_wait; the last two are shortened here
 * because time_read_hz75 and its neighbours would collide otherwise.
 *
 * Flags: as txtres.c plus -K.  Not -W: the (BYTE) -1 of the first function is
 * a bare move.b, which is what separates this object from cyberr.c below it.
 */
#include "portab.h"
#include "commons.h"
#include "dlgtone.h"
#include "kbwait.h"
#include "osbind.h"
#include "sndfrq.h"
#include "sndmute.h"
#include "timrd.h"

#define DT_STEP		5	/* dtone()'s period falls this much a tick */

BYTE func_return_n1()
{
	return ((BYTE) -1);
}

BOOLEAN fileio_read_disk_config(fhandle)
WORD fhandle;
{
	return (Fread(fhandle, &hdmode, 1) == 1);
}

VOID beep()
{
	LONG ct;

	ct = timrd() + 3;
	sndfrq(SV_A, NOTE_A4, SND_FULL);
	while (ct > timrd())
		;
	sndfrq(SV_A, 0, SND_OFF);
}

VOID dtone()
{
	LONG t;
	WORD f;

	abtwait();
	f = NOTE_A4;
	t = timrd();
	while (!kbchk()) {
		sndfrq(SV_A, f, SND_FULL);
		f -= DT_STEP;
		if (f <= NOTE_A6)
			f = NOTE_A4;
		while (timrd() == t)
			;
		t += 1;
	}
	snd_mute_all();
	abtwait();
}
