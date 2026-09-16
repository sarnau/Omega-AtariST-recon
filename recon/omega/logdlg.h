/*
 * LOGDLG.H - what logdlg.c defines for the other modules.
 */
#ifndef LOGDLG_H
#define LOGDLG_H

EXTERN WORD logedit();			/* 0x12d0e */
EXTERN WORD edidle();			/* 0x12de2 -- dlgrun idle callback: item 1 enabled iff text */
EXTERN WORD pwmask();			/* 0x12e78 */
EXTERN VOID dlgmsg();			/* 0x12ee6 */
EXTERN VOID btnbar();			/* 0x12fec -- load a button-bar preset into items 1..3 */
EXTERN WORD logkey();			/* 0x13122 */
EXTERN VOID logdraw();			/* 0x13136 -- draw the login screen, build its dialog */
EXTERN BYTE *btntab[][3];		/* 0x324fe */

#endif
