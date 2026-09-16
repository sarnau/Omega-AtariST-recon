/*
 * DIRPATH.C - the full pathname of one entry in the file selector's
 * directory list, at 0x24b40.
 *
 * One function, 44 bytes, a single link a6 frame and no tail gap.  It is not
 * the head of a module: the accessor directly below it at 0x24b32 returns
 * dl->dl_num from the same object, and the one directly above at 0x24b6c
 * returns dl->dl_path[0] - 'A', so this sits inside the run of directory-list
 * methods that begins at or below 0x246ee.
 *
 * The object is the file selector's, the one static instance at 0x36bf8, and
 * every one of its fifteen uses in the image is a pea of that address.  Its
 * shape is fixed by its siblings: 0x2494c writes 1 into the word at offset 0
 * and sprintf's "%c:\\" into offset 2, and 0x246ee memmoves 117 = 9 * 13
 * bytes from offset 81 + 13 down to offset 81 and then calls getdir on
 * offset 2 -- a word count, a path of 79 bytes, and ten 13-byte names.
 *
 * Flags: teamsel.c's set, less -W, plus -@peaptr.  See the note there.
 */
#include "portab.h"

EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID fs_replace_filename();			/* 0x2e5c4 */

struct dirlist {
	WORD dl_num;
	BYTE dl_path[79];
	BYTE dl_name[10][13];
};

VOID dirpath(dl, name, dest)
struct dirlist *dl;
BYTE *name;
BYTE *dest;
{
	strcpy(dest, dl->dl_path);
	fs_replace_filename(dest, name);
}
