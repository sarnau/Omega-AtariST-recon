/*
 * RDTNK.C - the .TNK/.TN read callback, at 0x1e4b2.
 *
 * 254 bytes, one link a6,#-8 frame, no tail gap: 0x1e4b0 is the rts of the
 * function before it and 0x1e5b0 is simid's link.
 *
 * WHAT IT IS.  A registered file callback, not dead code and not a jump-table
 * target.  A word-aligned scan of the whole image (text 0x30b90 + data
 * 0x58f8) for 0x0001e4b2 as a longword finds exactly two hits, 0x1f388 and
 * 0x1f3ea, and both are `pea 0x1e4b2' operands inside the resume routine at
 * 0x1f268:
 *	0x1f386  fileact(2, path, 0, rdtnk, (BYTE) -1)     ext "TNK"
 *	0x1f3e8  fileproc(1, name, 0, rdtnk)               ext "TN"
 * There is no c068 -T clamp-and-word table anywhere near it, and no other
 * longword or jsr reaches it.  So the signature comes from the dispatcher,
 * exactly as rdfld.c documents for the fileact family: BOOLEAN f(WORD fh).
 *
 * WHAT IT DOES.  Each tank's working image lives in a variable-length block
 * inside the bump-allocated arena whose base is the LONG at 0x390b2; the
 * LONG array at 0x39230 holds the start of every block, so entry i+1 is
 * also the end of block i, which is why tnkend below is declared as a
 * second array at 0x39234 rather than written tnkptr[t + 1]: the image has
 * `lea 0x39234' and rdbatl names the same symbol.  The block is
 * a 168-byte header followed by the tank's AI program.
 *
 * A .TNK/.TN file is a 128-byte header plus that program.  The total file
 * size sits at file offset 16 as a LITTLE-endian word -- BUSTER.TN is 306
 * bytes and carries 32 01 there, USER/VIPER.TNK is 269 and carries 0d 01 --
 * so the two bytes are read one at a time and put together by hand, and the
 * 128 taken back off is the program length.  If the block the arena laid out
 * for this tank is not exactly that long (168 + len, rounded up to even), the
 * file no longer matches the tank the saved simulation was built around, and
 * the routine says so and fails.  Otherwise it seeks to 128 and reads the
 * program in behind the header.
 *
 * The complaint is the image's own text at 0x33176, 0x3318c, 0x3319c and
 * 0x331a8: "The tank has changed" / "since the file" / "was saved." / "Any
 * stroke to cancel."  msgwait takes the four lines in that order.
 *
 * The sibling loader ldtnk at 0x1e1fc extracts the same field from its own copy of
 * the header with the identical instruction sequence (0x1e2bc..0x1e2d4) and
 * lays the block out with the same `+ 170 - 2 + len' rounding at 0x1e320.
 *
 * NAMES COINED HERE.  Nothing in the committed sources names any of these and
 * no string in the image attests them, so all three are derived from the call
 * sites:
 *   rdtnk   0x1e4b2  the fileact callback for the "TNK"/"TN" extensions, in
 *                    the rdsim/rdfld/rdstat/rdnsyn family and named the same
 *                    way.  No collision: rdtnk, tnkfnd and tnkptr appear
 *                    nowhere in recon/omega.
 *   tnkfnd  0x36f2a  the WORD the loaders walk the roster with -- clrtnks.c
 *                    already describes it as the tanks-found counter that
 *                    0x1e692 compares against numtank, and 0x1f268 uses it
 *                    as the loop variable of exactly that walk.
 *   tnkptr  0x39230  the LONG array of block starts.
 * Fseek (0x2f8ca) needed no name: gemdos.c already defines it, one of the
 * declarations the brief's address-keyed scan misses.  Its body is
 * link/move.w 14(a6),(sp)/push handle/push offset/push #66/jsr 0x44, i.e.
 * GEMDOS 0x42, and 0x2f8ea behind it is gemdos.c's Fseek128.
 *
 * PINNING IS NOT REQUIRED.  30 of the object's 127 words are masked by the
 * relocation stream; scanning the whole text for the remaining skeleton finds
 * one address, 0x1e4b2.  Stronger: resolving every external out of the
 * object's own symbol table (_Fread 0x2f7c6, _Fseek 0x2f8ca, _msgwait
 * 0x23b68, _tnkidx 0x36f2a, _tkbase 0x39230 with its +4 addend) and the four
 * data-segment literals (base 0x33176) and patching them into the text makes
 * all 254 bytes equal to the image with nothing masked at all.
 *
 * FLAGS.  -K -Y -@peaptr -P -9 and one new one; dropping any of the six
 * leaves 1, 68, 18, 3, 59 and 7 mismatched words respectively.
 *   -K         cmpi.w #2,d0 at 0x1e4f2, not cmp.w.
 *   -Y         move.b straight into and.w #255 with no ext.w between.
 *   -@peaptr   pea 168(a0) off the block pointer, not an add.l into a push.
 *   -P         the word operand of the long add goes in d3: `move.w -6(a6),d3
 *              / ext.l d3' at 0x1e53a, which is SHFTCREG.  The three constant
 *              terms are written long (170L, 2L, 1L) so only len takes that
 *              path -- as ints they would each be loaded into d3 and widened.
 *   -9         folds the +1 subscript into the lea, giving `lea 0x39234'.
 *   -@ymdefer  NEW, see below.
 *
 * THE NEW FLAG.  At 0x1e500 the image loads hdr[0], compiles the whole right
 * operand, and only then masks hdr[0]:
 *	move.b -8(a6),d0 / move.b -7(a6),d1 / and.w #255,d1 / asl.w #8,d1
 *	/ and.w #255,d0 / add.w d1,d0
 * The kit emits the mask next to its load.  This is -4's deferral -- with -4
 * and an unmasked left operand the kit already produces this exact order with
 * `ext.w d0' in the mask's place -- applied to the -Y shape: the left operand
 * is `char & 255', its load stays where the operand is and its mask goes in
 * the slot -4 keeps for a deferred ext.w.  Nothing existing covers it: every
 * one of the 70 c168 flags on its own, and all 2145 pairs of them, leave the
 * mask adjacent to the load (scan: ex/sweep3.sh over the isolated expression,
 * looking for "asl #8,R1;and #255,R0" -- zero hits).  -@ymdefer adds the
 * -Y-masked char to ct_bopdefer's left-operand test and renders that
 * skeleton's EXTW slot as the mask.  It is inert everywhere else: all 219
 * committed recon/omega modules build byte-identically with the patched c168
 * both with the flag off and with it on.
 */
#include "portab.h"

EXTERN VOID msgwait();			/* 0x23b68 */
EXTERN LONG Fseek();			/* 0x2f8ca -- gemdos.c */
EXTERN WORD Fread();			/* 0x2f7c6 -- gemdos.c */

EXTERN WORD tnkfnd;			/* 0x36f2a -- the tank the loaders are on */
EXTERN struct tnkrec *tnkptr[];			/* 0x39230 -- where each tank's block starts */

EXTERN struct tnkrec *tnkend[];			/* 0x39234 -- and where it ends */

BOOLEAN rdtnk(fh)
WORD fh;
{
	BYTE *tk;
	WORD len;
	BYTE hdr[2];

	tk = (BYTE *) tnkptr[tnkfnd];
	Fseek(fh, 16L, 0);
	if (Fread(fh, hdr, 2) != 2)
		return (FALSE);
	len = (hdr[0] & 255) + ((hdr[1] & 255) << 8) - 128;
	if (tnkend[tnkfnd] != (struct tnkrec *)(tk + 170L - 2L + len + 1L & -2L)) {
		msgwait("The tank has changed", "since the file",
			"was saved.", "Any stroke to cancel.");
		return (FALSE);
	}
	Fseek(fh, 128L, 0);
	return (Fread(fh, tk + 168, len) == len);
}
