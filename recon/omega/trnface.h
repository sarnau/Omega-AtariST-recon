/*
 * TRNFACE.H - what trnface.c defines for the other modules.
 */
#ifndef TRNFACE_H
#define TRNFACE_H

EXTERN VOID trnehq();			/* 0x1b74e */
EXTERN VOID trnenm();			/* 0x1b782 */
EXTERN VOID trntoxy();			/* 0x1b7b6 */
EXTERN VOID unlscn();			/* 0x1b7dc -- drop the lock, charge 5 cycles */

#endif
