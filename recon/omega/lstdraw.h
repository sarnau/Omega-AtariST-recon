/*
 * LSTDRAW.H - what lstdraw.c defines for the other modules.
 */
#ifndef LSTDRAW_H
#define LSTDRAW_H

EXTERN VOID lstdraw();			/* 0x26164 -- paint one list panel */
EXTERN VOID lstclik();			/* 0x26468 -- the five panes' click handler */
EXTERN WORD tkscrol();			/* 0x26a00 -- scroll the pool, TRUE if it moved */
EXTERN VOID selbar();			/* 0x26aba */

#endif
