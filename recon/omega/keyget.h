/*
 * KEYGET.H - what keyget.c defines for the other modules.
 */
#ifndef KEYGET_H
#define KEYGET_H

EXTERN WORD keyget();			/* 0x2bcb0 -- wait for a stroke and translate it */
EXTERN VOID scalexy();			/* 0x2be24 -- logical corner -> pixel corner */

#endif
