/*
 * KBWAIT.H - what kbwait.c defines for the other modules.
 */
#ifndef KBWAIT_H
#define KBWAIT_H

EXTERN WORD kbchk();			/* 0x15732 -- key or button waiting */
EXTERN VOID abtwait();			/* 0x1575a -- swallow a pending stroke */
EXTERN VOID kbwait();			/* 0x15792 -- swallow, wait for a stroke, swallow */
EXTERN VOID kbtime();			/* 0x157b6 */
EXTERN VOID ticwait();			/* 0x1580a */

#endif
