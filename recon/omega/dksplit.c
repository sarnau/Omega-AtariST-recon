/*
 * DKSPLIT.C - rebuild the disk block's entry list from its path, at 0x2483e.
 *
 * One function, 234 bytes, a single link a6 frame and no tail gap.  It is a
 * method on the 212-byte block the file/disk dialog keeps its state in, the
 * same object dskdrv.c and dirpath.c accessorise, whose one static instance
 * is at 0x36bf8: a WORD count at 0, a 79-byte path at 2, and ten 13-byte
 * entries at 81.  Every access here is through the parameter, offset 81 and
 * a 13-byte stride, which is that shape and no other.
 *
 * It walks the path from the leaf upwards, taking each component into the
 * next entry: getfilename() cuts the last name off the copy in buf and
 * getdir() then shortens buf to what is above it, so entry 0 is the deepest
 * directory and the last entry is the root.  Each entry is cut to twelve
 * characters and a NUL, exactly as the drive-letter init at 0x2494c does to
 * entry 0 with the same lea 81(a0) / clr.b 12(a0,d0) pair.  Where the leaf is
 * empty -- the path ended in a separator, or all that is left is "A:\" --
 * what remains of buf becomes the entry and buf is emptied, which is what
 * ends the loop.
 *
 * The overflow arm calls the block's pop, at 0x246ee: that one guards on
 * dk_nitem > 1, memmoves 117 = 9 * 13 bytes from 81 + 13 down to 81, drops
 * the count and calls getdir on the path, so it discards the deepest entry
 * and trims dk_path to match -- exactly what a path of more than ten
 * components needs while this loop is filling the list.  Its mirror image at
 * 0x24750 pushes a name the other way (memmove up, entry 0 written, the name
 * uppercased, appended to the path, count up), so "pop" and "push" are the
 * pair and this is the third member of the same family.
 *
 * The only caller is 0x24928, which uppercases dk_path and then calls this.
 *
 * NOT byte-identical with the shipped compiler: the member-array base needs
 * the -@memarr rule described in the report -- -@leaidx's "a member array
 * keeps its own base lea", carried from a constant subscript to a variable
 * one.  With it, 234 bytes and no mismatch.
 *
 * Flags: dskdrv.c's set less -E, plus -@peaptr and -@memarr.  -E is dropped
 * for the count compare: the original tests dk_nitem in place with
 * cmp.w #10,(a0) -- as its two neighbours at 0x246f6 and 0x24758 do -- and
 * -E's promoting row loads it into a data register first.  The two char
 * tests here are unaffected; both load and branch either way.
 */
#include "portab.h"

EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID getfilename();			/* 0x2efa6 */
EXTERN VOID getdir();			/* 0x2eee0 */
EXTERN VOID dskpop();			/* 0x246ee */

/*
 * The dialog's disk block, as dskdrv.c has it: a word count, the path, and
 * ten 8.3 names cut to twelve characters.  212 bytes, which is what the copy
 * at 0x14bb8 moves.
 */
typedef struct {
	WORD	dk_nitem;			/* entries below */
	BYTE	dk_path[79];			/* "A:\" and whatever is under it */
	BYTE	dk_item[10][13];		/* the path's components, leaf first */
} DSK;

VOID dksplit(dk)
DSK *dk;
{
	BYTE buf[80];

	strcpy(buf, dk->dk_path);
	dk->dk_nitem = 0;
	while (buf[0]) {
		if (dk->dk_nitem >= 10)
			dskpop(dk);
		getfilename(buf, dk->dk_item[dk->dk_nitem]);
		dk->dk_item[dk->dk_nitem][12] = '\0';
		if (!dk->dk_item[dk->dk_nitem][0]) {
			strcpy(dk->dk_item[dk->dk_nitem], buf);
			dk->dk_item[dk->dk_nitem][12] = '\0';
			buf[0] = '\0';
		}
		getdir(buf, buf);
		dk->dk_nitem++;
	}
}
