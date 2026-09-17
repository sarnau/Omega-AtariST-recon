/*
 * CYBERR.H - what cyberr.c defines for the other modules.
 */
#ifndef CYBERR_H
#define CYBERR_H

EXTERN VOID error_illegal_cybertank();	/* 0x2d05c */
EXTERN WORD numlab();			/* 0x2d0a4 */
EXTERN BYTE gParserTokenTable[128];	/* 0x3736c */
EXTERN WORD nlabels;			/* 0x373ec */

#endif
