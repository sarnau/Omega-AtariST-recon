/*
 * TEFILE.H - what tefile.c defines for the other modules.
 */
#ifndef TEFILE_H
#define TEFILE_H

EXTERN VOID tefload();			/* 0x0178e */
EXTERN BYTE tefsave();			/* 0x01826 */
EXTERN VOID tefdel();			/* 0x01918 */
EXTERN VOID tefprt();			/* 0x01938 */
EXTERN VOID tesatvw();			/* 0x019f6 */
EXTERN VOID tefillm();			/* 0x01a30 */
EXTERN VOID tefills();			/* 0x01b16 */
EXTERN VOID teclrm();			/* 0x01bf6 */
EXTERN VOID tebload();			/* 0x01c24 */
EXTERN VOID tebsave();			/* 0x01ca0 */
EXTERN VOID tebdel();			/* 0x01cf0 */
EXTERN VOID tebclr();			/* 0x01d10 */
EXTERN VOID tecpclr();			/* 0x01dba */

#endif
