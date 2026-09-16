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

/*
 * This file's own .data, in the image's order: 0x3532a..0x35750.  Like the
 * bss above it belongs to the whole layer and kclick.c, the first of its
 * users in link order, hosts it: the data runs mshand, notefrq, msarrow,
 * gmouok, vblidle, gCopyProtCheckDone, which no one later module could
 * define in that order -- mouse.c uses both cursors with sndnote.c's table
 * between them, and cprot.c, whose flag sits last, links after keyget.c,
 * whose data follows.  The first user of vblidle is this file.
 *
 * mshand and msarrow are 516-byte cursor definitions in moudef()'s layout:
 * a hotspot word, a format word, sixteen rows of mask padded to 128 words and
 * sixteen rows of image padded likewise.  The zero words are written out,
 * since the image half follows the mask padding.
 */
WORD mshand[258] = {		/* 0x3532a -- the second built-in cursor */
	0x0000, 0x1002, 0xc000, 0xf000, 0xfc00, 0xff00, 0xffc0, 0xfff0,
	0xfffc, 0xffc0, 0xf7c0, 0xc3f0, 0x01f0, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x3000, 0x3c00, 0x3f00, 0x3fc0,
	0x3f00, 0x2300, 0x0180, 0x00c0
};

WORD notefrq[12] = {		/* 0x3552e -- sndnote.c's tone divisors, one octave */
	0x01de, 0x01c3, 0x01aa, 0x0192, 0x017b, 0x0166, 0x0152, 0x013f,
	0x012d, 0x011c, 0x010c, 0x00fd
};

WORD msarrow[258] = {		/* 0x35546 -- the first built-in cursor */
	0x0000, 0x1002, 0xc000, 0xe000, 0xf000, 0xf800, 0xfc00, 0xfe00,
	0xff00, 0xff80, 0xffc0, 0xffc0, 0xfe00, 0xef00, 0xcf00, 0x0780,
	0x0780, 0x0300, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x4000, 0x6000, 0x7000, 0x7800, 0x7c00,
	0x7e00, 0x7f00, 0x7f80, 0x7c00, 0x6c00, 0x4600, 0x0600, 0x0300,
	0x0300
};

BYTE gmouok = 0;		/* 0x3574a -- mouinit.c/mouhide.c: the handler is installed */
BYTE vblidle = 0;		/* 0x3574c -- the VBL is inside the idle timer */
BYTE gCopyProtCheckDone = 0;	/* 0x3574e -- cprot.c's */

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
