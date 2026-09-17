/*
 * SETIDLE.H - what setidle.c defines for the other modules.
 */
#ifndef SETIDLE_H
#define SETIDLE_H

EXTERN VOID setidle();			/* 0x23054 */
EXTERN WORD (*idlefn)();		/* 0x3398a */

#endif
