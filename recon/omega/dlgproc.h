/*
 * DLGPROC.H - what dlgproc.c defines for the other modules.
 */
#ifndef DLGPROC_H
#define DLGPROC_H

EXTERN VOID dlgbox();			/* 0x0bfa6 */
EXTERN WORD dlgproc();			/* 0x0c124 -- the default item procedure */
EXTERN WORD (*dlgtype[])();		/* 0x31fa6 */

#endif
