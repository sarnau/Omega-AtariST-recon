/*
 * SNDIDLE.H - what sndidle.c defines for the other modules.
 */
#ifndef SNDIDLE_H
#define SNDIDLE_H

EXTERN VOID sndterm();			/* 0x15d1a */
EXTERN VOID sndstop();			/* 0x15d2e */
EXTERN WORD sndbusy();			/* 0x15d68 -- counts non-null longs in a 5 x 14-byte table at 0x38f20 */
EXTERN VOID sndclik();			/* 0x15d9e -- key click on or off */
EXTERN VOID idle_tick();		/* 0x15dd0 -- run the idle timer once */
EXTERN VOID idletim();			/* 0x15de8 */
EXTERN VOID grpinit();			/* 0x15e06 */
EXTERN VOID grpterm();			/* 0x15e20 */

#endif
