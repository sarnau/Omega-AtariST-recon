/*
 * DSKPOP.C - leave the innermost directory of the file selector's disk
 * block, at 0x246ee.
 *
 * One function, 98 bytes, a single link a6 frame and no tail gap.  It is one
 * of the methods of the 212-byte block whose single static instance is at
 * 0x36bf8 -- the same object dirpath.c at 0x24b40 and dskdrv.c at 0x24b6c
 * take apart, and the shape used here is theirs: a word count at 0, a path
 * of 79 bytes at 2, and ten 13-byte names at 81.
 *
 * The block holds the current path and, alongside it, that path's components
 * innermost first: dk_item[0] is the deepest directory and dk_nitem counts
 * them.  This is the inverse of the push at 0x24750, which opens a gap at
 * item[0] by moving 117 = 9 * 13 bytes up, copies the new name in, and
 * appends it to the path.  Here the same 117 bytes move back down over
 * item[0], the count drops by one, and getdir() cuts the last component off
 * the path in place -- the two halves stay in step.
 *
 * Its three callers say the same thing.  0x14c04 runs it in a loop, `while
 * (--n > 0)', to climb n levels at once for the path popup.  0x156ae picks
 * between it and the push at 0x24750 on a flag.  And 0x24860, which rebuilds
 * the whole block from a path, calls it to make room when dk_nitem has
 * reached ten, dropping the outermost-but-one entry the same way.
 *
 * NOT byte-identical with the shipped compiler: the subscripts on dk_item
 * need the -@addptr rule described in the report.  With it, 98 bytes and no
 * unmasked mismatch.
 *
 * The module also drops -E.  The flag's ct_relprom row is not restricted to
 * a char, so with it on `dk->dk_nitem > 1' loads the word and compares the
 * register; the original compares in place with cmpi.w #1,(a0), which is the
 * ctasg19 row below it in fc_rel.
 */
#include "portab.h"

EXTERN VOID memmove_src2dest();			/* 0x30894 */
EXTERN VOID getdir();			/* 0x2eee0 */

typedef struct {
	WORD	dk_nitem;			/* components below, 1 for the drive alone */
	BYTE	dk_path[79];			/* "A:\" and whatever is under it */
	BYTE	dk_item[10][13];		/* innermost first, twelve characters cut */
} DSK;

VOID dskpop(dk)
DSK *dk;
{
	if (dk->dk_nitem > 1) {
		memmove_src2dest(dk->dk_item[1], dk->dk_item[0], 117);
		dk->dk_nitem--;
		getdir(dk->dk_path, dk->dk_path);
	}
}
