/*
 * BTXRES.C - loading and releasing a BTX text resource, at 0x2dc5c.
 *
 * The caller names a file without an extension; "btx" is appended and the
 * group reserved, and only if the reservation is fresh -- it comes back false
 * when the group is already loaded -- is the file actually read, through
 * txt_resource() in txtres.c as the per-file callback.  The size accessor
 * copies the twelve-byte header back out of group memory and hands over the
 * count in it.
 *
 * The two empty functions at the head are in the image and called from
 * nowhere in it, like the one at 0x2e49e; Ghidra has no name for either.
 *
 * Ghidra calls these btx_load, btx_release and btx_get_size.  Flags: as
 * txtres.c plus -W, which is also what keeps this a separate object from it:
 * the (BYTE) -1 argument at 0x2dc84 is widened and txtres.c's (BYTE) -1
 * return at 0x2de94 is not.
 */
#include "portab.h"

typedef struct {
	LONG th_magic;
	LONG th_reserved;
	WORD th_flags;
	WORD th_count;
} TEXTHDR;

EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID addext();			/* 0x2fb44 */
EXTERN BOOLEAN grpresrv();			/* 0x04182 */
EXTERN VOID fileproc();			/* 0x2cc86 */
EXTERN BOOLEAN txt_resource();			/* 0x2de9c */
EXTERN VOID grpfree();			/* 0x4450 -- grpmem.c */
EXTERN BYTE *group_get_ptr();			/* 0x0458e */
EXTERN VOID memmove_src2dest();			/* 0x30894 */

VOID stub1()
{
}

VOID stub2()
{
}

VOID btx_load(disk, filename, group)
BYTE disk;
BYTE *filename;
WORD group;
{
	BYTE path[80];

	strcpy(path, filename);
	addext(path, "btx", (BYTE) -1);
	if (!grpresrv(path, group))
		fileproc(disk, path, 0, txt_resource);
}

VOID btx_release(group)
WORD group;
{
	grpfree(group);
}

WORD btx_size(group)
WORD group;
{
	TEXTHDR hdr;

	memmove_src2dest(group_get_ptr(group), &hdr, 12);
	return (hdr.th_count);
}
