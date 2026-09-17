/*
 * PRSERR.H - what prserr.c defines for the other modules.
 */
#ifndef PRSERR_H
#define PRSERR_H

EXTERN VOID preserr();			/* 0x00722 -- ptokinp.c's */
EXTERN BYTE pcontin();			/* 0x00876 -- COINED */
EXTERN BYTE parsprg();			/* 0x00884 -- PROVISIONAL */
EXTERN BYTE rdsyntx();			/* 0x009f6 -- PROVISIONAL */
EXTERN BYTE wrttnk();			/* 0x00a76 -- PROVISIONAL */

#endif
