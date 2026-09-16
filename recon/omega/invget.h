/*
 * INVGET.H - what invget.c defines for the other modules.
 */
#ifndef INVGET_H
#define INVGET_H

EXTERN WORD INVGet();			/* 0x2cdde -- read a tank's register */
EXTERN VOID INVSet();			/* 0x2ce54 -- the setter twin of INVGet */

#endif
