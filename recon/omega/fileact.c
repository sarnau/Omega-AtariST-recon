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
#include "drvavail.h"
#include "fileact.h"
#include "kbd.h"
#include "keyget.h"
#include "mouschk.h"
#include "msgbox.h"
#include "msgwait.h"
#include "omega.h"
#include "osbind.h"
#include "path.h"
#include "scrcopy.h"
#include "scrdiss.h"
#include "scrflip.h"
#include "string.h"
#include "tosdefs.h"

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
		if (mode == FA_CREATE)
			fh = Fcreate(name, 512);
		else
			fh = Fopen(name,
			    mode == FA_UPDATE ? RMODE_RW : RMODE_RD);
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
	if (mode == FA_DELETE) {
		Fclose(fh);
		ok = Fdelete(name) >= 0;
	} else {
		if (mode == FA_RECREATE) {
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
			case DISK_SYSTEM:
				dname = "the System Disk.";
				break;
			case DISK_OPS:
				dname = "the Operations Disk.";
				break;
			case DISK_USER:
				dname = "your User ID Disk.";
				break;
			}
			msgwait("Please insert", dname, 0L, "Any Key To Continue");
		}
	}
}
