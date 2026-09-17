/*
 * MOUVBL.H - what mouvbl.c defines for the other modules.
 */
#ifndef MOUVBL_H
#define MOUVBL_H

EXTERN VOID mouvbl();			/* 0x2b64e -- the VBL cursor redraw */
EXTERN WORD mouscrx();			/* 0x2b6a8 */
EXTERN WORD mouscry();			/* 0x2b6c8 */

#endif
