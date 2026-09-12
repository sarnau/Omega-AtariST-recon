/*
 * BUTNEXT.C - the tank editor's syntax walker, at 0x1d7f2, 316 bytes.
 *
 * One link a6,#-6 frame between the rts at 0x1d7f0 and curpane's link at
 * 0x1d92e, and no tail gap: 0x1d7f2..0x1d92e is one function.
 *
 * This is the step that moves the AI editor from one syntax menu to the
 * next.  butpick() (0x1cae6) hands back the two-byte record the player's
 * last button press selected; its first byte goes in syntype (0x3927e) and
 * its second in synarg (0x39280), and what happens then is the switch:
 *
 *   252  the record completes a command.  ButEnter() (0x1d58e) renders rule
 *        synarg out of NEW_SYN.DAT and puts it into the program, butclr()
 *        (0x1caa2) starts a fresh instruction word, and the walk goes round
 *        again with fresh forced true -- so one call can consume a whole
 *        run of records.  This is the only arm that loops.
 *    60  an operand record: the token run starts at record + 1.
 *    70  a whole-command record: the run is rule synarg of the offset table,
 *        syn->ofs[synarg] through syn->ofs[synarg + 1], which is the
 *        one arm that sets synend and the one arm that does not touch
 *        synptr or ask for the button widths.
 *  else  the token run starts at record + 2.
 *
 * Either way the run is handed to ButTitle() (0x1d3fc), which rebuilds the
 * title line, and on the two synptr arms to ButMaxLen() (0x1d756), which
 * measures the widest word button that run offers.
 *
 * NEW_SYN.DAT is 1024 bytes: 109 words of offsets and then the token text at
 * 218, so rule i runs from ofs[i] to ofs[i + 1].  That is why the type-70 arm
 * reads the table twice, two bytes apart -- the second read is the end, and
 * nothing else in the image sets synend but this arm and butpick.
 *
 * The parameter says whether to fetch a new record.  Seven of the eight call
 * sites pass (BYTE) -1; 0x0f95e passes 0, right after its own test of
 * syntype, and so re-renders the record already in hand.
 *
 * COINED HERE, three, none of which reaches the bytes -- all three are
 * relocated operands: butnext (this function), butpick (0x1cae6) and butclr
 * (0x1caa2), plus synarg for the word at 0x39280.  Ghidra calls them
 * ButtonBuilder_get_next_menu, ButtonBuilder_select_menu,
 * ButtonBuilder_reset_menu_level and gButtonBuilder_itemParam.  The But
 * prefix is the binary's own, out of "ButCatWord: Too Long" at 0x33042.
 * syntype, synptr, synend and nsyndat are committed names; ButTitle,
 * ButMaxLen and ButEnter are the names buttitle.c, butmaxl.c and
 * butenter.c give their own functions.
 *
 * The struct is this file's: the image only ever reads the table through
 * this pointer, and simstrt.c, which fills it, has it as a plain BYTE *.
 *
 * BYTE-IDENTICAL: 316 bytes, and identical in every byte after all 25
 * relocations are resolved from the object's own symbol table and relocation
 * stream and the real addresses patched in -- not merely consistent with the
 * mask.  Scanning the whole text for the masked skeleton finds one address,
 * 0x1d7f2, so no pinning is needed.
 *
 * FLAGS.  The region's base set less -E, plus -c, -j, -Y and two more.
 *   -c        (c068) again is a char at the odd frame offset -5, packed
 *             against vp.  Without it again is at -6 in the same #-6 frame:
 *             316/3.
 *   -j        (c068) the switch names a default, so the compare chain ends
 *             in `jmp L12' and not a bra.  314/30 without it -- and without
 *             the jmp, as68 -x has no label to pin either.
 *   no -E     the `while (again == -1)' is cmpi.b #-1,-5(a6) in place.  With
 *             -E it loads the byte and the constant into two registers: 320
 *             bytes, 9 mismatches.  -E is the pointer-dereference form only,
 *             and this function has no dereference it reaches.
 *   -Y        the two `vp[n] & 255' load the byte straight into the mask.
 *             322/96 without it.
 *   -@memarra `syn->txt' takes its member offset in a lea off the
 *             pointer's own address register.  316/6 without it.
 *   -@ptrbase the table's own base is one movea.l into a0, not a data
 *             register and a move across -- another agent's flag this round,
 *             and it lands on exactly this shape.  316/53 without it.
 *   -@scridx  NEW.  The promoted word of `txt + *(ofs + i)' goes to the
 *             scratch d3 even though the operand is an indexed element.
 *             316/55 without it.
 * as68 needs -x, also NEW: the case-70 break is a forward bra at
 * displacement 62 that the original leaves word-sized, and it is the one
 * branch in the function that spans L12, the label the switch's own `jmp'
 * names absolutely.  314/30 without it.  as68 -q is load-bearing too (the
 * two `move.l #n,d0' are not moveq); -k, -j, -r, -m and -g are inert here,
 * as are optimize's -x and -a, and optimize keeps -r.
 */
#include "portab.h"

EXTERN BYTE *butpick();			/* 0x1cae6 -- the selected record */
EXTERN VOID butclr();			/* 0x1caa2 -- start a fresh instruction */
EXTERN VOID ButEnter();			/* 0x1d58e -- put the command in the program */
EXTERN VOID ButTitle();			/* 0x1d3fc -- rebuild the title line */
EXTERN VOID ButMaxLen();		/* 0x1d756 -- measure the word buttons */

struct syndat {
	WORD	ofs[109];		/* where each rule starts */
	BYTE	txt[1];			/* 218, the token text itself */
};

EXTERN BYTE *nsyndat;			/* 0x39146, the NEW_SYN.DAT image */

#define syn	((struct syndat *) nsyndat)
EXTERN BYTE *synend;			/* 0x36f24, one past the token run */
EXTERN BYTE *synptr;			/* 0x392a2, the token run */
EXTERN WORD syntype;			/* 0x3927e, the record's type byte */
EXTERN WORD synarg;			/* 0x39280, and its argument byte */

VOID butnext(fresh)
BYTE fresh;
{
	BYTE	*vp;
	BYTE	again;

	do {
		again = 0;
		if (fresh) {
			vp = butpick();
			syntype = vp[0] & 255;
			synarg = vp[1] & 255;
		}
		if (syntype == 252) {
			ButEnter(synarg);
			butclr();
			fresh = (BYTE) -1;
			again = (BYTE) -1;
		} else switch (syntype) {
		case 60:
			synptr = 1L + vp;
			ButTitle(synptr);
			ButMaxLen();
			break;
		case 70:
			synend = syn->txt + *(syn->ofs + synarg + 1);
			ButTitle(syn->txt + *(syn->ofs + synarg));
			break;
		default:
			synptr = 2L + vp;
			ButTitle(synptr);
			ButMaxLen();
		}
	} while (again == -1);
}
