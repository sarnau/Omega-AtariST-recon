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

/*
 * This file's own bss (c068 -G), in the image's order: 0x37012..0x3736c.
 * It is the whole sound, timer and mouse layer's: kclick.c is the first of
 * those modules in link order, so it hosts the run and the others keep
 * EXTERNs.  kclkflg is this module's own; ghz200 is timer.c's, and the gm*
 * cursor state, gmimage and gmouse belong to the mou*.c driver.
 */
WORD gmsavey;			/* 0x37012 */
BYTE gmrdown;			/* 0x37014 */
WORD gmhide;			/* 0x37016 */
BYTE gmclick;			/* 0x37018 */
BYTE gmrdbl;			/* 0x3701a */
BYTE gmbutn;			/* 0x3701c */
BYTE gmldown;			/* 0x3701e */
LONG mvfunc;			/* 0x37020 */
BYTE gmldbl;			/* 0x37024 */
BYTE kclkflg;			/* 0x37026 -- what set_keyclick was last asked for */
WORD gmousey;			/* 0x37028 */
WORD mvslot;			/* 0x3702a */
BYTE gmimage[256];		/* 0x3702c */
BYTE gmright;			/* 0x3712c */
WORD mvsaved;			/* 0x3712e */
WORD gmsvcnt;			/* 0x37130 */
WORD svbot;			/* 0x37132 */
BYTE gmouse[516];		/* 0x37134 */
BYTE gmleft;			/* 0x37338 */
WORD gmdrawn;			/* 0x3733a */
WORD svrgt;			/* 0x3733c */
WORD gmldx;			/* 0x3733e */
WORD gmldy;			/* 0x37340 */
WORD gmrdx;			/* 0x37342 */
WORD gmrdy;			/* 0x37344 */
WORD svlft;			/* 0x37346 */
WORD gmlrx;			/* 0x37348 */
WORD gmlry;			/* 0x3734a */
LONG *kbdvbas;			/* 0x3734c */
WORD gmrrx;			/* 0x37350 */
WORD gmrry;			/* 0x37352 */
WORD gmlpx;			/* 0x37354 */
WORD gmlpy;			/* 0x37356 */
WORD gmsavex;			/* 0x37358 */
WORD svtop;			/* 0x3735a */
LONG oldmvec;			/* 0x3735c */
WORD gmrpx;			/* 0x37360 */
LONG ghz200;			/* 0x37362 */
WORD gmrpy;			/* 0x37366 */
UWORD gmsvofs;			/* 0x37368 */
WORD gmousex;			/* 0x3736a */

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
