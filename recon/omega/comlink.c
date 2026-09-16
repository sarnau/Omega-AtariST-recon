#include "portab.h"
#include "cansee.h"
#include "comlink.h"
#include "commons.h"
#include "invget.h"
#include "operand.h"
#include "tnkdist.h"
#include "tnkrec.h"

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
	if (curtnk->tr_spcl[1] && curtnk->tr_reg[64] && simcpu.tkteams[simcur])
		for (i = 0; i < simcpu.numtank; i++)
			if (i != simcur && simcpu.tkteams[simcur]
			    && (simcpu.tkteams[i] & 15) == (simcpu.tkteams[simcur] & 15)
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
				INVSet(i, 47, simcpu.tkteams[simcur] >> 4);
				tnkdist(i);
			}
}
