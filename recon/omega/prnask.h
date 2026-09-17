/*
 * PRNASK.H - what prnask.c defines for the other modules.
 */
#ifndef PRNASK_H
#define PRNASK_H

/*
 * prnask()'s buttons, counted from 0.
 */
#define PA_CANCEL	1
#define PA_PRINT	2

EXTERN WORD prnask();			/* 0x23ce4 -- "OK to Print Evaluation?" */

#endif
