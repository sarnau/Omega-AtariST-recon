/*
 * CTYPE.H - the character class functions OMEGA.PRG links.
 *
 * Real functions (isalpha.c, isupper.c, tolower.c), not the Developer's
 * Kit's table-lookup macros.
 */
#ifndef CTYPE_H
#define CTYPE_H

EXTERN WORD isalpha();			/* 0x2f3e0 -- isalpha.c */
EXTERN WORD isdigit();			/* 0x2f408 -- isalpha.c */
EXTERN WORD islower();			/* 0x2f42a -- isupper.c */
EXTERN WORD isupper();			/* 0x2f44c -- isupper.c */
EXTERN WORD tolower();			/* 0x2f46e -- tolower.c */
EXTERN WORD toupper();			/* 0x2f494 -- tolower.c */

#endif
