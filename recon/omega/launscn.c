/*
 * LAUNSCN.C - LAUNCH ?ab REMOTE ?ab SCANNER, optab slot 35, at 0x1aa02.
 *
 * One function, 610 bytes, one `link a6,#-16' frame and no tail gap.  The
 * statement is the tool's, not mine: tools/opcodes.py decodes slot 35 of
 * NEW_SYN.DAT as "LAUNCH ?ab REMOTE ?ab SCANNER", and the only reference to
 * 0x1aa02 anywhere in the image is the optab longword at 0x32db6 -- nothing
 * in the text calls it, so it is reached by dispatch alone.  launscn is
 * coined from that statement the way lowshld, raishld, rotscn and scnfor
 * are coined from theirs (LAUNCH -> laun, SCANNER -> scn, seven source
 * characters, so `_launscn' is the full eight Alcyon keeps).
 *
 * What it does.  A remote scanner is one of the tank's special items, and
 * register 38 counts the ones it still carries: the two opcodes that ask
 * about it read exactly that byte and nothing else -- 0x1a5be (IF REMOTE
 * SCANNER IS AVAILABLE) pushes curtnk->tr_reg[38] to simthen and 0x1a106
 * (IF REMOTE SCANNER IS UNAVAILABLE) pushes seq of it.  So this opcode
 * spends one: it costs a unit of fuel whatever happens, does nothing unless
 * the tank owns special item 6 and has a remote left, and then decrements
 * the count, walks the roster for an enemy, and writes the answer into the
 * ENEMY triple.
 *
 * The registers it writes are the ones scnlock.c already fixed against the
 * Python port's variable table (Omega_Python/omega_sim/config.py): 9 ENEMYX,
 * 10 ENEMYY, 11 ENEMYDIST, 12 ENEMYTYPE, 22/23 the tank's own column and
 * row, 63 the scanner mode.  Mode 2 is the value scnlock.c switches on to
 * take register 12 as the found-object slot, and `tank | 0x80' is the
 * encoding scnlock.c documents for "a tank, number in the low nibble" -- so
 * the two modules agree on both halves of what this one stores.  tr_wait =
 * 15 is the cycle charge, the same field movshld.c sets to 5 and 40.
 *
 * The candidate test is comlink.c's transmit() loop read backwards: alive
 * (register 61 clear), not me, and NOT a team-mate -- either unteamed or a
 * different team nibble -- where transmit() wants the same team.
 *
 * The scan is buggy, and the bug is in the shipped bytes, not in my reading
 * of them.  The distance is measured to `tank', the tank already chosen,
 * where every other part of the loop uses `i': the accept test, the two
 * INVGet calls that cache the square, and the store into `tank' itself all
 * use i.  Writing INVGet(i, 22) there instead compiles to the same 610 bytes
 * with one word different (fff0 vs fff8 at 0x1aada), so the original really
 * did index the wrong variable.  The consequence is that the first pass
 * measures tank 0 -- `tank' is still the 0 from the initialiser -- and every
 * later pass re-measures the incumbent, which by construction yields `best'
 * again, so `dist < best' can never fire.  In practice the opcode locks onto
 * the first live enemy in roster order and reports a range that belongs to
 * somebody else.  I have kept it exactly as written.
 *
 * Every source form below is pinned by a byte difference, not chosen:
 *   curtnk->tr_reg[38] = curtnk->tr_reg[38] - 1    206 bytes differ as either
 *                                                  --x or x -= 1 (both take
 *                                                  the byte in place)
 *   tkteams[i] == 0            177 differ as !tkteams[i]
 *   best == 0                  1 differs as !best (tst -14 vs move+cmp)
 *   !INVGet(i, 61)             194 differ as INVGet(i, 61) == 0
 *   the chain tank = best = x = y = 0   4 differ if the chain is reversed and
 *                                       206 if it is four statements; the
 *                                       object stores y, x, best, tank in
 *                                       that order from one `move #0,d0'
 *   max(dx, dy)                2 differ as max(dy, dx)
 *   delrow before delcol       4 differ if swapped
 *   !INVGet(i, 61) first       12 differ if i != simcur leads the chain
 *
 * BYTE-IDENTICAL: 610 bytes, and identical in all 610 after all eleven
 * externals are resolved from the object's own symbol table and relocation
 * stream and the 33 external longwords patched in -- not merely consistent
 * with the mask.  The masked skeleton occurs exactly once in the 0x30b90
 * text, at 0x1aa02, so no PINNED entry is needed.
 *
 * Flags: the GRP24/GRP26 baseline plus -@leaidx and -@memarra (clrdest.c's
 * load/store pair for curtnk->tr_reg[k]), plus -@idxreg for tkteams[simcur]
 * inside the second operand of the nibble compare, and -P with -@scrind for
 * the four `move.b 22(a0),d3 / ext.w d3 / sub.w d3,d0' differences -- the
 * same pair scnlock.c needs, and each is worth 12 bytes on its own.  Dropping
 * any of -p -v -C -B -E, as68 -q or optimize -r also breaks it.  Every other
 * flag in the group is inert here and kept only because the region shares it.
 */
#include "portab.h"

EXTERN VOID usefuel();			/* 0x185b4 -- burn one unit of fuel */
EXTERN WORD INVGet();			/* 0x2cdde -- read a tank's register */
EXTERN WORD abs();			/* 0x3080a */
EXTERN WORD max();			/* 0x30824 */

/*
 * The cybertank record, 170 bytes -- movshld.c's, unchanged.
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
EXTERN WORD simcur;			/* 0x36f02 -- its number */
EXTERN BYTE numtank;			/* 0x38f90 -- entries in the roster */
EXTERN BYTE tkteams[];			/* 0x3901b -- team and place, a nibble each */
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */
EXTERN WORD delrow;			/* 0x392b4 -- how far the view has to scroll */
EXTERN WORD delcol;			/* 0x392b6 */

VOID launscn()
{
	WORD	dx;
	WORD	dy;
	WORD	dist;
	WORD	i;
	WORD	x;			/* the chosen tank's column */
	WORD	y;			/* and its row */
	WORD	best;			/* the range reported as ENEMYDIST */
	WORD	tank;			/* the tank the remote settles on */

	usefuel();
	if (curtnk->tr_spcl[6] && curtnk->tr_reg[38]) {
		curtnk->tr_reg[38] = curtnk->tr_reg[38] - 1;
		tank = best = x = y = 0;
		for (i = 0; i < numtank; i++)
			if (!INVGet(i, 61) && i != simcur
			    && (tkteams[i] == 0
				|| (tkteams[i] & 15) != (tkteams[simcur] & 15))) {
				dx = abs(INVGet(tank, 22) - curtnk->tr_reg[22]);
				dy = abs(INVGet(tank, 23) - curtnk->tr_reg[23]);
				dist = max(dx, dy);
				if (dist < best || best == 0) {
					tank = i;
					best = dist;
					x = INVGet(tank, 22);
					y = INVGet(tank, 23);
				}
			}
		curtnk->tr_reg[63] = 2;
		curtnk->tr_wait = 15;
		curtnk->tr_reg[9] = x;
		curtnk->tr_reg[10] = y;
		if (simcur == curtank) {
			delrow = y - curtnk->tr_reg[23];
			delcol = x - curtnk->tr_reg[22];
		}
		curtnk->tr_reg[11] = best;
		curtnk->tr_reg[12] = best ? (tank | 0x80) : 0;
	}
}
