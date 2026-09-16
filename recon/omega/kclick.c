/*
 * KCLICK.C - the supervisor gate under the sound layer, at 0x2ad84.
 *
 * Four functions, and the middle two are the ones the rest of the sound code
 * calls: sndoff.c and sndmute.c name them set_keyclick and snd_set_register.
 * Both do the same thing in the same shape -- touch protected memory if we
 * are already in supervisor mode, and pay for a Supexec if we are not.  The
 * test is timer.c's: the VBL handler sets vblidle while it runs, and any
 * other supervisor caller has its stack below the program, so comparing the
 * address of a frame byte against the module's own text address decides it.
 * timer.c takes the address of a local; here there is a BYTE parameter to
 * hand, and Alcyon puts it at the odd byte of the word slot, so &flag is
 * 9(a6) -- the same slot the store above it reads.
 *
 * setkclk is the Supexec callback for set_keyclick, so it can take no
 * argument: the flag goes through kclkflg first and the callback reads it
 * back.  conterm is $484, bit 0 the keyboard click, and $484 is a system
 * address -- a plain constant, so those two words are not relocations and
 * compare literally.
 *
 * snd_set_register is Giaccess, XBIOS 28, with the register number carrying
 * bit 7 for a write.  In supervisor mode it skips the XBIOS and goes to the
 * hand-written writer at 0x2ab5c -- named sndwreg in gfxasm.s, it pokes $ffff8800
 * and $ffff8802 behind an ori #$700,sr -- which wants the bare register
 * number, hence the & 15 on that path only.
 *
 * snd_silence is snd_all_off's sibling: the same mute, then $f8 to the mixer
 * instead of $ff, which leaves the three tone gates open with the volumes at
 * zero -- the state sndfrq.c writes before it plays a tone.  Its one caller
 * is the sound-system reset at 0x15cd2, and play_sound_effect in sndplay.c
 * ends with the same two lines written out.
 *
 * BYTE-IDENTICAL: 216 bytes on the baseline flags, nothing added.  Unlike
 * sndmute.c this module needs no -W: every byte pushed here is a variable,
 * which promotes through d0 anyway, and the one constant argument pair is
 * already int.
 */
#include "portab.h"

#define CONTERM	(*(BYTE *)0x484L)	/* $484 bit 0 is the keyboard click */

EXTERN VOID sndwreg();			/* the supervisor-mode YM write, 0x2ab5c */
EXTERN VOID snd_mute_all();			/* 0x2ae8c */
EXTERN LONG trap14();			/* 0x00064 -- crunts1.s: XBIOS, trap #14 */

EXTERN BYTE vblidle;			/* 0x3574c -- the VBL is inside the idle timer */

BYTE kclkflg;				/* what set_keyclick was last asked for */

VOID setkclk()
{
	if (kclkflg)
		CONTERM |= 1;
	else
		CONTERM &= ~1;
}

VOID set_keyclick(flag)
BYTE flag;
{
	kclkflg = flag;
	if (vblidle || (LONG) &flag < (LONG) set_keyclick)
		setkclk();
	else
		trap14(38, setkclk);
}

VOID snd_set_register(data, regno)
BYTE data;
BYTE regno;				/* bit 7 set means write */
{
	if (vblidle || (LONG) &data < (LONG) snd_set_register)
		sndwreg(regno & 15, data);
	else
		trap14(28, data, regno);
}

VOID snd_silence()
{
	snd_mute_all();
	snd_set_register(248, 135);
}
