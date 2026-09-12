/*
 * REPAIR.C - the five REPAIR opcodes and RESUME, at 0x1b118..0x1b1ba.
 *
 * Six link a6 frames and no tail gap: five 20-byte forwarders at 0x1b118,
 * 0x1b12c, 0x1b140, 0x1b154 and 0x1b168, then 62 bytes at 0x1b17c, 162 in
 * all, between the rts at 0x1b116 and the link at 0x1b1ba.  The object's
 * data and bss are both empty, so this module owns none of the
 * 0x3300c..0x3306f literal run and that argument does not arise here --
 * nor does it bear on the "one file owning 0x3300c..0x3306f and text from
 * 0x1ca24 to 0x1ddba" bracket, which starts 6.4K above this code.
 *
 * WHAT THEY ARE.  All six are entries in the 108-entry opcode table at
 * 0x32d2a that simexec.c dispatches through, and tools/opcodes.py reads
 * their statements straight out of NEW_SYN.DAT and cmdtab:
 *
 *      table slot   address    the statement the editor writes
 *          82       0x1b118    REPAIR ARMOR
 *          81       0x1b12c    REPAIR INTERNAL
 *          84       0x1b140    REPAIR SCANNER
 *          83       0x1b154    REPAIR TREADS
 *          85       0x1b168    REPAIR WEAPON
 *          51       0x1b17c    RESUME
 *
 * The table slot for each is the long at 0x32e72, 0x32e6e, 0x32e7a,
 * 0x32e76, 0x32e7e and 0x32df6, and no other word in text or data holds
 * any of these six addresses -- so apart from RESUME (below) the opcode
 * table is their only reference and they are reached only from there.
 *
 * The five repair statements are laid out in alphabetical order of the
 * word after REPAIR -- ARMOR, INTERNAL, SCANNER, TREADS, WEAPON -- which
 * is not the order of their opcode numbers (82, 81, 84, 83, 85).  The
 * opcode table is sorted by nothing; the text is sorted the way somebody
 * typed the file.  Each is `repair(k);' and nothing else, with k the
 * damage register the statement names.
 *
 * THE REGISTER NUMBERS.  25, 17, 4, 24 and 28 are ARMORDAMAGE,
 * INTDAMAGE, SCANDAMAGE, TREADDAMAGE and WEAPDAMAGE, and the kit counter
 * repair() spends is 37, KITSLEFT.  Two independent readings agree: the
 * IBM build's variable table (Omega_Python/omega_sim/config.py 0x04
 * SCANDAMAGE, 0x11 INTDAMAGE, 0x18 TREADDAMAGE, 0x19 ARMORDAMAGE, 0x1C
 * WEAPDAMAGE, 0x25 KITSLEFT), and the five rows of the hit-damage table
 * at 0x42f7e, which are in the order armor, internal, treads, scanner,
 * weapon -- the same five systems, no more and no fewer.
 *
 * RESUME pops the tank's own call stack.  DO (opcode 50, 0x19b70) pushes
 * the return address into tr_seg[tr_depth++]; this undoes it.  At depth 0
 * it does nothing at all, and the opcode-0 handler at 0x1b1ba -- the
 * fall-off-the-end case -- is what turns that into a restart: it calls
 * this function when tr_depth is set and otherwise points simpc at
 * tr_mem, the top of the tank's program.  tr_seg holds LONGs that
 * rdbatl.c has already converted from file offsets to real pointers.
 *
 * COINED HERE, all six after the statement the editor writes and none
 * after the file:
 *   reparmr 0x1b118, repintl 0x1b12c, repscan 0x1b140, reptred 0x1b154,
 *   repweap 0x1b168 -- REPAIR ARMOR / INTERNAL / SCANNER / TREADS /
 *          WEAPON.  Alcyon keeps seven source characters and all five
 *          differ inside that (namecheck.py: no hazards).
 *   opret 0x1b17c -- the RESUME opcode.  It cannot be `resume': that
 *          name is already taken by committed resume.c at 0x1f268, and
 *          two globals spelled the same would be one symbol.  `op' is
 *          turntnk.c's prefix for interpreter internals (opval 0x18392,
 *          opturn 0x18da0), so opret is "the RESUME opcode" the way
 *          those are "the operand fetch" and "the turn body".
 * NOT coined: curtnk 0x36eea is batlset.c's and simpc 0x36efe is
 * simexec.c's (BYTE *, spelled as that file defines it); struct tnkrec is
 * batlset.c's with simexec.c's BYTE *tr_pc and tr_wait, unchanged.
 *   repair 0x1b06a is PROVISIONAL and names something outside this
 *          module: 50 bytes of the REPAIR body, `if (tr_reg[37] &&
 *          tr_reg[k]) { tr_reg[37]--; tr_reg[k] = max(tr_reg[k] -
 *          rand(16) - rand(16) - 5, 0); tr_wait = 60; usefuel();
 *          usefuel(); }'.  Its five call sites in the whole 0x30b90 text
 *          are 0x1b120, 0x1b134, 0x1b148, 0x1b15c and 0x1b170 -- the five
 *          functions here and nothing else -- so it is their private
 *          helper and belongs to whichever file owns 0x1b06a.  Likewise
 *          opret's only caller in the image is 0x1b1ca, inside the
 *          opcode-0 handler at 0x1b1ba directly below.  Both are reported
 *          as reference addresses, not merged here.
 *
 * SHAPES THAT CARRY BYTES.  `if (curtnk->tr_depth)' and not `if
 * (curtnk->tr_depth != 0)' or a copy into a local: the original tests the
 * move.b in place with no ext.w, where scnlock.c's `lock = tr_reg[59]; if
 * (lock)' widens first.  `curtnk->tr_depth--' is its own statement and
 * not folded into the subscript: the original does subq.b #1,69(a0) into
 * memory and then re-loads curtnk and re-reads the byte for the index,
 * three separate move.l 0x36eea,a0 in four instructions.  The five
 * constants go out as move.w #k,-(sp), so repair's parameter is a WORD.
 *
 * BYTE-IDENTICAL: 162 bytes, and identical in all 162 after every one of
 * the ten external references (five _repair, four _curtnk, one _simpc) is
 * resolved from the object's own symbol table and relocation stream and
 * patched in -- not merely consistent with the mask.  The module's masked
 * skeleton occurs exactly once in the 0x30b90 text, at 0x1b118, so no
 * PINNED entry is needed.  Per function it is 1, 2, 1, 1, 1 and 1 match:
 * repintl's second is 0x2c19e, an unrelated library forwarder that also
 * pushes 17.  With the pushed constant masked as well the 20-byte shape
 * matches seven addresses, so a one-function file here would need pinning.
 *
 * Flags: GRP24's base (c068 -s, optimize -r -x -a, as68 -j -k -q -r -m -g)
 * plus -@leaidx and -@memarra, trnface.c's pair.  Only -@memarra is load-
 * bearing -- it is what puts lea 36(a0),a0 in front of the scaled index
 * instead of adda.l #36,a0 and a second address register; without it the
 * tr_seg fetch costs three extra words and 14 mismatches.  -@leaidx is
 * inert here and kept only because the neighbouring files carry it.
 * Dropping -p (14), -v (19), -h (17), -C (6) or c068's -s (51) breaks the
 * module; -i -b -k -y -z -q -B -E -F -G -H -S -O -R -I are inert, as are
 * as68's -r (nothing forward-branches far enough to matter) and adding
 * as68 -x, and optimize's -x and -a.
 */
#include "portab.h"

EXTERN VOID repair();			/* 0x1b06a -- spend a kit on one system */

/*
 * The cybertank record, batlset.c's, with simexec.c's tr_pc and tr_wait.
 */
struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 -- one index into parts[i] per choice */
	BYTE	tr_spcl[9];		/* 14 -- one flag per special item */
	BYTE	tr_pad23[9];		/* 23 */
	BYTE	*tr_pc;			/* 32 -- where this tank's program stands */
	LONG	tr_seg[8];		/* 36 -- the DO return stack */
	BYTE	tr_wait;		/* 68 -- cycles still owed for the last opcode */
	BYTE	tr_depth;		/* 69 -- how deep the DO nesting goes */
	BYTE	tr_reg[98];		/* 70 -- INVGet's register file */
	BYTE	tr_mem[2];		/* 168 -- the code and data area */
};

EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the tank now running */
EXTERN BYTE *simpc;			/* 0x36efe -- its program counter */

/*
 * REPAIR ARMOR -- opcode 82.
 */
VOID reparmr()
{
	repair(25);
}

/*
 * REPAIR INTERNAL -- opcode 81.
 */
VOID repintl()
{
	repair(17);
}

/*
 * REPAIR SCANNER -- opcode 84.
 */
VOID repscan()
{
	repair(4);
}

/*
 * REPAIR TREADS -- opcode 83.
 */
VOID reptred()
{
	repair(24);
}

/*
 * REPAIR WEAPON -- opcode 85.
 */
VOID repweap()
{
	repair(28);
}

/*
 * RESUME -- opcode 51.  Undo one DO.
 */
VOID opret()
{
	if (curtnk->tr_depth) {
		curtnk->tr_depth--;
		simpc = curtnk->tr_seg[curtnk->tr_depth];
	}
}
