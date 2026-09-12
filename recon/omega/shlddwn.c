/*
 * SHLDDWN.C - four cybertank IF-opcodes, at 0x1a740..0x1a7ea.
 *
 * Four link a6,#0 frames and no tail gap: shlddwn 0x1a740 (38), shldup
 * 0x1a766 (34), enmfnd 0x1a788 (34) and enmnear 0x1a7aa (64), 170 bytes
 * in all, between the rts at 0x1a73e that closes IF SCANNER IS UNLOCKED
 * (0x1a6e8) and the link at 0x1a7ea that opens IF ENEMY TANK IS BEYOND
 * WEAPON RANGE.  The module emits no .data and no .bss, so it owns none
 * of the 0x3300c..0x3306f literal run and references no string.
 *
 * WHAT THEY ARE.  All four are entries in optab[], the 108-entry opcode
 * table at 0x32d2a that simexec.c dispatches through.  Each is referenced
 * exactly once in the whole image -- from its own optab slot, and from
 * nowhere else -- which is what every optab leaf looks like:
 *
 *   slot  optab entry  address   statement (NEW_SYN.DAT through cmdtab)
 *    19     0x32d76    0x1a740   IF <the> SHIELD <the> IS DOWN THEN
 *    18     0x32d72    0x1a766   IF <the> SHIELD <the> IS UP THEN
 *    59     0x32e16    0x1a788   IF <the> ENEMY TANK <the> WAS FOUND THEN
 *    71     0x32e46    0x1a7aa   IF <the> ENEMY TANK <the> IS WITHIN
 *                                <the> WEAPON RANGE THEN
 *
 * The names are taken from those statements, the way movshld.c, movtank.c
 * and trnface.c take theirs; no string in the binary attests any of them,
 * so all four are coined.  enmfnd is deliberately NOT tnkfnd: ldtnk.c has
 * already committed tnkfnd for the global at 0x36f2a, and Alcyon keeps
 * only seven source characters.  The four differ inside those seven.
 *
 * All four hand a truth value to simthen() (0x19bcc, committed ifkey.c's
 * spelling), "take the THEN branch or step simpc past it", which 46 sites
 * in the image call.
 *
 * THE REGISTERS.  Register 60 is the shield state: committed movshld.c
 * fixes it, raishld setting it to 1 and lowshld clearing it, both under
 * tr_spcl[7], the shield item; simexec.c's per-pass `if (curtnk->
 * tr_reg[60]) usefuel()' is the drain a raised shield costs.  So these
 * two opcodes are its only readers, and IS DOWN is IS UP negated -- the
 * object says so directly, the pair differing in nothing but seq against
 * ext.w on the same byte at the same offset.
 *
 * Register 11 is ENEMYDIST.  Committed tnkdist.c lays the register file
 * out as eight (X, Y, DIST) triples and comlink.c relays 9 and 10 as the
 * sender's enemy sighting, so 9/10/11 is the ENEMY triple; the keyword
 * pool at 0x35daa spells the three ENEMYX, ENEMYY and ENEMYDIST.  Four is
 * the weapon's reach: the mirror opcode at 0x1a7ea (slot 72, IS BEYOND)
 * is this function with sgt for sle, and the ENEMY HQ pair at 0x19e62 and
 * 0x19ec8 is byte-for-byte the same shape over register 44, the ENEMYHQ
 * triple's range.  The range register is zero when nothing is sensed --
 * tnkdist.c stores zero whenever the X member is zero -- so "within
 * range" has to exclude zero explicitly, which is what the first half of
 * the && is for.  It is written as the bare register and not `!= 0': the
 * object branches on the move.b's own flags with no seq in between, where
 * a written relational materialises the byte first (the IS BEYOND twin,
 * whose first half really is `== 0', does have that seq and tst.b).
 *
 * Register 12 is the enemy-tank-found latch, one past the ENEMY triple.
 * It is not a triple member and the keyword pool has no ENEMYFOUND, so it
 * is internal to the simulator and not an OCPL variable.  Two independent
 * checks: its negative twin at 0x1a1e8 (slot 60, IF ENEMY TANK WAS NOT
 * FOUND) reads the same byte with seq, and the same construction appears
 * one triple lower, where IF CLOSEST OBJECT WAS FOUND (0x1a302, slot 63)
 * reads register 8, one past the OBJ triple 5/6/7.
 *
 * MODULE BOUNDARIES -- the alphabetical test misfires inside this run,
 * and the evidence is the negative twin.  Sorting the 108 optab entries
 * by address, 0x1a788 does look like a break (SHIELD IS UP then ENEMY
 * TANK WAS FOUND), but the identical break sits mid-run in the block of
 * negated IF-opcodes at 0x1a0da..0x1a268, where SCANNER IS NOT FUNCTIONAL
 * (0x1a1a6) is followed by ENEMY TANK WAS NOT FOUND (0x1a1e8).  In fact
 * that whole negative block is an order-preserving subsequence of the
 * positive block 0x1a592..0x1a97e:
 *
 *     MOVEMENT OBSTRUCTED, REMOTE SCANNER AVAILABLE, [SCANNER LOCKED],
 *     TANK BEING SCANNED, SCANNER FUNCTIONAL, [SCANNER UNLOCKED, SHIELD
 *     DOWN, SHIELD UP], ENEMY TANK FOUND, [ENEMY TANK WITHIN, ENEMY TANK
 *     BEYOND], TANK TREADS FUNCTIONAL, [three arithmetic IFs], WEAPON
 *     FUNCTIONAL
 *
 * -- the bracketed entries being exactly the ones with no negated form.
 * The two blocks therefore follow one shared external order (the editor's
 * own statement menu, not the alphabet), so no break inside 0x1a592..
 * 0x1a97e is evidence of a file boundary, and these four functions are
 * most likely a fragment of a longer "positive IF" file rather than a
 * file of their own.  Contiguity is not proof either -- committed
 * movshld.c and movtank.c abut at 0x1af3e inside an unbroken LOCK, LOWER,
 * MOVE, RAISE run -- so the concatenation test is the parent's to run.
 * Two facts make extending this module downward cheap: the next function,
 * 0x1a7ea, builds byte-identical here with the same flags (its `||' form
 * is unaffected by -@notcc, verified both ways), and this module has no
 * .data to place.
 *
 * curtnk, struct tnkrec and tr_reg are spelled as trnface.c, movshld.c
 * and rdbatl.c define them; simthen is ifkey.c's.  shlddwn, shldup,
 * enmfnd and enmnear are coined from the syntax table.
 *
 * BYTE-IDENTICAL: 170 bytes, and identical in all 170 once _simthen and
 * _curtnk are resolved from the object's own symbol table and relocation
 * stream and the nine external longwords patched in -- not merely
 * consistent with the mask.  The masked skeleton of the module occurs
 * exactly once in the 0x30b90 text, at 0x1a740, and so does each function
 * on its own: shlddwn matches only 0x1a740, shldup only 0x1a766, enmfnd
 * only 0x1a788 and enmnear only 0x1a7aa.  The register subscript is an
 * unmasked literal in every one of them, which is what keeps the two
 * 34-byte functions apart.  No PINNED entry is needed.
 *
 * Flags: the baseline plus -@leaidx, the load half of curtnk->tr_reg[k]
 * (clrdest.c, trnface.c and movshld.c need it for the same shape; the
 * store half, -@memarra, is not wanted here because nothing is stored),
 * and -@notcc, which drwfld.c and fldvis.c already carry -- without it
 * the && in value context joins straight into `and #1,R0' and the
 * original re-materialises the condition with `sne R0' first.  c168 -v,
 * -C, -E, -H, -@leaidx and -@notcc and c068 -s are load-bearing; every
 * other CGFLAGS flag, every ASFLAGS flag and every OPTFLAGS flag is
 * inert here, dropped one at a time.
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

/*
 * IF * SHIELD * IS DOWN THEN -- opcode 19.
 */
VOID shlddwn()
{
	simthen(curtnk->tr_reg[60] == 0);
}

/*
 * IF * SHIELD * IS UP THEN -- opcode 18.
 */
VOID shldup()
{
	simthen(curtnk->tr_reg[60]);
}

/*
 * IF * ENEMY TANK * WAS FOUND THEN -- opcode 59.
 */
VOID enmfnd()
{
	simthen(curtnk->tr_reg[12]);
}

/*
 * IF * ENEMY TANK * IS WITHIN * WEAPON RANGE THEN -- opcode 71.
 */
VOID enmnear()
{
	simthen(curtnk->tr_reg[11] && curtnk->tr_reg[11] <= 4);
}
