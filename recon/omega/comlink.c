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
		curtnk->tr_reg[R_COMMLINK] = 0;
}

VOID comon()
{
	if (curtnk->tr_spcl[1])
		curtnk->tr_reg[R_COMMLINK] = 1;
}

VOID transmit()
{
	WORD	code;
	WORD	i;

	code = opval();
	if (curtnk->tr_spcl[1] && curtnk->tr_reg[R_COMMLINK] && simcpu.tkteams[simcur])
		for (i = 0; i < simcpu.numtank; i++)
			if (i != simcur && simcpu.tkteams[simcur]
			    && (simcpu.tkteams[i] & 15) == (simcpu.tkteams[simcur] & 15)
			    && INVGet(i, R_COMMLINK) && !INVGet(i, R_ISDEAD)
			    && tnkptr[i]->tr_spcl[1]) {
				INVSet(i, R_ALLYX, curtnk->tr_reg[R_TANKX]);
				INVSet(i, R_ALLYY, curtnk->tr_reg[R_TANKY]);
				INVSet(i, R_ALLYDIR, calcdir(INVGet(i, R_TANKY),
					INVGet(i, R_TANKX), curtnk->tr_reg[R_TANKY],
					curtnk->tr_reg[R_TANKX]));
				INVSet(i, R_ALLYENEMYX, curtnk->tr_reg[R_ENEMYX]);
				INVSet(i, R_ALLYENEMYY, curtnk->tr_reg[R_ENEMYY]);
				INVSet(i, R_ALLYENEMYDIR, calcdir(INVGet(i, R_TANKY),
					INVGet(i, R_TANKX), curtnk->tr_reg[R_ENEMYY],
					curtnk->tr_reg[R_ENEMYX]));
				if (curtnk->tr_reg[R_ENEMYHQX]) {
					INVSet(i, R_ENEMYHQX, curtnk->tr_reg[R_ENEMYHQX]);
					INVSet(i, R_ENEMYHQY, curtnk->tr_reg[R_ENEMYHQY]);
				}
				INVSet(i, R_ALLYCODE, code);
				INVSet(i, R_ALLYNUM, simcpu.tkteams[simcur] >> 4);
				tnkdist(i);
			}
}
