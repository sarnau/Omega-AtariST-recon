/*
 * LOWSHLD.C - the LOWER SHIELD opcode and the movement opcodes' helper,
 * at 0x1ae46..0x1af3e.
 *
 * Two link a6 frames and no tail gap: lowshld 0x1ae46 (56 bytes, link
 * a6,#0) and setdest 0x1ae7e (192 bytes, link a6,#-2), 248 bytes in all,
 * between the rts at 0x1ae44 that closes the LOCK SCANNER opcode at
 * 0x1ad14 and the link at 0x1af3e that opens movtank.c's movback.
 *
 * lowshld is optab slot 78.  tools/opcodes.py renders NEW_SYN.DAT through
 * cmdtab and gives that slot the editor statement LOWER <the> SHIELD, so
 * the name comes from the statement the way turntnk.c, trnface.c and
 * movtank.c take theirs; it is coined, and it is the exact mirror of
 * committed movtank.c's raishld for RAISE <the> SHIELD at 0x1af98.  Its
 * only reference in the whole image is the optab entry at 0x32e62 -- no
 * text calls it -- which is what every optab leaf looks like.
 *
 * It is raishld read backwards.  usefuel() (0x185b4) burns the unit of
 * fuel; then, if the tank carries a shield at all -- tr_spcl[7], the same
 * item flag raishld tests -- register 60, the shield state, is cleared and
 * tr_wait is set to 5 cycles against raising's 10.  Lowering does NOT test
 * register 18, the armour, where raising does: a dead tank cannot put its
 * shield up but dropping it is free, and that difference is why the two
 * functions are not the same shape.  The body is braced, two statements
 * under one inverted branch to the common exit.
 *
 * setdest is movtank.c's name, coined there as the counterpart of
 * committed clrdest.c -- this is the same write with a live delta where
 * clrdest()'s is zero.  Its only two references in the 0x30b90 text are
 * 0x1af64 and 0x1af8e, inside movback and movfwd, the two MOVE TANK
 * opcodes that begin 2 bytes past the end of this range, so it is their
 * private helper sitting immediately above them and needing no forward
 * declaration.  movtank.c fixes the argument order from the push order at
 * those two sites: setdest(distance, heading), distance first.
 *
 * What it does: tr_wait is charged 40 cycles, then for each axis the
 * heading's delta is multiplied by the distance, added to the tank's own
 * square (registers 23 row and 22 column, as tnkmove.c and tnkdist.c have
 * them), clamped to 0..63 -- the battlefield is 64x64 -- and stored into
 * registers 21 and 20, the destination pair clrdest.c settled.  Row is
 * done first, then column, and both halves share the single word local.
 *
 * The two delta tables are the 8-word pair at 0x32f06 ({-1,-1,0,1,1,1,0,
 * -1}, rows) and 0x32ef6 ({0,1,1,1,0,-1,-1,-1}, columns), so heading 0 is
 * north and the eight run clockwise.  fldstep.c holds a second, static
 * copy of exactly these two tables at 0x338ac and 0x338bc and calls them
 * stpdcol and stpdrow; simdcol and simdrow are coined here on that model
 * for the shared pair, which no committed module names yet.  They are also
 * read from 0x198f6/0x1999e and 0x19928/0x199d0, inside the FIRE WEAPON AT
 * <n> <n> and GET DISTANCE TO <n> <n> opcodes, so whichever module ends up
 * defining them is over there, not here -- this one emits no .data at all
 * (the object's data and bss sections are both empty), so it owns none of
 * the 0x3300c..0x3306f literal run either way.
 *
 * curtnk, struct tnkrec, tr_spcl, tr_reg, tr_wait and usefuel are spelled
 * as simexec.c, tnkmove.c, comlink.c and movtank.c define them; setdest is
 * movtank.c's.  lowshld, simdcol and simdrow are coined.
 *
 * No string literals are referenced.
 *
 * BYTE-IDENTICAL: 248 bytes, and identical in all 248 once _usefuel,
 * _curtnk, _simdrow and _simdcol are resolved from the object's own symbol
 * table and relocation stream and the eight external longwords patched in
 * -- not merely consistent with the mask.  The masked skeleton of the
 * module occurs exactly once in the 0x30b90 text, at 0x1ae46, and so does
 * each function on its own: lowshld matches only 0x1ae46 and setdest only
 * 0x1ae7e.  No PINNED entry is needed for either.
 *
 * Flags: the baseline plus -@leaidx and -@memarra, clrdest.c's load/store
 * pair for curtnk->tr_reg[k], plus -@idxreg for simdrow[dir] and one new
 * one, -@mulglob; see the report.  -p, -v, -C, -B and c068 -s are
 * load-bearing too; every other CGFLAGS flag, every ASFLAGS flag and every
 * OPTFLAGS flag is inert here.
 */
#include "portab.h"

EXTERN VOID usefuel();			/* 0x185b4 -- burn one unit of fuel */

/*
 * The cybertank record, 170 bytes -- movtank.c's, unchanged.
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

EXTERN WORD simdcol[];			/* 0x32ef6 -- column step per compass point */
EXTERN WORD simdrow[];			/* 0x32f06 -- row step per compass point */

/*
 * LOWER * SHIELD -- opcode 78.
 */
VOID lowshld()
{
	usefuel();
	if (curtnk->tr_spcl[7]) {
		curtnk->tr_reg[60] = 0;
		curtnk->tr_wait = 5;
	}
}

/*
 * Aim the destination pair at the square `dist' away on heading `dir'.
 */
VOID setdest(dist, dir)
WORD	dist;
WORD	dir;
{
	WORD	t;

	curtnk->tr_wait = 40;
	t = simdrow[dir] * dist + curtnk->tr_reg[23];
	if (t < 0)
		t = 0;
	else if (t > 63)
		t = 63;
	curtnk->tr_reg[21] = t;
	t = simdcol[dir] * dist + curtnk->tr_reg[22];
	if (t < 0)
		t = 0;
	else if (t > 63)
		t = 63;
	curtnk->tr_reg[20] = t;
}

/*
 * MOVTANK.C - three cybertank opcodes, at 0x1af3e..0x1afe2.
 *
 * Three link a6,#0 frames and no tail gap: movback 0x1af3e (48), movfwd
 * 0x1af6e (42) and raishld 0x1af98 (74), 164 bytes, between the rts at
 * 0x1af3c and the link at 0x1afe2.  No .data, so the module owns none of
 * the literal run and the adjacency argument does not arise.
 *
 * WHAT THEY ARE.  All three are entries in optab[], the 108-entry opcode
 * table simexec.c dispatches through, so nothing in the text calls them by
 * address and the caller scan finds nothing.  tools/opcodes.py renders
 * NEW_SYN.DAT through cmdtab and gives the editor statement for each slot:
 *
 *      slot   address    statement
 *        2    0x1af3e    MOVE <the> TANK BACKWARD <n>      movback
 *        1    0x1af6e    MOVE <the> TANK FORWARD  <n>      movfwd
 *       77    0x1af98    RAISE <the> SHIELD                raishld
 *
 * The names are taken from those statements, the way turntnk.c and
 * trnface.c take theirs; nothing in the binary's strings attests them, so
 * all three are coined.  They differ inside Alcyon's seven significant
 * source characters.
 *
 * THE TWO MOVE OPCODES set a destination and let the mover walk to it.
 * setdest() (0x1ae7e, coined here as the counterpart of committed
 * clrdest.c, which is the same write with a zero delta) takes a distance
 * and a compass heading, multiplies the heading's row and column deltas --
 * the two 8-word tables at 0x32f06 and 0x32ef6, which are {-1,-1,0,1,1,1,
 * 0,-1} and {0,1,1,1,0,-1,-1,-1}, so heading 0 is north and the eight run
 * clockwise -- by the distance, adds them to the tank's own row and column
 * (registers 23 and 22) and clamps each to 0..63 before storing them into
 * registers 21 and 20.  That is exactly the destination pair clrdest.c
 * describes.  setdest() is referenced from 0x1af64 and 0x1af8e and from
 * nowhere else in the 0x30b90 text, so it is these two opcodes' private
 * helper; it sits immediately below them and needs no forward declaration.
 *
 * Register 19 is the hull heading, as turntnk.c has it, and FORWARD hands
 * it over unchanged while BACKWARD adds 4 and masks with 7 -- the opposite
 * point of the compass.  The distance is the statement's one operand, so
 * it comes from opval() (0x18392, comlink.c's name), and it is the first
 * argument: the heading is computed and pushed before opval() is called,
 * which is the right-to-left push order for setdest(opval(), heading).
 * Writing setdest(heading, opval()) would call opval() first and cannot
 * produce these bytes.  `curtnk->tr_reg[19] + 4' and not `4 + ...' -- the
 * hard operand goes first and the addq lands on the loaded register.
 *
 * RAISE SHIELD burns a unit of fuel through usefuel() (0x185b4, simexec.c
 * and tnkmove.c both declare it as taking none) and then raises the shield
 * only if the tank carries one and is still alive.  tr_spcl[7] is the
 * shield item -- the same flag the twin at 0x1ae46, LOWER SHIELD (opcode
 * 78), tests before it clears the state.  Register 60 is the shield state:
 * simexec.c's `if (curtnk->tr_reg[60]) usefuel()' is the per-pass drain a
 * raised shield costs, and opcodes 18 and 19 (IF SHIELD IS UP/DOWN, at
 * 0x1a766 and 0x1a740) read it.  Register 18 is the armour batlset.c sets
 * to tr_part[1] * 10 and simkill.c tests before it counts a tank out, so
 * the second half of the condition is "and the tank is not dead"; the
 * LOWER SHIELD twin does not test it, which is why the two functions are
 * not the same shape.  tr_wait is simexec.c's cycle counter at offset 68;
 * raising costs 10 cycles against lowering's 5.  The store to it is a
 * plain moveb off the block pointer with no lea, so it is a member and not
 * a tr_reg subscript.
 *
 * The && and not two nested ifs: the original loads tr_spcl[7] into d0 and
 * branches on the move's own flags straight to the common exit, then does
 * the same for tr_reg[18] -- one exit label for both tests.
 *
 * curtnk, struct tnkrec, tr_spcl, tr_reg, tr_wait, opval and usefuel are
 * spelled as trnface.c, simexec.c and comlink.c define them.  setdest is
 * coined; movback, movfwd and raishld are coined from the syntax table.
 *
 * No string literals are referenced.
 *
 * BYTE-IDENTICAL: 164 bytes, and identical in all 164 once _opval,
 * _usefuel, _setdest and _curtnk are resolved from the object's own symbol
 * table and relocation stream and the eleven external longwords patched in
 * -- not merely consistent with the mask.  The masked skeleton of the
 * module occurs exactly once in the 0x30b90 text, at 0x1af3e, and so does
 * each function on its own: movback matches only 0x1af3e, movfwd only
 * 0x1af6e and raishld only 0x1af98.  No PINNED entry is needed.
 *
 * Flags: the baseline plus -@leaidx and -@memarra, the load and store
 * halves of curtnk->tr_reg[k] -- clrdest.c and trnface.c need the same
 * pair for the same shape.  c068 -s and c168 -p, -v and -C are load-bearing
 * too; every other CGFLAGS flag, every ASFLAGS flag and every OPTFLAGS flag
 * is inert here.
 */


EXTERN WORD opval();			/* 0x18392 -- one p-code operand */



/*
 * The cybertank record, 170 bytes -- trnface.c's, unchanged.
 */




/*
 * MOVE * TANK BACKWARD <n> -- opcode 2.
 */
VOID movback()
{
	setdest(opval(), (curtnk->tr_reg[19] + 4) & 7);
}

/*
 * MOVE * TANK FORWARD <n> -- opcode 1.
 */
VOID movfwd()
{
	setdest(opval(), curtnk->tr_reg[19]);
}

/*
 * RAISE * SHIELD -- opcode 77.
 */
VOID raishld()
{
	usefuel();
	if (curtnk->tr_spcl[7] && curtnk->tr_reg[18]) {
		curtnk->tr_reg[60] = 1;
		curtnk->tr_wait = 10;
	}
}
