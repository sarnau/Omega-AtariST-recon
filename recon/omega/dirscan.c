/*
 * DIRSCAN.C - handing every entry of a disk block's directory to a callback,
 * at 0x249b2.
 *
 * One function, 244 bytes, a single link a6 frame and no tail gap.  It is
 * another method on the file selector's 212-byte disk block -- the static
 * instance at 0x36bf8 -- and sits between the block's own initialiser at
 * 0x2494c and the accessors dirpath.c (0x24b40) and dskdrv.c (0x24b6c), so
 * the DSK shape is dskdrv.c's unchanged.  It copies the path out of the block
 * at 0x249ba, which is the third of the four `pea 2(a0)' sites dskdrv.c lists
 * for the field.
 *
 * The single call site is 0x150b0, which pushes the global block, the caller's
 * own extension filter and the callback at 0x1458c -- a routine taking
 * (BYTE *name, BYTE isdir) that prefixes the folder glyph pair "\032\033" at
 * 0x32aa0 or the two spaces at 0x32aa4, drops the extension of a plain file
 * and adds the line to the selector's list.  It reads its second argument at
 * offset 13, so that argument is a byte-wide flag; and the push order at the
 * call site fixes the three arguments as block, filter, callback.
 *
 * The walk itself is the fs_ family from fsvalid.c: the path with "*.*"
 * appended is handed to fs_validate_filename with FA_SUBDIR so directories
 * come back alongside files, fs_next_filename yields each name and
 * fs_attribute classifies it.  "." and ".." are dropped; a file is passed on
 * only when its extension matches the filter, and every file is passed on
 * when there is no filter.
 *
 * BYTE-IDENTICAL: 244 bytes.  Flags: the GRP9 baseline plus -W and -@peaptr,
 * and c068's -c.
 *
 * -W is the ext.w at 0x24a3c that widens (BYTE) -1 for the push, the same
 * flag simclik.c and teamsel.c need.  -@peaptr is dirpath.c's, for the
 * pea 2(a0) that takes the address of dk->dk_path.  -c is the char-local
 * packing: isdir is the last local declared and the original puts it at -165
 * inside a frame of 166, so the odd byte is not rounded up on its own, only
 * the frame is.  Without it the byte lands at -166 and both of its references
 * differ.
 */
#include "portab.h"

#define FA_SUBDIR	0x10

EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID fs_replace_filename();			/* 0x2e5c4 */
EXTERN WORD fs_validate_filename();			/* 0x2e6c2 */
EXTERN BYTE *fs_next_filename();			/* 0x2e8a8 */
EXTERN WORD fs_attribute();			/* 0x2ea74 */
EXTERN VOID getext();			/* 0x2ef64 */
EXTERN BOOLEAN stricmp();			/* 0x2f526 */

/*
 * The dialog's disk block, as dskdrv.c has it.
 */
typedef struct {
	WORD	dk_nitem;			/* entries below; the init sets it to 1 */
	BYTE	dk_path[79];			/* "A:\" and whatever is under it */
	BYTE	dk_item[10][13];		/* 8.3 names, twelve characters cut */
} DSK;

VOID dirscan(dk, ext, fn)
DSK *dk;
BYTE *ext;
WORD (*fn)();					/* VOID (*)() is not accepted here */
{
	BYTE path[80];
	BYTE fext[80];
	BYTE *name;
	BYTE isdir;

	strcpy(path, dk->dk_path);
	fs_replace_filename(path, "*.*");
	fs_validate_filename(path, FA_SUBDIR);
	while (name = fs_next_filename()) {
		isdir = fs_attribute() & FA_SUBDIR;
		if (isdir) {
			if (*name == '.' && (!name[1] || (name[1] == '.' && !name[2]))) {
				continue;
			}
			(*fn)(name, (BYTE) -1);
		} else if (ext) {
			getext(name, fext);
			if (stricmp(ext, fext))
				(*fn)(name, 0);
		} else {
			(*fn)(name, 0);
		}
	}
}
