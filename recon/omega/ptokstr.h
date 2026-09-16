/*
 * PTOKSTR.H - what ptokstr.c defines for the other modules.
 */
#ifndef PTOKSTR_H
#define PTOKSTR_H

EXTERN BYTE *ptokstr();			/* 0x06a68 */
EXTERN BYTE *ptoktxt();			/* 0x06ba4 */
EXTERN VOID pemit();			/* 0x06bec */
EXTERN WORD pchkprm();			/* 0x06d4a */
EXTERN BYTE pxypair();			/* 0x06e06 */
EXTERN BYTE pcon64();			/* 0x06e60 */
EXTERN BYTE pvarnum();			/* 0x06e90 */
EXTERN BYTE pcond();			/* 0x06ed8 */
EXTERN BYTE pasgvar();			/* 0x06f7c */
EXTERN UBYTE *psyndat;			/* 0x3674a -- the syntax bytes */
EXTERN WORD ptokcnt;			/* 0x3674e -- tokens taken on this line */
EXTERN WORD pcount;			/* 0x36750 */
EXTERN BYTE pcode[10];			/* 0x36752 -- the statement's p-code */
EXTERN WORD *psynofs;			/* 0x3675c -- entry offsets into psyndat */
EXTERN WORD perrcod;			/* 0x36760 */
EXTERN BYTE tokbuf[14];			/* 0x36762 */

#endif
