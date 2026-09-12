/*
 * SYNKIND.C - which kind of syntax menu the AI editor is building, at
 * 0x1d6e4, 84 bytes.
 *
 * The tank-program editor builds its button panel out of NEW_SYN.DAT.  The
 * walker at 0x1d7f2 reads one record, keeps its first byte in syntype
 * (0x3927e) and its second in the word at 0x39280, and points synptr
 * (0x392a2) at the record's token stream -- record + 1 for a type-60 record,
 * record + 2 for anything the switch at 0x1d90a does not name.  A type-70
 * record instead indexes the offset table at 0x39146 + 218, and that is the
 * "Branch To" menu: the caller at 0xec58 answers 2 here and draws the string
 * at 0x322c6.
 *
 * So this is the question "what am I editing?", asked six times and never
 * with an argument: 0xebfa (== 0), 0xec58, 0xf7fe, 0xf996 and 0xf9aa (== 2)
 * and 0xf704 (== 3).  1 and 3 both mean a type-60 record and are told apart
 * by the third token, 169 -- a value from the same alphabet as the 254 that
 * ends a token list and the 171 that marks an optional word, both of which
 * the title builder at 0x1d3fc walks.
 *
 * The else is not decoration: without it the second return's bra past the
 * first is gone and the function is 82 bytes.  The nop at 0x1d732 is the
 * conditional expression's own join branch, which as68 -k keeps as a short
 * branch to the next instruction for pass 2 to turn into a nop.
 *
 * PINNING IS NOT REQUIRED.  8 of the object's 42 words are masked by the
 * relocation stream; scanning the whole text for the remaining skeleton
 * finds one address, 0x1d6e4.  Stronger: resolving both externals out of the
 * object's own symbol table (_syntype 0x3927e, _synptr 0x392a2) and patching
 * them in makes all 84 bytes equal to the image with nothing masked at all.
 *
 * FLAGS.  The region's base set plus -Y; dropping -Y leaves 28 mismatched
 * words, and every other c168 flag of the set is inert here.  c068 takes -s
 * (without it the frame is link a6,#-4, not #0).  as68 needs -k (the join branch
 * above; without it, 82 bytes) and -q; -j, -r, -m and -g are inert, as are
 * optimize's -x and -a.  optimize keeps -r: the fall-through arm is
 * move.w #0,d0, not clr.w.
 *   -Y  move.b 2(a0) straight into and.w #255 with no ext.w between.  With
 *       -K off the mask's compare is cmp.w #169, which is what 0x1d700 has.
 */
#include "portab.h"

EXTERN WORD syntype;			/* 0x3927e, the menu record's type byte */
EXTERN BYTE *synptr;			/* 0x392a2, its token stream */

WORD synkind()
{
	if (syntype == 60 && (synptr[2] & 255) == 169)
		return (3);
	else
		return (syntype == 60 ? 1 : syntype == 70 ? 2 : 0);
}
