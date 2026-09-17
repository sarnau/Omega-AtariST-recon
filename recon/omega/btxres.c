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
#include "btxres.h"
#include "fileact.h"
#include "fileio.h"
#include "grpmem.h"
#include "string.h"
#include "text.h"
#include "txtres.h"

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
		fileproc(disk, path, FA_READ, txt_resource);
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

	memmove_src2dest(group_get_ptr(group), &hdr, sizeof(hdr));
	return (hdr.th_count);
}
