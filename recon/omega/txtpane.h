/*
 * TXTPANE.H - what txtpane.c defines for the other modules.
 */
#ifndef TXTPANE_H
#define TXTPANE_H

EXTERN VOID undocpy();			/* 0x03704 -- undo copy of fldmap/blkbuf */
EXTERN VOID txtopen();			/* 0x03750 -- open the scrolling text pane */
EXTERN VOID txtclos();			/* 0x037b4 */
EXTERN VOID txtlog();			/* 0x037bc */
EXTERN VOID txtink();			/* 0x037f6 */
EXTERN VOID txtwrap();			/* 0x03806 -- indent after a wrapped line */
EXTERN VOID txtrows();			/* 0x03816 */
EXTERN VOID txtwipe();			/* 0x038e4 -- clear the scrolling text pane */
EXTERN VOID txtputs();			/* 0x0396c */
EXTERN VOID txtprt();			/* 0x03a9c -- its printf, through "%r" */
EXTERN VOID txtmsg();			/* 0x03b02 -- print one BTX text into it */
EXTERN VOID txtmore();			/* 0x03b60 */
EXTERN VOID txtnopg();			/* 0x03c48 -- reset its page-break counter */
EXTERN BYTE txtfast;			/* 0x30ef4 */
EXTERN LONG txttime;			/* 0x30ef6 */

#endif
