/*
 * SETDRV.C - point the file selector's disk block at a drive's root,
 * at 0x2494c.
 *
 * One function, 102 bytes, a single link a6 frame and no tail gap.  It is
 * the init of the 212-byte block whose one static instance is at 0x36bf8 --
 * dskdrv at 0x24b6c reads back exactly what this writes, the first character
 * of the path, and dirpath at 0x24b40 builds a full pathname out of it.
 *
 * Both callers pass a zero-based drive number: 0x14b5e subtracts one from
 * its word argument before the call, and the wrapper at 0x15636 does the
 * same, sending drive 0 to the rescan at 0x24928 instead.  So the letter is
 * drive + 'A', formatted through the "%c:\\" literal at 0x348dc -- the only
 * use of that string in the image.
 *
 * The block's one visible entry is then the path itself, cut to the twelve
 * characters and a NUL that every other method of the block enforces
 * (0x247c4, 0x248ac, 0x248fe), and the count is one.
 *
 * NOT byte-identical: the first 54 bytes are exact and the two member-array
 * subscripts at the end are not.  See the report.
 */
#include "portab.h"

EXTERN VOID sprintf();			/* 0x300e4 */
EXTERN VOID strcpy();			/* 0x2fd3e */

/*
 * The file selector's disk block.  A word count, a path of 79 bytes and ten
 * 13-byte names: 0x14bb8 copies 212 bytes of it, 0x246ee memmoves 9 * 13
 * bytes from entry 1 down to entry 0, and the copies at 0x249ba and 0x24aae
 * take the path into an 80-byte local.
 */
typedef struct {
	WORD	dk_nitem;			/* entries below */
	BYTE	dk_path[79];			/* "A:\" and whatever is under it */
	BYTE	dk_item[10][13];		/* 8.3 names, twelve characters cut */
} DSK;

VOID setdrv(dk, drive)
DSK *dk;
WORD drive;
{
	dk->dk_nitem = 1;
	sprintf(dk->dk_path, "%c:\\", drive + 'A');
	strcpy(dk->dk_item[0], dk->dk_path);
	dk->dk_item[0][12] = '\0';
}
