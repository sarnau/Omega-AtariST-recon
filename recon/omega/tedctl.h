/*
 * TEDCTL.H - what tedctl.c defines for the other modules.
 */
#ifndef TEDCTL_H
#define TEDCTL_H

EXTERN VOID tepen();			/* 0x00fc0 -- PROVISIONAL, set teplop and option 16 */
EXTERN VOID tesetmd();			/* 0x0100e -- PROVISIONAL, set temode */
EXTERN VOID teinit();			/* 0x0105c -- PROVISIONAL */
EXTERN VOID ctlbump();			/* 0x010d0 -- nudge one control axis */
EXTERN VOID teclik();			/* 0x012ac -- PROVISIONAL */
EXTERN VOID temodmn();			/* 0x014ac */
EXTERN VOID temnuf();			/* 0x01534 -- PROVISIONAL (terscr.c) */
EXTERN VOID temnub();			/* 0x015c4 -- PROVISIONAL (terscr.c) */
EXTERN VOID teplmnu();			/* 0x0163a -- PROVISIONAL, menu 4 items 6/7 */
EXTERN BYTE tesave();			/* 0x01680 -- PROVISIONAL, offer to save map (0) or blocks (1) */
EXTERN BYTE teblkrd();			/* 0x016f2 -- read the 1000 block bytes */
EXTERN BYTE tefldwr();			/* 0x01726 -- write the 4096-byte map */
EXTERN BYTE teblkwr();			/* 0x0175a -- write the 1000 block bytes */

#endif
