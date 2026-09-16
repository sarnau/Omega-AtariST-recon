/*
 * DSKCURR.C - point the file selector's disk block at the current
 * directory, at 0x24928.
 *
 * One function, 36 bytes, a single link a6 frame and no tail gap.  It sits
 * between the list rebuilder at 0x2483e (which ends rts at 0x24926) and the
 * drive setter at 0x2494c, inside the run of methods on the 212-byte block
 * whose single static instance is at 0x36bf8 -- the same object dsknum
 * (0x24b32), dirpath (0x24b40) and dskdrv (0x24b6c) read, and the same shape:
 * a word count, a 79-byte path at offset 2, ten 13-byte entries at 81.
 *
 * What it does: it asks fs_current_path (0x2eb6c, reconstructed in
 * fsvalid.c) to write drive letter, colon, separator and Dgetpath's answer
 * into the block's path, then hands the whole block to the rebuilder at
 * 0x2483e, which strips that path apart from the tail end into the entry
 * list.  So it is the "wherever we happen to be" counterpart of the drive
 * setter at 0x2494c, which instead sprintf's "%c:\\" (the literal at
 * 0x348dc) into the path and sets the count to 1.
 *
 * The two are siblings at the call sites, which is what fixes the reading:
 * 0x15636 takes a drive number, and for a non-zero n calls 0x2494c(blk, n-1)
 * while for zero it calls this one -- zero meaning "the current drive, and
 * the current directory on it".  The other caller, 0x144a2, opens the file
 * dialog: it stores -1 into the flag at 0x36cd0 and calls this to seed the
 * block before building the rest of the dialog.
 *
 * Names coined here: dskcurr for 0x24928 (dsk- after dskdrv/dsknum) and
 * dksplit for 0x2483e.  Nothing in .data attests either -- the block's only
 * literal is the "%c:\\" the other setter uses.
 *
 * Flags: dirpath.c's set exactly -- teamsel.c's, less -W, plus -@peaptr for
 * the pea 2(a0) off the parameter at 0x24930.
 */
#include "portab.h"

EXTERN VOID fs_current_path();			/* 0x2eb6c */
EXTERN VOID dksplit();			/* 0x2483e */

/*
 * The dialog's disk block, as in DSKDRV.C: a word count, a 79-byte path and
 * ten 13-byte entries, 212 bytes in all because that is what the copy at
 * 0x14bb8 moves.
 */
typedef struct {
	WORD	dk_nitem;			/* entries below; the init sets it to 1 */
	BYTE	dk_path[79];			/* "A:\" and whatever is under it */
	BYTE	dk_item[10][13];		/* 8.3 names, twelve characters cut */
} DSK;

VOID dskcurr(dk)
DSK *dk;
{
	fs_current_path(dk->dk_path);
	dksplit(dk);
}
