/*
 * BUTLEVL.C - how deep the button panel is into the word it is building,
 * at 0x1ccda, 110 bytes.
 *
 * One link a6,#0 frame between the rts at 0x1ccd8 and the next link at
 * 0x1cd48, and no tail gap: 0x1ccda..0x1cd48 is one function.  Its two
 * references, 0x1cd54 and 0x1cf14, are both in the neighbouring block that
 * ends at 0x1cfbe, which is another agent's target this round.
 *
 * butword (0x36f22) is the tank-program instruction the AI editor's button
 * panel is assembling, and buttop.c has already read its layout out of the
 * four OR-in sites: a button value is shifted by 12 (0x1cf1e), 9 (0x1cf38),
 * 5 (0x1cf52) or 2 (0x1cf6a) bits before it is OR'd in, so the instruction
 * occupies four fields -- bits 12..15, 9..11, 5..8 and 2..4 -- and the low
 * two bits are the field counter butfld (0x1cad4) hands back.
 *
 * This function answers the same question from the instruction itself
 * rather than from that counter: it returns the index of the first field
 * still empty, 0 through 3, or 4 when all four are filled.  It walks the
 * fields backwards, so the first mask that hits is the last field written
 * and the answer is one past it.  Both callers use it exactly that way:
 *
 *   0x1cf0c  strips the counter (butword = (butword >> 2) << 2), asks for
 *            the level and switches 0/1/2/3 to the four OR-in sites above,
 *            with the default -- level 4, nothing left to fill -- going to
 *            butnew (0x1caa2) to start a fresh word.
 *   0x1cd4c  the undo: switches 2/3/4 to strip the last field written
 *            (>> n << n for n = 12, 9 and 5), and levels 0 and 1 reach the
 *            default and clear the whole word through butnew as well.
 *
 * Ghidra reached the same reading independently -- it calls this one
 * "ButtonBuilder_get_menu_nesting_level" -- and butsub.c and buttop.c
 * already use "level" for this panel ("is the panel still at the top
 * level"), which is where the coined name comes from.
 *
 * COINED HERE: butlevl, and only that.  butword, butfld and butnew are
 * buttop.c's and butnext.c's; the But/but prefix is the binary's own (see
 * butsub.c).
 *
 * The dead parameter is buttop.c's butfld situation exactly: both call
 * sites push butword and the body ignores it and reads the global, so the
 * parameter costs no code and is not decidable from the bytes.  It is
 * written here because the two call sites are the only evidence there is,
 * and it is spelled the way butfld spells it.
 *
 * WHAT DECIDES THE BYTES.  Every one of the four field tests is written
 * `(butword & MASK) != 0' and not `butword & MASK', and the last one is
 * `butword == 0' and not `!butword' -- three distinct shapes come out of
 * that:
 *
 *   and.w #MASK,d0 / tst.w d0 / beq   the relational reloads the value the
 *        and just produced and tests it.  A bare `if (butword & MASK)'
 *        never builds a relational at all and branches on the and's own
 *        flags, which is 150 of the image's 156 and.w-immediate-then-branch
 *        sites and eight bytes shorter here.  This is -@relzbop; see below.
 *   tst.w _butword / bne             the `== 0' at the end tests the global
 *        in place, the same thing butsub.c's `butword == 0' does and the
 *        reason buttop.c's `butword ?' loads instead.  Its left operand is
 *        a leaf, so -@relzbop does not reach it -- that gate is what keeps
 *        this one tst.w in memory while the other four go through d0.
 *   move.w #0,d0 / nop               `return (0);' puts the constant in a
 *        data register with move.w (OPTFLAGS -r), and the branch to the
 *        epilogue that follows it has a displacement of zero, which as68 -k
 *        keeps as a short branch for pass 2 to turn into the nop.
 *
 * The if/else chain is what doubles the branches: each arm emits the
 * return's bra to the epilogue and then the bra that skips the else, and
 * because the chain is the last statement in the function both land on the
 * epilogue.  Sequential `if (...) return (n);' statements would emit one
 * bra apiece and come out 8 bytes short.
 *
 * Flags: the group baseline plus -@relzbop, which is new this round.  Every
 * other flag in the set, added or dropped one at a time, leaves the module
 * at 102/36 without it and 110/0 with it -- see the report.
 */
#include "portab.h"
#include "butinit.h"
#include "butlevl.h"
#include "buttons.h"

WORD butlevl(word)
UWORD word;
{
	if ((butword & BW_LEVEL4) != 0)
		return (4);
	else if ((butword & BW_LEVEL3) != 0)
		return (3);
	else if ((butword & BW_LEVEL2) != 0)
		return (2);
	else if ((butword & BW_LEVEL1) != 0)
		return (1);
	else if (butword == 0)
		return (0);
}
