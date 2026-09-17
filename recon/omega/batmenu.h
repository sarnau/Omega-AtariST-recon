/*
 * BATMENU.H - what batmenu.c defines for the other modules.
 */
#ifndef BATMENU_H
#define BATMENU_H

EXTERN WORD tstscr();			/* 0x05132 */
EXTERN WORD evlscr();			/* 0x0514a */
EXTERN WORD simscr();			/* 0x05162 */
EXTERN VOID batmenu();			/* 0x0517a -- the screen's menu handler */

#endif
