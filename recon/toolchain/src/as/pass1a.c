/*
    Copyright 1983
    Alcyon Corporation
    8716 Production Ave.
    San Diego, Ca.  92121
*/

/* reduce long relative branches to short if possible */

#include "as68.h"
#include <stdlib.h>

short astrace;					/* ASTRACE: dump every branch decision */



/*
 * fix all symbol addresses that are text based and greater than loctr
 * fix means subtract al from them
 */
static VOID fixsyadr(P(int) al)
PP(int al;)
{
	register struct irts *sx1;
	register struct symtab *sx2;
	register long l;

	l = al;
	/* loop thru symbol initial reference table */
	for (sx1 = sirt; sx1 < &sirt[SZIRT]; sx1++)
	{
		if ((sx2 = sx1->irfe) == 0)		/* this chain is empty */
			continue;

		/* symbols on one chain */
		for (;;)
		{
			if (((sx2->flags & SYDF) || (sx2->flags & SYPC)) &&
				(sx2->flags & SYRO) &&
				sx2->vl1 > loctr)
			{
				sx2->vl1 -= l;
			}
			if (sx2 == sx1->irle)			/* end of chain */
				break;
			sx2 = sx2->tlnk;			/* next entry in chain */
		}
	}
}


/*
 * -D: is there a label between loctr and abstgt that some .dc expression
 * has already been measured against?
 */
static short spansdc(P(long) lo, P(long) hi)
PP(long lo;)
PP(long hi;)
{
	register struct irts *sx1;
	register struct symtab *sx2;

	for (sx1 = sirt; sx1 < &sirt[SZIRT]; sx1++)
	{
		if ((sx2 = sx1->irfe) == 0)
			continue;
		for (;;)
		{
			if ((sx2->flags & SYDC) && (sx2->flags & SYDF)
				&& (sx2->flags & SYRO)
				&& sx2->vl1 > lo && sx2->vl1 < hi)
				return 1;
			if (sx2 == sx1->irle)
				break;
			sx2 = sx2->tlnk;
		}
	}
	return 0;
}


short pass1a(NOTHING)
{
	register long reduced;
	short nred;
	register int i, wsize;
	long itpos;
	
	{
		static short p1apass;

		p1apass++;
		astrace = getenv("ASTRACE") ? p1apass : 0;
	}
	pitix = ITBSZ;
	reduced = itoffset = 0L;
	nred = 0;
	fflush(itfn);
	if (fseek(itfn, 0L, SEEK_SET) < 0)
	{
		rpterr(_("seek error on intermediate file"));
		asabort();
	}
	stbuf[0].itrl = 0;
	for (;;)
	{
		ristb();						/* read it for one statement */
		opcpt = stbuf[2].itop.ptrw2;	/* ptr to opcode entry in main tab */
		if (!(opcpt->flags & OPDR))
		{								/* not a directive */
			format = opcpt->flags & OPFF;
			p1inlen = stbuf[1].itrl;	/* pass 1 instr length guess */
			if (brloop && stbuf[3].itrl == TEXT
				&& stbuf[3].itop.l != (loctr = stbuf[3].itop.l - reduced))
			{
				/*
				 * -r: bring the recorded location up to date, so that a
				 * second call reads true addresses and starts from a zero
				 * reduction.  Without this the pass is only correct the
				 * first time: loctr would still be pass 1's address less a
				 * reduction that no longer covers the statements before it,
				 * and fixsyadr would move the wrong symbols.
				 */
				stbuf[3].itop.l = loctr;
				itpos = ftell(itfn);
				if (fseek(itfn, itoffset, SEEK_SET) < 0
					|| fwrite(&stbuf[0], 1, 4 * sizeof(struct it), itfn)
					   != 4 * sizeof(struct it)
					|| fseek(itfn, itpos, SEEK_SET) < 0)
				{
					rpterr(_("write error on it file"));
					asabort();
				}
			}
			if (((format == 6 && p1inlen == 4) || (!nojsropt && opcpt == jsrptr)) && (rlflg = stbuf[3].itrl) == TEXT)
			{
				nite = stbuf[0].itrl & 0xff;	/* # of it entries */
				pnite = &stbuf[nite];	/* ptr to end of stmt */
				modelen = stbuf[2].itrl;	/* instr mode length */
				opdix = ITOP1;			/* first operand */
				pitw = &stbuf[ITOP1];	/* ptr to first operand */
				/* -r has already brought this up to date above */
				loctr = brloop ? stbuf[3].itop.l : stbuf[3].itop.l - reduced;
				expr(p2gi);
				i = 0;
				wsize = 3 * sizeof(struct it);
				
				if (astrace)
				{
					register struct it *tw;
					register struct symtab *sy;

					fprintf(stderr,
							"P1A pass%d loctr=%ld p1len=%d reduced=%ld "
							"target=%ld itype=%d ext=%d reloc=%d",
							astrace, (long) loctr, (int) p1inlen,
							(long) reduced, (long) ival.l, (int) itype,
							(int) extflg, (int) reloc);
					/*
					 * The operand entries of this statement: any that names a
					 * symbol gets its name, value and flags dumped, so a
					 * branch decision can be read against the state of the
					 * label it is aimed at.  fixsyadr only moves a symbol
					 * that has SYDF or SYPC and also SYRO, so those three
					 * bits decide whether a target's address is being kept
					 * up to date as the sweep shortens the code ahead of it.
					 */
					for (tw = &stbuf[ITOP1]; tw < pnite; tw++)
					{
						if (tw->itty != ITSY)
							continue;
						sy = tw->itop.ptrw2;
						fprintf(stderr, " | sym %.8s vl1=%ld flags=%04x%s%s%s%s",
								sy->name, (long) sy->vl1,
								(unsigned) sy->flags,
								(sy->flags & SYDF) ? " DF" : "",
								(sy->flags & SYPC) ? " PC" : "",
								(sy->flags & SYRO) ? " RO" : "",
								(sy->flags & SYGL) ? " GL" : "");
						fprintf(stderr, " adj=%s",
								(((sy->flags & SYDF) || (sy->flags & SYPC))
								 && (sy->flags & SYRO)) ? "yes" : "NO");
					}
				}
				if (itype == ITCN && !extflg && reloc != ABS)
				{
					if ((dcfreeze || absfreeze || casefreeze) && format != 9 && ival.l > loctr
						&& spansdc(loctr, ival.l))
					{
						if (astrace)
							fprintf(stderr, " -> keep word (.dc label)\n");
						continue;
					}
					ival.l -= loctr + 2L;
					if (astrace)
						fprintf(stderr, " disp=%ld%s", (long) ival.l,
								(ival.l >= (no128br ? -127 : -128)
								 && ival.l <= 127)
								? " FITS" : " too far");
					if (format == 9)
					{
						/* jsr */
						i = (ival.l >= -128 && ival.l <= 127) ? p1inlen - 2 :
							(ival.l >= -32768 && ival.l <= 32767) ? p1inlen - 4 : 0;
						if (!i)
						{
							if (astrace)
								fprintf(stderr, " -> keep (jsr)\n");
							continue;
						}
						stbuf[2].itop.ptrw2 = bsrptr;	/* chng to bsr */
					} else if (ival.l >= (no128br ? -127 : -128)
							   && ival.l <= (shortmeas && ival.l > 0
											 ? 129 : 127))
					{
						if (ival.l == 2 && !keepnextbr)
							i = 4;		/* branch to next instr - delete */
						else			/* reduce long branch to short */
							i = 2;		/* -k leaves it for pass 2 to nop */
					} else
					{
						if (astrace)
							fprintf(stderr, " -> keep word (too far)\n");
						continue;
					}
				}
				if (astrace)
					fprintf(stderr, " -> %s\n", i ? "SHORTEN" : "keep word");
				if (i != 0)
				{
					fixsyadr(i);
					reduced += i;
					nred++;
					stbuf[1].itrl -= i;	/* reduced instr length somewhat */
					if (!stbuf[1].itrl)
						stbuf[1].itrl = -1;	/* ignore flag */
					itpos = ftell(itfn);
					if (fseek(itfn, itoffset, SEEK_SET) < 0)
					{
						rpterr(_("seek error on intermediate file"));
						asabort();
					}
					if (fwrite(&stbuf[0], 1, wsize, itfn) != wsize)
					{
						rpterr(_("write error on it file"));
						asabort();
					}
					if (fseek(itfn, itpos, SEEK_SET) < 0)
					{
						rpterr(_("seek error on intermediate file"));
						asabort();
					}
				}
			}
		} else if (opcpt == endptr)
		{
			savelc[TEXT] -= reduced;
			return nred;
		}
	}
}
