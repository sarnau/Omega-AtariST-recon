/*
 * SNDLOAD.H - what sndload.c defines for the other modules.
 */
#ifndef SNDLOAD_H
#define SNDLOAD_H

EXTERN VOID sndload();			/* 0x283aa */
EXTERN BYTE wavea[10];			/* 0x34a20 */
EXTERN BYTE waveb[10];			/* 0x34a2a */
EXTERN BYTE wavec[4];			/* 0x34a34 */
EXTERN BYTE waved[8];			/* 0x34a38 */
EXTERN BYTE wavee[8];			/* 0x34a40 */
EXTERN WORD phasea;			/* 0x34a48 */
EXTERN WORD phaseb;			/* 0x34a4a */
EXTERN WORD phasec;			/* 0x34a4c */
EXTERN WORD phased;			/* 0x34a4e */
EXTERN WORD splicon;			/* 0x34a50 */

#endif
