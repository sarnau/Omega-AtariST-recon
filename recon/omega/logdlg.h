/*
 * LOGDLG.H - what logdlg.c defines for the other modules.
 */
#ifndef LOGDLG_H
#define LOGDLG_H

/*
 * The login dialog's items, counted from 0.
 */
#define LG_BUTTON1	1	/* the button bar, btnbar() */
#define LG_BUTTON2	2
#define LG_BUTTON3	3
#define LG_EDIT		4	/* the name field (edarea) */
#define LG_PASS		5	/* the password field (logedit) */
#define LG_KEYS		6	/* logkey */
#define LG_FIELDH	4	/* the name and password fields' size */
#define LG_FIELDW	38

EXTERN WORD logedit();			/* 0x12d0e */
EXTERN WORD edidle();			/* 0x12de2 -- LG_BUTTON1 on with text */
EXTERN WORD pwmask();			/* 0x12e78 */
EXTERN VOID dlgmsg();			/* 0x12ee6 */
EXTERN VOID btnbar();			/* 0x12fec -- load a button-bar preset into items 1..3 */
EXTERN WORD logkey();			/* 0x13122 */
EXTERN VOID logdraw();			/* 0x13136 -- draw the login screen, build its dialog */
EXTERN BYTE *btntab[][3];		/* 0x324fe */

#endif
