/*
 * DSKADD.C - descending into a directory, at 0x24750.
 *
 * One function, 238 bytes, a single link a6 frame and no tail gap.  It is
 * the push half of a pair: the pop at 0x246ee directly below shifts the ten
 * name slots the other way, decrements the count and re-reads the path with
 * getdir.  The forwarder at 0x1568a picks between them on whether its
 * argument is a name or 0L, and the other caller at 0x14e6e hands the name
 * a directory entry gave it.
 *
 * The object is the file selector's 212-byte disk block, the one static
 * instance at 0x36bf8, and its shape is the one dirpath.c and dskdrv.c
 * already carry: a word count, a path of 79 bytes and ten 13-byte names.
 * The names are a stack with the newest at index 0 -- the memmove opens slot
 * 0 by pushing the other nine up -- so the twelve-character cut at 0x2498c
 * and the one here act on the same slot.
 *
 * The name goes on the path with fs_internal_replace_filename, which adds
 * the separator, except when the block is still empty and there is no
 * separator to add: that is the strcpy arm, and it is `<= 0' rather than
 * `== 0' because the compiler inverts it into the bgt that guards it.
 *
 * NOT byte-identical with the shipped compiler: this module needs one rule
 * the toolchain does not have, -@leaadd, described in the report.  With it,
 * and with -E dropped so the in-place compare against an immediate is
 * reached, 238 bytes and no mismatches -- and the pop at 0x246ee comes out
 * identical on the same set, which is what settles the flag.
 */
#include "portab.h"

EXTERN VOID memmove_src2dest();			/* 0x30894 */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID fs_internal_replace_filename();			/* 0x2e638 */
EXTERN WORD toupper();			/* 0x2f494 */

/*
 * The dialog's disk block, as dskdrv.c has it.
 */
typedef struct {
	WORD	dk_nitem;			/* entries below; the init sets it to 1 */
	BYTE	dk_path[79];			/* "A:\" and whatever is under it */
	BYTE	dk_item[10][13];		/* 8.3 names, twelve characters cut */
} DSK;

VOID dskadd(dk, name)
DSK *dk;
BYTE *name;
{
	BYTE *p;

	if (dk->dk_nitem >= 10)
		return;
	memmove_src2dest(dk->dk_item[0], dk->dk_item[1], 117);
	memmove_src2dest(name, dk->dk_item[0], 13);
	dk->dk_item[0][12] = 0;
	for (p = dk->dk_item[0]; *p; p++)
		*p = toupper(*p);
	if (dk->dk_nitem <= 0)
		strcpy(dk->dk_path, name);
	else
		fs_internal_replace_filename(dk->dk_path, name);
	dk->dk_nitem++;
}
