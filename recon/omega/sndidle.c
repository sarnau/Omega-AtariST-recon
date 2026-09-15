/*
 * SNDIDLE.C - sound shutdown, the idle hook, and the tile groups' init and
 * term, at 0x15d1a..0x15e38.
 *
 * Eight link a6 frames and no tail gap, 286 bytes.  No .data.  Directly
 * below committed tlib.c.
 *
 *   0x15d1a  sndterm    20  stop every sound and switch the chip off
 *   0x15d2e  sndstop    58  clear the five sound slots, mute everything
 *   0x15d68  sndbusy    54  how many sound slots are playing
 *   0x15d9e  sndclik    50  key click on or off
 *   0x15dd0  idle_tick  24  run the idle hook with the 200 Hz tick count
 *   0x15de8  idletim    30  call idleptr, if one is installed
 *   0x15e06  grpinit    26  set up group memory, clip to the whole screen
 *   0x15e20  grpterm    24  drop every loaded group, clear group memory
 *
 * Every function here has an absolute reference; none is dead.
 *
 * NAMES.  idle_tick is the committed callers'; sndterm is committed
 * savechg.c's; sndslot, planecnt, clickon and idleptr are committed
 * prntat.c's.  sndstop, sndbusy, sndclik, grpinit, grpterm, grpsetup
 * 0x40ae and grpclear 0x4170 are COINED.  sndbusy and sndclik were
 * declared under other names by files committed first -- kbwait.c's
 * placeholder and rand.c's clikset -- and those now follow this file.
 *
 * BYTE-IDENTICAL: 286 bytes, 0 masked and 0 strong mismatches.  The module
 * matches once in the text; sndterm alone would also match its twin
 * prnclos at 0x23edc and need a pin.
 *
 * FLAGS: the base plus -K, -@idxstore and -@ldzmov.
 * -@ldzmov WAS EXTENDED FOR THIS FILE.  sndbusy opens `n = i = 0' with
 * move.w #0,d7 / move.w d7,d6, where c168 always emitted clr d7.  The
 * flag's own comment already listed 0x15d70 as one of its two sites in the
 * image but only covered fillrec's ?: load.  It now also loads a zero with
 * move #0 when a register variable's value is used in a chained
 * assignment; a plain `i = 0' stays clr.  move.w #0 into d3..d7 occurs
 * exactly twice in the text, and clr dN / move dN,dM never.  All 320
 * committed objects compared before and after: none differ.
 */
#include "portab.h"

#define NSLOT	5

typedef struct {
	LONG	size;		/* nonzero while the slot is playing */
	BYTE	pad[10];
} SNDSLOT;

EXTERN VOID snd_all_off();		/* 0x2ae5c */
EXTERN VOID snd_keyclick_off();		/* 0x2ae7a */
EXTERN VOID snd_mute_all();		/* 0x2ae8c */
EXTERN LONG rhz200();			/* 0x2b03a */
EXTERN VOID Tnoclip();			/* 0x15fa4 */
EXTERN VOID Tdrop();			/* 0x1680c */
EXTERN VOID grpsetup();			/* 0x040ae */
EXTERN VOID grpclear();			/* 0x04170 */

EXTERN SNDSLOT sndslot[];		/* 0x38f20 */
EXTERN WORD planecnt;			/* 0x3922a */
EXTERN BYTE clickon;			/* 0x39136 */
EXTERN LONG idleptr;			/* 0x390a0 */

VOID sndstop();
WORD sndbusy();
VOID idletim();

VOID sndterm()
{
	sndstop();
	snd_all_off();
}

VOID sndstop()
{
	register WORD i;

	planecnt = -1;
	for (i = 0; i < NSLOT; i++)
		sndslot[i].size = 0L;
	snd_mute_all();
}

WORD sndbusy()
{
	register WORD i;
	register WORD n;

	for (n = i = 0; i < NSLOT; i++)
		if (sndslot[i].size)
			n++;
	return (n);
}

VOID sndclik(flag)
BYTE flag;
{
	clickon = flag;
	if (!flag)
		snd_mute_all();
	else if ((BYTE) sndbusy() > 1)
		snd_keyclick_off();
}

VOID idle_tick()
{
	idletim(rhz200());
}

VOID idletim(now)
LONG now;
{
	if (idleptr)
		(*(LONG (*)()) idleptr)(now);
}

VOID grpinit(pages)
WORD pages;
{
	grpsetup(pages);
	Tnoclip();
}

VOID grpterm()
{
	Tdrop(0L);
	grpclear();
}
