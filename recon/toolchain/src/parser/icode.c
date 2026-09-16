/*
    Copyright 1982, 1983
    Alcyon Corporation
    8716 Production Ave.
    San Diego, Ca.  92121
*/

#include "parser.h"



#define LMIN(x,y) (x <= y) ? x : y
#define LMAX(x,y) (x >= y) ? x : y

/*
 *  This interfaces the Parser and the Code Generator, note that these
 *  allow you to link together the Parser and the Code Generator.
 */

#define SAVESTATE(sp,xfil,sb) sp = obp; obp = xfil; sb = bol; bol = 1
#define RESTORSTATE(savep,sbol)   obp = savep; bol = sbol

short inittype;

short bol = 1;

short begseq;

/* output current line number into icode */
VOID outline(NOTHING)
{
	if (!bol)
		oputchar('\n');
	oprintf(".%X.%s\n", lineno, source);
	lst_ln_id = lineno;
}


/* defbdata - set up for byte data, was outbdata */
VOID defbdata(NOTHING)
{
	inittype = CHAR;
	oprintf("\t.dc.b ");
}


/* defwdata - set up for word data, was outwdata */
VOID defwdata(NOTHING)
{
	inittype = INT;
	oprintf("\t.dc.w ");
}


/* defldata - set up for long data, */
VOID defldata(NOTHING)
{
	inittype = LONG;
	oprintf("\t.dc.l ");
}


/* outc - output a constant */
VOID outc(P(int) type, P(int) value)
PP(int type;)
PP(int value;)
{
	if (type == CHAR)
		defbdata();
	else
		defwdata();
	oprintf("$%X\n", (unsigned short)value);
}


/* outdata - set up for data output */
VOID outdata(NOTHING)
{
	inittype = INT;
	oprintf("\t.data\n");
}


/* outldata - set up for long data output */
VOID outldata(NOTHING)
{
	inittype = LONG;
	oprintf("\t.data\n");
}


/* outfpdata - set up for floating poshort data output */
VOID outfpdata(NOTHING)
{
	inittype = FLOAT;
	oprintf("\t.data\n");
}


/* outbexit - output function exit code */
int sflag;						/* -s: reserve that slot only when it is used */

VOID outbexit(P(int) nlocs, P(int) nds, P(int) nas)
PP(int nlocs;)
PP(int nds;)								/* number of D registers */
PP(int nas;)								/* number of A registers */
{
	FILE *savep;
	int sbol;

	if (gflag)							/* for symbolic debugger */
		oprintf("\n\t~_lE%d:", lineno);
	if (aesflag)
	{
		unsigned int mask = 1;
		if (nds)
			mask |= ((1 << nds) - 1) << (8 - nds - 2);
		if (nas)
			mask |= ((1 << nas) - 1) << (14 - nas - 2);
		oprintf("\tdc.w $%04x\n", mask | 0xf000);
	} else
	{
		if (nds || nas)
		{
			/*
		 * -s completes here.  The slot in a frame that saves registers is
		 * the extra one the prologue pushes and this tst.l discards, so a
		 * module without a slot must not emit either.  Guarding only the
		 * *slot marker below suppressed the slot for frames with no saved
		 * registers and left it in place for the rest.
		 */
		if (!sflag)
			oprintf("\ttst.l (sp)+\n");
		oprintf("\tmovem.l (sp)+,");		/* 1 arg stuff */
			if (nds)
			{
				oprintf("R%d-R7", 8 - nds);
				if (nas)
					oputchar('/');
			}
			if (nas)
				oprintf("R%d-R13", 14 - nas);
			oputchar('\n');
		}
		oprintf("\tunlk R14\n\trts\n");
	}

	SAVESTATE(savep, lfil, sbol);
	if (!sflag)
	{							/* This module carries the (sp) argument slot.
								   It is a per-module property, not a
								   per-function one: in COMMAND.PRG exactly cmd2
								   carries one and cmd1 and cmd3 do not, and in
								   OMEGA.PRG all 34 frames that use one lie in
								   two clusters at the end of a 199568-byte
								   text.  See OMEGA.md.

								   Where the slot lives depends on the frame.
								   With no registers saved it is four bytes of
								   frame; otherwise it is the extra register the
								   movem below saves and the epilogue's
								   tst.l (sp)+ discards.  Either way c168 may
								   use it, so the marker goes out in both
								   cases -- it reads it back and drops it. */
		if (!nds && !nas)
			nlocs += 4;
		oprintf("*slot\n");
	}
	oprintf("link R14,#%d\n", -((nlocs + 1) & ~1));
	if (nds || nas)
	{
		oprintf("movem.l R%d-R7", (sflag ? 8 : 7) - nds);
		if (nas)
			oprintf("/R%d-R13,-(sp)\n", 14 - nas);
		else
			oprintf(",-(sp)\n");
	}
	oputchar('%');
	RESTORSTATE(savep, sbol);
}


/* outlocal - output local symbol for debugger */
VOID outlocal(P(int) type, P(int) sc, P(const char *) sym, P(int) val)
PP(int type;)								/* local name type */
PP(int sc;)									/* storage type */
PP(const char *sym;)								/* symbol name */
PP(int val;)
{
	switch (sc)
	{
	case STATIC:
		if (NOTFUNCTION(type))
			oprintf("\t~%.*s=L%d\n", SSIZE, sym, val);
		break;

	case REGISTER:
	case PDECREG:
		oprintf("\t~%.*s=R%d\n", SSIZE, sym, val);
		break;

	case AUTO:
	case PDECLIST:
		oprintf("\t~%.*s=%d\n", SSIZE, sym, val);
		break;
	}
}

/*
 * The most cases the original ever puts in a compare chain.  The kit's four
 * is not this compiler's number: over the whole text, chains of two cases and
 * more stand at 95 sites and run 2,3,4,5,6,7,8,9,10 (26,22,11,13,6,5,4,5,3 of
 * each), topping out at ten -- while the ten word-offset jump tables all have
 * eleven cases or more.  The split is clean, with nothing on either side of
 * it, so the threshold is ten and not a density rule.
 */
#define SWCHAIN 10

#define DSW "\tcmp.l (R8)+,R0\n\tdbeq R1,L%d\n\tmove.l %d(R8),R8\n\tjmp (R8)\n"

/* outswitch - output switch table info */
short hasdeflt;					/* -j: the switch being emitted has a real default */

VOID outswitch(P(int) ncases, P(int) deflab, P(struct swtch *) sp)
PP(int ncases;)								/* number of cases in switch */
PP(int deflab;)								/* default label */
PP(struct swtch *sp;)						/* switch table pointer */
{
	register short vdif, val, hval, i, tlab;
	register struct swtch *s;
	int32_t lswvalue;
	FILE *savep;
	int sbol;

	val = sp->sw_value;
	hval = sp[ncases - 1].sw_value;
	vdif = hval - val;
	if (ncases <= SWCHAIN)
	{
		/*
	     * simple switch, do compares and branches, followed by branch to default
	     *
	     * There used to be a -J here that sent everything the jump table
	     * below would have taken to this arm instead.  Its justification was
	     * that the table's prologue "occurs nowhere in OMEGA.PRG" -- but that
	     * scan looked only for the kit's shape, asl #2 into a long table.
	     * Origin's revision has a table of its own: it clamps an
	     * out-of-range value to one past the last case instead of branching
	     * to the default, and indexes a word table of offsets from the
	     * enclosing function's entry label.  Both halves of it stand ten
	     * times each in the image, every one below 0x2f3e0, each head
	     * exactly 24 bytes before its tail.  That form is -T below.  No
	     * module ever passed -J, so removing it changes no output.
	     */
		for (s = sp; --ncases >= 0; s++)
		{
			/*
			 * -Z: the zero case compares like every other one.  All 18
			 * compare chains in OMEGA.PRG whose first case is zero open
			 * with cmp #0,R0 and not one opens with tst, so the chain is
			 * uniform in the original where the kit special-cases zero.
			 * They are all below 0x2f3e0 and the library has no chain to
			 * disagree, so this stays behind a flag.
			 */
			if (!s->sw_value && !zflag)
				oprintf("\ttst R0\n");
			else
				oprintf("\tcmp #%d,R0\n", s->sw_value);
			oprintf("\tbeq L%d\n", s->sw_label);
		}
		/*
		 * -j: a switch with an explicit default: jumps to it with jmp, not
		 * bra.  doswitch leaves dlabel zero until the body is walked, so a
		 * real default has already had its label emitted by the time we get
		 * here and the reference is backward, while a switch without one
		 * gets blabel, emitted after this and so forward.  That is exactly
		 * the population the image shows: all 31 absolute jmp in the text
		 * are backward, and not one falls inside any of the 129 located
		 * byte-identical modules -- which is what we would expect if every
		 * module carrying a real default had failed to match until now.
		 */
		if (jmpdeflt && hasdeflt)
			oprintf("\tjmp L%d\n", deflab);
		else
			OUTGOTO(deflab);
	} else if (vdif > 0 && vdif <= ncases * 3)
	{
		/* jump switch, uses value in R0 to index into table of labels */

		if (val)
			oprintf("\tsub #%d,R0\n", val);
		tlab = nextlabel++;
		if (tflag2)
		{
			/*
			 * -T: Origin's jump table.  An out-of-range value is clamped to
			 * the slot one past the last case rather than branched to the
			 * default, and the table holds a word offset from the enclosing
			 * function's own entry label instead of a long address -- so the
			 * table is half the size and needs no relocation entry per case.
			 *
			 * Both halves stand ten times each in OMEGA.PRG, every one below
			 * 0x2f3e0, and each head sits exactly 24 bytes before its tail:
			 * heads (cmp/bls/move) at 0x3494 0x5600 0xb952 0xc464 0xca30
			 * 0xd48a 0x1f7e2 0x23326 0x2bd38 0x2c7a6, tails (adda.w/jmp) at
			 * those plus 0x18.  The kit's form -- asl #2 with a long table --
			 * has no site at all: the note that used to justify -J scanned
			 * only for that shape and so concluded the binary had no jump
			 * table anywhere.
			 */
			i = nextlabel++;
			oprintf("\tcmp #%d,R0\n\tbls L%d\n", vdif, i);
			oprintf("\tmove #%d,R0\n", vdif + 1);
			OUTLAB(i);
			oprintf("\tadd R0,R0\n");
			oprintf("\tmove.l #L%d,R8\n", tlab);
			oprintf("\tmove.l #_%.*s,R9\n", SSIZE, swfunc);
			oprintf("\tadd.w 0(R8,R0),R9\n\tjmp (R9)\n");
			/*
			 * -@swstr: the table goes to the string file, so it lands among
			 * the module's literals in the order it was created rather than
			 * ahead of all of them.
			 */
			if (swstrflag)
			{
				SAVESTATE(savep, sfil, sbol);
			} else
			{
				outdata();
			}
			OUTLAB(tlab);
			for (s = sp; val <= hval; val++)
			{
				if (val == s->sw_value)
				{
					oprintf("\t.dc.w L%d-_%.*s\n", s->sw_label, SSIZE, swfunc);
					s++;
				} else
					oprintf("\t.dc.w L%d-_%.*s\n", deflab, SSIZE, swfunc);
			}
			oprintf("\t.dc.w L%d-_%.*s\n", deflab, SSIZE, swfunc);
			if (swstrflag)
			{
				RESTORSTATE(savep, sbol);
			} else
			{
				OUTTEXT();
			}
		} else
		{
		oprintf("\tcmp #%d,R0\n\tbhi L%d\n", vdif, deflab);	/* check for max */
		oprintf("\tasl #2,R0\n\tmove R0,R8\n\tadd.l #L%d,R8\n", tlab);
		oprintf("\tmove.l (R8),R8\n\tjmp (R8)\n");
		outdata();
		OUTLAB(tlab);
		for (s = sp; val <= hval; val++)
		{
			if (val == s->sw_value)
			{
				OUTCLAB(s->sw_label);
				s++;
			} else
				OUTCLAB(deflab);
		}
		OUTTEXT();
		}
	} else
	{
		/*
	     * direct switch, searches down table of values for match, if match
	     * found, branches to corresponding label in label table.
	     */
		if (bsearchflag)
		{
			/*
			 * -B: Origin's sparse switch.  The kit walks the value table
			 * down with cmp.l (R8)+ / dbeq over LONG values and LONG label
			 * addresses; Origin's revision hands the table to a library
			 * helper that binary-searches it, and the table is words
			 * throughout -- ncases values, then ncases offsets from the
			 * enclosing function's entry label, then the default's offset.
			 * The helper takes the table in R9, twice the case count in R1
			 * and the entry label in R8, and adds the chosen offset to R8.
			 * All three sites in OMEGA.PRG (0x74fe, 0xbb1c, 0x11dc2) have
			 * exactly this shape, and the table needs no relocation entry
			 * per case.
			 */
			tlab = nextlabel++;
			oprintf("\tmove.l #L%d,R9\n", tlab);
			oprintf("\tmove #%d,R1\n", ncases * 2);
			oprintf("\tmove.l #_%.*s,R8\n", SSIZE, swfunc);
			oprintf("\tjsr switch\n\tjmp (R8)\n");
			/*
			 * -L applies to the searched table too: at 0xbb1c numedit's
			 * "%d%( %)" (0x31f60), created before the switch, stands
			 * ahead of the table (0x31f68) in the image.
			 */
			if (swstrflag)
			{
				SAVESTATE(savep, sfil, sbol);
			} else
			{
				outdata();
			}
			OUTLAB(tlab);
			for (s = sp, i = ncases; --i >= 0; s++)
				oprintf("\t.dc.w %d\n", s->sw_value);
			for (s = sp, i = ncases; --i >= 0; s++)
				oprintf("\t.dc.w L%d-_%.*s\n", s->sw_label, SSIZE, swfunc);
			oprintf("\t.dc.w L%d-_%.*s\n", deflab, SSIZE, swfunc);
			if (swstrflag)
			{
				RESTORSTATE(savep, sbol);
			} else
			{
				OUTTEXT();
			}
			return;
		}
		tlab = nextlabel++;
		oprintf("\text.l R0\n\tmove.l #L%d,R8\n\tmove #%d,R1\n", tlab, ncases);
		i = nextlabel++;
		OUTLAB(i);						/* loop label */
		oprintf(DSW, i, ncases * 4);
		outdata();
		OUTLAB(tlab);
		for (s = sp, i = ncases; --i >= 0; s++)
		{
			lswvalue = s->sw_value;
			OUTLCON(lswvalue);
		}
		OUTLCON(0L);					/* mark for default label */
		for (s = sp, i = ncases; --i >= 0; s++)
			OUTCLAB(s->sw_label);
		OUTCLAB(deflab);
		OUTTEXT();
	}
}


/* outword - output a word of data */
static VOID outword(P(int) w)								/* word expression */
PP(int w;)
{
	if (begseq)
		oputchar(',');
	begseq++;
	oprintf("$%X", (unsigned short)w);
}


static VOID outendseq(NOTHING)
{
	begseq = 0;
	oputchar('\n');
}


/*
 * outlong - output a long data
 * outfp - output floating poshort data
 */
VOID outfp_or_l(P(int32_t) l)
PP(int32_t l;)									/* long data (float or fixed point) to output */
{
	defldata();
	oprintf("$%lx", (long)l);
	outendseq();
}


/*
 * outtstr - output text string
 *      This outputs a string to the string file, this is used wherever
 *      you cannot output the string directly to data space, such as in
 *      the middle of expressions.
 */
VOID outtstr(P(int) lab)
PP(int lab;)
{
	FILE *savep;
	int sbol;

	SAVESTATE(savep, sfil, sbol);		/* save to restore later... */
	if (!packflag)
		OUTEVEN();						/* literals start on an even address (not under -P) */
	oprintf("\tL%d:", lab);
	outstr((int32_t) cstrsize, (int32_t) cstrsize);
	RESTORSTATE(savep, sbol);
}


/*
 * outstr - output a string as a sequence of bytes
 * Outputs ".dc.b <byte1>,<byte2>,...,<0>
 */
int32_t outstr(P(int32_t) maxsize, P(int32_t) strsize)
PP(int32_t maxsize;)
PP(int32_t strsize;)
{
	register char *s;
	register int32_t i;

	defbdata();
	i = LMIN(strsize, maxsize);
	for (s = cstr; i > 0; i--)
	{
		outword((int) (*s++ & 0xff));
		if (begseq == 30 && i > 2)
		{
			outendseq();				/* limit line length to something */
			defbdata();					/* reasonable, next .dc.b */
		}
	}
	outendseq();
	if (maxsize > strsize)
		OUTRESMEM((int32_t) (maxsize - strsize));
	else if (maxsize && (strsize > maxsize))
		warning(_("String initalizer truncated"));
	return LMAX(strsize, maxsize);

}


/*
 * oputchar - This catches tabs to allow for the integration of the
 *      parser and code generator into one pass.  By merely throwing
 *      away the tabs here, the output will be OK for the assembler.
 */
VOID oputchar(P(char) c)
PP(char c;)
{
	if (c == '\t')
	{
		if (bol)						/* not used  && !onepass ) */
			kputc('(', obp);				/* for code generator */
	} else
	{
		bol = c == '\n';
		kputc(c, obp);
	}
}
