/*
 * DLGPOLL.H - what dlgpoll.c defines for the other modules.
 */
#ifndef DLGPOLL_H
#define DLGPOLL_H

EXTERN WORD dlgpoll();			/* 0x0d5aa */
EXTERN WORD dlghit();			/* 0x0d7b4 */
EXTERN VOID dlgend();			/* 0x0d86a -- message 6 to every item */
EXTERN VOID DLItem();			/* 0x0d890 -- send a message to a dialog item */
EXTERN VOID dlgeach();			/* 0x0d906 -- send a message to items first..last */
EXTERN BOOLEAN DLGet();			/* 0x0d95e */

#endif
