/*
 * IFOBSTR.C - three cybertank IF-opcodes, at 0x1a592..0x1a634.
 *
 * Three link a6,#0 frames and no tail gap: obstrct 0x1a592 (44), remavl
 * 0x1a5be (34) and scnlckd 0x1a5e0 (84), 162 bytes in all, between the
 * rts at 0x1a590 that closes the function above (itself a simthen leaf)
 * and the link at 0x1a634 that opens committed ifscan.c's IF TANK IS
 * BEING SCANNED.  The module emits no .data and no .bss, so it owns none
 * of the 0x3300c..0x3306f literal run and says nothing either way about
 * the "one file owning 0x3300c..0x3306f and text 0x1ca24..0x1ddba"
 * bracket, which starts 10K above this code.
 *
 * WHAT THEY ARE.  All three are entries in optab[], the 108-entry opcode
 * table at 0x32d2a that simexec.c dispatches through, and tools/opcodes.py
 * reads their statements straight out of NEW_SYN.DAT and cmdtab:
 *
 *   slot  optab entry  address   statement (NEW_SYN.DAT through cmdtab)
 *    39     0x32dc6    0x1a592   IF <the> MOVEMENT <the> IS OBSTRUCTED THEN
 *    45     0x32dde    0x1a5be   IF REMOTE <the> SCANNER <the> IS
 *                                AVAILABLE THEN
 *    26     0x32d92    0x1a5e0   IF <the> SCANNER <the> IS LOCKED THEN
 *
 * A scan of the whole 0x30b90 text plus the 0x58f8 data finds each of the
 * three addresses exactly once, in its own optab slot and nowhere else.
 * So all three are pure optab leaves: no caller, no private helper, and
 * nothing in the reference graph that could bracket a file around them.
 * Each hands one truth value to simthen (0x19bcc, committed ifkey.c's
 * spelling for "take the THEN branch or step simpc past it", the helper
 * 46 sites in the image share) and does nothing else.
 *
 * MODULE BOUNDARIES.  These three open the positive IF block that
 * committed shlddwn.c, ifscan.c and ifrange.c continue, and shlddwn.c's
 * finding applies unchanged: the negative block 0x1a0da..0x1a268 is an
 * order-preserving subsequence of the positive block 0x1a592..0x1a97e, so
 * the two follow the editor's statement menu, not the alphabet, and no
 * break inside either block is evidence of a file boundary.  The evidence
 * here is positive rather than negative: the three functions' own negative
 * twins are the first two entries of that negative block, 0x1a0da (slot 8,
 * IF MOVEMENT IS NOT OBSTRUCTED) and 0x1a106 (slot 40, IF REMOTE SCANNER
 * IS UNAVAILABLE) -- IS LOCKED has no negated form, its place being taken
 * by the separate IS UNLOCKED statement at 0x1a6e8.  Concatenating this
 * module with shlddwn.c/ifscan.c is cheap if the parent wants it: same
 * flag set bar -@notcc and -@memarra and c068 -c, all three verified inert
 * here, and no .data to place.  The concatenation test is the parent's.
 *
 * THE STATE THEY READ.  The register numbers agree with the IBM port's
 * table (Omega_Python/omega_sim/config.py) everywhere the committed
 * modules have already checked it -- 4 SCANDAMAGE (ifscan.c, repops.c),
 * 38 REMOTESLEFT (launscn.c), 59 the lock word (scnlock.c) -- and the two
 * new ones are read off the same table:
 *   tr_reg[15] is OBSTACLEDIST, the third member of the OBSTACLE triple
 *      13/14/15 that sits where tnkdist.c's (X, Y, DIST) layout puts it,
 *      one triple above the ENEMY triple 9/10/11 that shlddwn.c's enmnear
 *      uses.  Movement is obstructed when that range is exactly 1, i.e.
 *      the obstacle is in the very next square -- distance 0 is "nothing
 *      sensed", the same convention tnkdist.c stores.
 *   tr_reg[4] is SCANDAMAGE and 100 the dead-system threshold, exactly as
 *      committed ifscan.c's scnfunc uses them; tr_part[4] is the scanner
 *      part choice, 0 when the tank was built without a scanner
 *      (batlset.c, crdok.c).
 *   tr_reg[38] is the remote-scanner count: committed launscn.c spends one
 *      of them and records that the only two opcodes that ask about it are
 *      this one and its twin at 0x1a106, both reading nothing but that
 *      byte.
 *   tr_reg[59] is OCPL's scanner lock word, scnlock.c's: the scan mode in
 *      its high nibble and the locked tank's number in its low one, zero
 *      when nothing is locked.
 *
 * scnlckd is ifscan.c's scnunlk negated, and the object agrees term for
 * term: IS UNLOCKED is `>= 100 || !tr_part[4] || !tr_reg[59]' with sge,
 * seq, seq and bne, IS LOCKED is `< 100 && tr_part[4] && tr_reg[59]' with
 * slt, sne, sne and beq over the same three bytes at the same offsets.
 * Writing it as De Morgan's `!(a || b || c)' gives 170 bytes and 21 words
 * differ, so the && really is written out.
 *
 * COINED HERE, all three from the statement the editor writes, the way
 * shlddwn.c, movshld.c and trnface.c coin theirs; no string in the binary
 * attests any of them.  All three are distinct inside Alcyon's seven
 * significant source characters, and nothing among the 595 function names
 * the 232 committed modules define begins with obstrct, remavl or scnlckd
 * (namecheck.py: no name hazards):
 *   obstrct 0x1a592 -- IF MOVEMENT IS OBSTRUCTED.
 *   remavl  0x1a5be -- IF REMOTE SCANNER IS AVAILABLE.  rem* and not scn*
 *      because the remote is a special item with its own count, not the
 *      turret scanner the scn* family reads.
 *   scnlckd 0x1a5e0 -- IF SCANNER IS LOCKED.  Not `scnlock', which is
 *      scnlock.c's own 0x1b8e8 LOCK SCANNER opcode, and not `unlscn',
 *      trnface.c's 0x1b7dc; it is the exact twin of ifscan.c's scnunlk
 *      0x1a6e8 and is spelled to pair with it.
 * NOT coined: simthen is ifkey.c's, curtnk trnface.c's and clrdest.c's,
 * and struct tnkrec is movshld.c's and rdbatl.c's unchanged.
 *
 * SHAPES THAT CARRY BYTES -- every one pinned by a measured difference,
 * not chosen:
 *   tr_reg[15] == 1        1 word differs as `!= 1' (57c0 seq for 56c0
 *                          sne) -- which is exactly the negative twin at
 *                          0x1a0da, whose 44 bytes differ from these in
 *                          that one word and nothing else
 *   tr_reg[4] < 100        2 words differ as `<= 99' (cmpi #99/sle)
 *   bare tr_reg[38]        4 bytes longer and 42 words differ as `!= 0':
 *                          the value form pushes ext.w of the byte with no
 *                          scc at all, which is shlddwn.c's shldup shape,
 *                          and the negative twin 0x1a106 is the same byte
 *                          with the seq the `== 0' form needs
 *   bare tr_part[4]        2 bytes longer, 16 words differ as `!= 0'
 *   bare tr_reg[59]        2 bytes longer, 9 words differ as `!= 0'
 *   a && b && c flat       2 bytes shorter and 16 words differ if the
 *                          second && is parenthesised as a && (b && c);
 *                          8 bytes longer and 21 differ as !(!a||!b||!c)
 *
 * BYTE-IDENTICAL: 162 bytes, and identical in all 162 once _simthen and
 * _curtnk are resolved from the object's own symbol table and relocation
 * stream and the eight external longwords patched in -- not merely
 * consistent with the mask.  The masked skeleton of the module occurs
 * exactly once in the 0x30b90 text, at 0x1a592, and so does each function
 * on its own: obstrct matches only 0x1a592, remavl only 0x1a5be and
 * scnlckd only 0x1a5e0.  The register subscript is an unmasked literal in
 * every one of them, which is what keeps remavl apart from the other
 * 34-byte simthen leaves.  No PINNED entry is needed.
 *
 * Flags: GRP26's baseline (c068 -s, optimize -r -x -a, as68 -j -k -q -r -m
 * -g) plus -@leaidx, the load half of curtnk->tr_reg[k] that shlddwn.c,
 * ifscan.c and trnface.c all carry; the store half -@memarra is not wanted
 * because nothing is stored.  Load-bearing, with the cost of dropping each
 * measured one at a time: c068 -s (49 words), c168 -v (54), -C (50), -E
 * (57), -H (9) and -@leaidx (20).  Everything else in the group is inert
 * here and kept only because the region shares it: c168 -p -i -b -k -y -z
 * -h -q -B -F -G -S -O -R -I, optimize -r -x -a and every one of as68's -j
 * -k -q -r -m -g -- so no forward branch in the module is width-sensitive,
 * dropping as68 -r changes nothing.  Adding shlddwn.c's -@notcc, ifscan.c's
 * -@memarra or ifscan.c's c068 -c each leaves all 162 bytes unchanged.
 */
#include "portab.h"

EXTERN VOID simthen();			/* 0x19bcc -- take the THEN branch or skip it */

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

/*
 * IF * MOVEMENT * IS OBSTRUCTED THEN -- opcode 39.  OBSTACLEDIST of 1 is
 * an obstacle in the next square; 0 means nothing was sensed at all.
 */
VOID obstrct()
{
	simthen(curtnk->tr_reg[15] == 1);
}

/*
 * IF REMOTE * SCANNER * IS AVAILABLE THEN -- opcode 45.  The count of
 * remotes still aboard, which launscn() spends one of.
 */
VOID remavl()
{
	simthen(curtnk->tr_reg[38]);
}

/*
 * IF * SCANNER * IS LOCKED THEN -- opcode 26.  A scanner has to be
 * fitted and alive before it can be holding a lock at all.
 */
VOID scnlckd()
{
	simthen(curtnk->tr_reg[4] < 100 && curtnk->tr_part[4]
		&& curtnk->tr_reg[59]);
}
