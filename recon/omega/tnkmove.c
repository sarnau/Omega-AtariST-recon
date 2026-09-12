/*
 * TNKMOVE.C - drive the running cybertank one square toward its
 * destination, at 0x1bb32.
 *
 * One function, 1212 bytes, one link a6,#-10 frame and no tail gap: the
 * rts at 0x1bb30 closes simsfx() (clrdest.c) and the frame at 0x1bfee
 * opens tnkdist(), both named by committed modules.  One reference,
 * 0x1c67a, inside simexec() (0x1c496), which declares this function
 * `EXTERN BYTE tnkmove()' and calls it with no arguments -- the name and
 * the return type are simexec.c's, not coined here.
 *
 * curtnk (0x36eea) is the state block of the tank the simulator is
 * running and simcur (0x36f02) its number, as clrdest.c and simexec.c
 * have them; var 23/22 is the tank's square and 21/20 its destination,
 * which is clrdest()'s whole business.  This is the mover: nothing to do
 * when the two pairs agree, a refusal when the tank cannot move, and
 * otherwise one square's worth of stepping, terrain and damage.
 *
 *   - equal pairs return 0, "destination reached".
 *   - var 24 at 100 or more, or no engine part (tr_part[2] == 0), and the
 *     move is abandoned: clrdest() stops the tank and the answer is 0.
 *     24 is the mobility counter tnkhurt() drives up; 17 and 25 are the
 *     two that kill outright at 100.
 *   - stepto() (0x189da) moves row and col one square each toward the
 *     destination pair, by address, one axis at a time.
 *   - the move costs two usefuel() calls (0x185b4, three off the tank's
 *     interpreter clock apiece) and resets the stall counter, and it books
 *     the tank 40 cycles plus its body's own cost (0x32cf2 by tr_part[0])
 *     plus its CPU's adjustment (0x32cfe by tr_part[2], which runs 0 8 4 0
 *     -3 -6 -7 -10 -13 -17 -20 0 -- a faster CPU moves sooner).
 *   - bit 7 of the destination cell is another tank: both take damage, the
 *     mover 3/2/1 and the tank already standing there 7/4/2, and the move
 *     is abandoned.  tnkhere() (0x18c3a) is the simulator's own scan for a
 *     live tank on a square; it answers the tank's number or -1, where
 *     tnkat() (0x20762) answers the number plus one.
 *   - otherwise the square's terrain class -- terrtyp[] (0x32f1e), the
 *     0..6 table explode.c names -- decides.  Class 0 and 1 are free
 *     going.  2 is water: a body the table at 0x32d14 does not mark
 *     amphibious takes 25 on register 17, which is most of a kill.  3 is
 *     just a noise.  4 and 5 are obstacles that are crushed flat -- a
 *     one-in-four chance of being stopped, then the square becomes 80, or
 *     84/79 for class 5 -- and 6 stops the tank outright with the heaviest
 *     damage of the five, on five registers rather than three.
 *   - a surviving move calls tnkmov() (0x2124a) with (simcur, row, col),
 *     which is the call site tnkmov.c already records, and then writes the
 *     new square back into vars 23 and 22.  The answer is (BYTE) -1.
 *
 * t does triple duty: the destination column first, then the map cell,
 * then the cell's terrain class.  The frame is five words and the object
 * reuses -8 for all three, so the source does too -- and that is what
 * makes `if (t == 83)' in case 5 dead code.  83 is a real terrain code
 * whose class is 5, so the line was meant to ask whether the square just
 * crushed was that one; by the time it runs t has been overwritten with
 * the class, which is never more than 6.  The else arm therefore always
 * runs and every class-5 square becomes 79.  This is the original's own
 * bug, not a reconstruction artefact: the object has cmpi.w #83,-8(a6) at
 * 0x1be9c against the same slot the switch dispatches on at 0x1bd38.
 *
 * ss->ss_team[0] / [1] (0x392ae, 0x392b0) are batlset.c's names for the
 * two side-strength words of the 48-byte record at 0x392aa; ss->ss_turn is
 * the word simexec.c calls stalltm.  strty[0] / strtx[0] are the first
 * team's start square, spelled as batlset.c, drwstrt.c and fldok.c spell
 * them.
 *
 * Names coined here: tnkhurt 0x186e4 (apply damage to one register of one
 * tank: the amount is shifted right by the armour table at 0x32d0a,
 * randomised, added through min(100), and 17 or 25 reaching 100 sets
 * register 61 dead), stepto 0x189da, tnkhere 0x18c3a, and the three data
 * tables mvcost 0x32cf2, cpuadj 0x32cfe and amphib 0x32d14.  Everything
 * else is read out of a committed module: tnkmove, usefuel, simcur and
 * curtnk from simexec.c, clrdest and simsfx from clrdest.c, struct tnkrec
 * from simexec.c/rdbatl.c, struct sstat and simstat from batlset.c,
 * terrtyp from explode.c, fldmap and fldset from explode.c/fldset.c,
 * strty/strtx from batlset.c, tnkmov from tnkmov.c and rand from fldrnd.c.
 *
 * No string literals are referenced, and the module emits no .data at all,
 * so it owns none of 0x3300c..0x3306f.
 *
 * BYTE-IDENTICAL: 1212 bytes, and identical in all 1212 after every one of
 * the 80 relocations is resolved from the object's own symbol table and
 * relocation stream and the real addresses patched in -- not merely
 * consistent with the mask.  The masked skeleton of the module occurs
 * exactly once in the 0x30b90 text, at 0x1bb32, so no PINNED entry is
 * needed.
 *
 * Flags: the baseline plus -9, -@memarra, -@leaidx, -@idxreg, -@idx2d and
 * three new ones, -@vextop, -@cvtchar and -@scrbidx; see the report.
 * -@leaidx and -@memarra are clrdest.c's pair for curtnk->tr_reg[k], load
 * and store.  -@idx2d is fldmap[row][col] as mapcell.c and tnkmov.c have
 * it and -@idxreg is d(An,Dn.w) for the three byte tables.  Dropping any
 * of -p -v -b -k -C -q -B -E, -9, the five named flags or c068 -s breaks
 * the module; -i -y -z -h -F -G -H -S -O -R -I are inert here, as are all
 * of ASFLAGS and OPTFLAGS.
 */
#include "portab.h"

EXTERN WORD rand();			/* 0x15972 -- 0..n-1 */
EXTERN VOID usefuel();			/* 0x185b4 -- three off the tank's clock */
EXTERN VOID tnkhurt();			/* 0x186e4 -- damage one tank register */
EXTERN VOID stepto();			/* 0x189da -- one square toward a square */
EXTERN WORD tnkhere();			/* 0x18c3a -- the live tank on a square, or -1 */
EXTERN VOID clrdest();			/* 0x1bac6 -- make the destination the square */
EXTERN VOID simsfx();			/* 0x1bb06 -- a noise, if the tank is on screen */
EXTERN VOID fldset();			/* 0x208b6 -- write one battlefield square */
EXTERN VOID tnkmov();			/* 0x2124a -- move the tank and repaint */

/* The cybertank record, as rdbatl.c, simexec.c and batlset.c have it. */
struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 -- one index into parts[i] per choice */
	BYTE	tr_spcl[9];		/* 14 -- one flag per special item */
	BYTE	tr_pad23[9];		/* 23 */
	LONG	tr_pc;			/* 32 */
	LONG	tr_seg[8];		/* 36 */
	BYTE	tr_wait;		/* 68 -- cycles still owed for this opcode */
	BYTE	tr_depth;		/* 69 */
	BYTE	tr_reg[98];		/* 70 -- the OCPL variables */
	BYTE	tr_mem[2];		/* 168 -- the code and data area */
};

/* The 48-byte simulation status record at 0x392aa, as batlset.c has it. */
struct sstat {
	WORD	ss_turn;		/* 0x392aa, simexec.c's stalltm */
	WORD	ss_free;		/* 0x392ac */
	WORD	ss_team[2];		/* 0x392ae, the two sides' strength */
	WORD	ss_live;		/* 0x392b2 */
	WORD	ss_st1;			/* 0x392b4 */
	WORD	ss_st2;			/* 0x392b6 */
	BYTE	ss_stop;		/* 0x392b8 */
	BYTE	ss_tick;		/* 0x392b9 */
	BYTE	ss_row[16];		/* 0x392ba */
	BYTE	ss_col[16];		/* 0x392ca */
};

EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the tank now running */
EXTERN WORD simcur;			/* 0x36f02 -- its number */
EXTERN BYTE simstat[];			/* 0x392aa -- rdstat.c's name for the record */

#define ss	((struct sstat *) simstat)

EXTERN BYTE mvcost[];			/* 0x32cf2 -- cycles the body costs a move */
EXTERN BYTE cpuadj[];			/* 0x32cfe -- what the CPU part takes off */
EXTERN BYTE amphib[];			/* 0x32d14 -- may this body cross water */
EXTERN BYTE terrtyp[];			/* 0x32f1e -- terrain code to class */
EXTERN BYTE strty[];			/* 0x39033 -- the teams' start rows */
EXTERN BYTE strtx[];			/* 0x39035 -- the teams' start columns */
EXTERN BYTE fldmap[][64];		/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */

BYTE tnkmove()
{
	WORD	row;
	WORD	col;
	WORD	drow;
	WORD	t;
	WORD	tank;

	row = curtnk->tr_reg[23];
	col = curtnk->tr_reg[22];
	drow = curtnk->tr_reg[21];
	t = curtnk->tr_reg[20];
	if (row == drow && col == t)
		return (0);
	if (curtnk->tr_reg[24] >= 100 || !curtnk->tr_part[2]) {
		clrdest();
		return (0);
	}
	stepto(&row, &col, drow, t);
	simsfx(2);
	usefuel();
	usefuel();
	ss->ss_turn = 0;
	curtnk->tr_wait = 40 + mvcost[curtnk->tr_part[0]] + cpuadj[curtnk->tr_part[2]];
	t = fldmap[row][col];
	if (t & 0x80) {
		tnkhurt(simcur, 25, 3);
		tnkhurt(simcur, 17, 2);
		tnkhurt(simcur, 24, 1);
		tank = tnkhere(row, col);
		tnkhurt(tank, 25, 7);
		tnkhurt(tank, 17, 4);
		tnkhurt(tank, 24, 2);
		clrdest();
		return (0);
	}
	t = terrtyp[t];
	switch (t) {
	case 3:
		simsfx(3);
		break;
	case 2:
		if (!amphib[curtnk->tr_part[0]]) {
			tnkhurt(simcur, 25, 2);
			tnkhurt(simcur, 17, 25);
			tnkhurt(simcur, 24, 4);
		}
		break;
	case 4:
		simsfx(3);
		tnkhurt(simcur, 25, 5);
		tnkhurt(simcur, 17, 2);
		tnkhurt(simcur, 24, 3);
		if (rand(4)) {
			clrdest();
			return (0);
		}
		fldset(row, col, 80);
		break;
	case 5:
		simsfx(3);
		tnkhurt(simcur, 25, 3);
		tnkhurt(simcur, 17, 2);
		tnkhurt(simcur, 24, 2);
		if (rand(4)) {
			clrdest();
			return (0);
		}
		if (t == 83) {
			fldset(row, col, 84);
			if (strty[0] == row && strtx[0] == col)
				ss->ss_team[0] = 0;
			else
				ss->ss_team[1] = 0;
		} else
			fldset(row, col, 79);
		break;
	case 6:
		simsfx(3);
		tnkhurt(simcur, 25, 9);
		tnkhurt(simcur, 17, 7);
		tnkhurt(simcur, 24, 6);
		tnkhurt(simcur, 4, 3);
		tnkhurt(simcur, 28, 3);
		clrdest();
		return (0);
	}
	tnkmov(simcur, row, col);
	curtnk->tr_reg[23] = row;
	curtnk->tr_reg[22] = col;
	return ((BYTE) -1);
}
