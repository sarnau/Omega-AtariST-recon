/*
 * CRDOK.C - is the player's cybertank inside its credit budget, at 0x1ecb8.
 *
 * One function, 216 bytes, one link a6,#-4 frame and no tail gap, between the
 * rts at 0x1ecb6 and the frame at 0x1ed90.  It calls nothing at all: the whole
 * body is two counted loops over the design of tank 0 and a pair of table
 * lookups.  One caller, the `jsr 0x1ecb8' at 0x1efe2, inside the clearance
 * evaluation entry point at 0x1ed90 -- and no other reference anywhere: the
 * address does not appear as a longword in either section.
 *
 * The budget comes from the clearance level.  usrrec.ur_clr (0x357ce, promo.c's byte)
 * is worth a thousand credits a level up to nine; from ten it stops at 15000.
 * The designer's own credit line, at 0xaa9c, tests the same byte the same way
 * and prints "NO LIMIT" (0x31a46) at ten and above where it otherwise prints
 * the running total -- so the cap here is the evaluation's own, not a number
 * the player is ever shown.
 *
 * A design is six choices.  parts[0..4] are the five that must be made --
 * "Tank Class", "Fuel Cells", "Drive System", "Weapon", "Scanner", the strings
 * at the head of each 76-byte descriptor -- and each holds pt_cnt names in
 * pt_name and their prices in pt_cost, entry 0 being "None" at no cost.  The
 * sixth, spitem at 0x314bc, is "Special Items": nine independent switches, so
 * its pt_cost has no zero entry and the design carries a flag per item rather
 * than one index.  The two run together in the data -- spitem is exactly
 * parts + 5 * 76 -- and the designer walks all six as one array; this module
 * does not, because the image leas the two bases separately.  With -p, canon
 * never folds a constant into an external's address, so `parts[5].pt_cost[i]'
 * would have to add 380 by hand before the member offset, which is three
 * instructions where the image has two.  Two definitions, side by side.
 *
 * The design itself lives in the tank-state block: tnkptr (0x39230) is the
 * array of per-tank pointers the battle code indexes by tank number -- 0x2ce32
 * and 0x186ee index it with a parameter, 0x64ce and 0xb410 with curtank -- and
 * the five indices sit at offset 9 with the nine switches at 14, which is the
 * same pair of offsets 0x186f8 and 0x64d8 reach through it.  This routine only
 * ever looks at tank 0, the design under evaluation.
 *
 * An unmade choice is a refusal, not a free one: the first loop returns 0 the
 * moment tr_part[i] is zero, and that is `if (!...)' rather than `== 0' -- the
 * byte is loaded into d0 and branched on, where a comparison against zero
 * would have been a tst in place.  The answer itself is `credits >= 0', the
 * sge/and #1 pair at the tail, so a design that spends the budget exactly is
 * still inside it.
 *
 * Flags: the round's baseline plus -@memarra, -@eqopidx and -@idx2dld.
 * -@memarra is -@memarr for a member array whose own base is not a pointer
 * variable in the frame: `tnkptr[0]->tr_part', `spitem.pt_cost' and
 * `parts[i].pt_cost' all reach an address register with a lea of the member
 * offset, which is what the image has at all four sites and what the whole
 * image has everywhere -- 393 `lea k(An),An' against nine `adda.l #k,An', not
 * one of the nine in a0 or a1.  -@eqopidx puts the subscript before the base,
 * which is the order of both cost lookups; -@idx2dld keeps the outer subscript
 * of parts[i].pt_cost[c] out of the addressing mode, the ext.l/add.l/movea.l
 * shape ct_bopidx2 already names.
 */
#include "portab.h"

typedef struct {
	BYTE	ur_clr;			/* the clearance level, 1..10 */
	BYTE	ur_name[9];		/* the employee name, "Fred" */
	BYTE	ur_pass[10];		/* the password */
} USRREC;			/* the 20 bytes on the user ID disk */

/*
 * One choice a designer makes, seventy-six bytes.  pt_title and pt_abbr are
 * the long and short captions the designer draws at 0xa650 and 0xa734; pt_cnt
 * is how many of pt_name and pt_cost are live.  Only the prices are read here.
 */
typedef struct {
	LONG	pt_title;			/* 0  "Tank Class", "Special Items" */
	LONG	pt_abbr;			/* 4  the one-line caption */
	BYTE	pt_cnt;				/* 8  live entries in pt_name and pt_cost */
	BYTE	pt_pad9;
	LONG	pt_name[11];		/* 10 "None", "Cougar X", ... */
	WORD	pt_cost[11];		/* 54 what each one costs in credits */
} PART;

/*
 * The tank state block, as rdbatl.c lays it out: the five choices and the
 * nine special-item switches lie next to each other at 9 and 14, inside what
 * the reader calls the record's head.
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

EXTERN PART parts[];			/* 0x31340 -- the five required choices */
EXTERN PART spitem;				/* 0x314bc -- "Special Items", the nine flags */
EXTERN struct tnkrec *tnkptr[];			/* 0x39230 -- the tank state blocks */
EXTERN USRREC usrrec;			/* 0x357ce -- omega.c */

WORD
crdok()
{
	WORD	credits;			/* what is left of the budget */
	WORD	i;

	if (usrrec.ur_clr >= 10)
		credits = 15000;
	else
		credits = usrrec.ur_clr * 1000;
	for (i = 0; i < 5; i++) {
		if (!tnkptr[0]->tr_part[i])
			return (0);
		credits -= parts[i].pt_cost[tnkptr[0]->tr_part[i]];
	}
	for (i = 0; i < 9; i++) {
		if (tnkptr[0]->tr_spcl[i])
			credits -= spitem.pt_cost[i];
	}
	return (credits >= 0);
}
