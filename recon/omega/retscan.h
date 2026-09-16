/*
 * RETSCAN.H - what retscan.c defines for the other modules.
 */
#ifndef RETSCAN_H
#define RETSCAN_H

EXTERN BOOLEAN retscan();		/* 0x13cc2 -- "Look into retinal scanner"; 0 on Cancel */
EXTERN BOOLEAN chkpass();		/* 0x13e84 */

#endif
