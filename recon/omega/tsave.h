/*
 * TSAVE.H - what tsave.c defines for the other modules.
 */
#ifndef TSAVE_H
#define TSAVE_H

EXTERN BYTE Twrite();			/* 0x1663e */
EXTERN VOID TSave();			/* 0x16770 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID Tdrop();			/* 0x1680c */
EXTERN WORD Tcount();			/* 0x16820 */

#endif
