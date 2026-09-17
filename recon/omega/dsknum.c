/*
 * DSKNUM.C - how many entries the file selector's disk block holds, at
 * 0x24b32.
 *
 * One function, 14 bytes, a single link a6 frame and no tail gap.  It is the
 * count accessor of the same 212-byte block dirpath (0x24b40) and dskdrv
 * (0x24b6c) read; the one static instance is at 0x36bf8 and every use of it
 * in the image is a pea of that address.
 *
 * The count lives in the word at offset 0: the init at 0x2494c writes 1 into
 * it and sprintf's "%c:\\" (the literal at 0x348dc) into the path at offset
 * 2; the pop at 0x246ee returns at once when it is <= 1, otherwise memmoves
 * 117 = 9 * 13 bytes from 81 + 13 down to 81, decrements it and re-derives
 * the path; and the push at 0x24750 opens by testing it against 10, which is
 * exactly the ten 13-byte slots at offset 81.
 *
 * Its single caller is at 0x14624, which pushes the result straight into the
 * list setter at 0x23210 for item 36 of the descriptor at 0x32a08 - that
 * setter stores it as the byte at offset 12 of the descriptor, the field
 * whose built-in value there is the same 10.  So the word is the live entry
 * count of a ten-slot list, and the name follows dskdrv's prefix.
 *
 * Flags: dskdrv.c's set, less -@leaidx - there is no member array here.
 */
#include "portab.h"
#include "disk.h"
#include "dsknum.h"

WORD dsknum(dk)
DSK *dk;
{
	return (dk->dk_nitem);
}
