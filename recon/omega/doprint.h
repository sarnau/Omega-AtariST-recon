/*
 * DOPRINT.H - what doprint.c defines for the other modules.
 */
#ifndef DOPRINT_H
#define DOPRINT_H

EXTERN WORD fmtchr();			/* 0x3011c */
EXTERN VOID doprnt();			/* 0x30156 -- the formatter, 0x30156 */
EXTERN VOID putnum();			/* 0x30676 */
EXTERN VOID putlnum();			/* 0x30700 */

#endif
