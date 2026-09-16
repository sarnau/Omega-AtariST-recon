/*
 * RETSCAN.C - the identification disk's retina check and password login,
 * at 0x13cc2..0x14092.
 *
 * Two link a6 frames and no tail gap, 976 bytes, and 406 bytes of .data at
 * 0x3270e, between scanner.c's strings and the imprint screen's.
 *
 *   0x13cc2  retscan  450  "Look into retinal scanner to record/verify
 *                          retina pattern" -- 2 records, 1 verifies
 *   0x13e84  chkpass  526  "Employee name: %s", "Enter Personal Password"
 *
 * chkpass reads the ID disk, asks for the password over an 8-character
 * field that echoes X's, and compares it case-insensitively with the one on
 * the disk.  A match goes on to retscan(1); a mismatch shows
 * "<< SECURITY BREACH >>  Invalid Password!", sounds the alarm tone and
 * returns 0.  retscan runs the scanner animation and, when recording,
 * writes the user record back to the disk.
 *
 * THE USER RECORD is the 20 bytes committed wrtuid writes: usrrec.ur_clr 0x357ce
 * (the clearance level, one byte), usrrec.ur_name 0x357cf (nine bytes) and usrrec.ur_pass
 * 0x357d8 (the remaining ten).  The first two addresses are committed
 * crdok.c's and mainscr.c's, which bracket the name at nine bytes.
 *
 * NAMES.  retscan, chkpass and usrrec.ur_pass are COINED; so are the callee names
 * dlgmsg, btnbar, iddisk, imprint, edcopy, pwmask and dlgres, from Ghidra
 * leads, and all are provisional.  scanner and idclear are committed
 * scanner.c's; this file first called them scanseq and scanclr.
 *
 * BYTE-IDENTICAL: 976 bytes of text, 0 masked and 0 strong mismatches, and
 * 406 bytes of data identical to the image.
 *
 * FLAGS: the base plus -W -1 -Q -- together they give each ?: between two
 * strings as lea / move.l a0,d0 rather than a direct pea; resume.c carries
 * the same three.
 */
#include "portab.h"

typedef struct {
	BYTE	ur_clr;			/* the clearance level, 1..10 */
	BYTE	ur_name[9];		/* the employee name, "Fred" */
	BYTE	ur_pass[10];		/* the password */
} USRREC;			/* the 20 bytes on the user ID disk */

EXTERN VOID fillrec();			/* 0x29626 */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN VOID ctrtext();			/* 0x23a5e */
EXTERN VOID drawbox();			/* 0x23e18 */
EXTERN VOID dlgmsg();			/* 0x12ee6 */
EXTERN WORD dlgrun();			/* 0xd530 */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN VOID winset();			/* 0xfef6 */
EXTERN VOID delrgn();			/* 0x104fe */
EXTERN VOID edcopy();			/* 0x10852 */
EXTERN VOID edsel();			/* 0x10ac2 */
EXTERN VOID edmark();			/* 0x10fc6 */
EXTERN VOID edfmt();			/* 0x11aba */
EXTERN VOID btnbar();			/* 0x12fec */
EXTERN BOOLEAN iddisk();		/* 0x1329e */
EXTERN VOID imprint();			/* 0x13592 */
EXTERN VOID scanner();			/* 0x13bda */
EXTERN VOID idclear();			/* 0x13c86 */
EXTERN WORD pwmask();			/* 0x12e78 */
EXTERN VOID dtone();			/* 0x2cff2 */
EXTERN BOOLEAN stricmp();		/* 0x2f526 */

EXTERN USRREC usrrec;			/* 0x357ce -- omega.c */
EXTERN WORD dlgres;			/* 0x36bec */

BOOLEAN retscan(mode)
WORD	mode;
{
	WORD	res;

	fillrec(8027, 8008, 8037, 8108, 1);
	prntat(8027, 8020, -2, "Identification Disk");
	prntat(8032, 8036, -2, "Authorized");
	dlgmsg("\n\ncLook into retinal scanner\ncto %s retina pattern!\ncPress Enter to scan.",
		mode == 2 ? "record" : "verify");
	fillrec(8038, 8014, 8039, 8100, 2);
	fillrec(8045, 8014, 8046, 8100, 2);
	ctrtext(8040, 8014, 86, 16, "%s Recognized", usrrec.ur_name);
	ctrtext(8081, 8057, 50, 16, "Standing By");
	res = dlgrun(0L, 0L);
	if (res == 2) {
		ctrtext(8081, 8057, 50, 16, "    Off    ");
		idclear();
		return 0;
	}
	scanner();
	if (mode == 2)
		imprint();
	dlgmsg("cRetina Pattern %s\n%s%s", mode == 2 ? "Recorded" : "Verified",
		"cEntry Access Approved\n\n", "cPress Enter to enter OSI!");
	res = dlgrun(0L, 0L);
	if (res == 2) {
		idclear();
		return 0;
	}
	return (BYTE) -1;
}

BOOLEAN chkpass()
{
	BYTE	pass[10];

	if (!iddisk(1))
		return 0;
	btnbar(4);
	fillrec(8038, 8008, 8062, 8110, 1);
	ctrtext(8038, 8008, 100, 16, "Employee name: %s", usrrec.ur_name);
	ctrtext(8042, 8008, 100, 16, "Enter Personal Password");
	drawbox(8047, 8037, 8055, 8079, 2);
	ctrtext(8057, 8008, 100, 16, "Press Enter to authorize!");
	edfmt((BYTE) -1, 8);
	edsel(3);
	edmark(0);
	delrgn(1);
	DLItem(4, 40, 8049, 8040);
	winset(0, 3, 8049, 8040, 1, 9);
	DLItem(4, 25);
	dlgres = dlgrun(0L, pwmask);
	if (dlgres == 2)
		return 0;
	DLItem(4, 17);
	winset(0, -1);
	edmark(0);
	edcopy(pass, 8);
	if (stricmp(pass, usrrec.ur_pass)) {
		return retscan(1);
	} else {
		dlgmsg("%s%s%s", "\nc<< SECURITY BREACH >>\n\n", "cInvalid Password!\n",
			"cPress Enter to continue.");
		dtone();
		dlgres = dlgrun(0L, 0L);
		return 0;
	}
}
