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
 * group 12 with one channel and with two; effect 0, the turn notch tnkrot
 * and tnkturn play, is group 12 cut to five units; effect 5 is the only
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
 * Flags: the battlefield-engine baseline plus c168 -Q and c068 -j -Z.
 */
#include "portab.h"

EXTERN WORD mnuqry();			/* 0x227ae -- read one menu item's property */
EXTERN VOID play_sound_effect();	/* 0x2f15e -- sndplay.c */
EXTERN VOID Error();			/* 0x15be4 */

EXTERN WORD simmode;			/* 0x3927a */

BYTE sndfx(n)
WORD n;
{
	LONG t;

	if (!mnuqry(2, simmode == 1 ? 7 : 3, 18))
		return(0);
	switch (n) {
	case 1:
		play_sound_effect(1, 12, 0, 0, 1, -1);
		break;
	case 2:
		play_sound_effect(1, 12, 0, 0, 2, -1);
		break;
	case 4:
		play_sound_effect(1, 11, 0, 100, 1, -1);
		break;
	case 5:
		play_sound_effect(1, 12, 0, 0, 1, 11, 75, 50, 1, -1);
		break;
	case 8:
		play_sound_effect(1, 9, 0, 0, 3, -1);
		break;
	case 6:
		play_sound_effect(1, 13, 0, 0, 1, -1);
		break;
	case 7:
		play_sound_effect(1, 14, 0, 0, 1, -1);
		break;
	case 0:
		play_sound_effect(1, 12, 0, 5, 1, -1);
		break;
	case 3:
		play_sound_effect(1, 10, 0, 0, 1, -1);
		break;
	default:
		Error("no sound effect %d", n);
		break;
	}
	return((BYTE) -1);
}
