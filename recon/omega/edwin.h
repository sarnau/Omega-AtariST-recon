/*
 * EDWIN.H - what edwin.c defines for the other modules.
 */
#ifndef EDWIN_H
#define EDWIN_H

EXTERN WORD ednlcnt();			/* 0x12430 -- newlines in (s, n) */
EXTERN VOID edinvr();			/* 0x12490 -- XOR a block of character cells */
EXTERN WORD edscrln();			/* 0x124f6 */
EXTERN VOID EdGetSPos();		/* 0x1257a */
EXTERN VOID eddirty();			/* 0x12616 */

#endif
