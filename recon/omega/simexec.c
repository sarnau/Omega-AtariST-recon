/*
 * SIMEXEC.C - the cybertank CPU's round-robin, at 0x1c48e and 0x1c496.
 *
 * Two functions, 626 bytes, two link a6 frames and no tail gap.  simstop is
 * eight bytes of nothing; simexec is the 618-byte interpreter loop that runs
 * every tank's compiled CCL until one of them actually executes an opcode.
 *
 * WHAT IT IS.  simexec walks the roster over and over.  Each pass bumps the
 * battle's turn counter (0x392aa, which rdstat.c reads as the head of the
 * 48-byte simstat record and 0x1c766/0x1c7a8 test against 5120), then runs
 * every tank in tnkptr[] once, then flips simflip.  The pass repeats while no
 * tank has done anything -- a tank whose tr_wait is still positive only has it
 * decremented -- so one call always advances the simulation by at least one
 * opcode instead of burning a wall-clock tick on a roster that is all cooling
 * down.  When a pass did do something, the death sweep at 0x1b80e runs once
 * and the loop ends.
 *
 * Per tank: a tank whose register 61 is set is dead and is skipped; on the
 * odd pass (simflip set) a tank is skipped as well unless it carries special
 * item 8 and is not more than ten cycles behind, which is why that item makes
 * a tank run its program about twice as fast.  A tank still standing between
 * two squares -- register 23 against 21 and 22 against 20, the row and column
 * against the destination pair -- does not fetch: its move is finished first.
 * Otherwise one byte is fetched from tr_pc and dispatched through the
 * 108-entry table at 0x32d2a; an opcode outside 0..107 is reported with the
 * tank's number and the byte offset of the faulting instruction inside the
 * tank's own memory, and nothing is executed.  Then a raised shield burns a
 * unit of fuel, and a tank with fuel left tracks any scanner lock it holds
 * (only while the scanner is under 100% damaged and its arc is non-zero) and
 * takes one step of its move; if either of those changed anything the tracked
 * scanner distances are recomputed.
 *
 * chg is read before it is written whenever the scanner test above fails --
 * an original bug, not a transcription slip: the object stores the scnlock()
 * result into -2(a6) only inside that if and then ors tnkmove()'s result into
 * the same slot unconditionally.  Written any other way the or is not an
 * or.b d0,-2(a6).
 *
 * SHAPES THAT DECIDE BYTES.
 *
 *   - The per-tank guard is an if with an EMPTY then-arm and everything in
 *     the else.  That is what puts a bare `bra' at 0x1c502 with three short
 *     conditional branches aimed at it.  Written the natural way round --
 *     `if (!dead && (!simflip || ...)) { body }' -- c068 aims those branches
 *     straight at the end of the loop body and the module comes out 628 bytes
 *     with 196 mismatches.  `continue' and `goto' both fold the same way: the
 *     intermediate .1 file shows c068 resolving the true label to the loop
 *     label itself, so neither leaves the bra behind.  Only the empty arm does.
 *
 *   - `simflip = (simflip == 0)' and not `simflip = !simflip'.  The `!' form
 *     promotes the char first and re-tests after the seq: move.b / ext.w /
 *     seq / tst.b / and.w, four bytes more than the move.b / seq / and.w the
 *     image has.
 *
 *   - The Error() offset argument is cast to WORD.  Alcyon warns that a
 *     pointer subtraction yields a long and pushes it as one without the cast,
 *     which also turns the trailing lea into lea 12(sp),sp.
 *
 *   - flag is set to -1, not TRUE: move.b #-1 and not move.b #1.
 *
 *   - Three byte locals in this order, op at -1, chg at -2, flag at -3, which
 *     is link a6,#-4 with c068's -c.
 *
 * MODULE BOUNDARY.  0x1c48e is the first `link' above 0x1c700 that is not in
 * the block below, and the pair has no tail gap.  The two belong together on
 * the caller graph: 0x050d8 is the only reference to simstop and 0x05956 the
 * only one to simexec, and both sit in the same battle driver at 0x04a62 --
 * 0x05954 pushes (0x3927a == 3), which is the trace argument, and 0x050d6
 * calls simstop on the way out of the same function.  As one module the
 * object matches at exactly one address in the image, so no PINNED entry is
 * needed; simstop on its own is one of nineteen identical
 * `link a6,#0 / unlk / rts' stubs (0x37b4, 0xd186, 0xfeee, 0x144e6, 0x1596a,
 * 0x15fe6, 0x1c48e, 0x2a892, 0x2a89a, 0x2a8a2, 0x2b08c, 0x2bc7c, 0x2bc84,
 * 0x2c4fe, 0x2dc5c, 0x2dc64, 0x2e49e, 0x2f14e, 0x2f156) and would need
 * pinning if it were ever split out.
 *
 * This is evidence AGAINST the bracket that puts one source file over text
 * from 0x1ca24 to 0x1ddba: that file would have to reach down past 0x1c700 to
 * take simexec in, and simexec's two callers are both in the driver at
 * 0x04a62, not in the button panel or the main screen.
 *
 * NAMES.  Nothing here is attested by a string, so all of these are coined.
 * Their Ghidra counterparts, as leads only: simexec 0x1c496 is
 * SIM_opcode_processing, simstop 0x1c48e is SIM_shutdown, shwcode 0xaf0e is
 * SIM_Disassemble_code, usefuel 0x185b4 is SIM_tank_burn_fuel_cycle, simkill
 * 0x1b80e is SIM_tank_process_deaths, scnlock 0x1b8e8 is
 * SIM_tank_scanner_lock_tracking, tnkmove 0x1bb32 is SIM_tank_process_move,
 * tnkdist 0x1bfee is SIM_tank_update_scanner_vars, optab 0x32d2a is
 * cSimCPU_OpcodeTable, simcur 0x36f02 is gSimCPU_CurrentTankIndex, simpc
 * 0x36efe is gSimCPU_CurrentPC and simflip 0x392b9 is the round toggle in the
 * simstat block.  curtnk 0x36eea and stalltm 0x392aa are mine.  tnkptr,
 * numtank, curtank and Error are read out of rdbatl.c, deltank.c, drwblip.c
 * and mnuitem.c and are spelled as those files define them.  0x392aa and
 * 0x392b9 are two members of the 48-byte record rdstat.c calls simstat; a
 * struct with named members would compile to the same absolute addresses, so
 * whichever way that record is finally modelled these two can follow it.
 *
 * struct tnkrec is rdbatl.c's, with two changes this module forces and
 * rdbatl.c does not contradict: tr_pc is a BYTE * here because that is what
 * the fetch does with it, and the first byte of rdbatl's tr_pad[2] at 68 is
 * the per-opcode cycle counter, so it is named.
 *
 * Flags: the baseline plus -@leaidx, -@memarra and -@eqopcr, with -c on c068.
 * -@eqopcr is new -- see the report.  Dropping any of -p -v -k -h -C -E, the
 * three named flags, -s or -c, or optimize's -a, breaks the module; every
 * other flag in the line is inert here.
 */
#include "portab.h"

struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 -- one index into parts[i] per choice */
	BYTE	tr_spcl[9];		/* 14 -- one flag per special item */
	BYTE	tr_pad23[9];		/* 23 */
	BYTE	*tr_pc;			/* 32 -- where this tank's program stands */
	LONG	tr_seg[8];		/* 36 */
	BYTE	tr_wait;		/* 68 -- cycles still owed for the last opcode */
	BYTE	tr_pad69;		/* 69 */
	BYTE	tr_reg[98];		/* 70 -- INVGet's register file */
	BYTE	tr_mem[2];		/* 168 -- the code and data area */
};

EXTERN VOID Error();			/* 0x15be4 -- report and carry on */
EXTERN VOID shwcode();			/* 0xaf0e -- show the p-code line at a pc */
EXTERN VOID usefuel();			/* 0x185b4 -- burn one unit of fuel */
EXTERN VOID simkill();			/* 0x1b80e -- the end-of-pass death sweep */
EXTERN BYTE scnlock();			/* 0x1b8e8 -- follow a held scanner lock */
EXTERN BYTE tnkmove();			/* 0x1bb32 -- one step of a tank's move */
EXTERN VOID tnkdist();			/* 0x1bfee -- recompute the scan distances */

EXTERN VOID (*optab[])();		/* 0x32d2a -- the 108 opcode handlers */
EXTERN struct tnkrec *tnkptr[];		/* 0x39230 -- each tank's block */
EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the tank now running */
EXTERN BYTE *simpc;			/* 0x36efe -- its program counter */
EXTERN WORD simcur;			/* 0x36f02 -- its number */
EXTERN WORD stalltm;			/* 0x392aa -- passes since the battle began */
EXTERN BYTE simflip;			/* 0x392b9 -- odd pass, only the quick run */
EXTERN BYTE numtank;			/* 0x38f90 -- entries in the roster */
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */

VOID simstop()
{
}

VOID simexec(trace)
BYTE trace;
{
	BYTE op;
	BYTE chg;
	BYTE flag;

	flag = 0;
	while (!flag) {
		stalltm++;
		for (simcur = 0; simcur < numtank; simcur++) {
			curtnk = tnkptr[simcur];
			if (curtnk->tr_reg[61] || (simflip
				&& (!curtnk->tr_spcl[8] || curtnk->tr_wait > 10)))
				;
			else if (curtnk->tr_wait > 0)
				curtnk->tr_wait--;
			else {
				flag = -1;
				if (curtnk->tr_reg[23] == curtnk->tr_reg[21]
					&& curtnk->tr_reg[22] == curtnk->tr_reg[20]) {
					simpc = curtnk->tr_pc;
					if (trace && simcur == curtank)
						shwcode(simpc);
					op = *simpc++;
					if (op < 0 || op >= 108)
						Error("Opcode %d tnk %d off 0x%x",
							op, simcur + 1,
							(WORD) (simpc - curtnk->tr_mem));
					else
						(*optab[op])();
					curtnk->tr_pc = simpc;
				}
				if (curtnk->tr_reg[60])
					usefuel();
				if (curtnk->tr_reg[18]) {
					if (curtnk->tr_reg[4] < 100
						&& curtnk->tr_reg[3])
						chg = scnlock();
					chg |= tnkmove();
					if (chg && curtnk->tr_reg[4] < 100
						&& curtnk->tr_reg[3])
						tnkdist(simcur);
				}
			}
		}
		if (flag)
			simkill();
		simflip = (simflip == 0);
	}
}
