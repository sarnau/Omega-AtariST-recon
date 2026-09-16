/*
 * DSGSCR.H - what dsgscr.c defines for the other modules.
 */
#ifndef DSGSCR_H
#define DSGSCR_H

#include "design.h"

EXTERN WORD dsgscr();			/* 0x08c82 */
EXTERN VOID undomnu();			/* 0x08f30 */
EXTERN BYTE dsgpath[80];		/* 0x312f0 */
EXTERN PART parts[5];			/* 0x31340 -- the six chassis descriptors */
EXTERN PART spitem;			/* 0x314bc -- "Special Items", the nine flags */
EXTERN BYTE undocmd;			/* 0x31508 */
EXTERN BYTE hexdig[];			/* 0x3150a -- "0123456789ABCDEF" */
EXTERN BYTE serbuf[];			/* 0x3151c -- "OSI-*****-*****-***" */
EXTERN WORD dsnlast;			/* 0x31530 */
EXTERN BYTE redoflg;			/* 0x3677c */
EXTERN WORD crdleft;			/* 0x3677e -- credits left for the design */
EXTERN BYTE redocmd;			/* 0x36780 */

#endif
