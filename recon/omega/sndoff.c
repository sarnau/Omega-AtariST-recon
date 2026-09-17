/*
 * SNDOFF.C - the two sound shutdown wrappers, at 0x2ae5c.
 *
 * Both are one-line wrappers over the layer below.  snd_all_off mutes the
 * three YM2149 channel volumes (snd_mute_all, immediately above at 0x2ae8c,
 * which also turns the keyclick back on) and then writes $ff to register 7,
 * the mixer, disabling tone and noise on every channel.  snd_keyclick_off
 * is set_keyclick(FALSE) and nothing else; sndplay.c already names it, and
 * calls it between snd_mute_all and the same mixer write.
 *
 * Ghidra calls them snd_all_off and snd_keyclick_off, with
 * snd_mute_all_channels_keyclick_on, snd_set_register and set_keyclick
 * below; snd_mute_all and snd_keyclick_off are the names sndplay.c fixed.
 *
 * The FALSE pushes as clrw -(sp) because a constant zero to memory is clr,
 * and both cleanups are addql, so nothing here needs -k to be visible.
 *
 * BYTE-IDENTICAL: 48 bytes on the baseline flags, unchanged.
 */
#include "portab.h"
#include "kclick.h"
#include "sndmute.h"
#include "sndoff.h"
#include "ym.h"

VOID snd_all_off()
{
	snd_mute_all();
	snd_set_register(MIX_OFF, YM_WR(YM_MIXER));
}

VOID snd_keyclick_off()
{
	set_keyclick(FALSE);
}
