/*
 * DSNPRNT.H - what dsnprnt.c defines for the other modules.
 */
#ifndef DSNPRNT_H
#define DSNPRNT_H

EXTERN BYTE *serial();			/* 0x0960e */
EXTERN VOID dsnprnt();			/* 0x0975c */
EXTERN VOID capopen();			/* 0x099c4 */
EXTERN VOID capsave();			/* 0x09a02 */
EXTERN VOID capnew();			/* 0x09a48 */
EXTERN VOID capprnt();			/* 0x09a80 */

#endif
