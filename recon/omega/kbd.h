/*
 * KBD.H - what kbd.c defines for the other modules.
 */
#ifndef KBD_H
#define KBD_H

EXTERN VOID kbd_init();			/* 0x2bc7c */
EXTERN VOID kbd_term();			/* 0x2bc84 */
EXTERN WORD kbd_stat();			/* 0x2bc8c -- Bconstat(2), after a VBL poll */

#endif
