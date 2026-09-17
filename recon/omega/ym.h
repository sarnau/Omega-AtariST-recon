/*
 * YM.H - the YM2149 sound chip's registers, as Giaccess() and
 * snd_set_register() take them: the register number with YM_WRITE set.
 */
#ifndef YM_H
#define YM_H

#define YM_WRITE	0x80
#define YM_WR(r)	(YM_WRITE | (r))

#define YM_TONE		0	/* voice A's period, low byte first; +2 a voice */
#define YM_NOISE	6	/* the noise period */
#define YM_MIXER	7	/* the mixer: a clear bit enables */
#define YM_VOLUME	8	/* voice A's level; +1 a voice */

#define MIX_TONES	0xf8	/* three tones, no noise */
#define MIX_NOISE	0xf1	/* noise on A, tones on B and C */
#define MIX_OFF		0xff	/* everything off */

#endif
