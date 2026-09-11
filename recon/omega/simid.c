/*
 * SIMID.C - the simulation's O.S.I. identifier, at 0x1e5b0.
 *
 * One function, 226 bytes, one link a6,#-20 frame, no tail gap: 0x1e5ae is
 * the rts above and 0x1e692 the next link.
 *
 * It builds the running title every O.S.I. report on a simulation carries:
 * "OSI-", the roster size, the roster's initials, and the battle count, from
 * the format at 0x331be.  The initials are a fixed sixteen columns -- the
 * loop bound is the literal 16, not numtank -- and each column is the first
 * character of that tank's name uppercased when there is a tank there and
 * its name starts with a letter, and '0' otherwise.  Eight tanks named
 * Alpha, Beta, ... Hotel after seven battles give
 * "OSI-08-ABCDEFGH-00000000-0007".
 *
 * The '-' in the middle is not in the format.  The sixteen columns are laid
 * down first, memmove_src2dest then slides id[8..15] up one byte to
 * id[9..16] -- src < dest, so mem.c's copy runs backwards and does not smear
 * -- and the byte that opens up at id[8] is written with '-'.  id[17] closes
 * it: 8 + 1 + 8 = 17 characters and the NUL, which is the whole of id[18].
 * That is why the frame is 20 and not 18: the WORD counter is declared first
 * and takes -2, and the buffer runs from -20 to -3.
 *
 * numtank is signed here (move.b + ext.w) and numbatl unsigned (move.b +
 * and.w #255), exactly as prnsim.c has them: numtank is a plain BYTE read
 * and numbatl is written `numbatl & 255` at every site in the image.
 *
 * Two callers, and the address is never taken: the only two longwords equal
 * to 0x1e5b0 in the whole image are the jsr operands at 0x1e740, inside the
 * simulation set-up at 0x1e692, and at 0x1fc66, inside prnsim.
 *
 * Names.  simid is prnsim.c's, already committed.  0x2f494 is toupper --
 * committed, in tolower.c, which declares the module at 0x2f46e and puts
 * tolower first; 0x2f494 calls islower at 0x2f42a and subtracts 32, which is
 * toupper's body exactly.  It looks unnamed only to an address-keyed scan,
 * because the five committed modules that call it (dskadd, dskok,
 * fsdrive, fsvalid, ptokniz) declare it without an address comment.  Nothing is coined here.
 *
 * Flags: the region's base set plus -V (a frame address is not folded with a
 * constant: &id[8] and &id[9] are a lea, a move.l and an add.l, not a pea),
 * -Y (the char load feeding & 255 keeps no ext.w) and two table rows this
 * module is the first to need, -@idxstore and -@idxchar; the report records
 * both.  -K is inert here.
 */
#include "portab.h"

EXTERN WORD isalpha();			/* 0x2f3e0 */
EXTERN WORD toupper();			/* 0x2f494 */
EXTERN VOID memmove_src2dest();		/* 0x30894 -- memmove(src, dest, n) */
EXTERN VOID sprintf();			/* 0x300e4 */

EXTERN BYTE numtank;			/* 0x38f90, entries in the roster */
EXTERN BYTE numbatl;			/* 0x38f92, battles fought so far */
EXTERN BYTE tanknam[][9];		/* 0x38f94, the roster */

VOID simid(s)
BYTE *s;
{
	WORD	i;
	BYTE	id[18];

	for (i = 0; i < 16; i++) {
		if (i < numtank && isalpha(tanknam[i][0]))
			id[i] = toupper(tanknam[i][0]);
		else
			id[i] = '0';
	}
	memmove_src2dest(&id[8], &id[9], 8);
	id[8] = '-';
	id[17] = '\0';
	sprintf(s, "OSI-%02d-%s-%04d", numtank, id, numbatl & 255);
}
