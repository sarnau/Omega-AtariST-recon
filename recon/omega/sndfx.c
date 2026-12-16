/*
 * SNDFX.C - play one of the battle sound effects, at 0x20080.
 *
 * 490 bytes, the whole span between the rts at 0x2007e and the frame at
 * 0x2026a.  One link a6 frame, no tail gap, six callers -- 0x1bb26 and the
 * five in this region at 0x20cca, 0x20d96, 0x20e68, 0x20f74 and 0x21068.
 * The name is settled: committed tnkfire.c, tnkrot.c and tnkturn.c all
 * declare sndfx at this address.
 *
 * The whole function is a gate and a switch.  The gate asks the menu whether
 * sound is on -- mnuqry(2, item, 18) on menu 2 -- and returns 0 when it is
 * not, which is the false that tnkfire.c tests in `if (!sndfx(4))
 * delay(32L);': no sound played, so a delay stands in for its duration.
 * Which item carries the flag depends on simmode (0x3927a, drwdisp.c's
 * name): item 7 while a simulation is running and item 3 otherwise, because
 * the two modes put up different menus.  The compare is cmpi.w #1 straight
 * on the global, so it is written `simmode == 1' and not a load-and-test.
 *
 * The nine arms each call play_sound_effect (0x2f15e, sndplay.c) with one or
 * two of its four-word entries -- group, start offset, duration, channel
 * count -- and the -1 terminator.  Effects 1 and 2 are the same sample from
 * group 12 with one channel and with two; effect 0, the turret notch
 * tnkrot plays -- tnkturn plays effect 1, a different arm with a different
 * duration -- is group 12 cut to five units; effect 5 is the only
 * two-entry one, group 12 followed by group 11 from offset 75 for 50.  The
 * default is Error("no sound effect %d", n) -- the literal is at 0x338cc,
 * not 0x338ce, and the pea in the image settles that.
 *
 * Four things in it are decided by flags rather than by the source:
 *
 *   - The bodies come out in source order (1, 2, 4, 5, 8, 6, 7, 0, 3,
 *     default) and the compare chain after them ascends 0..8, which is the
 *     ordinary chain.  It reaches the default with `jmp' and not `bra', so
 *     the switch has a written default: and the module takes c068 -j.
 *   - The chain opens `cmp #0,d0' where stock c068 special-cases the zero
 *     case into `tst d0': c068 -Z.
 *   - The item number is worked out in d0 and pushed once, where the kit
 *     pushes from inside each arm of the ?:.  That is c168 -Q, the flag
 *     committed tnkturn.o already carries.
 *   - The tail is `move.b #-1,d0', a byte.  portab.h's TRUE is 1, so the
 *     returned constant is byte-typed at the source: `return((BYTE) -1)',
 *     the same (BYTE) -1 explode.c and tnkrot.c write for their erase flag.
 *     The early `return(0)' is a word, move.w #0,d0, which is what an
 *     untyped 0 gives -- the two really do disagree in the image.
 *
 * The frame is link a6,#-4 and nothing in the 490 bytes ever touches
 * -4(a6) or -2(a6).  c068 sizes the frame from the declared locals alone
 * (decl.c's localsize, passed to outbexit), and -s is certainly on -- every
 * argument is pushed with move -(sp) and the cleanups are addq #6 / lea,
 * never the (sp) slot form -- so the original source declares four bytes of
 * locals it never uses.  Their type and name are not recoverable: one LONG,
 * one pointer, two WORDs or two BYTEs all give link a6,#-4 and identical
 * bytes.  `LONG t' is the placeholder.
 *
 * BYTE-IDENTICAL in 488 of 490 bytes, and identical in all 490 after the
 * four externals and the string are resolved from the object's own symbol
 * table and relocation stream and patched in -- not merely consistent with
 * the mask.  The masked skeleton occurs exactly once in the 0x30b90 text,
 * at 0x20080.
 *
 * The one residual is a forward branch width, the round's known unresolved
 * class: case 3's `break' at 0x201fe is 6000 0062 in the original, a word
 * branch at displacement 98, and as68 shortens it to 6060.  Every other
 * branch in the function agrees, including two short forward branches to the
 * same label at 0x20214 and 0x20216 (displacements 76 and 74) and two short
 * backward ones at 0x2021c and 0x20232 (-98 and -84).  No as68 flag reaches
 * it: -g only widens the acceptance to 129, -n makes all six of the
 * function's short branches word and costs 12 bytes, and dropping -r, -m or
 * -g changes nothing.  Measured any way the assembler could measure it --
 * reduced loctr against unreduced label (110), both unreduced (104), both
 * reduced (98) -- the displacement is inside the byte range, so the widening
 * is not a measurement the current as68 can reproduce.
 *
 * THE BATTLEFIELD FILE'S TABLES.  The image's data runs straight from
 * prnsim's last literal (0x337ea) through eleven initialised tables to this
 * module's "no sound effect %d" at 0x338cc, and only then come the literals
 * of tnkfire (0x338e0), drwdisp (0x338fe), drwtank and mapdraw.  Alcyon
 * emits a file's initialised data first and its string pool last, so the
 * tables are the head of one large battlefield source file whose first
 * literal is this function's (tnkfire.c makes the same argument).  Split
 * one function per module, the tables have to come out of an object linked
 * no later than this one, so they are defined here, in the image's order,
 * and their users -- fldok, mapcell, mapdraw, drwshot, tnkfire, drwdisp and
 * fldstep, all later in this file's text -- declare them EXTERN.  rdstat.c
 * and sndfree.c lie between prnsim and here as well and would give the same
 * bytes; nothing in the image separates the three, and this is the module
 * the pool boundary names.  tnkfire's and fldstep's tables were static in
 * their own modules and are global now for that reason; their names are
 * kept.  simtxt points at four strings that sit in drwdisp's part of the
 * pool, after tnkfire's literal, so they cannot be literals here: drwdisp.c
 * defines them as named arrays and simtxt names those.
 *
 *   nostart 0x337ea  12  fldok.c      terrcol 0x337f6  96  mapcell/mapdraw
 *   shotpic 0x33856   6  drwshot.c    shtdcol 0x3385c  16  tnkfire.c
 *   shtdrow 0x3386c  16  tnkfire.c    simtxt  0x3387c  16  drwdisp.c
 *   noenter 0x3388c  20  fldok.c      stplo   0x338a0   6  fldstep.c
 *   stphi   0x338a6   6  fldstep.c    stpdcol 0x338ac  16  fldstep.c
 *   stpdrow 0x338bc  16  fldstep.c
 *
 * terrcol is 96 bytes: shotpic follows it directly.  noenter is a char
 * list because the twenty bytes carry no NUL and a string initialiser of
 * exactly that length draws c068's truncation warning.
 *
 * Flags: the battlefield-engine baseline plus c168 -Q and c068 -j -Z.
 */
#include "portab.h"
#include "commons.h"
#include "drwdisp.h"
#include "menu.h"
#include "mnuqry.h"
#include "prntat.h"
#include "runsim.h"
#include "sndfx.h"
#include "sndload.h"
#include "sndplay.h"

/*
 * The battlefield engine's tables, 0x337ea..0x338cc, in the image's order.
 * See THE BATTLEFIELD FILE'S TABLES above.
 */
BYTE nostart[12] = ",-./01234FG";	/* 0x337ea -- fldok.c */

BYTE terrcol[96] = {			/* 0x337f6 -- mapcell.c, mapdraw.c */
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 6, 6, 6,
	6, 6, 6, 6, 6, 12, 5, 0, 0, 0, 0, 0, 0, 1, 1, 1,
	1, 1, 1, 1, 1, 12, 6, 6, 1, 1, 1, 1, 5, 12, 12, 2,
	5, 2, 0, 0, 0, 1, 1, 1, 1, 12, 0, 0, 1, 5, 1, 0
};

WORD shotpic[3] = { 0, 1, 3 };		/* 0x33856 -- drwshot.c */

WORD shtdcol[8] = { 0, 4, 4, 4, 0, -4, -4, -4 };	/* 0x3385c -- tnkfire.c */
WORD shtdrow[8] = { -4, -4, 0, 4, 4, 4, 0, -4 };	/* 0x3386c -- tnkfire.c */

BYTE *simtxt[4] = {			/* 0x3387c -- drwdisp.c */
	simsim, simin, simprog, simeval
};

BYTE noenter[20] = {			/* 0x3388c -- fldok.c */
	'=', '>', '?', '@', 'A', 'B', 'C', 'D', 'H', 'I',
	'J', 'K', 'R', 'S', 'U', 'V', 'W', 'X', '\\', '^'
};

WORD stplo[3] = { -127, 0, 1 };		/* 0x338a0 -- fldstep.c */
WORD stphi[3] = { 128, MAPLAST, MAPLAST };	/* 0x338a6 -- fldstep.c */
WORD stpdcol[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };	/* 0x338ac -- fldstep.c */
WORD stpdrow[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };	/* 0x338bc -- fldstep.c */

BYTE sndfx(n)
WORD n;
{
	LONG t;

	if (!mnuqry(RS_MENU, simmode == SM_SIM ? SN_SOUND : EV_SOUND,
	    MA_CHECK))
		return(0);
	switch (n) {
	case SFX_TURN:
		play_sound_effect(1, SG_ENGINE, 0, 0, 1, SND_END);
		break;
	case SFX_MOVE:
		play_sound_effect(1, SG_ENGINE, 0, 0, 2, SND_END);
		break;
	case SFX_BLAST:
		play_sound_effect(1, SG_EXPLODE, 0, 100, 1, SND_END);
		break;
	case SFX_SHOT + SH_SHELL:
		play_sound_effect(1, SG_ENGINE, 0, 0, 1,
		    SG_EXPLODE, 75, 50, 1, SND_END);
		break;
	case SFX_BEAM:
		play_sound_effect(1, SG_TERMINAL, 0, 0, 3, SND_END);
		break;
	case SFX_SHOT + SH_GAUSS:
		play_sound_effect(1, SG_LASER1, 0, 0, 1, SND_END);
		break;
	case SFX_SHOT + SH_PLASMA:
		play_sound_effect(1, SG_LASER2, 0, 0, 1, SND_END);
		break;
	case SFX_TURRET:
		play_sound_effect(1, SG_ENGINE, 0, 5, 1, SND_END);
		break;
	case SFX_CRASH:
		play_sound_effect(1, SG_COLLIDE, 0, 0, 1, SND_END);
		break;
	default:
		Error("no sound effect %d", n);
		break;
	}
	return((BYTE) -1);
}
