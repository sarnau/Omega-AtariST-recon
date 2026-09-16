/*
 * DLGTONE.H - what dlgtone.c defines for the other modules.
 */
#ifndef DLGTONE_H
#define DLGTONE_H

EXTERN BYTE func_return_n1();		/* 0x2cf78 */
EXTERN BOOLEAN fileio_read_disk_config();	/* 0x2cf84 */
EXTERN VOID beep();			/* 0x2cfac -- the refusal tone */
EXTERN VOID dtone();			/* 0x2cff2 */

#endif
