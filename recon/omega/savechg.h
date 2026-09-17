/*
 * SAVECHG.H - what savechg.c defines for the other modules.
 */
#ifndef SAVECHG_H
#define SAVECHG_H

/*
 * savechg()'s buttons, counted from 0.
 */
#define SC_CANCEL	1
#define SC_YES		2
#define SC_NO		3

EXTERN WORD savechg();			/* 0x154d0 */
EXTERN VOID seldrv();			/* 0x15636 */
EXTERN VOID fldpath();			/* 0x1566a */
EXTERN VOID seldir();			/* 0x1568a */
EXTERN VOID sysinit();			/* 0x156ba */
EXTERN VOID systerm();			/* 0x15706 -- shut every subsystem down */

#endif
