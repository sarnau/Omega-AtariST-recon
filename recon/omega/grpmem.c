/*
 * GRPMEM.C - the FAR-memory file groups: reserve, fill, drop, look up.
 *
 * A group is a number 0..29 the caller picks; grpslot[] maps it to a slot
 * in load order.  Each slot remembers the file it holds (a 14-byte name)
 * and where its bytes start; grpaddr[grpnum] is the fill pointer of the
 * slot being loaded.  grplru[] holds slot numbers, most recently used first.
 *
 * Ten link a6 frames, 0x04170..0x045fe, and the six literals at 0x30f70.
 *
 * NAMES.  grpclear is sndidle.c's, grpresrv btxres.c's and tload.c's,
 * grpskip tlbread.c's, grpfree sndfree.c's and tsave.c's, grpdrop tsave.c's,
 * grpappf txtres.c's, group_decr_slot_count txtres.c's (0x4442, by its
 * object's relocation), group_get_ptr btxres.c's, grpload sndload.c's (0x4556:
 * seven calls from 0x283aa).  group_add_to_group_memory is thuffrd.c's.
 * txtres.c called the same address grpaddm and btxres.c called grpfree's
 * group_release_group; both now use these names.  COINED: grpdel
 * 0x47d2 (delete slot i), grppurg 0x499e (evict an unreferenced slot, false if
 * none), and the bss names grpname, grplru, grpend, grpaddr, grpslot, grpnum.
 *
 * SOURCE FORMS.  `(WORD) (p - q)' with -@asgltoi is the ext.l after the
 * long subtraction at 0x4384.
 *
 * Flags: -@idxstore -@bopidxl -@idxnest -@asgltoi -@idxthru -M (-U neutral).
 */
#include "portab.h"

#define NGROUPS	30

EXTERN VOID getfilename();			/* 0x2efa6 -- path.c */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN BOOLEAN stricmp();		/* 0x2f526 */
EXTERN WORD memchr();			/* 0x308fe */
EXTERN VOID memmove_src2dest();		/* 0x30894 */
EXTERN VOID memset();			/* 0x308d4 */
EXTERN BYTE *strcpy();			/* 0x2fd3e */
EXTERN WORD Fread();			/* 0x2f7c6 */
EXTERN VOID fileproc();			/* 0x2cc86 */
EXTERN BOOLEAN grppurg();		/* 0x0499e */
EXTERN VOID grpdel();			/* 0x047d2 */

EXTERN BYTE grpname[][14];		/* 0x364e4 */
EXTERN BYTE grplru[];			/* 0x36688 */
EXTERN BYTE *grpend;			/* 0x366a6 */
EXTERN BYTE *grpaddr[];			/* 0x366aa */
EXTERN BYTE grpslot[];			/* 0x36728 */
EXTERN WORD grpnum;			/* 0x36746 */

BOOLEAN grpresrv();
BOOLEAN group_add_to_group_memory();
BOOLEAN grpskip();
VOID group_decr_slot_count();
VOID grpdrop();
BOOLEAN grpappf();

VOID grpclear()
{
	grpdrop(0L);
}

BOOLEAN grpresrv(name, group)
BYTE *name;
WORD group;
{
	WORD i;
	BYTE fname[80];

	getfilename(name, fname);
	fname[13] = 0;
	if (group < 0 || group >= NGROUPS)
		Error("Invalid group (%d)", group);
	if (grpslot[group] >= 0)
		Error("Group %d in use for '%s'", group, grpname[grpslot[group]]);
	for (i = 0; i < grpnum; i++) {
		if (stricmp(grpname[i], fname)) {
			grpslot[group] = i;
			memmove_src2dest(grplru, grplru + 1, memchr(grplru, grpnum, i));
			grplru[0] = i;
			return ((BYTE) -1);
		}
	}
	if (grpnum >= NGROUPS && !grppurg()) {
		Error("FCLoad: too many file groups");
		return ((BYTE) -1);
	}
	strcpy(grpname[grpnum], fname);
	grpslot[group] = grpnum;
	memmove_src2dest(grplru, grplru + 1, grpnum);
	grplru[0] = grpnum;
	grpnum++;
	grpaddr[grpnum] = grpaddr[grpnum - 1];
	return (FALSE);
}

BOOLEAN group_add_to_group_memory(buf, n)
BYTE *buf;
WORD n;
{
	BYTE *p;
	LONG off;

	off = (WORD) (grpaddr[grpnum] - grpaddr[grpnum - 1]);
	if (!grpskip(n))
		return (FALSE);
	p = grpaddr[grpnum - 1] + off;
	memmove_src2dest(buf, p, n + 1);
	return ((BYTE) -1);
}

BOOLEAN grpskip(n)
WORD n;
{
	BYTE *p;

	do {
		p = grpaddr[grpnum] + n;
		if (p <= grpend) {
			grpaddr[grpnum] = p;
			return ((BYTE) -1);
		}
	} while (grppurg());
	Error("Out of FAR memory!");
	return (FALSE);
}

VOID group_decr_slot_count()
{
	grpnum--;
}

VOID grpfree(group)
WORD group;
{
	grpslot[group] = -1;
}

VOID grpdrop(name)
BYTE *name;
{
	WORD i;
	BYTE fname[80];

	if (!name) {
		grpnum = 0;
		memset(grpslot, NGROUPS, -1);
	} else {
		getfilename(name, fname);
		fname[13] = 0;
		for (i = 0; i < grpnum; i++)
			if (stricmp(grpname[i], fname))
				grpdel(i--);
	}
}

BOOLEAN grpappf(fd)
WORD fd;
{
	WORD n;
	BYTE buf[512];

	while ((n = Fread(fd, buf, 512)) > 0) {
		if (n & 1)
			n++;
		if (!group_add_to_group_memory(buf, n)) {
			n = -1;
			break;
		}
	}
	if (n < 0) {
		group_decr_slot_count();
		return (FALSE);
	}
	return ((BYTE) -1);
}

VOID grpload(disk, name, group)
BYTE disk;
BYTE *name;
WORD group;
{
	if (!grpresrv(name, group))
		fileproc(disk, name, 0, grpappf);
}

BYTE *group_get_ptr(group)
WORD group;
{
	if (group < 0 || group >= NGROUPS)
		Error("Invalid group number (%d)", group);
	if (grpslot[group] < 0)
		Error("Refrencing a non-loaded group (%d)", group);
	return (grpaddr[grpslot[group]]);
}
