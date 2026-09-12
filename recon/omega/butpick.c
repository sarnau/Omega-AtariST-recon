/*
 * BUTPICK.C - which BUTTONS.DAT record the button panel has selected,
 * at 0x1cae6, 500 bytes.
 *
 * One link a6,#-2 frame between the rts at 0x1cae4 (buttop.c's butfld) and
 * the next link at 0x1ccda, and nothing else in the block: 0x1cae6..0x1ccda
 * is one function, and its single word local is the loop counter.
 *
 * butnext.c (0x1d7f2) already names it: `EXTERN BYTE *butpick();  0x1cae6 --
 * the selected record', and 0x1d802 is the only reference in the image.  It
 * hands back a two-byte header whose first byte butnext puts in syntype
 * (0x3927e) and whose second goes in synarg (0x39280), and it leaves synend
 * (0x36f24) pointing one past the record.
 *
 * The data is BUTTONS.DAT, the 2048-byte image butinit.c reads into butdata
 * (0x390aa) through the callback at 0x1c9f6 -- the literal "BUTTONS.DAT" is
 * at 0x33018, two bytes past "NEW_SYN.DAT".  Its layout is exactly what the
 * offsets in this function say: 226 four-byte entries, {UWORD code; UWORD
 * off;}, and then the token text at 904 = 226 * 4.  The shipped file agrees
 * -- entry 0 is {0, 0}, entry 1 is {0x1000, 14}, and the last entry with a
 * code is 147 -- so a record runs from text[off[i]] to text[off[i + 1]],
 * which is why the loop reads +2 and +6 off the same scaled index: +2 is
 * entry i's offset and +6 is entry i + 1's.
 *
 * butword (0x36f22) is the instruction the panel is assembling; its low two
 * bits are the field counter buttop.c's butfld returns and butinit.c's
 * butmode (0x36f28) holds.  That split is the whole of the search:
 *
 *   - 0x84A0 < butword < 0x84BA is the one family whose low bits are not a
 *     field counter.  0x1ced4, in butadd, tests the same window and adds the
 *     button value into butword instead of shifting it into a field, so in
 *     that window the code must match exactly and butmode is whatever the
 *     addition left behind.
 *   - everywhere else the low two bits are the counter, so the match is on
 *     butword & ~3 against the bucket [code[i] & ~3, code[i + 1] & ~3), and
 *     butword is then snapped to the entry's own code.
 *
 * Both arms end the same way -- butmode = butfld(butword), synend past the
 * record, return the record -- and that tail is written out twice because
 * the image has it twice.  0x7CC0 is not a code in the file; it is the
 * "nothing selected" word, and it and the fall-out of the loop both reset
 * the panel with butclr() (0x1caa2) and hand back record 0, text + 0, with
 * synend at text[off[1]] -- the second of those two is the `p->tab[1].off'
 * that compiles to a bare 6(a0) with no index.
 *
 * All the comparisons are unsigned (bls/bcc/bcs/bcc) because butword is
 * UWORD; the loop bound is signed (ble) because i is WORD.  The unbraced
 * `for' body's inner `if' with no else is what puts the skip-bra at 0x1cbd0
 * in front of the else arm.
 *
 * NOTHING IS COINED HERE.  butpick is butnext.c's name for this address;
 * butclr, butmode and butdata are butinit.c's; butfld is buttop.c's;
 * butword and synend were already committed.  butinit.c and buttop.c landed
 * during this round, so those four should be treated as provisional in the
 * same way their own files say.
 *
 * BYTE-IDENTICAL: 500 bytes, and identical in every one of them after all
 * six externals are resolved from the object's own symbol table and
 * relocation stream and the real addresses patched in -- not merely
 * consistent with the mask.  80 of the 250 words are masked; scanning the
 * whole text for the remaining skeleton finds exactly one address,
 * 0x1cae6, so no pinning is needed.
 *
 * FLAGS.  The group baseline plus five, and every one of the five is
 * measured by dropping it on its own:
 *   -@idxreg   the scaled subscript is an index register in the mode, not
 *              an ext.l/add.l/movea.l chain.  506/94 without it.
 *   -@ptrbase  butdata is a pointer variable, so its own base is one
 *              movea.l into a0 rather than a data register and a move
 *              across.  512/140 without it.
 *   -J         with -@cmpidx, the indexed word is compared in place:
 *              cmp.w 0(a0,d1.w),d0 at 0x1cb64.  502/133 without it.
 *   -@cmpidx   the other half of that pair.  502/138 without it.
 *   -@memarra  `butdata + 904' reaches an address register with a lea and
 *              is moved across, movea.l/lea/move.l, where the plain add
 *              renders move.l into the data register and add.l #904 on top
 *              of it.  Same 500 bytes without it, 24 mismatched words, all
 *              eight of those sites.
 *   -@scridx   the promoted offset word goes to the scratch d3 -- move.w
 *              6(a0,d1.w),d3 / and.l #$ffff,d3 / add.l d3,d0 -- which is
 *              ct_bopscrl's rule for an operand that is not addressable
 *              inline.  462/148 without it.  This is butnext.c's new flag
 *              this round; see the note below.
 * Of the baseline, -p, -y and -C are load-bearing; -v, -i, -b, -k, -z, -h,
 * -q, -B, -E, -F, -G, -H, -S, -O, -R and -I are all inert here, each
 * measured by dropping it.  c068 -s is inert (the frame is link a6,#-2
 * either way) and so are optimize's -r, -x and -a.  Every as68 flag is
 * inert: -j, -k, -q, -r, -m and -g dropped one at a time, an empty ASFLAGS
 * and -x all give the same 500 bytes.  (-n does not: 508 bytes.)
 *
 * -@scridx NEEDS ONE FIX TO REACH THIS MODULE.  Its skeleton ct_bopscri
 * descends the right operand with S_INDR, and smatch's S_INDR arm then
 * assumes the node under the INDR is an ADD of a base and a subscript.  Two
 * of this function's six promoted words have no subscript at all -- the
 * `off[1]' of the reset arms, which is 6(a0) -- and on those the arm reads
 * p->t_left of a SYMBOL node and c168 segfaults.  Guarding that block with
 * `p->t_op == ADD' and giving it an else that materialises the base and
 * renders REGOFF is all it takes; see toolchain.diff beside this file.  The
 * patch was measured against the whole committed corpus: 252 objects built
 * with their own Makefile flags, byte-identical to both the shared
 * toolchain's build and recon/build, 0 differ.
 */
#include "portab.h"

EXTERN VOID butclr();			/* 0x1caa2 -- butword = butmode = 0 */
EXTERN UWORD butfld();			/* 0x1cad4 -- butword & 3 */

EXTERN UWORD butword;			/* 0x36f22, the instruction being built */
EXTERN BYTE *synend;			/* 0x36f24, one past the token run */
EXTERN WORD butmode;			/* 0x36f28, butword & 3, the live field */
EXTERN BYTE *butdata;			/* 0x390aa, the BUTTONS.DAT image */

BYTE *butpick()
{
	WORD i;

	if (butword == 0x7CC0) {
		butclr();
		synend = butdata + 904 + *(UWORD *) (butdata + 6);
		return (butdata + 904);
	} else {
		for (i = 0; i <= 225; i++) {
			if (butword > 0x84A0 && butword < 0x84BA) {
				if (butword == *(UWORD *) (butdata + i * 4)) {
					butmode = butfld(butword);
					synend = butdata + 904 + *(UWORD *) (butdata + i * 4 + 6);
					return (butdata + 904 + *(UWORD *) (butdata + i * 4 + 2));
				}
			} else if ((butword & ~3) >= (*(UWORD *) (butdata + i * 4) & ~3)
				&& (butword & ~3) < (*(UWORD *) (butdata + i * 4 + 4) & ~3)) {
				butword = *(UWORD *) (butdata + i * 4);
				butmode = butfld(butword);
				synend = butdata + 904 + *(UWORD *) (butdata + i * 4 + 6);
				return (butdata + 904 + *(UWORD *) (butdata + i * 4 + 2));
			}
		}
	}
	butclr();
	synend = butdata + 904 + *(UWORD *) (butdata + 6);
	return (butdata + 904);
}
