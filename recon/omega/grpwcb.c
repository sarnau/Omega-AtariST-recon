/*
 * GRPWCB.C - write a loaded group out to a file, at 0x045fe..0x0475c
 * (350 bytes), and 62 bytes of .data at 0x3100e..0x3104c.
 *
 *   grpwcb  (0x045fe)  the fileproc write callback: copies block wrslot
 *                      out of FAR memory through a 512-byte buffer and
 *                      Fwrites it; FALSE on a short write, else (BYTE) -1.
 *   grpwrit (0x046c0)  check the group number (0..29) and that it is
 *                      loaded, point wrslot at its block and hand grpwcb
 *                      to fileproc in mode 1 (create).  No caller in the
 *                      image -- no absolute long and no pc-relative
 *                      reference (Ghidra: group_write_UNUSED).
 *
 * BOUNDARIES.  0x0475c is a FLAG CONFLICT with grpkill.c: grpwcb's
 * `p + n' is move.w n,d1 / ext.l d1 (0x0469c) and wants c168 -P off (with
 * -P it goes to d3, 3 mismatches, no flag or spelling found that fixes it);
 * grpdel's `&grplru[i]' is move.w i,d3 / ext.l d3 (0x04862) and wants -P on
 * (197 mismatches without).  Below, committed grpmem.c (0x04170..0x045fe)
 * concatenates with this file byte-identically under grpmem.c's flags plus
 * -9 (grpmem.c is -9-neutral): 1516 bytes text and the 220 bytes of .data
 * 0x30f70..0x3104c, 0 masked / 0 strong -- weak evidence for one file.  The
 * two strings here repeat group_get_ptr's (0x30fd0, 0x30fea); Alcyon does
 * not pool literals, so that fits either layout.  This .data ends where
 * statdrw.c's gaugreg begins (0x3104c).
 *
 * NAMES.  Data names are grpmem.c's.  COINED: grpwcb, grpwrit, and wrslot
 * 0x36726 (the slot grpwcb writes; read and written only here).
 *
 * `(grpaddr + 1)[i]' under -9 is what gives lea 0x366ae; the (WORD) cast on
 * the slot length is the ext.l after the sub.l (-@asgltoi), and -@bopidxl
 * the sub.l 0(a0,d1.w),d0, as in grpmem.c and rstbatl.c.
 *
 * Flags: baseline plus c168 -9 -@bopidxl -@asgltoi.
 */
#include "portab.h"

EXTERN VOID Error();			/* 0x15be4 */
EXTERN VOID fileproc();			/* 0x2cc86 */
EXTERN WORD Fwrite();			/* 0x2f7e8 */
EXTERN VOID memmove_src2dest();		/* 0x30894 */

EXTERN BYTE *grpaddr[];			/* 0x366aa */
EXTERN WORD wrslot;			/* 0x36726 */
EXTERN BYTE grpslot[];			/* 0x36728 */

BOOLEAN grpwcb(fh)
WORD fh;
{
	BYTE *p;
	LONG size;
	LONG left;
	WORD n;
	BYTE buf[512];

	p = grpaddr[wrslot];
	size = (WORD) ((grpaddr + 1)[wrslot] - grpaddr[wrslot]);
	for (left = size; left > 0; left -= n) {
		if (left >= 512)
			n = 512;
		else
			n = left;
		memmove_src2dest(p, buf, n);
		if (Fwrite(fh, buf, n) < n)
			return (FALSE);
		p = p + n;
	}
	return ((BYTE) -1);
}

VOID grpwrit(disk, name, grp)
BYTE disk;
BYTE *name;
BYTE grp;
{
	if (grp < 0 || grp >= 30)
		Error("Invalid group number (%d)", grp);
	if (grpslot[grp] < 0)
		Error("Refrencing a non-loaded group (%d)", grp);
	wrslot = grpslot[grp];
	fileproc(disk, name, 1, grpwcb);
}
