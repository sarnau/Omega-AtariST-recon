/*
 * TLIB.H - what tlib.c defines for the other modules.
 */
#ifndef TLIB_H
#define TLIB_H

EXTERN VOID DBInit();			/* 0x15e38 */
EXTERN BYTE *DBaddr();			/* 0x15e68 */
EXTERN BYTE *Tlocate();			/* 0x15e76 -- (group, tile, &hdr): copy the header, return the data */
EXTERN BYTE *Tdim();			/* 0x15eca */
EXTERN BOOLEAN TDecode();		/* 0x15efe */
EXTERN VOID Ttable();			/* 0x15f60 */
EXTERN VOID Tclip();			/* 0x15f84 */
EXTERN VOID Tnoclip();			/* 0x15fa4 */
EXTERN VOID Tsvclip();			/* 0x15fb2 */
EXTERN VOID Trsclip();			/* 0x15fd8 */
EXTERN VOID Tsetmap();			/* 0x15fe6 */
EXTERN VOID Tconv();			/* 0x15fee */
EXTERN BYTE *dbbase;			/* 0x32b06 */
EXTERN WORD lftmask[];			/* 0x32b0a */
EXTERN WORD rgtmask[];			/* 0x32b2a */
EXTERN BYTE pixmask[];			/* 0x32b4a -- 1, 3, 7, 15 */
EXTERN BYTE tmform[4];			/* 0x36cdc */
EXTERN BYTE tmmask[256];		/* 0x36ce0 */
EXTERN BYTE tmplane[256];		/* 0x36de0 */
EXTERN WORD tcurgrp;			/* 0x36ee0 */
EXTERN WORD tsavgrp;			/* 0x36ee2 -- the group TSave hands to Twrite */
EXTERN BYTE *tdtable;			/* 0x36ee4 */

#endif
