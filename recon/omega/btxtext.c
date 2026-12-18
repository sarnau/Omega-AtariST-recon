/*
 * BTXTEXT.C - copying one string out of a BTX text resource, at 0x2dd10.
 *
 * 252 bytes, one link a6,#-26 frame, no tail gap: 0x2dd0e is the rts of
 * btxres.c and 0x2de0c is txtres.c's link.  Called by jsr from prserr.c
 * (0x75e) and txtpane.c (0x3b12), both of which already name it btx_text;
 * the binary's own "invalid text id (%d,%d/%d)" says the same thing.
 *
 * The group holds what txtres.c loaded: the twelve-byte TEXTHDR, count longs
 * of string offsets, then the strings.  A string runs to the next offset, or
 * for the last one to the header's second long -- which is therefore not
 * reserved, but one more absolute offset of the same kind as the table's,
 * measured from the start of the resource, and so the resource's whole
 * length.  Calling it a body length would put the subtraction below on the
 * wrong origin.  All six .BTX files across the three discs agree: that long
 * is the file size exactly, and the first string begins at 12 + count * 4.
 * The copy is terminated in the caller's buffer.
 *
 * The offset of the table entry is an unsigned word (and.l #$ffff at
 * 0x2dd76).  `(UWORD) (12 + (id << 2))' says so; `sizeof(TEXTHDR) + id *
 * sizeof(LONG)' builds the same bytes, but only under c068 -S, which no
 * neighbour takes.
 *
 * Flags: as txtres.c plus -@leftsh and -@ptrbase.
 *   -@leftsh   the 12 loaded before the shifted id (drop: 5 words).
 *   -@ptrbase  buf goes straight to a0 for buf[len] (drop: 7 words, +2 bytes).
 */
#include "portab.h"
#include "btxtext.h"
#include "grpmem.h"
#include "prntat.h"
#include "string.h"
#include "text.h"

VOID btx_text(group, id, buf)
WORD group;
WORD id;
BYTE *buf;
{
	TEXTHDR hdr;
	BYTE *p;
	LONG start;
	LONG next;
	WORD len;

	p = group_get_ptr(group);
	memmove_src2dest(p, &hdr, sizeof(hdr));
	if (id < 0 || id >= hdr.th_count) {
		Error("invalid text id (%d,%d/%d)", group, id, hdr.th_count);
		return;
	}
	p += (UWORD) (12 + (id << 2));
	memmove_src2dest(p, &start, 4);
	if (id == hdr.th_count - 1)
		len = hdr.th_reserved - start;
	else {
		memmove_src2dest(p + 4, &next, 4);
		len = next - start;
	}
	memmove_src2dest(group_get_ptr(group) + start, buf, len);
	buf[len] = 0;
}
