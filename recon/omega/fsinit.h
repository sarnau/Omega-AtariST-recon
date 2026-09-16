/*
 * FSINIT.H - what fsinit.c defines for the other modules.
 */
#ifndef FSINIT_H
#define FSINIT_H

#include "menu.h"

EXTERN VOID fsinit();			/* 0x144a2 */
EXTERN VOID fsterm();			/* 0x144e6 */
EXTERN VOID fsscrl();			/* 0x144ee -- scroll the pane by n lines */
EXTERN VOID fsadd();			/* 0x1458c -- dirscan's callback, one line */
EXTERN MENU drvmenu;			/* 0x32974 */
EXTERN MITEM dskitms[];			/* 0x32988 */
EXTERN MITEM drvnams[];			/* 0x329d8 */
EXTERN MENU dskmenu;			/* 0x32a08 */
EXTERN MITEM fsdrvs[];			/* 0x32a1c */
EXTERN BYTE drvltr[][4];		/* 0x32a4c */
EXTERN BYTE drvtxt[][10];		/* 0x32a64 */
EXTERN WORD fscur;			/* 0x36bee -- selected line */
EXTERN WORD fstop;			/* 0x36bf0 -- first line shown */
EXTERN WORD fsitem;			/* 0x36bf2 -- the pane's base dialog item */
EXTERN WORD fsx;			/* 0x36bf4 -- pane left */
EXTERN WORD fsy;			/* 0x36bf6 -- pane top */
EXTERN BYTE selblk[212];		/* 0x36bf8 -- the file selector's disk block */
EXTERN BYTE *fsfilt;			/* 0x36ccc -- extension filter, 0L for all */
EXTERN BYTE fsdirs;			/* 0x36cd0 */
EXTERN WORD fsrows;			/* 0x36cd2 -- rows visible */

#endif
