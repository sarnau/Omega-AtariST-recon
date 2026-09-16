/*
 * DISK.H - the file selector's disk block.
 *
 * A word count, a 79-byte path and ten 13-byte names (8.3, cut to twelve
 * characters and a NUL at 0x249aa): 212 bytes, which is what the copy at
 * 0x14bb8 moves.  0x246ee memmoves 9 * 13 bytes from entry 1 down to entry
 * 0, and the copies at 0x249ba and 0x24aae take the path into an 80-byte
 * local.  fsinit.c defines the one block, selblk.
 */
#ifndef DISK_H
#define DISK_H

typedef struct {
	WORD	dk_nitem;			/* components below, 1 for the drive alone */
	BYTE	dk_path[79];			/* "A:\" and whatever is under it */
	BYTE	dk_item[10][13];		/* innermost first, twelve characters cut */
} DSK;

#endif
