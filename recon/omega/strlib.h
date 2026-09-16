/*
 * STRLIB.H - what string.c defines for the other modules.
 */
#ifndef STRLIB_H
#define STRLIB_H

EXTERN VOID prninit();			/* 0x2fc82 */
EXTERN VOID prnout();			/* 0x2fc8a -- GEMDOS Cprnout */
EXTERN WORD prnready();			/* 0x2fca2 -- Cprnos */
EXTERN VOID prndone();			/* 0x2fcc0 */

#endif
