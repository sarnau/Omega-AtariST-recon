/*
 * MNUNEW.H - what mnunew.c defines for the other modules.
 */
#ifndef MNUNEW_H
#define MNUNEW_H

#include "menu.h"

EXTERN VOID mnunew();			/* 0x2229e -- start an empty menu bar */
EXTERN MNUSTAT mnustat;			/* 0x36f44 */
EXTERN MBAR mnubtab[12];		/* 0x36f46 -- the bar, twelve slots */
EXTERN WORD mnupend;			/* 0x36fa6 -- (menu << 8) + item, 0 if none */

#endif
