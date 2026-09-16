/*
 * SNDPLAY.C - the sound effect player, at 0x2f15e.
 *
 * Game code rather than library, and the first module below the ctype cluster.
 * It takes a repeat count and then a variadic run of four-word entries --
 * group index, start offset, duration, channel count -- ending at a negative
 * group index.  Each entry's sample is looked up, its two-byte rate turned into
 * a YM2149 timer period, its four-byte length read, and the offset and duration
 * applied in units of rate/200 bytes.  Then the whole table is played through,
 * count times, stopping early on a mouse click or a key.
 *
 * The frame is exactly the locals, so this module carries no argument slot and
 * takes -s, like ctype below it; startup.c above it does carry one.  The call
 * to the abort check is followed straight by a beq with no tst, which is -v's
 * flags rule, and the ten-byte stack cleanups come out as lea, which is -k.
 *
 * BYTE-IDENTICAL: 642 bytes.  Flags: -s -p -v -i -b -k -y -z -h -C -q -u -B,
 * optimize -x -r, as68 -k -q.  This is the first module from OMEGA.PRG's
 * newer cluster -- game code rather than library -- and the nine differences
 * that separated it from the original are below, each reproduced on its own
 * with a three-line control before anything was changed for it:
 *
 *   1. Indexed frame array.  Fixed in all three forms -- load, store and
 *      address -- by c168 -p: the scaled index stays in a data register and
 *      the access is d(An,Dn.w), through loadexpr for a load, fe_assign's
 *      ctasg05v for a store, and a pea for &tbl[i].m.
 *      A fourth arm, ct14dv, covers a load reached through a skeleton
 *      rather than through loadexpr; it drops ct14d's clr, which is
 *      redundant for a word-sized load.
 *      A fifth, in loadexpr's tail, keeps a word-sized field out of a push
 *      straight from memory: nowhere in OMEGA.PRG is a word pushed from a
 *      frame array, though 17 are pushed from static ones.
 *   2. UWORD widened to ULONG.  Fixed by c168 -y, at both of the idioms this
 *      has: fr_itl's ctitl02 for an addressable source, and OUTUEXT for a
 *      value already in a register.  Every site in this module is the second.
 *   3. The ldiv and lmul runtime helpers.  Fixed by c168 -z: the result comes
 *      off the caller's own argument slot with movel (sp)+.  The other four
 *      bytes are discarded only after the divide helper at 0x30a82, which
 *      returns with a plain rts; the multiply helpers at 0x30af4 and 0x30b4e
 *      end movel (sp)+,(sp) and drop that slot themselves, so ctbop12m omits
 *      the POP4 for them.
 *      -z also carries the operand order: both operands go into registers
 *      before either is pushed, which is what puts the constant in a
 *      register rather than in an addl immediate.
 *   4. Postfix ++ in a call argument.  Fixed by c168 -h, which leaves the node
 *      in the tree for fr_postop instead of pruning it into scodegen's
 *      deferred list.  The site matches; see OMEGA.md for a count that went
 *      the wrong way and is not yet explained.
 *   5. &frameobj assigned to a pointer.  Fixed by fe_assign's ctasg18v, whose
 *      RIGHT carries the new S_AOK modifier: the lea's address register is
 *      the source of a move to memory, which the 68000 takes directly, so it
 *      is adopted as CR instead of being copied into a data register.  The
 *      copy came from codegen's own ADDR arm, not from CR being data-only.
 *      The mirror case -- the lea as the added operand of a binop -- is
 *      ctbop06a, applied once cause 7 stopped it firing on the compound
 *      assignments.  See OMEGA.md.
 *   6. Operand order in a register binop.  Fixed by c168 -q, whose ctbop06v
 *      evaluates the right operand before the left -- which is what puts a
 *      constant left operand after the right's code rather than before it.
 *      Its RIGHT also carries S_CVT, so an INT2L over a UWORD is compiled as
 *      the word it is and the skeleton's own EXRLN widens it, putting the
 *      mask after the constant load where the original has it.
 *   7. In-place op=.  Fixed by c168 -u: the original leaves ++ and -- as an
 *      addq on memory but unfolds a compound assignment into a load, an
 *      operate and a store.  Both reach fe_eqop's ctasg09, and the operator
 *      tells them apart -- POSTINC against EQADD -- so the earlier note that
 *      canon had collapsed the two was wrong.  cteop10v does the same for an
 *      indexed destination, compiling the address twice as the original does,
 *      with the scaled index in a different data register each time.
 *   8. Assigning a helper result to t[i].m.  Fixed by fe_assign's ctasg23v:
 *      ctasg23 pushes the value and pops it into memory, and OMEGA.PRG has no
 *      such store anywhere -- of its 80 stack pops, 70 go into a register and
 *      none through an address register.  The value stays in CR and the
 *      destination is the -p indexed store.
 *   9. The scratch address register.  Fixed by c168 -B: the newer cluster
 *      uses a0 whatever data register the value lands in, where the older
 *      one pairs them.  In OMEGA.PRG a moveal into an address register
 *      feeding a load into d1 is a0 at all 44 sites at 0x2f286 and below,
 *      and a1 at all five from 0x2fc42 up -- the cluster boundary, with this
 *      function's own site the last of the 44.  The corpus confirms the
 *      older behaviour, which is why -B is off by default.
 *
 * Two things here are the source rather than a flag.
 *
 * The braces on the two `break' statements are not decoration.  c068's stmt.c
 * takes an "easy goto" shortcut when the body of an if is a bare break, goto,
 * continue or return, branching straight to the exit label; a brace defeats
 * the keyword peek and gives the branch-over-a-branch the original has.  The
 * shortcut is present in Origin's revision too -- 154 conditional branches in
 * OMEGA.PRG reach an epilogue in one hop -- so this is not a compiler
 * difference.
 *
 * The casts on `unit' are load-bearing.  outextend zero-extends only when the
 * source type is unsigned, and the two uses disagree: *ap * unit is a signed
 * word multiply, while (ULONG) *ap * unit zero-extends both operands for the
 * long helper.  No single declaration does both.  The object cannot say which
 * spelling was written -- `UWORD unit' with a (WORD) cast at the first site
 * compiles to the same bytes -- so this one is a judgement, and OMEGA.md
 * records the alternatives.
 */
#include "portab.h"

#define NSND	25

typedef struct {
	ULONG size;
	UWORD speed;
	BYTE *data;
	BYTE count;
} SNDENT;

EXTERN BYTE *group_get_ptr();			/* 0x0458e */
EXTERN VOID memmove_src2dest();			/* 0x30894 */
EXTERN VOID snd_mute_all();			/* 0x2ae8c */
EXTERN VOID snd_keyclick_off();			/* 0x2ae7a */
EXTERN VOID snd_set_register();			/* 0x2ade4 */
EXTERN VOID snd_do_playback();			/* 0x2e546 */
EXTERN WORD kbchk();			/* 0x15732 */

VOID play_sound_effect(count)
WORD count;
{
	SNDENT tbl[NSND];
	ULONG period;
	WORD *ap;
	BYTE *src;
	WORD i;
	WORD k;
	WORD j;
	WORD unit;

	ap = &count;
	ap++;
	i = 0;
	while (*ap >= 0 && i <= NSND) {
		src = group_get_ptr(*ap++);
		memmove_src2dest(src, &tbl[i].speed, 2);
		unit = tbl[i].speed / 200;
		period = (614400L + (tbl[i].speed >> 1)) / tbl[i].speed;
		tbl[i].speed = (UWORD) period;
		src += 2;
		memmove_src2dest(src, &tbl[i].size, 4);
		tbl[i].data = src + 4;
		if (*ap > 0)
			tbl[i].data += *ap * unit;
		ap++;
		if (*ap > 0)
			tbl[i].size = (ULONG) (UWORD) *ap * (UWORD) unit;
		ap++;
		tbl[i].count = *ap++;
		i++;
	}
	snd_mute_all();
	snd_keyclick_off();
	snd_set_register(255, 135);
	for (j = 0; j < count; j++) {
		for (k = 0; k < i; k++) {
			snd_do_playback(tbl[k].data, (WORD) tbl[k].size,
					tbl[k].speed, tbl[k].count);
			if (kbchk()) {
				break;
			}
		}
		if (kbchk()) {
			break;
		}
	}
	snd_mute_all();
	snd_set_register(248, 135);
}
