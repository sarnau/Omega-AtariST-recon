/*
 * LDTNK.C - the .TNK/.TN loader that appends a tank to the arena, at 0x1e1fc.
 *
 * 694 bytes, one function, one link a6,#-142 frame and no tail gap: 0x1e1fa
 * is the rts of rdsym (0x1e158) and 0x1e4b2 is rdtnk's link.
 *
 * THE NAME IS COMMITTED, not coined: simstrt.c (0x1e692) declares
 * "EXTERN BOOLEAN ldtnk();" against 0x1e1fc and hands it to the file
 * dispatcher twice --
 *	0x1eaf4  fileproc(1, fname, 0, ldtnk)                the "TN" path
 *	0x1eb18  fileact(2, fname, 0, ldtnk, (BYTE) -1)      the "TNK" path
 * -- and those are the only two references to 0x1e1fc in the image.  So the
 * signature is the dispatcher's, exactly as rdtnk.c records for the fileact
 * family: BOOLEAN f(WORD fh).
 *
 * WHAT IT DOES, and how it differs from its sibling rdtnk (0x1e4b2).  rdtnk
 * reads a tank into a block the saved simulation already laid out and fails
 * if the file no longer fits it; this one is the loader that lays the block
 * out, so it appends.  tnkptr[tnkfnd] is where this tank's 170-byte header
 * starts; the routine
 *   - refuses before it reads anything if the header alone would run past
 *     mempool + 15360 + 16, the end of the 15376-byte work buffer rdbatl.c
 *     names;
 *   - reads the file's 128-byte header, copies hdr[2..6] into tr_part and
 *     hdr[7..15] into tr_spcl -- 5 and 9 bytes, the exact lengths of those
 *     two members in rdbatl.c's tnkrec, which is what says the copies are
 *     the part and special-item choices and not two runs of bytes;
 *   - takes the program length out of hdr[16..17], a LITTLE-endian word put
 *     together one byte at a time, less the 128-byte header -- the identical
 *     instruction sequence rdtnk has at 0x1e500, here at 0x1e2bc..0x1e2d4;
 *   - checks the format byte hdr[19] and complains "Wrong version of" "tank
 *     file. On file" <tank name> if it is not 1;
 *   - writes the end of the block, tk + 170 - 2 + len rounded up to even,
 *     into tnkend[tnkfnd] -- the same rounding rdtnk checks against at
 *     0x1e53a, and written as the two statements rdbatl.c already has at its
 *     lines 56-57 rather than one expression, because the image computes the
 *     sum, stores it, reads it back, rounds it and stores it again;
 *   - refuses again if that end runs past the same limit;
 *   - clears tr_reg[40], reads the program in behind the header, and sums
 *     every byte of the file header (with the two checksum bytes hdr[0] and
 *     hdr[1] taken out) and of the program modulo 256.  A non-zero total is
 *     "Bad checksum on" <tank name>, and the routine returns whether the
 *     total was zero.
 *
 * The four complaints are the image's own data: 0x330a4/0x330b2/0x330c6 and
 * 0x33118/0x33126/0x3313a are two separate copies of "Out of memory" "for
 * loading tanks." "Any stroke to cancel.", which is why the two out-of-memory
 * arms are written out twice -- Alcyon does not pool literals, so the same
 * three strings twice in the image are the same three strings twice in the
 * source.  0x330dc/0x330ee/0x33102 are the version complaint and
 * 0x33150/0x33160 the checksum one.
 *
 * NOTHING IS COINED HERE.  ldtnk is simstrt.c's; tnkfnd, mempool, tnkptr and
 * tnkend are rdbatl.c's and rdtnk.c's; tanknam is deltank.c's; msgwait,
 * Fread and memmove_src2dest come from rdtnk.c, rdbatl.c and ctrline.c.  The
 * struct is rdbatl.c's tnkrec unchanged -- this module only needs tr_part,
 * tr_spcl, tr_reg and tr_mem, and the offsets 9, 14, 70 and 168 the image
 * uses are exactly where rdbatl put them.  tr_reg[40] is the one member
 * reference whose meaning is inherited rather than shown: the image clears
 * the byte at tk + 110 and rdbatl.c's layout makes that register 40.
 *
 * PINNING IS NOT REQUIRED.  74 of the object's 347 words are masked by the
 * relocation stream; scanning the whole text for the remaining skeleton finds
 * one address, 0x1e1fc.  Stronger: resolving all 33 relocations out of the
 * object's own symbol table (_msgwait 0x23b68, _Fread 0x2f7c6, _memmove
 * 0x30894, _tnkfnd 0x36f2a, _tanknam 0x38f94, _mempool 0x390b2, _tnkptr
 * 0x39230, _tnkend 0x39234) and the eleven data-segment literals (base
 * 0x330a4) and patching them in makes all 694 bytes equal to the image with
 * nothing masked at all.
 *
 * FLAGS.  The region's base set plus -K -Y -@peaptr -P -@ymdefer -@leaidx -V
 * -@memarr and one new one; dropping any of the nine leaves 1, 201, 233, 6,
 * 7, 113, 216, 110 and 1 mismatched words respectively.  c068 takes -s.
 *   -K         cmpi.w #128,d0 on the Fread result at 0x1e26e.
 *   -Y         move.b straight into and.w #255 with no ext.w between, at the
 *              five "& 255" sites.
 *   -@ymdefer  0x1e2bc: hdr[16] is loaded, the whole right operand compiled,
 *              and only then masked -- rdtnk.c's flag, same expression.
 *   -@peaptr   pea 9(a0)/14(a0)/168(a0) off tk, not an add.l into a push.
 *   -V         and the other half of the same call: a frame array's address
 *              plus a constant is NOT folded, so hdr + 2L is lea/move.l/
 *              addq.l.  -@peaptr's own comment cites 0x1e288 for this pair.
 *   -P         the word operand of a long add goes in the scratch register:
 *              move.w -6(a6),d3 / ext.l d3 at 0x1e32c.  The constants are
 *              written 170L/2L (and 2L/7L in the two memmove calls) so only
 *              len takes that path.
 *   -@leaidx   with -@memarr: lea 70(a0),a0 / clr.b 40(a0) at 0x1e3c6 -- the
 *              store side of the flag's own rule; the kit loads the member
 *              offset into a data register and writes clr.b 40(a0,d0.w).
 *   -@memarr   lea 168(a0),a0 / move.l a0,-142(a6) at 0x1e440, the same lea
 *              standing as the source of a move to memory.
 *   -@relmask  NEW: a -Y byte mask as a relational's left operand compares
 *              with cmp, not -K's cmpi.  0x1e2dc is and.w #255,d0 into
 *              cmp.w #1,d0 while 0x1e26e in the same function is
 *              cmpi.w #128,d0, so -K is on and the mask is what splits them.
 *              Over the whole 199568-byte text an and.w #255,Dn feeding a
 *              compare of that register against an immediate is cmp.w 27
 *              times and cmpi.w not once.  It is inert everywhere else: all
 *              233 committed objects build byte-identically with it forced
 *              on for every module.
 *
 * -9 and -@bconst are inert here and are not passed.  as68 keeps -r: no
 * branch in the function disagrees either way.
 *
 * THE ONE ODD SPELLING.  0x1e3f4 is move.b #0,d0 / and.w #255,d0 in front of
 * the two byte stores.  The mask is not something the compiler invents -- an
 * and.w #255 comes either from an "& 255" the source wrote or from
 * -@ymdefer's deferred slot, and -@ymdefer does not reach an assignment -- so
 * the zero really is written masked.  "(BYTE) 0 & 255" reproduces it exactly:
 * -b folds the cast into a char-typed constant, -Y suppresses its widening
 * and the and.w is the operator itself.  "0 & 255" and "'\0' & 255" are both
 * int-typed and give move.w #0 with no mask, and a plain 0 gives move.w #0
 * too.  The bytes are certain; this spelling of them is the only one found.
 */
#include "portab.h"

EXTERN VOID msgwait();			/* 0x23b68 */
EXTERN WORD Fread();			/* 0x2f7c6 */
EXTERN VOID memmove_src2dest();		/* 0x30894 -- ctrline.c */

/*
 * The cybertank record, 170 bytes -- rdbatl.c's, unchanged.
 */
struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 -- one index into parts[i] per choice */
	BYTE	tr_spcl[9];		/* 14 -- one flag per special item */
	BYTE	tr_pad23[9];		/* 23 */
	LONG	tr_pc;			/* 32 */
	LONG	tr_seg[8];		/* 36 */
	BYTE	tr_pad[2];		/* 68 */
	BYTE	tr_reg[98];		/* 70 -- INVGet's register file */
	BYTE	tr_mem[2];		/* 168 -- the code and data area */
};

EXTERN WORD tnkfnd;			/* 0x36f2a -- the tank the loaders are on */
EXTERN BYTE tanknam[][9];		/* 0x38f94 -- the roster */
EXTERN LONG mempool;			/* 0x390b2 -- the 15376-byte Malloc pool */
EXTERN struct tnkrec *tnkptr[];		/* 0x39230 -- each tank's block */
EXTERN struct tnkrec *tnkend[];		/* 0x39234 -- and the byte past it */

BOOLEAN ldtnk(fh)
WORD fh;
{
	struct tnkrec *tk;
	WORD len;
	WORD i;
	WORD cksum;
	BYTE hdr[128];
	BYTE *p;

	tk = tnkptr[tnkfnd];
	if ((BYTE *) tk + 170L > mempool + 15360L + 16L) {
		msgwait("Out of memory", "for loading tanks.", 0L,
			"Any stroke to cancel.");
		return (FALSE);
	}
	if (Fread(fh, hdr, 128) != 128)
		return (FALSE);
	memmove_src2dest(hdr + 2L, tk->tr_part, 5);
	memmove_src2dest(hdr + 7L, tk->tr_spcl, 9);
	len = (hdr[16] & 255) + ((hdr[17] & 255) << 8) - 128;
	if ((hdr[19] & 255) != 1) {
		msgwait("Wrong version of", "tank file. On file",
			tanknam[tnkfnd], "Any stroke to cancel.");
		return (FALSE);
	}
	tnkend[tnkfnd] = (struct tnkrec *) ((BYTE *) tk + 170L - 2L + len);
	tnkend[tnkfnd] = (struct tnkrec *) (((LONG) tnkend[tnkfnd] + 1) & -2);
	if ((BYTE *) tk + 170L - 2L + len > mempool + 15360L + 16L) {
		msgwait("Out of memory", "for loading tanks.", 0L,
			"Any stroke to cancel.");
		return (FALSE);
	}
	tk->tr_reg[40] = 0;
	if (Fread(fh, tk->tr_mem, len) != len)
		return (FALSE);
	hdr[0] = hdr[1] = (BYTE) 0 & 255;
	for (i = cksum = 0, p = hdr; i < 128; i++)
		cksum += *p++ & 255;
	for (i = 0, p = tk->tr_mem; i < len; i++)
		cksum += *p++ & 255;
	cksum &= 255;
	if (cksum)
		msgwait("Bad checksum on", tanknam[tnkfnd], 0L,
			"Any stroke to cancel.");
	return (cksum == 0);
}
