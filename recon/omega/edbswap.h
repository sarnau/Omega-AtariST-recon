/*
 * EDBSWAP.H - what edbswap.c defines for the other modules.
 */
#ifndef EDBSWAP_H
#define EDBSWAP_H

EXTERN WORD wordwid();			/* 0x12a46 */
EXTERN VOID EdBuffSwap();		/* 0x12ac0 */
EXTERN VOID paneswp();			/* 0x12c7a -- flip edpane 2<->3, swap items 4 and 5 */

#endif
