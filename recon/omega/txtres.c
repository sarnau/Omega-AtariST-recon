/*
 * TXTRES.C - reading a TEXT resource into group memory, at 0x2de0c.
 *
 * The first module below the copy protection.  A TEXT file opens with a
 * twelve-byte header carrying the magic and a count, followed by that many
 * longs; both are read straight into the group's memory, and only then is the
 * body appended.  Every failure is the same answer, so the reservation the
 * caller made has to be given back on the way out -- which is what the second
 * function is for.
 *
 * Ghidra calls these fileio_read_text_resource_header and
 * fileio_read_text_resource.  Both would truncate to the same eight characters
 * Alcyon keeps, so the identifiers here are shorter.
 *
 * Flags: as fsdrive.c.
 */
#include "portab.h"

#define TEXT_MAGIC	0x54455854L		/* 'TEXT' */

typedef struct {
	LONG th_magic;
	LONG th_reserved;
	WORD th_flags;
	WORD th_count;
} TEXTHDR;

EXTERN WORD Fread();			/* 0x2f7c6 */
EXTERN BOOLEAN group_add_to_group_memory();	/* 0x435a -- grpmem.c */
EXTERN VOID group_decr_slot_count();			/* 0x04442 */
EXTERN BOOLEAN grpappf();			/* 0x044f2 */

BOOLEAN txt_header(fhandle)
WORD fhandle;
{
	TEXTHDR hdr;
	BYTE offsets[560];
	WORD n;

	if (Fread(fhandle, &hdr, 12) != 12 || hdr.th_magic != TEXT_MAGIC) {
		return (FALSE);
	}
	if (!group_add_to_group_memory(&hdr, 12)) {
		return (FALSE);
	}
	n = hdr.th_count << 2;
	if (Fread(fhandle, offsets, n) != n) {
		return (FALSE);
	}
	if (!group_add_to_group_memory(offsets, n)) {
		return (FALSE);
	}
	return ((BYTE) -1);
}

BOOLEAN txt_resource(fhandle)
WORD fhandle;
{
	if (!txt_header(fhandle)) {
		group_decr_slot_count();
		return (FALSE);
	}
	return (grpappf(fhandle));
}
