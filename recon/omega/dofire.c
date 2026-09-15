/*
 * DOFIRE.C - put a round on a square, at 0x19484..0x19682.
 *
 * One link a6 frame, 510 bytes, between the rts at 0x19482 that closes
 * doscan and the link at 0x19682 that opens committed fireops.c.  Its
 * seven references in the whole text are the seven FIRE statements, all
 * in fireops.c, and they fix `dofire(row, column)': the body saves
 * register 23 beside 8(a6) and register 22 beside 10(a6), and indexes
 * fldmap as row * 64 + column out of that pair.
 *
 * WHAT IT DOES.  It burns fuel twice, then refuses if the weapon is
 * wrecked (register 28 >= 100), not fitted (tr_part[3] == 0), the tank is
 * dry (register 18) or the shield is up (register 60).  Otherwise it
 * clears stalltm -- a shot counts as something happening, so it resets
 * the draw counter -- and charges tr_wait by weapon class: weapons 1, 2,
 * 3 and 8 cost 50 cycles and fire shot kind 0, weapons 4 and 5 cost 30
 * and fire kind 3, weapons 6 and 7 cost 40 and fire kind (weapon - 5).
 * Then it clamps the target to the board with fldclip -- on its OWN two
 * parameters, which is why both are pea'd -- and walks toward it with
 * stpline from the tank's own square, stopping at a tank or at terrain of
 * class 3 or more.  It draws the shot with tnkfire and resolves the hit
 * on whatever it stopped at.
 *
 * THE WALK IS FOUR SQUARES, WHATEVER THE TARGET.  The loop runs at most
 * four steps and then fires at wherever it has got to, so a FIRE at a
 * square ten away lands four squares along the line.  That is the weapon
 * range every WITHIN/BEYOND WEAPON RANGE opcode tests against 4, enforced
 * here by the walk rather than by a refusal.
 *
 * NAMES.  dofire is fireops.c's.  fldclip and stpline are committed
 * cansee.c's, usefuel is spelled as seven committed callers declare it,
 * tnkfire is tnkfire.c's.  0x392aa carries two committed names; this use
 * clears one WORD, so it is stalltm, the first field of the simstat record.
 * hittnk 0x187ac and hitfld 0x188b0 are PROVISIONAL -- the tank arm calls
 * tnkhere and tnkhurt, the terrain arm fldset -- and their own file is not
 * reconstructed yet; whoever owns that range decides the spellings.
 *
 * SOURCE FORMS PINNED BY A BYTE.  `(BYTE)(t = terrtyp[t]) >= 3' needs the
 * cast -- without it the module is 508 bytes, the second ext.w gone -- and
 * the loop's break is braced, which is what gives blt over bra.
 *
 * BYTE-IDENTICAL: 510 bytes, 0 masked and 0 strong mismatches, every
 * external resolved from the object's own symbol table and agreeing with
 * its EXTERN comment.  The masked skeleton occurs once in the text.
 *
 * WHY THIS IS ITS OWN FILE.  It concatenates byte-identically with
 * fireops.c, under that file's flags less -P (inert for fireops, costly
 * here) -- but that is weak evidence, and fireops.c's order argument
 * points at its opening at 0x19682.  dofire is shared by seven statements
 * rather than private to one, so it stays separate until something
 * stronger says otherwise.
 *
 * FLAGS: the base plus -@leaidx, -@idx2d, -K and the new -@relext, with
 * as68 -c.  -c keeps the switch dispatch's bra.w long; -m is load-bearing
 * too, for a beq.w at 0x19576 whose displacement is exactly -128.
 * NEW FLAG -@relext: a computed char re-promoted as a relational's left
 * operand renders through ctbop02 as ext.w then cmp; -K covers only the
 * int-typed row, and the original has cmpi at 0x19624.  ctbop02k is the
 * cmpi twin.  Measured: forced onto every module, 0 of 298 objects change.
 */
#include "portab.h"
EXTERN VOID usefuel();			/* 0x185b4 -- burn one unit of fuel */
EXTERN VOID fldclip();			/* 0x18986 -- clamp a square to the board */
EXTERN VOID stpline();			/* 0x18a36 -- one square along a line */
EXTERN VOID tnkfire();			/* 0x20b44 -- draw the shot */
EXTERN VOID hittnk();			/* 0x187ac -- PROVISIONAL: a round lands on a tank square */
EXTERN VOID hitfld();			/* 0x188b0 -- PROVISIONAL: a round lands on terrain */
EXTERN BYTE terrtyp[];			/* 0x32f1e -- terrain code to class */
EXTERN WORD stalltm;			/* 0x392aa -- passes since anything happened */
EXTERN BYTE fldmap[][64];		/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */
EXTERN WORD simcur;			/* 0x36f02 -- the tank being run, by number */

struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 */
	BYTE	tr_spcl[9];		/* 14 */
	BYTE	tr_pad23[9];		/* 23 */
	LONG	tr_pc;			/* 32 */
	LONG	tr_seg[8];		/* 36 */
	BYTE	tr_wait;		/* 68 */
	BYTE	tr_depth;		/* 69 */
	BYTE	tr_reg[98];		/* 70 */
	BYTE	tr_mem[2];		/* 168 */
};

EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the tank being run */

VOID dofire(row, col)
WORD	row;
WORD	col;
{
	WORD	r;
	WORD	c;
	WORD	sr;
	WORD	sc;
	WORD	i;
	WORD	kind;
	WORD	t;

	usefuel();
	usefuel();
	if (curtnk->tr_reg[28] >= 100 || !curtnk->tr_part[3] ||
	    !curtnk->tr_reg[18] || curtnk->tr_reg[60]) {
		return;
	}
	stalltm = 0;
	switch (curtnk->tr_part[3]) {
	case 1:
	case 2:
	case 3:
	case 8:
		curtnk->tr_wait = 50;
		kind = 0;
		break;
	case 4:
	case 5:
		curtnk->tr_wait = 30;
		kind = 3;
		break;
	case 6:
	case 7:
		curtnk->tr_wait = 40;
		kind = curtnk->tr_part[3] - 5;
		break;
	}
	sr = r = curtnk->tr_reg[23];
	sc = c = curtnk->tr_reg[22];
	fldclip(&row, &col);
	for (i = 0; i < 4; i++) {
		stpline(sr, sc, &r, &c, row, col);
		t = fldmap[r][c];
		if (t & 128 || (BYTE)(t = terrtyp[t]) >= 3) {
			break;
		}
	}
	tnkfire(simcur, r, c, kind);
	if (t & 128)
		hittnk(r, c);
	else
		hitfld(r, c);
}
