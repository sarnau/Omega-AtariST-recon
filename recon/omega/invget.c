/*
 * INVGET.C - the range-checked tank register accessors, at
 * 0x2cdde..0x2cee4 (262 bytes).
 *
 *   0x2cdde  INVGet  118  tnkptr[t]->tr_reg[r], after checking t and r
 *   0x2ce54  INVSet  144  store v clamped to 0..100
 *
 * .data 0x359a2..0x359ca (40 bytes) matches.  Both error strings say
 * "INVGet" -- the setter's is a copy of the getter's in the original, so the
 * binary's name for 0x2ce54 is not trustworthy and the tree's INVSet stays.
 *
 * FLAGS: c068 -s; c168 the group baseline plus -@memval -@idx2d -@asgpnr
 * -@idxfree and the NEW -@memvidx; as68 -j -k -q -r -m.  -@memvidx extends
 * -@memvadd's keep-the-add rule to a plain word subscript: without it the
 * fold renders d(An,Dn.w) and compiles the base over the index register
 * (wrong code).
 */
#include "portab.h"

EXTERN VOID Error();			/* 0x15be4 */
EXTERN WORD max();			/* 0x30824 */
EXTERN WORD min();			/* 0x30840 */

struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 */
	BYTE	tr_spcl[9];		/* 14 */
	BYTE	tr_pad23[9];		/* 23 */
	LONG	tr_pc;			/* 32 */
	LONG	tr_seg[8];		/* 36 */
	BYTE	tr_pad[2];		/* 68 */
	BYTE	tr_reg[98];		/* 70 */
	BYTE	tr_mem[2];		/* 168 */
};

EXTERN BYTE numtank;			/* 0x38f90 */
EXTERN struct tnkrec *tnkptr[];		/* 0x39230 */

WORD INVGet(t, r)
WORD t;
WORD r;
{
	if (t < 0 || t >= numtank || r < 0 || r >= 98)
		Error("INVGet %d/%d %d/%d", t, numtank, r, 98);
	return (tnkptr[t]->tr_reg[r]);
}

VOID INVSet(t, r, v)
WORD t;
WORD r;
WORD v;
{
	if (t < 0 || t >= numtank || r < 0 || r >= 98)
		Error("INVGet %d/%d %d/%d", t, numtank, r, 98);
	tnkptr[t]->tr_reg[r] = max(0, min(v, 100));
}
