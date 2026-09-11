/*
 * DSKDRV.C - which drive a disk block names, at 0x24b6c.
 *
 * One of the accessors of the 212-byte block the file/disk dialog keeps its
 * state in -- the global one is at 0x36bf8.  Its path always begins with a
 * drive letter, because the only thing that ever fills it is the init at
 * 0x2494c: sprintf(dk->dk_path, "%c:\\", 'A' + n) off the literal at
 * 0x348dc.  So the drive is the first character of the path, and the caller
 * wants it as a number: both call sites at 0x14be4 and 0x14df6 add one to it
 * and hand it to DLItem for item 36, the Drive popup whose six entries are
 * the "Drive A:".."Drive F:" strings at 0x32a64.
 *
 * The field is at offset 2 in every function of the module -- pea 2(a0) at
 * 0x24948, 0x2496c, 0x249ba and 0x24aae -- and the word in front of it is
 * read on its own at 0x24b32.
 *
 * NOT byte-identical with the shipped compiler: the member array's base
 * needs the -@leaidx rule described in the report.  With it, 24 bytes.
 */
#include "portab.h"

/*
 * The dialog's disk block.  Only the path matters here; the rest is sized
 * from the module's own use of it -- the copies at 0x249ba and 0x24aae take
 * the path into an 80-byte local, the entries begin at 81, each is cut to
 * twelve characters and a NUL at 0x249aa, and the whole block is 212 bytes
 * because that is what the copy at 0x14bb8 moves.
 */
typedef struct {
	WORD	dk_nitem;			/* entries below; the init sets it to 1 */
	BYTE	dk_path[79];			/* "A:\" and whatever is under it */
	BYTE	dk_item[10][13];		/* 8.3 names, twelve characters cut */
} DSK;

WORD dskdrv(dk)
DSK *dk;
{
	return (dk->dk_path[0] - 'A');
}
