/*
 * IDINFO.C - the identification disk's "Enter Personal Info" screen, 0x14092.
 *
 * One function, 772 bytes, one link a6,#-2 frame; the rts at 0x14394 is
 * followed directly by the login screen's link at 0x14396, its only caller
 * (jsr at 0x14444, dialog results 2 and 3).  .data is the 70 bytes at
 * 0x328a4..0x328e9, directly after "...Press Enter to continue." and before
 * the login screen's "start" at 0x328ea.
 *
 * Unless in hard-drive mode, it first asks for an ID disk (iddisk(2), the
 * "personnel imprinting" variant) and gives up on Cancel.  Then it draws the
 * panel, opens two eight-character edit windows -- name at 8012, password at
 * 8064 -- and runs the dialog; button 1 while the name window is active
 * moves to the password window, anything else leaves the loop.  Cancel (2)
 * returns 0.  Otherwise it copies both fields into the 20-byte user record
 * wrtuid() writes (usrrec.ur_clr, usrrec.ur_name[9], usrrec.ur_pass[10]), resets the clearance to
 * 1 and returns what the retinal scan in "record" mode returns.
 *
 * NAMES.  This file's agent called the function imprint, but committed
 * retscan.c already gives that name to 0x13592, the routine that shows
 * "Imprinting in Progress!" and writes the record -- so this, the screen
 * that collects the name and password, is idinfo.  0x10852 follows
 * retscan.c's edcopy; this agent had called it edget.  All other callee
 * names are COINED from Ghidra leads and provisional.
 *
 * BYTE-IDENTICAL: 772 bytes of text, 0 masked and 0 strong mismatches, and
 * 70 bytes of data identical to the image.
 *
 * FLAGS: the base plus c068 -c (the two BYTE locals packed into a two-byte
 * frame) and c168 -W -1.
 */
#include "portab.h"

typedef struct {
	BYTE	ur_clr;			/* the clearance level, 1..10 */
	BYTE	ur_name[9];		/* the employee name, "Fred" */
	BYTE	ur_pass[10];		/* the password */
} USRREC;			/* the 20 bytes on the user ID disk */

EXTERN WORD dlgrun();			/* 0xd530 */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN VOID winset();			/* 0xfef6 */
EXTERN VOID delrgn();			/* 0x104fe */
EXTERN VOID edcopy();			/* 0x10852 -- copy the selected edit text out, n chars max */
EXTERN VOID edsel();			/* 0x10ac2 */
EXTERN VOID edmark();			/* 0x10fc6 */
EXTERN VOID edblink();			/* 0x11670 -- cursor blink on/off for the current window */
EXTERN VOID edfmt();			/* 0x11aba */
EXTERN VOID paneswp();			/* 0x12c7a -- flip edpane 2<->3, swap items 4 and 5 */
EXTERN WORD edidle();			/* 0x12de2 -- dlgrun idle callback: item 1 enabled iff text */
EXTERN VOID btnbar();			/* 0x12fec -- load a button-bar preset into items 1..3 */
EXTERN WORD iddisk();			/* 0x1329e -- "Insert an ID disk"; 0 on Cancel */
EXTERN BYTE retscan();			/* 0x13cc2 -- "Look into retinal scanner"; 0 on Cancel */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN VOID ctrtext();			/* 0x23a5e */
EXTERN VOID drawbox();			/* 0x23e18 */
EXTERN VOID fillrec();			/* 0x29626 */

EXTERN USRREC usrrec;			/* 0x357ce -- omega.c */
EXTERN WORD edpane;			/* 0x36bea -- the text window in use, 2 or 3 */
EXTERN WORD dlgres;			/* 0x36bec -- the last dlgrun() result */
EXTERN BYTE hdmode;			/* 0x390d0 -- hard-drive mode: no ID disk to insert */

BYTE idinfo()
{
	BYTE	ok;
	BYTE	done;

	if (!hdmode && !iddisk(2))
		return (0);
	btnbar(4);
	fillrec(8038, 8008, 8062, 8110, 1);
	ctrtext(8039, 8008, 100, 16, "Enter Personal Info");
	drawbox(8044, 8008, 8052, 8057, 2);
	drawbox(8044, 8059, 8052, 8108, 2);
	prntat(8053, 8008, 16, "  (name)      (password)");
	ctrtext(8057, 8008, 100, 16, "Press Enter to imprint.");
	edfmt((BYTE) -1, 8);
	edsel(3);
	winset(1, 3, 8046, 8064, 1, 9);
	edmark(0);
	delrgn(1);
	edblink(0);
	edsel(2);
	winset(0, 2, 8046, 8012, 1, 9);
	edmark(0);
	delrgn(1);
	DLItem(4, 40, 8046, 8012);
	DLItem(4, 25);
	DLItem(5, 40, 8046, 8064);
	DLItem(5, 25);
	edpane = 2;
	DLItem(1, 16);
	done = 0;
	while (!done) {
		dlgres = dlgrun(0L, edidle);
		if (dlgres == 1 && edpane == 2)
			paneswp();
		else
			done = -1;
	}
	if (dlgres == 2)
		return (0);
	DLItem(1, 24);
	DLItem(4, 17);
	DLItem(5, 17);
	winset(0, -1);
	winset(1, -1);
	edsel(2);
	edmark(0);
	edcopy(usrrec.ur_name, 8);
	edsel(3);
	edmark(0);
	edcopy(usrrec.ur_pass, 8);
	usrrec.ur_clr = 1;
	ok = retscan(2);
	return (ok);
}
