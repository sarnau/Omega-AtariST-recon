/*
 * OPROT.C - the two heading movers the cybertank interpreter shares, at
 * 0x18d26..0x18e22.
 *
 * Two link a6,#0 frames and no tail gap: oprot 0x18d26 (122) and opturn
 * 0x18da0 (130), 252 bytes, between the rts at 0x18d24 (the tail of the
 * function ending 0x18d1e/unlk/rts) and the link a6,#-32 at 0x18e22, which
 * is doscan.  No .data and no .bss, so this module owns none of any literal
 * run and the adjacency argument -- which three agents have already called
 * unreliable in this region -- does not arise.
 *
 * BOTH NAMES ARE COMMITTED, NOT COINED.  rotscn.c and rotface.c each declare
 * `EXTERN VOID oprot();' against 0x18d26 and turntnk.c declares
 * `EXTERN VOID opturn();' against 0x18da0, and turntnk.c coined opturn with
 * the note that "its scanner twin at 0x18d26 wants the matching name when
 * that half is reconstructed", which rotscn.c and rotface.c then took up.
 * Spelled here exactly as those three files spell them; nothing in this file
 * is a new name.  tnkrot 0x20f16 and tnkturn 0x20ff0 are committed
 * tnkturn.c's, usefuel 0x185b4 is launscn.c's (and six other files'), curtnk
 * 0x36eea is batlset.c's and simcur 0x36f02 is launscn.c's.  struct tnkrec
 * is batlset.c's/turntnk.c's, verbatim.
 *
 * WHAT THEY ARE.  Neither is an optab leaf: 0x32d2a is in .data (text ends
 * at 0x30b90) and a scan of text+data for the two longwords finds only jsr
 * operands, five apiece and all of them outside these 252 bytes --
 *
 *   oprot   0x196bc (ALIGN SCANNER WITH TANK, the twin of 0x1969a) and
 *           0x1b208, 0x1b234, 0x1b24c inside committed rotscn.c's
 *           rotlft/rotrgt/rotdir, 0x1b292 inside committed rotface.c's rotxy
 *   opturn  0x1969a and 0x1b6ba, 0x1b6e6, 0x1b6fe inside committed
 *           turntnk.c's turnlft/turnrgt/turndir, 0x1b744 in its turnxy
 *
 * -- so neither is the other's private helper and neither is a private
 * helper of any committed neighbour; each is a shared body with five
 * callers, which is what makes the pair a module of its own rather than a
 * tail of something above.  Each half's callers lie entirely in its own
 * half's opcode run, the perfect symmetry rotscn.c and turntnk.c describe.
 *
 * Each takes the heading the opcode worked out, charges the tank 16 cycles
 * whatever happens, refuses the swing if the moving part is destroyed or was
 * never bought or the tank is out of fuel, and otherwise burns a unit of
 * fuel, wraps the heading into 0..7, animates the move through tnkrot() /
 * tnkturn(), and writes the heading back into the live tank's own register
 * file.  The three gate bytes are read straight off committed sources:
 *   tr_reg[24] / tr_part[2]  the treads and the chassis part -- tnkmove.c's
 *          own refusal test, `curtnk->tr_reg[24] >= 100 || !curtnk->
 *          tr_part[2]', and ifscan.c quotes the same pair.  opturn's.
 *   tr_reg[28] / tr_part[3]  the weapon condition and the weapon part --
 *          fireops.c's ("damaged (register 28 >= 100), absent (tr_part[3]
 *          == 0)"), ifops.c's and lokscan.c's.  oprot's.
 *   tr_reg[18]  FUELLEVEL, batlset.c's (`tr_reg[18] = tr_part[1] * 10') and
 *          movshld.c's and simexec.c's.
 * That oprot gates on the WEAPON and not on the scanner (tr_reg[4] /
 * tr_part[4], ifscan.c's pair) is a real reading of the bytes and worth
 * recording: what 0x18d26 swings is the turret, which carries the gun, and
 * fireops.c fires along tr_reg[1] -- the same register oprot writes -- so
 * the scanner heading and the gun heading are one thing and the turret is
 * dead when the weapon is.  tnkrot() INVSets 62 on top of that, the turret
 * facing tnkturn.c caches in tnkdir.
 *
 * THE TWO ARE NEAR-TWINS, and differ in exactly four things: the damage
 * register (28 / 24), the part index (3 / 2), the mover (tnkrot(simcur, dir)
 * / tnkturn(simcur, dir, (BYTE) -1)) and the register written back (1 / 19).
 * This file was built as rotscn.c and turntnk.c were, one function adapted
 * into the other.
 *
 * SHAPES THAT CARRY BYTES, each measured by compiling the alternative:
 *   dir &= 7                12 bytes longer and 76 words differ as
 *                           `dir = dir & 7' (move/and/move through d0
 *                           instead of andi.w #7,8(a6) in place)
 *   the mask BEFORE usefuel()   8 differ if the two statements are swapped
 *   tr_reg[28] < 100        4 differ as `<= 99' (cmpi #99 / ble)
 *   (BYTE) -1               19 differ as TRUE and 18 as a plain -1 -- the
 *                           original builds it move.b #-1,d0 / ext.w / push,
 *                           which is tnkturn.c's third argument exactly and
 *                           the reason -W is on
 *   the two gate bytes read bare      the part and the fuel tests are move.b
 *                           / beq with no ext.w, so both are BYTE truth
 *                           values; only the `< 100' relational widens
 * UNDECIDABLE FROM THE BYTES, and said so rather than asserted: the guard is
 * byte-identical written either way round -- `if (a < 100 && b && c) { ... }'
 * as below, or tnkmove.c's `if (a >= 100 || !b || !c) return;' followed by
 * the four statements unindented.  Both compile to the same 252 bytes with
 * the same three branches to the unlk.  The positive form is kept because
 * launscn.c, movshld.c and ifscan.c spell the positive gate that way in this
 * same opcode layer; the negative form is tnkmove.c's and is equally
 * defensible.
 *
 * BYTE-IDENTICAL: 252 bytes, and identical in ALL 252 with nothing masked
 * once the sixteen external references are resolved from the object's own
 * symbol table and relocation stream (_curtnk x10, _usefuel x2, _simcur x2,
 * _tnkrot, _tnkturn) and the real addresses patched in.  The masked skeleton
 * of the whole module occurs exactly once in the 0x30b90 text, at 0x18d26;
 * so does oprot's alone (122 bytes, 1 hit) and opturn's alone (130 bytes,
 * 1 hit).  No PINNED entry is needed for either.
 *
 * FLAGS: the round's base set plus -W, -@leaidx and -@memarra.  Load-bearing
 * by dropping each flag in turn and re-verifying -- c168 -v -b -C -B -E -W
 * -@leaidx -@memarra and c068 -s.  -@leaidx is turntnk.c's and rotface.c's,
 * for the lea of the 70-byte member offset in front of the constant
 * subscript; -@memarra is clrdest.c's and rotscn.c's, for the store half of
 * curtnk->tr_reg[k]; -W is tnkturn.c's own, for the (BYTE) -1.  Every other
 * flag in CGFLAGS, every flag in ASFLAGS (-j -k -q -r -m -g) and all three
 * OPTFLAGS are inert here and are kept only because the region shares them.
 */
#include "portab.h"

EXTERN VOID usefuel();			/* 0x185b4 -- burn one unit of fuel */
EXTERN VOID tnkrot();			/* 0x20f16 -- animate the turret round */
EXTERN VOID tnkturn();			/* 0x20ff0 -- animate the chassis round */

/*
 * The cybertank record, 170 bytes -- batlset.c's, unchanged.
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

EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the tank being run */
EXTERN WORD simcur;			/* 0x36f02 -- its number */

/*
 * Swing the scanner (and with it the gun) round to a heading.  The five
 * ROTATE SCANNER opcodes reach it: rotlft, rotrgt, rotdir, rotxy and the
 * ALIGN at 0x196bc.
 */
VOID oprot(dir)
WORD dir;
{
	curtnk->tr_wait = 16;
	if (curtnk->tr_reg[28] < 100 && curtnk->tr_part[3]
	    && curtnk->tr_reg[18]) {
		dir &= 7;
		usefuel();
		tnkrot(simcur, dir);
		curtnk->tr_reg[1] = dir;
	}
}

/*
 * Swing the chassis round to a heading, bringing the turret with it.  The
 * five TURN TANK opcodes reach it: turnlft, turnrgt, turndir, turnxy and
 * the ALIGN at 0x1969a.
 */
VOID opturn(dir)
WORD dir;
{
	curtnk->tr_wait = 16;
	if (curtnk->tr_reg[24] < 100 && curtnk->tr_part[2]
	    && curtnk->tr_reg[18]) {
		dir &= 7;
		usefuel();
		tnkturn(simcur, dir, (BYTE) -1);
		curtnk->tr_reg[19] = dir;
	}
}
