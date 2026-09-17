/*
 * DLGBTN.H - what dlgbtn.c defines for the other modules.
 */
#ifndef DLGBTN_H
#define DLGBTN_H

#include "dialog.h"

EXTERN WORD dlgbtn();			/* 0x0c48a */
EXTERN WORD dlgradg();			/* 0x0c8f6 */
EXTERN struct dlgitem dlgitems[24];	/* 0x36782 */
EXTERN WORD ndlg;			/* 0x36a82 */
EXTERN BYTE dlglive;			/* 0x36a84 */
EXTERN LONG btntime;			/* 0x36a86 */
EXTERN BYTE dlgdrwn;			/* 0x36a8a */

#endif
