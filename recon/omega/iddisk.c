/*
 * IDDISK.C - read the identification disk, at 0x1329e..0x1356a.
 *
 * One link a6 frame, 716 bytes, and 256 bytes of .data at 0x32592, between
 * the login screen's "off" and the imprint routine's "%s%s".
 *
 * iddisk(mode) loops until a user record has been read: it asks for an ID
 * disk "for personnel imprinting." (mode 2) or "verifying." (mode 1), then
 * either lets the player pick a UID file with the file selector -- always,
 * in hard-drive mode -- or tries drives A, B and C in turn for USER.UID,
 * skipping C when no second floppy exists.  It reads the 20-byte record
 * straight into usrrec.ur_clr/usrrec.ur_name/usrrec.ur_pass.
 *
 *   mode 2, a name already on the disk:  "Are you sure you want to erase
 *                                         '<name>'?"
 *   mode 1, no name on the disk:         "Identification disk has not been
 *                                         imprinted.  Press New to imprint."
 *
 * Cancel returns 0 and success returns (BYTE) -1 -- the bytes settle it at
 * 0x132f4, and Ghidra's decompile has it backwards, as idinfo.c noted.
 * On success the file's path goes to uidfile and the selector moves to its
 * directory, so the imprint that may follow writes back to the same place.
 *
 * NAMES.  iddisk and every callee are committed spellings; nothing COINED.
 *
 * SOURCE FORMS PINNED BY A BYTE.  Fread is compared unsigned (bcc), hence
 * UWORD Fread().  The drive-C skip is a braced `{ continue; }'.  The name
 * tests are `usrrec.ur_name[0] != 0L', for the ext.l / cmp.l.
 *
 * BYTE-IDENTICAL: 716 bytes of text, 0 masked and 0 strong mismatches, and
 * 256 bytes of data identical to the image.
 *
 * FLAGS: retscan.c's set plus -M -- base, -Q -M -W -1 -- and c068 -c for the
 * one-byte locals.
 */
#include "portab.h"

typedef struct {
	BYTE	ur_clr;			/* the clearance level, 1..10 */
	BYTE	ur_name[9];		/* the employee name, "Fred" */
	BYTE	ur_pass[10];		/* the password */
} USRREC;			/* the 20 bytes on the user ID disk */

EXTERN WORD dlgrun();			/* 0xd530 */
EXTERN VOID dlgmsg();			/* 0x12ee6 */
EXTERN VOID btnbar();			/* 0x12fec */
EXTERN VOID logdraw();			/* 0x13136 */
EXTERN VOID setdirs();			/* 0x14f3e */
EXTERN BOOLEAN selopen();		/* 0x15428 */
EXTERN VOID seldrv();			/* 0x15636 */
EXTERN VOID fldpath();			/* 0x1566a */
EXTERN VOID seldir();			/* 0x1568a */
EXTERN VOID beep();			/* 0x2cfac */
EXTERN WORD drive_is_available();	/* 0x2e660 */
EXTERN VOID getname();			/* 0x2ef2e */
EXTERN WORD Fopen();			/* 0x2f744 */
EXTERN UWORD Fread();			/* 0x2f7c6 */
EXTERN WORD Fclose();			/* 0x2f80a */
EXTERN VOID strcpy();			/* 0x2fd3e */

EXTERN USRREC usrrec;			/* 0x357ce -- omega.c */
EXTERN WORD dlgres;			/* 0x36bec */
EXTERN BYTE simname[];			/* 0x38eb2 */
EXTERN BYTE hdmode;			/* 0x390d0 */
EXTERN BYTE uidfile[];			/* 0x3af84 */

BYTE iddisk(mode)
WORD mode;
{
	BYTE	drv;
	BYTE	ok;
	WORD	fd;

	do {
		btnbar(1);
		dlgmsg("cInsert an ID disk\ncinto any access slot\ncfor %s\n\ncPress Enter to start.",
		    mode == 2 ? "personnel imprinting." : "verifying.");
		dlgres = dlgrun(0L, 0L);
		if (dlgres == 2)
			return 0;
		if (dlgres == 3 || hdmode) {
			if (hdmode && dlgres != 3) {
				seldrv(0);
				setdirs(0);
			}
			if (ok = selopen("UID", simname)) {
				if ((fd = Fopen(simname, 0)) >= 0)
					ok = (BYTE) -1;
				else
					ok = 0;
			}
			if (hdmode && dlgres != 3)
				setdirs((BYTE) -1);
			logdraw();
		} else {
			for (drv = 0, ok = 0; ok == 0 && drv < 3; drv++) {
				if (drv >= 2 && !drive_is_available(1)) {
					continue;
				}
				seldrv(drv);
				fldpath("USER.UID", simname);
				if ((fd = Fopen(simname, 0)) >= 0)
					ok = (BYTE) -1;
			}
			if (!ok)
				seldrv(0);
		}
		if (ok) {
			if (Fread(fd, &usrrec, 20) < 20)
				ok = 0;
			Fclose(fd);
		}
		if (mode == 2 && ok && usrrec.ur_name[0] != 0L) {
			dlgmsg("\ncAre you sure you want\ncto erase '%s'?", usrrec.ur_name);
			btnbar(2);
			dlgres = dlgrun(0L, 0L);
			if (dlgres == 2)
				ok = 0;
		}
		if (mode == 1 && ok && usrrec.ur_name[0] == 0L) {
			btnbar(3);
			dlgmsg(" Identification disk has\n  not been imprinted.\n Press New to imprint.\n\ncPress OK to continue.");
			dlgres = dlgrun(0L, 0L);
			return 0;
		}
		if (!ok)
			beep();
	} while (!ok);
	strcpy(uidfile, simname);
	getname(simname, simname);
	seldir(simname);
	return (BYTE) -1;
}
