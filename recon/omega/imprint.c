/*
 * IMPRINT.C - write the user record, at 0x1356a..0x1378e (548 bytes).
 * Two link a6 frames, no tail gap, 76 bytes of .data at 0x32692..0x326de,
 * directly before scanner.c's.
 *
 *   wrtuid  (0x1356a)  the fileproc/fileact write callback: one Fwrite of the
 *                      20-byte record at usrrec.ur_clr, true on a full-length write.
 *   imprint (0x13592)  "Imprinting in Progress!".  From an ID disk it rewrites
 *                      uidfile.  In hard-drive mode there is no ID disk: the
 *                      record goes to <usrrec.ur_name>.UID in the selector's
 *                      current directory, and every file of the prototype
 *                      user directory PROTO.USR is copied into the user's
 *                      own directory <usrrec.ur_name> (a failed read reports both
 *                      paths through Error).
 *
 * COINED: edmkpos (0x1102c, a mark's position in the edit buffer),
 * rdcopy (0xd9f6) and wrcopy (0xda22), the 10240-byte copy callbacks.
 *
 * PROTO.USR, then: USER.UID is the record on an ID disk; in hard-drive mode
 * the record becomes <name>.UID and PROTO.USR is the template directory a new
 * user's own directory is populated from.
 *
 * DATA.  76 bytes at 0x32692, ending exactly where scanner.c's begin at
 * 0x326de.  The two concatenate byte-identically under this file's flags --
 * no flag conflict, but scanner.c does not need -V and this file does, so
 * that is weak evidence and they are registered separately.
 *
 * A CORRECTION to committed strfind.c: it said nullproc 0x2e49e is called
 * from nowhere in the image.  imprint calls it, at 0x13632.
 *
 * BYTE-IDENTICAL: 548 bytes of text, 0 masked and 0 strong mismatches, and
 * 76 bytes of data identical to the image.
 *
 * Flags: baseline plus c168 -W -V.  -V is line + 2 as lea / move.l / addq.l,
 * as in tnkpane.c.
 */
#include "portab.h"

typedef struct {
	BYTE	ur_clr;			/* the clearance level, 1..10 */
	BYTE	ur_name[9];		/* the employee name, "Fred" */
	BYTE	ur_pass[10];		/* the password */
} USRREC;			/* the 20 bytes on the user ID disk */

EXTERN VOID edcopy();			/* 0x10852 */
EXTERN BOOLEAN ednextl();		/* 0x10d1e */
EXTERN WORD edmkpos();			/* 0x1102c */
EXTERN VOID dlgmsg();			/* 0x12ee6 */
EXTERN VOID setdirs();			/* 0x14f3e */
EXTERN VOID fsscan();			/* 0x15072 */
EXTERN VOID seldrv();			/* 0x15636 */
EXTERN VOID fldpath();			/* 0x1566a */
EXTERN VOID seldir();			/* 0x1568a */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN BOOLEAN fileact();		/* 0x2caec */
EXTERN VOID fileproc();			/* 0x2cc86 */
EXTERN VOID nullproc();			/* 0x2e49e */
EXTERN VOID fs_replace_filename();	/* 0x2e5c4 */
EXTERN VOID getdir();			/* 0x2eee0 */
EXTERN WORD Fwrite();			/* 0x2f7e8 */
EXTERN VOID addext();			/* 0x2fb44 */
EXTERN BYTE *strcpy();			/* 0x2fd3e */
EXTERN BOOLEAN rdcopy();		/* 0xd9f6 */
EXTERN BOOLEAN wrcopy();		/* 0xda22 */

EXTERN USRREC usrrec;			/* 0x357ce -- omega.c */
EXTERN BYTE simname[];			/* 0x38eb2 */
EXTERN BYTE hdmode;			/* 0x390d0 */
EXTERN BYTE uidfile[];			/* 0x3af84 */

BOOLEAN wrtuid(fh)
WORD fh;
{
	return (Fwrite(fh, &usrrec, 20) == 20);
}

VOID imprint()
{
	BYTE from[80];
	BYTE to[80];
	BYTE line[20];

	dlgmsg("%s%s", "\n\ncImprinting in Progress!\n", "cPlease Wait\n");
	if (hdmode) {
		seldrv(0);
		fldpath(usrrec.ur_name, simname);
		strcpy(uidfile, simname);
		addext(uidfile, "UID", (BYTE) -1);
		fileproc(2, uidfile, 4, wrtuid);
		nullproc(simname);
		seldir("PROTO.USR");
		setdirs(0);
		fsscan(0L);
		setdirs((BYTE) -1);
		fldpath("a", from);
		seldrv(0);
		seldir(usrrec.ur_name);
		while (edmkpos(1) > 0) {
			getdir(from, from);
			edcopy(line, 19);
			fs_replace_filename(from, line + 2);
			fldpath(line + 2, to);
			if (fileact(2, from, 0, rdcopy, (BYTE) -1))
				fileact(2, to, 4, wrcopy, (BYTE) -1);
			else {
				Error("f'%s'", from);
				Error("t'%s'", to);
			}
			ednextl();
		}
	} else
		fileproc(2, uidfile, 1, wrtuid);
}
