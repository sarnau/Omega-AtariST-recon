/*
 * TEMODE.H - what temode.c defines for the other modules.
 */
#ifndef TEMODE_H
#define TEMODE_H

EXTERN VOID temodst();			/* 0x01df2 */
EXTERN VOID temapmd();			/* 0x01ec8 */
EXTERN VOID teblkmd();			/* 0x01f54 */
EXTERN VOID teplot();			/* 0x01fa4 */
EXTERN VOID tepenon();			/* 0x0204e */
EXTERN VOID tepenof();			/* 0x020ea */
EXTERN VOID tesavck();			/* 0x02162 -- PROVISIONAL */
EXTERN VOID temenu();			/* 0x021ac -- PROVISIONAL */
EXTERN WORD notedge();			/* 0x02368 -- row and col in 1..62 */
EXTERN VOID teblkin();			/* 0x023b6 -- PROVISIONAL */

#endif
