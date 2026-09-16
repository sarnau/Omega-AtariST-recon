/*
 * USEFUEL.H - what usefuel.c defines for the other modules.
 */
#ifndef USEFUEL_H
#define USEFUEL_H

EXTERN VOID usefuel();			/* 0x185b4 -- three off the tank's clock */
EXTERN VOID tnkhurt();			/* 0x186e4 -- (tank, R_ register, amount) */
EXTERN VOID hittnk();			/* 0x187ac -- PROVISIONAL: a round lands on a tank square */
EXTERN VOID hitfld();			/* 0x188b0 -- PROVISIONAL: a round lands on terrain */

#endif
