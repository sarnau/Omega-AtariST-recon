/*
 * IFRANGE.C - three cybertank IF opcodes, at 0x1a7ea..0x1a8a2.
 *
 * Three link a6 frames and no tail gap: enmbeyd 0x1a7ea (66 bytes, link
 * a6,#0), trdfunc 0x1a82c (44, link a6,#0) and ifrel 0x1a858 (74, link
 * a6,#-4), 184 bytes in all, between the rts at 0x1a7e8 that closes the
 * IF ENEMY TANK IS WITHIN WEAPON RANGE opcode at 0x1a7aa and the link at
 * 0x1a8a2 that opens the IF <var> <rel> <var> + <n> opcode.  The object
 * emits neither .data nor .bss, so this code owns none of the
 * 0x3300c..0x3306f literal run and the adjacency argument does not arise;
 * it is also 6K below the bracketed 0x1ca24..0x1ddba file, so it bears on
 * that claim neither way.
 *
 * WHAT THEY ARE.  All three are entries in optab (0x32d2a), the 108-entry
 * table simexec.c dispatches through, and tools/opcodes.py renders
 * NEW_SYN.DAT through cmdtab to give the editor statement for each slot:
 *
 *      slot   address    the statement the editor writes
 *       72    0x1a7ea    IF <the> ENEMY TANK <is> IS BEYOND <the> WEAPON
 *                          RANGE THEN                        enmbeyd
 *       14    0x1a82c    IF <the> TANK TREADS <are> ARE FUNCTIONAL THEN
 *                                                            trdfunc
 *       64    0x1a858    IF <var> <rel> <n> THEN              ifrel
 *
 * The three optab longs are 0x32e4a, 0x32d62 and 0x32e2a, and no other
 * longword in the 0x30b90 text or the data segment holds any of the three
 * addresses -- the table is their only reference, which is what every
 * optab leaf looks like.  All three names are coined from those
 * statements, the way turntnk.c, trnface.c, movtank.c and repops.c take
 * theirs; nothing in the binary's strings attests them, and none of them
 * is the file's name.  They differ well inside Alcyon's seven significant
 * source characters (namecheck.py: no hazards), and none collides at
 * seven characters with any name the 232 committed modules define --
 * oprel below is the nearest, against repops.c's opret, and the two part
 * at the fifth character.
 *
 * Every one of the three is one call to simthen() (0x19bcc, ifkey.c's
 * spelling: take the THEN branch or step simpc past it) and nothing else.
 *
 * enmbeyd.  Register 11 is ENEMYDIST -- the Python port's variable table
 * for the IBM build has 0x0b ENEMYDIST, and the two opcodes that read it
 * here are exactly the WITHIN/BEYOND pair -- and 4 is the weapon's
 * maximum range in hectometers, the same 4 the port carries as
 * WEAPON_MAX_RANGE.  The test is `no enemy found, or further than four':
 * a zero distance means the scan found nothing, and that counts as beyond
 * range rather than as range zero.  It is a `||' and not two statements:
 * the original evaluates `== 0' into d0 with seq, tests that byte and
 * branches over the second half to the common `and.w #1,d0', which is the
 * short-circuit shape.  The first half is tested on the move.b's own
 * flags with no ext.w where the second widens before `cmp.w #4' -- the
 * `if (x==0) tests in place' rule, one operand of the `||' at a time.
 * `> 4' and not `>= 5': `>= 5' assembles sge against the original's sgt
 * and 5 against 4, two words wrong.  `curtnk->tr_reg[11] == 0' and
 * `!curtnk->tr_reg[11]' are byte-identical here, both 184 with nothing
 * unmasked, so the `==' is the reading and not a measurement.
 *
 * The complement of this function sits immediately above it at 0x1a7aa
 * (slot 71, IS WITHIN WEAPON RANGE) and is the same two reads of register
 * 11 against the same 4, assembled as `!(x == 0 || x <= 4)' -- sle where
 * this one has sgt and a closing sne.  That is the strongest single piece
 * of module evidence here; see BOUNDARIES below.
 *
 * trdfunc.  Register 24 is TREADDAMAGE, committed repops.c's reading for
 * REPAIR TREADS, and the damage registers run 0..100, so `< 100' is "the
 * treads still work".  The register is a signed char and the original
 * widens with ext.w before `cmp.w #100', which is what a BYTE array
 * element compared against an int gives.  The negative twin, slot 15 IF
 * TANK TREADS ARE NOT FUNCTIONAL, is 0x1a20e and is somebody else's
 * ground.
 *
 * ifrel is the generic comparison: IF <variable> <relational operator>
 * <value> THEN.  In NEW_SYN.DAT's operand classes ?b2 is a variable, ?b3
 * a relational operator and ?b0 a value, and this function reads them in
 * exactly that order -- opval() (0x18392, comlink.c's name for the
 * operand fetch) for the variable's value, then one raw byte straight off
 * simpc for the operator, then opval() again for the right-hand side.
 * The operator byte is NOT fetched through opval(): the original loads
 * simpc, bumps it with addq.l #1 into memory and reads the byte through
 * the saved pointer, which is `*simpc++'.
 *
 * The two locals are WORDs in declaration order -- v at -2, rel at -4,
 * link a6,#-4.  v has to be a local and cannot be folded into the call:
 * the first opval() runs before the simpc byte is read, and arguments
 * push right to left, so writing simthen(oprel(opval(), rel, opval()))
 * would order the two opval() calls the other way round.
 *
 * THE CAST IS LOAD-BEARING.  The original ext.w's oprel's result before
 * pushing it, and c068 does not honour a `char'-returning declaration --
 * `EXTERN BYTE oprel();' with no cast produces no ext.w and a 182-byte
 * function.  The widening comes from a source `(BYTE)' on the result,
 * which is ifkey.c's own idiom two hundred bytes away (`simthen((BYTE)
 * -1)') and reads as "simthen takes a BYTE".  So oprel is declared WORD
 * and the result is cast, and that is the only shape found that produces
 * these 184 bytes.
 *
 * COINED HERE:
 *   enmbeyd 0x1a7ea, trdfunc 0x1a82c, ifrel 0x1a858 -- from the three
 *          statements above, as described.
 *   oprel   0x18504 -- PROVISIONAL, and it names something outside this
 *          module: 184 bytes at 0x18504 that mask both its outer operands
 *          to 255 in place and switch on the middle one, case 0..5 giving
 *          seq / sne / slt / sgt / sge / sle and each `and.w #1' -- the
 *          six relational operators the editor's ?b3 class offers.  Its
 *          only three references in the whole 0x30b90 text are 0x1a88c,
 *          0x1a8e4 and 0x1a940, i.e. this file's ifrel and the two
 *          opcodes at 0x1a8a2 and 0x1a8fa that add and subtract before
 *          comparing -- so it is those three opcodes' private helper and
 *          belongs to whichever file owns 0x18504, which is 9K below this
 *          code beside opval 0x18392 and usefuel 0x185b4.  Reported as
 *          reference addresses, not merged.  `op' is turntnk.c's prefix
 *          for interpreter internals (opval 0x18392, opturn 0x18da0) and
 *          repops.c's for opret 0x1b17c, so oprel is "the relational
 *          operator" the way those are "the operand fetch" and "the
 *          RESUME opcode".
 * NOT coined: simthen 0x19bcc is committed ifkey.c's, opval 0x18392 is
 * comlink.c's and turntnk.c's, curtnk 0x36eea is batlset.c's and simpc
 * 0x36efe is simexec.c's (BYTE *, spelled as those files define them).
 * struct tnkrec is movtank.c's, unchanged.
 *
 * BOUNDARIES.  The alphabetical order of the handlers breaks at 0x1a788:
 * 0x1a740 and 0x1a766 are IF SHIELD IS DOWN / IS UP and 0x1a788 is IF
 * ENEMY TANK WAS FOUND, so a file starts at 0x1a788.  From there to
 * 0x1a982 (JAM SCANNER SIGNAL, where a fresh alphabetical run J, L...
 * begins at 0x1a982 and 0x1aa02) nothing is in alphabetical order at all
 * -- ENEMY TANK WAS FOUND, ENEMY TANK IS WITHIN, ENEMY TANK IS BEYOND,
 * TANK TREADS ARE FUNCTIONAL, the three <rel> opcodes, WEAPON IS
 * FUNCTIONAL -- which is the signature of a later-added file, the same
 * reading the brief gives the IF LAST KEY pair at 0x1afe2/0x1affc.  So
 * the likely file is 0x1a788..0x1a982, eight functions and 506 bytes, of
 * which this 184 is the middle three; 0x1a7aa is enmbeyd's exact
 * complement and 0x1a8a2/0x1a8fa are ifrel with an add and a subtract
 * spliced in, and all four share this file's externals.  This module does
 * not declare that merge -- the reference addresses are reported and the
 * concatenation test is the parent's.
 *
 * No string literals are referenced.
 *
 * BYTE-IDENTICAL: 184 bytes, and identical in all 184 after every one of
 * the twelve external references (three _curtnk, two _simpc, two _opval,
 * one _oprel, three _simthen) is resolved from the object's own symbol
 * table and relocation stream and the longwords patched in -- not merely
 * consistent with the mask.  The masked skeleton of the module occurs
 * exactly once in the 0x30b90 text, at 0x1a7ea, and so does each function
 * on its own: enmbeyd matches only 0x1a7ea, trdfunc only 0x1a82c and
 * ifrel only 0x1a858.  No PINNED entry is needed for any of them.
 *
 * Flags: GRP26's base (c068 -s, optimize -r -x -a, as68 -j -k -q -r -m -g)
 * with repops.c's and trnface.c's -@leaidx -@memarra.  Load-bearing, by a
 * drop-one test on every flag in all four lists: c068 -s (44 mismatches
 * without it), -v (63), -h (5), -C (59), -E (54) and -@leaidx (12).
 * -@memarra is inert here -- there is no store to tr_reg in this file,
 * only loads -- and is kept because every neighbouring module carries it.
 * -p -i -b -k -y -z -q -B -F -G -H -S -O -R -I are inert, as are all three
 * optimize flags, all six as68 flags (nothing branches far enough forward
 * to matter) and adding as68 -x.
 */
#include "portab.h"

EXTERN VOID simthen();			/* 0x19bcc -- take the THEN branch, or skip it */
EXTERN WORD opval();			/* 0x18392 -- one p-code operand */
EXTERN WORD oprel();			/* 0x18504 -- apply one relational operator */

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
EXTERN BYTE *simpc;			/* 0x36efe -- its program counter */

/*
 * IF * ENEMY TANK * IS BEYOND * WEAPON RANGE THEN -- opcode 72.
 */
VOID enmbeyd()
{
	simthen(curtnk->tr_reg[11] == 0 || curtnk->tr_reg[11] > 4);
}

/*
 * IF * TANK TREADS * ARE FUNCTIONAL THEN -- opcode 14.
 */
VOID trdfunc()
{
	simthen(curtnk->tr_reg[24] < 100);
}

/*
 * IF <var> <rel> <n> THEN -- opcode 64.
 */
VOID ifrel()
{
	WORD	v;
	WORD	rel;

	v = opval();
	rel = *simpc++;
	simthen((BYTE) oprel(v, rel, opval()));
}
