/*
 * DUPSCR.H - what dupscr.c defines for the other modules.
 */
#ifndef DUPSCR_H
#define DUPSCR_H

EXTERN WORD dupscr();			/* 0x0e21c */
EXTERN WORD align4();			/* 0x0e55e */
EXTERN VOID ttldraw();			/* 0x0e570 */
EXTERN WORD ttlhit();			/* 0x0e5cc */
EXTERN VOID ttlmark();			/* 0x0e660 */

#endif
