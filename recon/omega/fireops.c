/*
 * FIREOPS.C - the nineteen acting opcodes, at 0x19682..0x19ae2: the two
 * ALIGN forms, BEEP, BREAK, the two
 * Comm-Link data statements, the three DETECT forms, all seven FIRE forms,
 * GET DISTANCE and the two GET RANDOM forms.
 *
 * Nineteen link a6 frames and no tail gap, 1120 bytes, between the rts at
 * 0x19680 that closes dofire (0x19484) and the link at 0x19ae2 that opens
 * the DO/BRANCH TO file's private helper.  Four agents reconstructed the
 * pieces independently -- 0x1972c, 0x197fa, 0x19952 and 0x19a96 -- and
 * concatenated in address order they come out byte-identical at 0x1972c
 * under one flag set.
 *
 * WHERE IT ENDS, and this one is read off the statement order rather than
 * off a flag conflict.  Through this whole file the statements run
 * alphabetically by first word -- ALIGN, BEEP, BREAK, CLEAR, COPY, DETECT,
 * FIRE, GET DISTANCE, GET RANDOM, GET RANDOM TO -- and then it stops: DO
 * and BRANCH TO follow at 0x19b70 and 0x19b88, where the alphabet would
 * have put them before BREAK.  Their private helper, which has no statement
 * to sort by, sits between GET RANDOM TO and them and is reached only from
 * them.  That is the shape of a later-added file opening with its own
 * helper -- the same signature that identified committed ifkey.c, whose IF
 * LAST KEY pair sits between RAISE and REPAIR.  The whole run 0x1972c
 * through 0x1a1a6 does concatenate byte-identically under a union flag
 * set, so nothing here is proved; the order is the only evidence that
 * separates them, and it points at 0x19ae2.  The object
 * emits no .data and no .bss.
 *
 * Unlike the IF block above, these opcodes ACT: they step simpc through
 * opval(), spend fuel and cycles, and write their answers back into the
 * register file.  The statement order here is alphabetical by first word
 * -- CLEAR, COPY, DETECT, FIRE, GET -- with the editor's menu order
 * inside each group, which is why the three DETECT forms and the seven
 * FIRE forms are each contiguous but not sorted among themselves.
 *
 *   slot  address   statement                                name
 *    38   0x19682   ALIGN TANK WITH SCANNER                  algntnk
 *    80   0x196a4   ALIGN SCANNER WITH TANK                  algnscn
 *   106   0x196c6   BEEP                                     opbeep
 *   107   0x196e6   BREAK                                    opbreak
 *    88   0x1972c   CLEAR COMMLINK DATA                      comclr
 *    62   0x1976c   COPY COMMLINK DATA                       comcpy
 *    10   0x197fa   DETECT OBSTRUCTION AT <n>                detobs
 *    37   0x19812   DETECT OBSTRUCTION AT SCANNER DIRECTION  detscn
 *    36   0x1982a   DETECT OBSTRUCTION AT TANK DIRECTION     dettnk
 *    99   0x19842   FIRE WEAPON AT ENEMY HQ                  firehq
 *     3   0x19876   FIRE WEAPON AT CLOSEST OBJECT            firobj
 *    92   0x198aa   FIRE WEAPON AT OBSTRUCTION               firobs
 *    91   0x198de   FIRE WEAPON AT SCANNER DIRECTION         firscn
 *    30   0x19952   FIRE WEAPON AT ENEMY TANK                firetnk
 *    90   0x19986   FIRE WEAPON AT TANK DIRECTION            firetdr
 *    53   0x199fa   FIRE WEAPON AT <x> <y>                   firexy
 *    89   0x19a20   GET DISTANCE TO <x> <y>                  getdist
 *   104   0x19a96   GET RANDOM                               getrand
 *   105   0x19a20+  GET RANDOM TO <value>                    getrndt
 *
 * TWO SHARED ROUTINES, both below this file and both named on the same
 * model.  doscan 0x18e22 is committed scnfor.c's name for the sweep
 * engine, and its six references in the whole text are scnfor.c's three
 * SCAN wrappers and the three DETECT wrappers here -- a detect costs 4
 * cycles and leaves the scanner lock alone where a scan costs 8 and
 * clears it, which the engine decides on the same first argument.
 * dofire 0x19484 is coined here on doscan's model; its seven references
 * in the whole text are exactly the seven FIRE opcodes, all of them in
 * this file.  Two agents reached it with two different spellings and
 * they are reconciled to one here, because two names for one address is
 * the hazard that has silently broken links in this project before.
 *
 * dofire's arguments are ROW then COLUMN, and that is fixed by the
 * callee's own body rather than inferred from the call sites: 0x1957a
 * saves register 23 beside 8(a6) and register 22 beside 10(a6), and
 * 0x195e2 indexes the field array at 0x39f0e as row * 64 + column out of
 * that first pair.  It burns two units of fuel, refuses if the weapon is
 * damaged (register 28 >= 100), absent (tr_part[3] == 0), the tank dead
 * or the shield up, and charges tr_wait by weapon class.
 *
 * WHICH SQUARE EACH FIRE FORM AIMS AT.  Four of them just hand over what
 * a SCAN or DETECT left behind: 43/42 is ENEMYHQ, 6/5 CLOSEST OBJECT,
 * 14/13 OBSTACLE, 10/9 ENEMY.  The two direction forms have no stored
 * square, so they build one four squares along a heading -- register 1
 * for the scanner, register 19 for the hull -- through the same 8-word
 * delta tables committed movshld.c's setdest uses.  Nothing clamps the
 * result to the board the way setdest does; dofire's own walk stops at
 * the edge instead.
 *
 * simdcol 0x32ef6 and simdrow 0x32f06 are read from four sites here and
 * from 0x1ae96/0x1aeec inside committed movshld.c, two modules away, so
 * they are genuinely global and no reader owns them as statics.  That
 * answers the question movshld.c left open.
 *
 * ANOTHER BUG IN THE SHIPPED GAME.  CLEAR COMMLINK DATA clears TEN
 * registers, 29..38, where COPY copies eight.  37 and 38 are KITSLEFT
 * and REMOTESLEFT -- committed repair.c spends tr_reg[37] and launscn.c
 * spends tr_reg[38] -- so clearing the mailbox also wipes the tank's
 * repair kits and its remote scanners.  Not inferred: cmpi.w #10 at
 * 0x19760 against cmpi.w #8 at 0x197b6.
 *
 * THE MAILBOX.  tr_reg[29..39] plus [47] is what arrives, and COPY
 * snapshots it into [46] and [48..56] where the tank's own program reads
 * it.  Committed comlink.c's transmit writes exactly 29, 30, 32, 33, 34,
 * 36, 39 and 47 into the receiver and then calls tnkdist to recompute 31
 * and 35 -- which is why those two are the gaps -- and every index here
 * lands on its counterpart in the IBM port's register table, eleven for
 * eleven.
 *
 * GET RANDOM stores rand(99) + 1 into tr_reg[45], RANDOMNUM.
 *
 * THE TWO ALIGN FORMS cross the two movers over: ALIGN TANK WITH SCANNER
 * reads the scanner heading and calls opturn, the chassis mover, and ALIGN
 * SCANNER WITH TANK reads the hull heading and calls oprot.  Each is the
 * committed <mover> DIRECTION opcode with opval() replaced by a register
 * read -- turntnk.c's turndir and rotscn.c's rotdir respectively.
 *
 * BEEP and BREAK are both gated on `simcur == curtank': only the tank the
 * display is following is heard, and only it can stop the battle.  BREAK
 * drops the run into single step and ticks the Single Step menu item, but
 * only while simmode says the simulator owns the screen.  The two globals
 * it writes belong to the battle dispatcher at 0x4a00..0x6800, which is
 * not reconstructed yet, so simrun 0x38f18 and simstep 0x38f1c are
 * provisional spellings.  What separates them is 0xaf12, `if (simstep)
 * simrun = 0;' at the end of a pass -- that is what makes one the run flag
 * and the other the mode flag -- and 0x6790 does `simstep = mnuqry(2, 6,
 * 18)', i.e. simstep IS the state of the very menu item BREAK writes.
 *
 * A NAME THAT HAD TO BE BENT.  The second ALIGN wants to be alignscn, but
 * committed simthen.c already defines alignsc for 0x19cac, and at Alcyon's
 * seven significant characters alignscn truncates to exactly that and would
 * link to the wrong function.  algnscn drops the vowel the way trnface.c's
 * trnenm and trntoxy do.
 *
 * BYTE-IDENTICAL: 950 bytes, and identical in all 874 once every
 * external is resolved from the object's own symbol table and relocation
 * stream and patched in.  The module's masked skeleton occurs exactly
 * once in the 0x30b90 text.  Taken alone three of the thirteen would
 * need pins -- firehq matches 4 addresses and firetnk and firexy 5 each,
 * all of them the same two-loads-and-a-call shape over a register pair
 * -- but the module does not.  The three 24-byte DETECT forwarders do
 * NOT collide, despite their size: the immediate pair each one pushes is
 * unrelocated, so each matches only itself.
 *
 * FLAGS, and two toolchain changes, each reached independently by two
 * agents from two different functions.
 *
 * -@mulglob needed one line widened.  Its guard tested ISWORDMULT, but
 * canon.c's power2() rewrites a multiply by a power of two into LSH
 * before that test is reached, so a CONSTANT multiplier could never
 * satisfy it -- and both direction-firing forms multiply by 4.  The
 * proof that it is only the MULT/LSH distinction: compiling the same
 * source with *5 instead of *4 under the stock flag produces the
 * original's exact register assignment, with only the muls differing
 * from the shipped asl.  Measured: every committed module rebuilds
 * byte-identical, and movshld.o -- the only other -@mulglob module -- is
 * untouched because its multiplier is a variable.
 *
 * -@asgbyte is new.  `t[i] = u[j]' between two char elements reaches
 * ctasg05v, whose RIGHT codegens the load through ctlod02: MOV LADDR,CR
 * plus EXTW CR.  The original never widens there -- the byte is stored
 * as a byte and nothing reads the promoted value.  ct_loadidx, the LADDR
 * form without the EXTW, is excluded for CHAR by its own guard and
 * ctlod02 has no guarded twin, so suppressing the widening is the only
 * way in.  Measured inert across all committed objects even when forced
 * on: no committed module contains this shape.
 *
 * The rest is the base plus -@leaidx, -@memarra, -@idxreg, -@globidx and
 * -@idxthru.  Dropping -@idxreg or -@idxthru produces a file as68
 * refuses outright.  There is not a single branch in the FIRE half, so
 * none of the forward-branch-width machinery applies to it.
 */
#include "portab.h"
EXTERN WORD rand();			/* 0x15972 -- 0..n-1, fldrnd.c */
EXTERN WORD oplab();			/* 0x1844a -- one p-code label operand */
EXTERN VOID memmove_src2dest();		/* 0x30894 -- mem.c */
EXTERN BYTE *simpc;			/* 0x36efe -- its program counter */
EXTERN VOID doscan();			/* 0x18e22 -- sweep for a thing, answer in four registers */
EXTERN VOID dofire();			/* 0x19484 -- put a round on a square (row, column) */
EXTERN WORD simdcol[];			/* 0x32ef6 -- column step per compass point */
EXTERN WORD simdrow[];			/* 0x32f06 -- row step per compass point */
EXTERN WORD opval();			/* 0x18392 -- one p-code operand */
EXTERN WORD abs();			/* 0x3080a */
EXTERN WORD max();			/* 0x30824 */
EXTERN WORD simdcol[];			/* 0x32ef6 -- column step per compass point */
EXTERN WORD simdrow[];			/* 0x32f06 */


EXTERN VOID oprot();			/* 0x18d26 -- swing the scanner to a heading */
EXTERN VOID opturn();			/* 0x18da0 -- swing the chassis to a heading */
EXTERN VOID beep();			/* 0x2cfac -- the refusal tone */
EXTERN VOID mnuitem();			/* 0x2271a -- set one property of one menu item */

/*
 * The cybertank record, turntnk.c's, unchanged.  Only tr_reg is touched
 * here: 1 is the scanner heading and 19 the hull heading.
 */
struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 -- one index into parts[i] per choice */
	BYTE	tr_spcl[9];		/* 14 -- one flag per special item */
	BYTE	tr_pad23[9];		/* 23 */
	LONG	tr_pc;			/* 32 */
	LONG	tr_seg[8];		/* 36 */
	BYTE	tr_wait;		/* 68 */
	BYTE	tr_depth;		/* 69 */
	BYTE	tr_reg[98];		/* 70 -- INVGet's register file */
	BYTE	tr_mem[2];		/* 168 -- the code and data area */
};

EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the tank being run */
EXTERN WORD simcur;			/* 0x36f02 -- its number */
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */
EXTERN WORD simmode;			/* 0x3927a -- which screen owns the machine */
EXTERN BYTE simrun;			/* 0x38f18 -- advance the battle one pass */
EXTERN BYTE simstep;			/* 0x38f1c -- single-step mode is on */

/*
 * ALIGN TANK * WITH * SCANNER -- opcode 38.
 */
VOID algntnk()
{
	opturn(curtnk->tr_reg[1]);
}

/*
 * ALIGN SCANNER * WITH * TANK -- opcode 80.
 */
VOID algnscn()
{
	oprot(curtnk->tr_reg[19]);
}

/*
 * BEEP -- opcode 106.  Only the tank the display is following is heard.
 */
VOID opbeep()
{
	if (simcur == curtank)
		beep();
}

/*
 * BREAK -- opcode 107.  Drop the running battle into single step and tick
 * the Single Step menu item, but only for the tank being watched and only
 * while the simulator owns the screen.
 */
VOID opbreak()
{
	if (simcur == curtank && simmode == 3) {
		simstep = -1;
		simrun = 0;
		mnuitem(2, 6, 18);
	}
}
/* 0x32f06 -- row step per compass point */


VOID comclr()
{
	WORD	i;

	if (curtnk->tr_spcl[1])
		for (i = 0; i < 10; i++)
			curtnk->tr_reg[29 + i] = 0;
}

VOID comcpy()
{
	WORD	i;

	if (curtnk->tr_spcl[1]) {
		for (i = 0; i < 8; i++)
			curtnk->tr_reg[48 + i] = curtnk->tr_reg[29 + i];
		curtnk->tr_reg[56] = curtnk->tr_reg[39];
		curtnk->tr_reg[46] = curtnk->tr_reg[47];
	}
}

/*
 * DETECT * OBSTRUCTION AT <n> -- opcode 10.
 */
VOID detobs()
{
	doscan(4, 16);
}

/*
 * DETECT * OBSTRUCTION AT SCANNER DIRECTION -- opcode 37.
 */
VOID detscn()
{
	doscan(6, 16);
}

/*
 * DETECT * OBSTRUCTION AT TANK DIRECTION -- opcode 36.
 */
VOID dettnk()
{
	doscan(5, 16);
}

/*
 * FIRE * WEAPON AT ENEMY HQ -- opcode 99.
 */
VOID firehq()
{
	dofire(curtnk->tr_reg[43], curtnk->tr_reg[42]);
}

/*
 * FIRE * WEAPON AT * CLOSEST OBJECT -- opcode 3.
 */
VOID firobj()
{
	dofire(curtnk->tr_reg[6], curtnk->tr_reg[5]);
}

/*
 * FIRE * WEAPON AT OBSTRUCTION -- opcode 92.
 */
VOID firobs()
{
	dofire(curtnk->tr_reg[14], curtnk->tr_reg[13]);
}

/*
 * FIRE * WEAPON AT SCANNER DIRECTION -- opcode 91.
 */
VOID firscn()
{
	dofire(simdrow[curtnk->tr_reg[1]] * 4 + curtnk->tr_reg[23],
	       simdcol[curtnk->tr_reg[1]] * 4 + curtnk->tr_reg[22]);
}

/*
 * FIRE * WEAPON AT * ENEMY TANK -- opcode 30.
 */
VOID firetnk()
{
	dofire(curtnk->tr_reg[10], curtnk->tr_reg[9]);
}

/*
 * FIRE * WEAPON AT TANK DIRECTION -- opcode 90.
 */
VOID firetdr()
{
	dofire(simdrow[curtnk->tr_reg[19]] * 4 + curtnk->tr_reg[23],
		simdcol[curtnk->tr_reg[19]] * 4 + curtnk->tr_reg[22]);
}

/*
 * FIRE * WEAPON AT <n> <n> -- opcode 53.
 */
VOID firexy()
{
	WORD	x;

	x = opval();
	dofire(opval(), x);
}

/*
 * GET DISTANCE * TO <n> <n> -- opcode 89.
 */
VOID getdist()
{
	WORD	d;

	d = opval();
	d = max(abs(curtnk->tr_reg[23] - opval()), abs(curtnk->tr_reg[22] - d));
	curtnk->tr_reg[41] = d;
}

/*
 * GET RANDOM -- opcode 104.
 */
VOID getrand()
{
	curtnk->tr_reg[45] = rand(99) + 1;
}

/*
 * GET RANDOM TO <value> -- opcode 105.
 */
VOID getrndt()
{
	curtnk->tr_reg[45] = rand(opval()) + 1;
}

