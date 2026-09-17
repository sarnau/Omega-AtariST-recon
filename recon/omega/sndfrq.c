/*
 * SNDFRQ.C - programming one YM2149 voice, at 0x2aece.
 *
 * Ghidra calls it snd_set_freq_for_channel_with_volume; dlgtone.c already
 * calls it sndfrq, so that name is fixed.  The single callee is the mid-level
 * register write at 0x2ade4, snd_set_register there, named sndreg here.
 *
 * Channel 3 is the noise generator: mixer register 7 gets $f1 (noise on for
 * voice A), the period goes to register 6 and the level to register 8.  A
 * tone channel gets $f8 in the mixer and its own low/high period pair (0/1,
 * 2/3, 4/5) plus its own level register (8, 9, 10).  The register numbers
 * carry bit 7 for a write, so 7 is 135 and 8 is 136.  Volume arrives on a
 * 0..127 scale and is shifted down to the chip's four bits.
 *
 * BYTE-IDENTICAL: 202 bytes.  Flags: the baseline set without -q and with -P.
 * Every one of the three register numbers is a constant plus a value read
 * from the frame, and the constant is loaded into a register first -- so the
 * constant is the LEFT operand in the source and the operands are evaluated
 * left to right, which is -q off.  The last of the three adds the promoted
 * channel byte straight into that register and does it through d3, which is
 * -P; the other two shift the byte first and stay in d1.
 */
#include "portab.h"
#include "kclick.h"
#include "sndfrq.h"
#include "ym.h"

VOID sndfrq(chan, freq, vol)
BYTE chan;				/* 0..2 tone, 3 noise */
UWORD freq;				/* 12-bit period */
BYTE vol;				/* 0..127 */
{
	chan &= 3;
	vol = (vol >> 3) & 15;
	if (chan == 3) {
		snd_set_register(MIX_NOISE, YM_WR(YM_MIXER));
		snd_set_register(freq, YM_WR(YM_NOISE));
		snd_set_register(vol, YM_WR(YM_VOLUME));
	} else {
		snd_set_register(MIX_TONES, YM_WR(YM_MIXER));
		snd_set_register(freq, YM_WR(YM_TONE) + chan * 2);
		snd_set_register(freq >> 8, YM_WR(YM_TONE + 1) + chan * 2);
		snd_set_register(vol, YM_WR(YM_VOLUME) + chan);
	}
}
