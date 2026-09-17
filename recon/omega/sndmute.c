/*
 * SNDMUTE.C - silencing the YM2149, at 0x2ae8c.
 *
 * The teardown half of the sound layer: it writes zero to the three volume
 * registers -- 8, 9 and 10, with bit 7 set for a write, so 136, 137 and 138 --
 * and then turns the keyboard click back on, undoing the snd_keyclick_off()
 * just above it at 0x2ae7a.  sndplay.c calls it on both sides of a sound
 * effect, and the two wrappers at 0x2ae3e and 0x2ae5c call it before setting
 * the mixer.
 *
 * BYTE-IDENTICAL: 66 bytes.  The one thing that decides it is the argument of
 * the last call: TRUE here is (BYTE) -1, and this module widens it, so the
 * push is a move.b #-1 and an ext.w rather than the bare byte immediate -b
 * leaves behind.  That is c168 -W.
 */
#include "portab.h"
#include "kclick.h"
#include "sndmute.h"
#include "ym.h"

VOID snd_mute_all()
{
	snd_set_register(0, YM_WR(YM_VOLUME));
	snd_set_register(0, YM_WR(YM_VOLUME + 1));
	snd_set_register(0, YM_WR(YM_VOLUME + 2));
	set_keyclick((BYTE) -1);
}
