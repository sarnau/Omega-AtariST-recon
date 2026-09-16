/*
 * RDSCAN.H - what rdscan.c defines for the other modules.
 */
#ifndef RDSCAN_H
#define RDSCAN_H

EXTERN BYTE rdscan();			/* 0x05a5a -- read scantbl.dat */
EXTERN VOID batladj();			/* 0x05a92 */
EXTERN WORD batlsel;			/* 0x36748 */

#endif
