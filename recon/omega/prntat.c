/*
 * PRNTAT.C - print at a position, report an error, reset the sound system,
 * at 0x15ba8..0x15d1a.
 *
 * Three link a6 frames and no tail gap, 370 bytes, and 14 bytes of .data at
 * 0x32af8 -- "%r" and "Error: %r" -- ending exactly where committed tlib.c's
 * data begins at 0x32b06.
 *
 *   0x15ba8  prntat   60  printf at a logical position, in a colour
 *   0x15be4  Error   238  the error strip: print, beep, wait, maybe quit
 *   0x15cd2  sndinit  72  silence the sound system and clear its slots
 *
 * prntat and Error are two of the most-referenced routines in the program,
 * 68 and 56 references.  Both are varargs passed through one level: they
 * hand their format and a pointer to their arguments to the formatter as
 * "%r", which committed doprint.c implements as "take a format and an
 * argument pointer and run doprnt on them".
 *
 * ERROR CAN QUIT THE GAME.  It paints the error on a strip, rings the bell
 * and waits for a key; if that key is 'q' it shuts every subsystem down
 * and calls Pterm(1).  Any other key clears the strip and carries on.
 *
 * NAMES.  prntat and Error are the committed callers'.  sndinit is committed
 * kclick.c's "sound-system reset at 0x15cd2".  txtcolr 0x15a40, txtpos
 * 0x15ab2 and txtprnt 0x15b70 are committed txtprnt.c's -- this file's agent
 * first called two of them txtcol and scrprf.  sndslot, idleptr, clickon and
 * planecnt are COINED from Ghidra leads and provisional.  0x15706 is committed
 * savechg.c's systerm; this agent first called it sysexit.
 *
 * BYTE-IDENTICAL: 370 bytes of text, 0 masked and 0 strong mismatches, and
 * 14 bytes of data identical to the image.
 *
 * FLAGS: the base plus c068 -c (Error's BYTE local), -W, -K (cmpi.w #113 for
 * the 'q') and -@idxstore (sndinit's clr.l through the slot index).  as68 -k
 * is load-bearing: Error's `while (!kbchk()) ;' keeps its nop.
 */
#include "portab.h"

typedef struct {
	LONG size;
	BYTE pad[10];
} SNDSLOT;

EXTERN VOID txtcolr();			/* 0x15a40 -- pick the text colour */
EXTERN VOID txtpos();			/* 0x15ab2 -- set the text cursor */
EXTERN VOID txtprnt();			/* 0x15b70 -- format to the screen */
EXTERN VOID systerm();			/* 0x15706 -- shut every subsystem down */
EXTERN WORD kbchk();			/* 0x15732 */
EXTERN VOID abtwait();			/* 0x1575a */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN BYTE scrback();			/* 0x29f0c */
EXTERN VOID snd_silence();		/* 0x2ae3e */
EXTERN WORD kbd_stat();			/* 0x2bc8c */
EXTERN WORD keyget();			/* 0x2bcb0 */
EXTERN VOID Bell();			/* 0x2c1b2 */
EXTERN VOID Pterm();			/* 0x2f72c */

EXTERN SNDSLOT sndslot[];		/* 0x38f20 */
EXTERN LONG idleptr;			/* 0x390a0 */
EXTERN BYTE clickon;			/* 0x39136 */
EXTERN WORD planecnt;			/* 0x3922a */

VOID prntat(y, x, colour, fmt, args)
WORD y;
WORD x;
WORD colour;
BYTE *fmt;
WORD args;
{
	txtcolr(colour);
	txtpos(y, x);
	txtprnt("%r", fmt, &args);
}

VOID Error(fmt, args)
BYTE *fmt;
WORD args;
{
	BYTE back;

	back = scrback();
	setshow((BYTE) -1);
	fillrec(3998, 2000, 4000, 4000, 1);
	txtcolr(-2);
	txtpos(3998, 2000);
	txtprnt("Error: %r", fmt, &args);
	Bell();
	abtwait();
	while (!kbchk())
		;
	if (kbd_stat()) {
		if (keyget() == 'q') {
			systerm();
			Pterm(1);
		}
	}
	abtwait();
	txtcolr(-1);
	fillrec(3998, 2000, 4000, 4000, 0);
	setshow(back);
}

VOID sndinit()
{
	register WORD i;

	snd_silence();
	for (i = 0; i < 5; i++)
		sndslot[i].size = 0;
	planecnt = -1;
	clickon = -1;
	idleptr = 0;
}
