/*
 * IFOBJ.C - the eight CLOSEST OBJECT and OBSTRUCTION IF-opcodes, at
 * 0x1a268..0x1a592.
 *
 * Eight link a6 frames and no tail gap, 810 bytes, flush against committed
 * ifnot.c below (its last rts is 0x1a266) and committed ifobstr.c above (its
 * link is 0x1a592).  Neither edge is a cut: this range is exactly one file,
 * and the whole of it compiles under one flag set.  The object emits no
 * .data and no .bss, so it owns none of the 0x3300c..0x3306f literal run.
 *
 * Four agents reconstructed fragments of this range independently -- 0x1a268,
 * 0x1a324, 0x1a420 and 0x1a4fc -- and each reported the same thing from its
 * own side: the neighbours are the same shapes, and concatenating is cheap
 * because there is no data to place.  Two of them built a neighbour's bytes
 * from their own source to check.  Concatenated in address order the eight
 * come out byte-identical at 0x1a268 on the first attempt, which is what
 * makes this a file rather than four fragments.
 *
 * WHAT THEY ARE.  All eight are optab leaves -- entries in the 108-entry
 * table at 0x32d2a that simexec.c dispatches through.  Each address is
 * referenced by exactly one longword in the whole text plus data, its own
 * slot, and by nothing else: no caller, no private helper.  tools/opcodes.py
 * renders NEW_SYN.DAT through cmdtab (0x35a3c) and gives the statements:
 *
 *   slot  optab entry  address   statement                          name
 *    95     0x32ea6    0x1a268   IF CLOSEST OBJECT IS ENEMY HQ      objehq
 *    63     0x32e26    0x1a302   IF CLOSEST OBJECT WAS FOUND        objfnd
 *    96     0x32eaa    0x1a324   IF CLOSEST OBJECT IS ALLY HQ       objally
 *    73     0x32e4e    0x1a3ba   IF CLOSEST OBJECT IS WITHIN
 *                                  WEAPON RANGE                     objnear
 *    70     0x32e42    0x1a3fa   IF CLOSEST OBJECT WAS NOT FOUND    objnfnd
 *    74     0x32e52    0x1a420   IF CLOSEST OBJECT IS BEYOND
 *                                  WEAPON RANGE                     objbeyd
 *    97     0x32eae    0x1a462   IF OBSTRUCTION IS ENEMY HQ         obsenhq
 *    98     0x32eb2    0x1a4fc   IF OBSTRUCTION IS ALLY HQ          obsally
 *
 * In slot order that reads 95, 63, 96, 73, 70, 74, 97, 98 -- neither
 * alphabetical nor sorted.  It is the editor's statement menu, exactly as
 * shlddwn.c found for the positive-IF block, so the order says nothing about
 * where files begin; the frames and the flag set do.
 *
 * All eight names are coined from those statements.  None collides at
 * Alcyon's seven significant characters with anything the committed modules
 * define -- no committed name begins "obj" or "obs" at all.
 *
 * THE REGISTERS.  5/6/7 is the CLOSEST OBJECT triple (X, Y, DIST) and 8 is
 * the object-found latch one past it, the same relation 12 has to the ENEMY
 * triple 9/10/11 -- committed tnkdist.c lays the register file out as eight
 * (X, Y, DIST) triples and shlddwn.c already read register 8 from the other
 * side.  13/14/15 is the OBSTACLE triple, as committed ifobstr.c fixes it.
 * The bytes here confirm the X/Y assignment on their own: register 6 is
 * compared against strty[] (rows) and register 5 against strtx[] (columns),
 * the pairing committed batlset.c makes when it seeds a tank's own HQ.
 *
 * THE TEAM INDEX.  strty[]/strtx[] hold the two teams' start squares at
 * index 0 and 1.  batlset.c takes a tank's OWN HQ as (tkteams[i] & 15) - 1;
 * the enemy's is the other of the pair, 2 - (tkteams[i] & 15).  That one
 * word of arithmetic is the whole difference between the ENEMY and ALLY
 * halves of each pair, and it is visible in the sizes: 0x1a268 is 154 bytes
 * and 0x1a324 is 150, the four being move #2 / sub against subq.  A tank on
 * no team has neither HQ, hence the outer guard on the bare array element
 * (the object branches on the move.b's own flags, with no tst between) and
 * the second simthen(0) in the else arm.
 *
 * objfnd is committed shlddwn.c's enmfnd over register 8 instead of 12, and
 * objnear and objbeyd are its enmnear and ifrange.c's enmbeyd over register
 * 7 instead of 11 -- the same three shapes one triple down.  "Within weapon
 * range" is `dist && dist <= 4' and "beyond" is `dist == 0 || dist > 4', so
 * a distance of zero -- nothing detected -- counts as beyond, not within.
 *
 * ONE TOOLCHAIN CHANGE, in c168's relational skeleton table, and three
 * agents arrived at it separately from three different functions.  -@relnr
 * ("a relational with two hard operands computes the right one first, into
 * NR") had rows only at T_ANY/T_LONG, and the char pair above them --
 * ctrelcx and ctrelc -- matches first, so a byte compare could never reach
 * it.  `curtnk->tr_reg[6] == strty[n]' is exactly that: pointer dereference
 * against indexed table element, both hard, both bytes.  Stock c168 gets it
 * wrong two different ways -- with -v it builds the subscript with an
 * illegal ext.l on an address register, which as68 rejects outright, and
 * with -@relcidx it folds the load into a one-instruction cmp.b
 * 0(a0,d1.w),d0.  Added: ctrelcn, ctrel06n's body with TLEFT for TEITHER
 * (TEITHER emits .l for a long pair and word otherwise, so a byte pair came
 * out cmp d1,d0), one row ahead of the ctrelcx/ctrelc pair, and a gate on
 * the EXISTING relnrflag.  No new command-line flag: this is ctrelcx's own
 * precedent -- "ct_relidx's char twin ... the char row had no twin" -- one
 * level up.  Between them the agents exhausted the alternatives first: every
 * named flag singly, all 2850 unordered pairs, both operand orders, and a
 * drop-one over each baseline.  Nothing stock reaches these bytes.
 *
 * These four functions hold the image's only eight cmp.b d1,d0 instructions
 * outside a single site at 0x35d4 -- a scan of the whole 0x30b90 text for
 * 0xF1F8/0xB000 finds 29, and the d1,d0 form is exactly those eight plus
 * that one.  So the row this change adds is needed here and nowhere else.
 *
 * BYTE-IDENTICAL: 810 bytes, and identical in all 810 once every external
 * longword is resolved from the object's own symbol table and relocation
 * stream and patched in.  The masked skeleton of the module occurs exactly
 * once in the 0x30b90 text, and so does each of the eight functions taken
 * alone -- the register subscript is an unmasked literal, which is what
 * keeps objfnd apart from shlddwn.c's identically shaped enmfnd at 0x1a788.
 * No PINNED entry is needed.
 *
 * Flags: the baseline plus -@leaidx, -@notcc (the &&-in-value-context shape
 * shlddwn.c and fldvis.c also need), -@idxreg (tkteams[simcur] and strty[n]
 * as d(An,Dn.w) rather than ext.l into an address register) and -@relnr.
 * Dropping -@idxreg or -@relnr produces a file as68 refuses.  -h and
 * -@memarra are both inert here; -h is kept because every neighbouring file
 * carries it, -@memarra is not passed.  As one file the module needs no as68
 * shortening flag beyond the group's, and optimize -x -a are inert.
 */
#include "portab.h"


EXTERN VOID simthen();			/* 0x19bcc -- take the THEN branch or skip it */

/*
 * The cybertank record, 170 bytes -- trnface.c's, unchanged.
 */
struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 -- one index into parts[i] per choice */
	BYTE	tr_spcl[9];		/* 14 -- one flag per special item */
	BYTE	tr_pad23[9];		/* 23 */
	LONG	tr_pc;			/* 32 */
	LONG	tr_seg[8];		/* 36 */
	BYTE	tr_wait;		/* 68 -- cycles still owed for this opcode */
	BYTE	tr_depth;		/* 69 -- GOSUB nesting */
	BYTE	tr_reg[98];		/* 70 -- INVGet's register file */
	BYTE	tr_mem[2];		/* 168 -- the code and data area */
};

EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the tank now running */
EXTERN WORD simcur;			/* 0x36f02 -- its index in the battle */
EXTERN BYTE tkteams[];			/* 0x3901b -- team and place, a nibble each */
EXTERN BYTE strty[];			/* 0x39033 -- the two teams' start rows */
EXTERN BYTE strtx[];			/* 0x39035 -- and their start columns */

/*
 * IF * CLOSEST OBJECT * IS ENEMY HQ THEN -- opcode 95.
 */
VOID objehq()
{
	WORD	n;

	if (tkteams[simcur]) {
		n = 2 - (tkteams[simcur] & 15);
		simthen(curtnk->tr_reg[6] == strty[n]
			&& curtnk->tr_reg[5] == strtx[n]);
	} else
		simthen(0);
}

/*
 * IF * CLOSEST OBJECT * WAS FOUND THEN -- opcode 63.
 */
VOID objfnd()
{
	simthen(curtnk->tr_reg[8]);
}
/*
 * IF * CLOSEST OBJECT * IS ALLY HQ THEN -- opcode 96.
 */
VOID objally()
{
	WORD	n;

	if (tkteams[simcur]) {
		n = (tkteams[simcur] & 15) - 1;
		simthen(curtnk->tr_reg[6] == strty[n]
			&& curtnk->tr_reg[5] == strtx[n]);
	} else
		simthen(0);
}

/*
 * IF * CLOSEST OBJECT * IS WITHIN * WEAPON RANGE THEN -- opcode 73.
 */
VOID objnear()
{
	simthen(curtnk->tr_reg[7] && curtnk->tr_reg[7] <= 4);
}

/*
 * IF * CLOSEST OBJECT * WAS NOT FOUND THEN -- opcode 70.
 */
VOID objnfnd()
{
	simthen(curtnk->tr_reg[8] == 0);
}
/*
 * IF * CLOSEST OBJECT * IS BEYOND * WEAPON RANGE THEN -- opcode 74.
 */
VOID objbeyd()
{
	simthen(curtnk->tr_reg[7] == 0 || curtnk->tr_reg[7] > 4);
}

/*
 * IF OBSTRUCTION * IS ENEMY HQ THEN -- opcode 97.
 */
VOID obsenhq()
{
	WORD	e;

	if (tkteams[simcur]) {
		e = 2 - (tkteams[simcur] & 15);
		simthen(curtnk->tr_reg[14] == strty[e]
		    && curtnk->tr_reg[13] == strtx[e]);
	} else
		simthen(0);
}
/*
 * IF OBSTRUCTION <the> IS ALLY HQ THEN -- opcode 98.  The square the last
 * DETECT OBSTRUCTION found is our own team's start square.  A tank on no
 * team has no ally HQ and answers FALSE.
 */
VOID obsally()
{
	WORD	n;

	if (tkteams[simcur]) {
		n = (tkteams[simcur] & 15) - 1;
		simthen(curtnk->tr_reg[14] == strty[n]
			&& curtnk->tr_reg[13] == strtx[n]);
	} else
		simthen(0);
}
