/*
 * GRPKILL.C - evicting a FAR-memory block, at 0x0475c..0x04a62 (774
 * bytes), no .data.
 *
 *   lmove   (0x0475c)  memmove_src2dest for a LONG length, in chunks of at
 *                      most 32766.  Called only from grpdel (0x04918).
 *   grpdel  (0x047d2)  drop slot blk: groups mapped to it become -1 and
 *                      higher ones shift down; it leaves the usage order
 *                      grplru and higher entries there shift down; the
 *                      blocks above it slide down in FAR memory with their
 *                      names.  Called from 0x044d8, 0x049e0, 0x04a44
 *                      (Ghidra: group_release_and_compact).
 *   grppurg (0x0499e)  evict one block no group maps to (memchr over
 *                      grpslot finds no match): two times in three scan by
 *                      block number from the top, otherwise by grplru.
 *                      (BYTE) -1 when one went, FALSE when all are in use.
 *                      Called from grpresrv (0x042a6, "FCLoad: too many
 *                      file groups" on FALSE) and grpskip (0x04426, "Out
 *                      of FAR memory!")
 *                      (Ghidra: group_evict_unused_slot).
 *
 * FILE BOUNDARY at 0x0475c: a flag conflict with grpwcb.c below (c168 -P,
 * see there); under grpmem.c's flags plus -9 -K -P this file is
 * still byte-identical.  lmove builds identically with and without -P; it
 * goes here on the caller graph.
 *
 * NAMES.  grpdel and grppurg are the names committed grpmem.c already
 * calls these by; data names are grpmem.c's.  COINED: lmove.
 *
 * `&grplru[i] + 1L': the L keeps the addq.l under -P.
 *
 * Flags: baseline plus c168 -9 -@bopidxl -@asgltoi -@idxstore -K -P.
 */
#include "portab.h"

EXTERN WORD rand();			/* 0x15972 */
EXTERN BYTE *strcpy();			/* 0x2fd3e */
EXTERN VOID memmove_src2dest();		/* 0x30894 */
EXTERN WORD memchr();			/* 0x308fe -- memchr(s, n, c), an index */

EXTERN BYTE grpname[][14];		/* 0x364e4 */
EXTERN BYTE grplru[];			/* 0x36688 */
EXTERN BYTE *grpaddr[];			/* 0x366aa */
EXTERN BYTE grpslot[];			/* 0x36728 */
EXTERN WORD grpnum;			/* 0x36746 */

VOID lmove(src, dst, len)
LONG src;
LONG dst;
LONG len;
{
	UWORD n;

	while (len > 0) {
		if (len > 32766)
			n = 32766;
		else
			n = len;
		memmove_src2dest(src, dst, n);
		src = src + n;
		dst = dst + n;
		len -= n;
	}
}

VOID grpdel(blk)
WORD blk;
{
	LONG len;
	WORD i;

	for (i = 0; i < 30; i++) {
		if (grpslot[i] == blk)
			grpslot[i] = -1;
		else if (grpslot[i] > blk)
			grpslot[i]--;
		if (i < grpnum) {
			if (grplru[i] == blk)
				memmove_src2dest(&grplru[i] + 1L, &grplru[i], grpnum - i - 1);
			if (grplru[i] > blk)
				grplru[i]--;
		}
	}
	grpnum--;
	for (i = blk; i < grpnum; i++) {
		len = (WORD) ((grpaddr + 2)[i] - (grpaddr + 1)[i]);
		lmove((grpaddr + 1)[i], grpaddr[i], len);
		(grpaddr + 1)[i] = grpaddr[i] + len;
		strcpy(grpname[i], (grpname + 1)[i]);
	}
	grpname[grpnum][0] = 0;
}

BOOLEAN grppurg()
{
	WORD i;

	if (rand(3)) {
		for (i = grpnum - 1; i >= 0; i--)
			if (memchr(grpslot, 30, i) >= 30) {
				grpdel(i);
				return ((BYTE) -1);
			}
	} else {
		for (i = grpnum - 1; i >= 0; i--)
			if (memchr(grpslot, 30, grplru[i]) >= 30) {
				grpdel(grplru[i]);
				return ((BYTE) -1);
			}
	}
	return (FALSE);
}
