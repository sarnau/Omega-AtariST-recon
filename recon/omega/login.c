/*
 * LOGIN.C - the login screen, at 0x14396..0x144a2.
 *
 * One link a6 frame, 268 bytes, and 138 bytes of .data at 0x328ea -- "start"
 * and the five lines of the employee message -- directly after committed
 * idinfo.c's data.
 *
 * Screen 1 of the screen dispatcher, which calls it at 0x2c654.  It loads the
 * "start" tiles and loops on "Employees: Insert an ID disk into any access
 * slot and press Verify.  Recruits: Either press New or Orient.": Verify runs
 * chkpass, New and Orient both run idinfo, and the sixth button quits.  It
 * repeats until one of those succeeds, then returns screen 20 (quit the
 * game) or 2 (the main screen).
 *
 * WHERE THE FILE ENDS.  The agent built 0x14396..0x1460c as one module and
 * it verifies that way, but the data says two files.  This file's literals
 * end at 0x32974, and the pane's initialised tables -- drive menus, drive
 * names, directory items -- begin exactly there; everything from 0x144a2 on
 * is pane start-up and pane handling.  Built separately, both halves are
 * byte-identical.  That is layout evidence, not a flag conflict.
 *
 * NAMES.  login and logdraw 0x13136 are COINED; chkpass and idinfo are
 * committed retscan.c's and idinfo.c's.  They are declared WORD here on
 * purpose: the ext.w after each call comes from a (BYTE) cast on the result,
 * and c068 drops that cast if the function is declared BYTE -- the same
 * property ifrange.c records.
 *
 * BYTE-IDENTICAL: 268 bytes of text, 0 masked and 0 strong mismatches, and
 * 138 bytes of data identical to the image.
 *
 * FLAGS: the base plus -@relvh -M -9 -@fold1 and as68 -c, the command line
 * the whole range was verified under; as68 -c keeps the switch's branches
 * word-sized.
 */
#include "portab.h"

typedef struct {
	LONG	mi_text;
	WORD	mi_val;
	BYTE	mi_key;
	BYTE	mi_flag;
} MITEM;

EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID logdraw();			/* 0x13136 -- draw the login screen, build its dialog */
EXTERN VOID dlgmsg();			/* 0x12ee6 */
EXTERN VOID btnbar();			/* 0x12fec -- load a button-bar preset into items 1..3 */
EXTERN VOID DLItem();			/* 0xd890 */
EXTERN WORD dlgrun();			/* 0xd530 */
EXTERN BOOLEAN chkpass();		/* 0x13e84 */
EXTERN WORD idinfo();			/* 0x14092 -- a BYTE function; see above */
EXTERN VOID dskcurr();			/* 0x24928 */
EXTERN WORD drive_is_available();	/* 0x2e660 */
EXTERN WORD edlines();			/* 0x10816 */
EXTERN VOID EdScroll();			/* 0x1131a */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID strcat();			/* 0x2fcc8 */
EXTERN BYTE *strchr();			/* 0x2fd8a */
EXTERN VOID edins();			/* 0x10336 -- insert a line in sorted order */

EXTERN BYTE dsgpath[];			/* 0x312f0 */
EXTERN WORD nbattle;			/* 0x390dc */
EXTERN BYTE selblk[];			/* 0x36bf8 */
EXTERN BYTE fsdirs;			/* 0x36cd0 */
EXTERN BYTE fsdrvs[];			/* 0x32a1c */
EXTERN BYTE *drvnams[];			/* 0x329d8 */
EXTERN WORD fstop;			/* 0x36bf0 */
EXTERN BYTE *fsfilt;			/* 0x36ccc */
EXTERN WORD fsrows;			/* 0x36cd2 */

WORD login(prev)
WORD prev;
{
	WORD	item;
	WORD	res;

	TLoad(1, "start", 1);
	logdraw();
	dsgpath[0] = 0;
	nbattle = 1;
	do {
		dlgmsg("%s%s%s%s%s", " Employees: Insert an ID\n",
		    "  disk into any access\n", "  slot and press Verify.\n",
		    " Recruits: Either press\n", "  New or Orient.");
		btnbar(0);
		DLItem(6, 25);
		item = dlgrun(0L, 0L);
		DLItem(6, 17);
		switch (item) {
		case 1:
			res = (BYTE) chkpass();
			break;
		case 2:
		case 3:
			res = (BYTE) idinfo();
			break;
		case 6:
			res = 2;
			break;
		}
	} while (!res);
	Tfree(1);
	return (res == 2 ? 20 : 2);
}

