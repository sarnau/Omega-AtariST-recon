/*
 * FILEACT.C - open/create/delete a file with a retry box, and the
 * drive-cycling wrapper, at 0x2caec..0x2cdde (754 bytes).
 *
 *   0x2caec  fileact   410  open (mode 0/2), create (4), delete (3) or
 *                            open-then-recreate (1) name, hand the handle
 *                            to proc, close; "The file ... was not found."
 *   0x2cc86  fileproc  344  prefix a drive letter from drvnum and retry
 *                            fileact across the drives, asking for the
 *                            System/Operations/User ID disk when it wraps
 *
 * .data 0x35900..0x359a2 (162 bytes) matches byte for byte.
 *
 * NAMES.  fileact and fileproc are the tree's (newsim.c, authscr.c and
 * others).  COINED: drvnum 0x35832, the drive being tried (0 = default,
 * 1 = A:, 2 = B:), a BYTE: every use is move.b / addq.b / clr.b.
 *
 * BOUNDARY at 0x2cdde: INVGet/INVSet cannot share this command line.
 * fileact needs -1 (return (ok) is not widened) and fileproc -P (the
 * promoted drvnum in 64 + drvnum goes to d3); under either one INVGet loses
 * its ext.w or moves r into d3.  Hence the L on 9L and 2L: under -P an int
 * constant added to a pointer routes through d3.
 *
 * FLAGS: c068 -s -c -Z; c168 the group baseline plus -W -K -Q -V -1 -M
 * -@ccbconst -P; as68 -j -k -q -r -m -c.
 */
#include "portab.h"

EXTERN WORD Fcreate();			/* 0x2f786 */
EXTERN WORD Fopen();			/* 0x2f744 */
EXTERN WORD Fclose();			/* 0x2f80a */
EXTERN WORD Fdelete();			/* 0x2f822 */
EXTERN VOID scrcopy();			/* 0x29e16 */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID getfilename();		/* 0x2efa6 */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN VOID msgbox();			/* 0x23abc */
EXTERN WORD kbd_stat();			/* 0x2bc8c */
EXTERN WORD mouschk();			/* 0x2b962 */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN WORD keyget();			/* 0x2bcb0 */
EXTERN WORD drive_is_available();	/* 0x2e660 */
EXTERN VOID msgwait();			/* 0x23b68 */

EXTERN BYTE drvnum;			/* 0x35832 */

BOOLEAN fileact(disk, name, mode, proc, retry)
WORD disk;
BYTE *name;
WORD mode;
BOOLEAN (*proc)();
BYTE retry;
{
	WORD fh;
	WORD key;
	WORD mx;
	WORD my;
	BYTE msg[90];
	BYTE ok;

	do {
		if (mode == 4)
			fh = Fcreate(name, 512);
		else
			fh = Fopen(name, mode == 2 ? 2 : 0);
		if (fh < 0) {
			if (!retry)
				return (FALSE);
			scrcopy();
			strcpy(msg, "The file ");
			getfilename(name, msg + 9L);
			setshow((BYTE) -1);
			msgbox(msg, "was not found.", "Any stroke to retry.",
			    "ESC or ` to cancel.");
			while (!kbd_stat() && !mouschk(7, &mx, &my))
				;
			scrflip();
			if (kbd_stat()) {
				if ((key = keyget()) == 27 || key == 96)
					return (FALSE);
			}
		}
	} while (fh < 0);
	if (mode == 3) {
		Fclose(fh);
		ok = Fdelete(name) >= 0;
	} else {
		if (mode == 1) {
			Fclose(fh);
			if ((fh = Fcreate(name, 512)) < 0)
				return (FALSE);
		}
		ok = (*proc)(fh);
		Fclose(fh);
	}
	return (ok);
}

VOID fileproc(disk, name, mode, proc)
BYTE disk;
BYTE *name;
WORD mode;
BOOLEAN (*proc)();
{
	BYTE path[80];
	BYTE start;
	BYTE *dname;

	if (name[0] && name[1] == ':')
		strcpy(path, name);
	else {
		path[1] = ':';
		strcpy(path + 2L, name);
	}
	start = drvnum;
	while ((BYTE) -1) {
		path[0] = 64 + drvnum;
		if (fileact(disk, drvnum ? path : name, mode, proc, 0)) {
			break;
		}
		drvnum++;
		if (drvnum >= 3)
			drvnum = 0;
		if (drvnum >= 2 && !drive_is_available(1))
			drvnum = 0;
		if (start == drvnum) {
			switch (disk) {
			case 0:
				dname = "the System Disk.";
				break;
			case 1:
				dname = "the Operations Disk.";
				break;
			case 2:
				dname = "your User ID Disk.";
				break;
			}
			msgwait("Please insert", dname, 0L, "Any Key To Continue");
		}
	}
}
