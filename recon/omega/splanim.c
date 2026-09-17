/*
 * SPLANIM.C - one frame of the animated splash screen, at 0x284a6.
 *
 * DATA: none of its own.  The five wave tables and the four phase counters
 * lie at 0x34a20..0x34a50, in front of sndload.c's strings, so they are
 * defined at the head of sndload.c, the first module of the title-sequence
 * run; this module keeps EXTERNs.
 */

#include "portab.h"
#include "coords.h"
#include "sndload.h"
#include "splanim.h"
#include "tdraw.h"
#include "tile.h"

VOID
splanim(step)
BYTE step;
{
	WORD i;

	for (i = AT(28); i < AT(80); i += 4)
		Tdraw(i, AT_MID(0), TG_SCREEN,
		    SPL_BEAM + (phased & (SPL_NBEAM - 1)));
	Tdraw(AT(80), AT(40), TG_SCREEN, SPL_OPERATOR + (phased >> PH_HALF));
	Tdraw(AT(17), AT(56), TG_SCREEN, SPL_CEILING + (phasea >> PH_HALF));
	Tdraw(AT(8), AT(32), TG_SCREEN, *(wavea + SPL_BLUEAHEAD(0) + phasec));
	Tdraw(AT(10), AT(32), TG_SCREEN, *(wavea + SPL_BLUEAHEAD(1) + phasec));
	Tdraw(AT(12), AT(32), TG_SCREEN, *(wavea + SPL_BLUEAHEAD(2) + phasec));
	Tdraw(AT(14), AT(32), TG_SCREEN, wavea[phasec]);
	Tdraw(AT(25), AT(48), TG_SCREEN, SPL_STRIP + (phased >> PH_QUARTER));
	Tdraw(AT(10), AT(80), TG_SCREEN, SPL_CYANLAMP);
	Tdraw(AT(12), AT(80),
	    TG_SCREEN, SPL_CYANLAMP + (phasea < SPL_CYANTOP - 3
	    || phasea > SPL_CYANTOP + 3 ? 1 : 0));
	Tdraw(AT(14), AT(80),
	    TG_SCREEN, SPL_CYANLAMP + (phasea < SPL_CYANTOP - 2
	    || phasea > SPL_CYANTOP + 2 ? 1 : 0));
	Tdraw(AT(16), AT(80),
	    TG_SCREEN, SPL_CYANLAMP + (phasea < SPL_CYANTOP - 1
	    || phasea > SPL_CYANTOP + 1 ? 1 : 0));
	Tdraw(AT(18), AT(80),
	    TG_SCREEN, SPL_CYANLAMP + (phasea == SPL_CYANTOP ? 0 : 1));
	Tdraw(AT(18), AT(96), TG_SCREEN, waveb[phasea]);
	Tdraw(AT(1), AT(56), TG_SCREEN, SPL_YELLOW + (phasea >> PH_HALF));
	Tdraw(AT(20), AT(124),
	    TG_SCREEN, phasea < SPL_REDPEAK + 1
	    ? SPL_REDBAR + 1 + SPL_REDPEAK - phasea
	    : SPL_REDBAR + 1 - SPL_REDPEAK + phasea);
	Tdraw(AT(11), AT(52), TG_SCREEN, SPL_LEVEL + (phasea >> PH_HALF));
	Tdraw(AT(88), AT(92),
	    TG_SCREEN, SPL_GREENBAR
	    + (phasea >= SPL_NGREEN ? phasea - SPL_NGREEN : phasea));
	Tdraw(AT(88), AT(80), TG_SCREEN, wavec[phased >> PH_QUARTER]);
	Tdraw(AT(11), AT(116), TG_SCREEN, waved[phased >> PH_HALF]);
	Tdraw(AT(87), AT(32),
	    TG_SCREEN, phaseb < SPL_NCONSOLE ? SPL_CONSOLE + phaseb
	    : SPL_CONSOLE + NPHASEB - phaseb);
	Tdraw(AT(92), AT(32),
	    TG_SCREEN, phaseb < SPL_CONLAG + 1
	    ? SPL_CONSOLE + SPL_CONLAG - phaseb
	    : SPL_CONSOLE - SPL_CONLAG + phaseb);
	Tdraw(AT(6), AT(96), TG_SCREEN, wavee[phaseb]);
	Tdraw(AT(87), AT(124), TG_SCREEN, SPL_RAINBOW + phasec);
	if (step) {
		if (++phasec >= NPHASEC)
			phasec = 0;
		if (++phaseb >= NPHASEB)
			phaseb = 0;
		if (++phasea >= NPHASEA)
			phasea = 0;
		if (++phased >= NPHASED)
			phased = 0;
	}
}
