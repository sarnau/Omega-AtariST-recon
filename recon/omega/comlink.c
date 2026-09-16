#include "portab.h"
#include "tnkrec.h"

EXTERN WORD INVGet();			/* 0x2cdde -- read a tank's register */
EXTERN VOID INVSet();			/* 0x2ce54 -- write a tank's register */
EXTERN WORD opval();			/* 0x18392 -- one p-code operand */
EXTERN WORD calcdir();			/* 0x18ca6 -- compass direction, square to square */
EXTERN VOID tnkdist();			/* 0x1bfee -- recompute the scan distances */

EXTERN struct tnkrec *curtnk;		/* 0x36eea -- the tank now running */
EXTERN WORD simcur;			/* 0x36f02 -- its number */
EXTERN BYTE numtank;			/* 0x38f90 -- entries in the roster */
EXTERN BYTE tkteams[];			/* 0x3901b -- team and place, a nibble each */
EXTERN struct tnkrec *tnkptr[];		/* 0x39230 -- each tank's block */

VOID comoff()
{
	if (curtnk->tr_spcl[1])
		curtnk->tr_reg[64] = 0;
}

VOID comon()
{
	if (curtnk->tr_spcl[1])
		curtnk->tr_reg[64] = 1;
}

VOID transmit()
{
	WORD	code;
	WORD	i;

	code = opval();
	if (curtnk->tr_spcl[1] && curtnk->tr_reg[64] && tkteams[simcur])
		for (i = 0; i < numtank; i++)
			if (i != simcur && tkteams[simcur]
			    && (tkteams[i] & 15) == (tkteams[simcur] & 15)
			    && INVGet(i, 64) && !INVGet(i, 61)
			    && tnkptr[i]->tr_spcl[1]) {
				INVSet(i, 29, curtnk->tr_reg[22]);
				INVSet(i, 30, curtnk->tr_reg[23]);
				INVSet(i, 32, calcdir(INVGet(i, 23),
					INVGet(i, 22), curtnk->tr_reg[23],
					curtnk->tr_reg[22]));
				INVSet(i, 33, curtnk->tr_reg[9]);
				INVSet(i, 34, curtnk->tr_reg[10]);
				INVSet(i, 36, calcdir(INVGet(i, 23),
					INVGet(i, 22), curtnk->tr_reg[10],
					curtnk->tr_reg[9]));
				if (curtnk->tr_reg[42]) {
					INVSet(i, 42, curtnk->tr_reg[42]);
					INVSet(i, 43, curtnk->tr_reg[43]);
				}
				INVSet(i, 39, code);
				INVSet(i, 47, tkteams[simcur] >> 4);
				tnkdist(i);
			}
}
