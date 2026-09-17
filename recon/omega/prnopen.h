/*
 * PRNOPEN.H - what prnopen.c defines for the other modules.
 */
#ifndef PRNOPEN_H
#define PRNOPEN_H

EXTERN VOID prnopen();			/* 0x23ea8 -- start a printer report */
EXTERN BYTE *prttitl;			/* 0x36fa8 -- the report's title */
EXTERN BYTE prthdr;			/* 0x36fac -- prnt a running head */
EXTERN BYTE prnquit;			/* 0x36fae -- cleared by the prnt init */
EXTERN WORD prtpage;			/* 0x36fb0 -- page number, 0 on the first */
EXTERN WORD prnline;			/* 0x36fb2 -- line within the page */

#endif
