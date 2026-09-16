/*
 * TDRAWN.H - what tdrawn.c defines for the other modules.
 */
#ifndef TDRAWN_H
#define TDRAWN_H

EXTERN VOID Tdrawn();			/* 0x16fe6 -- (y, x, &hdr, data, tile) */
EXTERN VOID Tdraw8();			/* 0x1703a -- (y, x, &hdr, data, group) */
EXTERN VOID Tdraw13();			/* 0x170c0 -- (y, x, &hdr, data, group) */

#endif
