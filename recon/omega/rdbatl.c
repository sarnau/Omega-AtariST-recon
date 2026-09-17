#include "portab.h"
#include "commons.h"
#include "mainscr.h"
#include "optinit.h"
#include "osbind.h"
#include "rdbatl.h"
#include "rdstat.h"
#include "seltank.h"
#include "tnkrec.h"

/*
 * The record sizes stay literal: sizeof(fldmap), sizeof(size) and
 * sizeof(tail) each change this function's code.
 */
BYTE rdbatl(fh)
WORD fh;
{
	WORD size;
	WORD i;
	BYTE t;
	BYTE tail[4];

	tnkptr[0] = (struct tnkrec *) (mempool + 1024);
	optinit();
	if (Fread(fh, &simcpu, sizeof(simcpu)) != sizeof(simcpu))
		return (FALSE);
	if (Fread(fh, fldmap, 4096) != 4096)
		return (FALSE);
	if (!rdstat(fh))
		return (FALSE);
	t = 0;
	while (t < simcpu.numtank) {
		if (Fread(fh, &size, 2) != 2)
			return (FALSE);
		(&tnkptr[1])[t] = (struct tnkrec *) ((BYTE *) tnkptr[t] + size);
		(&tnkptr[1])[t] = (struct tnkrec *) (((LONG) (&tnkptr[1])[t] + 1) & -2);
		if (Fread(fh, tnkptr[t], sizeof(struct tnkrec))
			!= sizeof(struct tnkrec))
			return (FALSE);
		tnkptr[t]->tr_pc = tnkptr[t]->tr_mem + tnkptr[t]->tr_pc;
		i = 0;
		while (i < 8) {
			tnkptr[t]->tr_seg[i] = tnkptr[t]->tr_mem + tnkptr[t]->tr_seg[i];
			i++;
		}
		t++;
	}
	if (Fread(fh, tail, 4) != 4)
		return (FALSE);
	seltank(tail[0], 0);
	batltot = tail[1];
	batlcur = tail[2];
	savclr = tail[3];
	return ((BYTE) -1);
}
