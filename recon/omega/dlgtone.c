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

EXTERN WORD Fread();
EXTERN LONG timrd();
EXTERN VOID sndfrq();
EXTERN VOID abtwait();
EXTERN WORD kbchk();
EXTERN VOID snd_mute_all();

EXTERN BYTE gHardDriveMode;

BYTE func_return_n1()
{
	return ((BYTE) -1);
}

BOOLEAN fileio_read_disk_config(fhandle)
WORD fhandle;
{
	return (Fread(fhandle, &gHardDriveMode, 1) == 1);
}

VOID beep()
{
	LONG ct;

	ct = timrd() + 3;
	sndfrq(0, 284, 127);
	while (ct > timrd())
		;
	sndfrq(0, 0, 0);
}

VOID dtone()
{
	LONG t;
	WORD f;

	abtwait();
	f = 284;
	t = timrd();
	while (!kbchk()) {
		sndfrq(0, f, 127);
		f -= 5;
		if (f <= 71)
			f = 284;
		while (timrd() == t)
			;
		t += 1;
	}
	snd_mute_all();
	abtwait();
}
