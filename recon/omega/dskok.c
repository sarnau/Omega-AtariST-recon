/*
 * DSKOK.C - can the file selector read what the disk block names, at 0x24aa6.
 *
 * One function, 140 bytes, one link a6 frame and no tail gap: the previous
 * function's unlk/rts ends at 0x24aa5 and the dk_nitem accessor begins at
 * 0x24b32 with link #0.  It is another method on the 212-byte block whose
 * single static instance is at 0x36bf8 -- the same object dskdrv.c and
 * dirpath.c just above it read, and the path is again at offset 2 (pea 2(a0)
 * at 0x24aae, as at 0x24948, 0x2496c and 0x249ba).
 *
 * Its one caller is at 0x14bae, the Drive popup's handler: 0x2494c fills a
 * local block for the drive the user picked, and if dskdrv() says it is not
 * the drive already showing, this asks whether the new one can be read.  Yes
 * and the block is copied over the global (212 bytes at 0x14bb8) and the list
 * redrawn; no and the machine beeps at 0x2cfac and the popup is put back to
 * the drive dskdrv() reports for the global block.
 *
 * The question is asked of "path\*.*", not of the path: a drive letter is
 * checked against drive_is_available() first, because Fsfirst on an absent
 * floppy would put up TOS's own alert, and then the wildcard is handed to
 * fs_validate_filename() with FA_SUBDIR.  An empty directory answers -33, so
 * that reads as success along with a hit; anything else is a real failure.
 *
 * Flags: dirpath.c's set -- teamsel.c's less -W, plus -@peaptr for the
 * pea 2(a0) that fetches dk_path.
 */
#include "portab.h"

#define E_FILENOTFOUND	(-33)
#define FA_SUBDIR	0x10

EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID fs_replace_filename();			/* 0x2e5c4 */
EXTERN WORD toupper();			/* 0x2f494 */
EXTERN WORD drive_is_available();			/* 0x2e660 */
EXTERN WORD fs_validate_filename();			/* 0x2e6c2 */

/*
 * The file/disk dialog's block, as dskdrv.c has it.
 */
typedef struct {
	WORD	dk_nitem;			/* entries below */
	BYTE	dk_path[79];			/* "A:\" and whatever is under it */
	BYTE	dk_item[10][13];		/* 8.3 names, twelve characters cut */
} DSK;

WORD dskok(dk)
DSK *dk;
{
	WORD rc;
	BYTE path[80];

	strcpy(path, dk->dk_path);
	fs_replace_filename(path, "*.*");
	if (path[1] == ':' && !drive_is_available(toupper(path[0]) - 'A'))
		return (0);
	rc = fs_validate_filename(path, FA_SUBDIR);
	return (rc >= 0 || rc == E_FILENOTFOUND);
}
