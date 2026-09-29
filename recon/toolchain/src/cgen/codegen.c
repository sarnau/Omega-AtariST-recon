/*
	Copyright 1982
	Alcyon Corporation
	8716 Production Ave.
	San Diego, Ca.  92121
*/

#include "cgen.h"





/*
 * addptree - prune off postfix ++, -- from expression tree
 * This prunes off ++, -- and collects those expressions for scodegen.
 * returns pointer to pruned tree
 */
static struct tnode *addptree(P(struct tnode *) tp, P(struct tnode ***) clp)
PP(struct tnode *tp;)
PP(struct tnode ***clp;)
{
	register int op;
	register struct tnode *stp;

	op = tp->t_op;
	if (LEAFOP(op) || op == QMARK || op == LAND || op == LOR)
		return tp;
	if ((op == POSTINC || op == POSTDEC) && !hflag)
	{
		/*
		 * -h leaves the node in the tree for fr_postop to generate where the
		 * operand is used.  Pruning it here defers the increment to the end
		 * of the whole statement, which is a call later than the original
		 * applies it.
		 */
		stp = tcopy(tp->t_left, A_DOPRE);
		*(*clp)++ = tcopy(tp, A_DOPOST);
		return stp;
	}
	if (BINOP(op))
		tp->t_right = addptree(tp->t_right, clp);
	tp->t_left = addptree(tp->t_left, clp);
	return tp;
}


/*
 * scodegen - over-all code generation for expression
 * Picks off post-fix ++, --. 
 * returns register result is in
 */
int scodegen(P(struct tnode *) tp, P(int) cookie, P(int) reg)
PP(struct tnode *tp;)
PP(int cookie;)
PP(int reg;)
{
	struct tnode *clist[20];
	struct tnode **clp;
	register struct tnode **cp;
	register int r;
	register int ccflag;
	short lconst;
	register struct tnode *rtp;

	if (tp->t_op == COMMA)
	{
		scodegen(tp->t_left, FOREFF, reg);
		return scodegen(tp->t_right, cookie, reg);
	}
	ccflag = 0;
	clp = clist;
	tp = addptree(tp, &clp);
	if (clp > clist)
	{
		/*
		 * post ++, -- in tree.  We need to compile the tree post operators
		 * then generate code to do the post operators, then do any fix up of
		 * condition codes since the Stupid 68000 architect was a nimnul.
		 */
		if (cookie == FORCC)
		{
			/*
			 * here we make the observation that if we are comparing something with
			 * zero OR the top operator of the tree is not a comparison operator,
			 * we can compile the tree to a register, and then set the condition
			 * codes OK with a tst instruction at the end.
			 */
			if (RELOP(tp->t_op))
			{
				if ((rtp = constant(tp->t_right, &lconst)) && CONSTZERO(lconst, rtp))
				{
					ccflag = 1;
					tp = tp->t_left;
					cookie = FORREG;
				} else
				{
					ccflag = 2;
				}
			} else
			{
				ccflag = 1;
				cookie = FORREG;
			}
		}
	}
	r = codegen(tp, cookie, reg);
	if (clp > clist)
	{
		if (ccflag == 2)
		{
			if (!m68010)
				OUTSRSAVE(r);
			else
				OUTCCSAVE(r);
		}
		for (cp = clist; cp < clp; cp++)
			codegen(*cp, FOREFF, r + 1);
		if (ccflag == 1)
			outcmp0(r, tp);
		else if (ccflag == 2)
			OUTCCRESTORE(r);
	}
	return r;
}


/* fixresult - fix result of code generation */
static int fixresult(P(struct tnode *) tp, P(int) cookie, P(int) reg)
PP(struct tnode *tp;)
PP(int cookie;)								/* wanted this cookie */
PP(int reg;)
{
#ifdef DEBUG
	if (cflag)
		oprintf("fixresult cookie=%d reg=%d op=%d\n", cookie, reg, tp->t_op);
#endif
	switch (cookie)
	{
	case FORCC:
		outcmp0(reg, tp);
		break;

	case FORSP:
	case FORSTACK:
		stacksize++;
		outrpush(reg, tp, cookie == FORSTACK);
		break;
	}
	return reg;
}


/* outstrcpy - output structure copy */
static VOID outstrcpy(P(int) lr, P(int) rr, P(int) size)
PP(int lr;)
PP(int rr;)									/* left register, right register */
PP(int size;)								/* structure size to copy */
{
	register short lab;

#ifdef DEBUG
	if (cflag)
		oprintf("size is %d\n", size);
#endif
	if (ISDREG(lr))
	{
		oprintf("move.l r%d,r%d\n", lr, AREG(lr));
		lr = AREG(lr);
	}
	if (ISDREG(rr))
	{
		oprintf("move.l r%d,r%d\n", rr, AREG(rr));
		rr = AREG(rr);
	}
	lab = nextlabel++;
	oprintf("move #%d,r%d\n", (size / INTSIZE) - 1, DREG(lr));
	OUTLAB(lab);
	oprintf("move (r%d)+,(r%d)+\ndbra r%d,L%d\n", rr, lr, DREG(lr), lab);
}


/*
 *	loadexpr - load an addressable expression into a register
 *	This checks for any possible usage of the register indexed
 *	addressing mode.  Note that this relies on the good graces of the
 *	load code skeletons not to muck up the compiler registers before
 *	loading an addressable expression...
 *  returns register loaded or -1
 */
/*
 * -@idxnest: does this subscript read an element of an array -- an INDR of
 * an add whose base is an array's address?
 */
static int nestidx(P(struct tnode *) tp)
PP(struct tnode *tp;)
{
	if (tp == 0)
		return 0;
	if (tp->t_op == INDR && tp->t_left->t_op == ADD
		&& (ISBASEADDR(tp->t_left->t_left) || ISBASEADDR(tp->t_left->t_right)))
		return 1;
	if (LEAFOP(tp->t_op))
		return 0;
	if (nestidx(tp->t_left))
		return 1;
	return BINOP(tp->t_op) && nestidx(tp->t_right);
}


static int loadexpr(P(struct tnode *) tp, P(int) cookie, P(int) reg)
PP(struct tnode *tp;)						/* pointer to expression tree */
PP(int cookie;)
PP(int reg;)								/* register to load */
{
	register struct tnode *rtp, *ltp, *xtp, *atp;
	register short off, r, type, nr, ar, xr, xt;
	short dxreg;
	short dxstat;			/* the indexed base is a static array */
	short gsub;

	ar = 0;
	xr = 0;
	xt = 0;
	dxreg = 0;
	dxstat = 0;
	gsub = 0;
	/*
	 * -@leaadd: &p->member[k] where the address itself is the value, pushed
	 * or assigned.  The member offset belongs to the base, which reaches an
	 * address register with a lea of its own; the subscript is materialised
	 * as a long in the data register and the base added to it.
	 */
	if (leaaddflag && (cookie == FORSTACK || cookie == FORREG)
		&& tp->t_op == ADD && tp->t_left->t_op == ADD
		&& tp->t_left->t_right->t_op == CINT)
	{
		rtp = tp->t_right;
		if (rtp->t_op == CINT)
		{
			rtp->t_lvalue = (int32_t) rtp->t_value;
			rtp->t_op = CLONG;
			rtp->t_type = LONG;
		}
		xr = codegen(rtp, FORREG, DREG(reg));
		ar = codegen(tp->t_left->t_left, FORREG, AREG(0));
		if (ISDREG(ar))
		{
			outmovr(ar, AREG(ar), tp->t_left->t_left);
			ar = AREG(ar);
		}
		oprintf("lea %ld(R%d),R%d\n",
				(long) tp->t_left->t_right->t_value, ar, ar);
		oprintf("add.l R%d,R%d\n", ar, xr);
		if (cookie == FORSTACK)
		{
			oprintf("move.l R%d,-(sp)\n", xr);
			stacksize++;
		}
		return xr;
	}
	if (pflag && cookie == FORSTACK && tp->t_op == ADD)
	{
		/*
		 * -p: &t[i].m.  canon has already cancelled the ADDR against the
		 * INDR, so this arrives as a bare ADD and never reaches the indexed
		 * arm below.  Build the INDEXED node and push it with a pea of our
		 * own: going through move.l #d(An,Dn),-(sp) and leaving optimize to
		 * fold it would depend on mvi2pea, which -x turns off, and the
		 * unfolded move.l is not something as68 will take.
		 */
		off = 0;
		rtp = tp;
		if (rtp->t_right->t_op == CINT)
		{
			off = rtp->t_right->t_value;
			rtp = rtp->t_left;
		}
		/*
		 * Only where there is a displacement to fold in.  At a zero offset
		 * the original does not reach for the indexed pea at all -- it
		 * sign-extends the index and adds the base -- so &t[i] and
		 * &t[i].m are not the same case.
		 */
		/*
		 * -e: the same pea, one level simpler -- a static's address plus a
		 * constant, with no index at all.  canon.c deliberately declines to
		 * fold &static + const into one relocatable immediate under -p, so
		 * this arrives as ADD(ADDR(static), CINT) and, the static not being
		 * a frame address, falls past every arm here to the generic add.
		 * The whole 199568-byte text has exactly one `lea <abs.l>,An'
		 * followed by `pea d16(Am)' -- 0x25f6e, the 38th argument of
		 * teamsel's first dlgadd -- so this closes one instruction in the
		 * program and is off by default.
		 */
		if (eflag && off != 0 && ISSTATICADDR(rtp))
		{
			ar = codegen(rtp, FORREG, AREG(0));
			ltp = snalloc(tp->t_type, AUTO, (int32_t) off, 0, 0);
			ltp->t_reg = ar;
			oprintf("pea ");
			outaexpr(ltp, A_NOIMMED);
			oputchar('\n');
			stacksize++;
			return reg;
		}
		/*
		 * -@peaptr: the same pea, off a pointer variable rather than an
		 * address.  canon cancels the ADDR against the INDR, so the left
		 * arrives as a bare SYMBOL with REGOFF storage -- the pointer's
		 * value -- and falls past every arm above to the generic ADD.
		 * The image splits cleanly: `moveal d(fp),An' followed by
		 * `pea off(An)' stands at 15 sites, every one inside
		 * 0x1e280..0x24b44, while the unfolded movel/addq/movel stands at
		 * 11, five elsewhere in the game code and six in the library.
		 * 0x1e288 settles the key: in one call a frame array's address
		 * plus 2 takes the unfolded form while a pointer variable plus 9
		 * two instructions earlier takes the pea, so this must key on
		 * SYMBOL/REGOFF and leave ADDR alone -- that is -V's territory.
		 */
		if ((peaptrflag || globptrflag) && off != 0 && rtp->t_op == SYMBOL
			&& ((peaptrflag && rtp->t_sc == REGOFF)
				|| (globptrflag && (rtp->t_sc == EXTERNAL
									|| rtp->t_sc == STATIC)))
			&& ISPOINTER(rtp->t_type))
		{
			ar = codegen(rtp, FORREG, AREG(0));
			ltp = snalloc(tp->t_type, AUTO, (int32_t) off, 0, 0);
			ltp->t_reg = ar;
			oprintf("pea ");
			outaexpr(ltp, A_NOIMMED);
			oputchar('\n');
			stacksize++;
			return reg;
		}
		/*
		 * -@memarra: &t[i].m for a static or extern array as well --
		 * lea _edtxt,a0 / pea 6(a0,d0.w) at 0x12c2c; the lea into a0 and
		 * move.l a0,-(sp) is the member-array lea the same flag builds for
		 * a value, and the original never pushes it that way.
		 */
		if (off != 0 && rtp->t_op == ADD
			&& (ISFRAMEADDR(rtp->t_left) || ISFRAMEADDR(rtp->t_right)
				|| (memarraflag && ISSTATICADDR(rtp->t_left)
					&& !ISBASEADDR(rtp->t_right))))
		{
			atp = ISBASEADDR(rtp->t_left) ? rtp->t_left : rtp->t_right;
			xtp = (atp == rtp->t_left) ? rtp->t_right : rtp->t_left;
			/*
			 * The base is always a0 and an address indexes with
			 * DREG(freg); see the table of all fourteen indexed sites
			 * in OMEGA.md.  AREG(reg) is only right where reg is 0.
			 */
			xr = codegen(xtp, FORREG, DREG(reg));
			ar = codegen(atp, FORREG, AREG(0));
			ltp = xnalloc(tp->t_type, ar, (int32_t) off, xr, INT);
			oprintf("pea ");
			outaexpr(ltp, A_NOIMMED);
			oputchar('\n');
			stacksize++;
			return reg;
		}
	}
	if (tp->t_op == INDR || LOADABLE(tp))
	{
		short leabase = 0;
		short keepadd = 0;
		short globkeep = 0;

		PUTEXPR((cflag > 1), "loadexpr", tp);
		type = tp->t_type;
		/*
		 * -@idx2d, the load side of smatch's ct_bopidx2 rule: the outer add
		 * of a two-dimensional subscript is an expression, not an address
		 * mode.  a[i][j] arrives here as INDR(ADD(ADD(ADDR,scaled i),j)),
		 * and the arms below fold that outer add into d(An,Dn.w) -- a shape
		 * the original never has for a two-level subscript: ext.l d1/add.l
		 * a0,d1 followed by ext.l d0/add.l d1,d0/movea.l d0,a0 stands at 48
		 * sites in the text, and the folded d(An,Dn.w) form of a two-level
		 * subscript at none.  Skipping
		 * the fold sends the whole address through the ordinary binary-op
		 * path, which is where ct_bopidx2 already puts the store side.
		 */
		if (tp->t_op == INDR && (ltp = tp->t_left)->t_op == ADD
			&& !(idx2dflag && ltp->t_left->t_op == ADD
				 && LONGORPTR(ltp->t_left->t_type)
				 && ISARRBASE(ltp->t_left->t_left)
				 && ltp->t_right->t_op != CINT
				 && (ISWORDIDX(ltp->t_right)
					 || ISWORDSHFT(ltp->t_right)
					 || ISWORDMULT(ltp->t_right))))
		{
			rtp = ltp->t_right;
			ltp = ltp->t_left;
			off = 0;
			/*
			 * -@idx2dld: a[i][j] read for its value.  The row address is a
			 * whole sub-expression, not a pointer sitting in the frame, so
			 * it cannot be the base of a d(An,Dn) -- compiling it clobbers
			 * the data register the index was already loaded into.  Keep
			 * the outer add instead: the address is worked out in a data
			 * register, moved to a0 and dereferenced with no index at all.
			 */
			keepadd = (idx2dldflag && rtp->t_op != CINT && ltp->t_op == ADD
					   && ISARRBASE(ltp->t_left) && ISWORDIDX(rtp));
			/*
			 * -@idxadd, the scaled-index half.  The nr = HICREG + 1 arm
			 * below drops a hard subscript out of the indexed form but
			 * leaves the whole INDR to the ordinary path, which compiles a
			 * scaled index straight into the address register the base then
			 * leas over -- ext.l on an address register, which as68 rejects.
			 * Keep the add instead: the address is worked out in a data
			 * register, moved to a0 and dereferenced with no index, which is
			 * the shape the image has at 0x1c7f4 and 0x18694.
			 */
			if (idxaddflag && rtp->t_op != CINT && ISARRBASE(ltp)
				&& !(rtp->t_op == ADDR || ADDRESSABLE(rtp)))
				keepadd = 1;
			/*
			 * -@idxnest: the narrow half of -@idxadd.  Only a subscript
			 * that is itself an array element read is added up --
			 * cmdtab[sysvar[*pc++ & 255] & 255] at 0xb01c and 0xaed8 --
			 * while cmdtab[*p & 255] in the same function at 0xb136
			 * still indexes.
			 */
			/*
			 * -@memvadd: p->m[i] read for its value, where p is itself a
			 * computed pointer.  -U's rule for a store's address holds for a
			 * load too: the member array's address is parked in the next
			 * data register, the scaled subscript is added to it in the
			 * accumulator and the sum moved to a0 -- lea 36(a0),a0 / move.l
			 * a0,d1 / move.w i,d0 / asl.w #2,d0 / ext.l d0 / add.l d1,d0 /
			 * movea.l d0,a0 / move.l (a0),d0 at 0x68c6, wrtbatl's
			 * tnkptr[t]->tr_seg[i] - tnkptr[t]->tr_mem.  Without it that
			 * left operand indexed with a0 as both base and index: wrong
			 * code that as68 rejects.
			 */
			if (memvaddflag && rtp->t_op != CINT && ISMEMVAL(ltp)
				&& !(rtp->t_op == ADDR || ADDRESSABLE(rtp)))
				keepadd = 1;
			/*
			 * -@memvidx: the same, where the subscript is a plain word the
			 * frame holds.  INVGet's tnkptr[t]->tr_reg[r] at 0x2ce3c is
			 * lea 70(a0),a0 / move.l a0,d1 / move.w r,d0 / ext.l d0 /
			 * add.l d1,d0 / movea.l d0,a0 / move.b (a0),d0 -- the unscaled
			 * word is addressable, so -@memvadd's test passes it over and
			 * the fold renders d(An,Dn.w) over a base that clobbers the
			 * index register.
			 */
			if (memvidxflag && rtp->t_op != CINT && ISMEMVAL(ltp)
				&& ISINTIDX(rtp))
				keepadd = 1;
			if (idxnestflag && rtp->t_op != CINT && ISARRBASE(ltp)
				&& nestidx(rtp))
				keepadd = 1;
			/*
			 * -@idx2dm: t[i].m[j] read for its value where j is a plain
			 * operand.  The member array's address is worked out first and
			 * parked in NR, the column goes in the accumulator, and the two
			 * are added up -- parts[sel].pt_cost[i] at 0xabb0, 0xaca6 and
			 * 0xad8a: lea 54(a0,d2.w),a0 / move.l a0,d2 / move i,d1 /
			 * asl #1,d1 / ext.l d1 / add.l d2,d1 / movea.l d1,a0.
			 */
			if (idx2dmflag && rtp->t_op != CINT && ISMEMARRI(ltp)
				&& memcol(rtp))
				keepadd = 1;
			/*
			 * -@globadd: *(p + i + k) where p is a pointer that lives in
			 * memory of its own -- an extern or a static, not the frame.
			 * The original does not index off it: the pointer and the
			 * subscript are added up in a data register, moved to a0, and
			 * the constant stays the displacement -- edcopy's
			 * `*(edcur + len + 1)' at 0x108cc is move.l _edcur,d0 /
			 * move.w len,d3 / ext.l d3 / add.l d3,d0 / movea.l d0,a0 /
			 * move.b 1(a0),d0, where the frame-pointer arm below would
			 * write move.b 1(a0,d0.w),d0.
			 */
			globkeep = (globaddflag && rtp->t_op == CINT
						&& ltp->t_op == ADD
						&& ltp->t_left->t_op == SYMBOL
						&& ltp->t_left->t_sc != REGOFF
						&& LONGORPTR(ltp->t_left->t_type)
						&& ISINTIDX(ltp->t_right));
			/*
			 * -@globscl: -@globadd for a scaled subscript.  A typed pointer
			 * that lives in memory of its own, subscripted by a word, is
			 * added up in a data register and moved to a0 whether or not a
			 * member offset follows -- dlgbase[i].di_proc at 0xd8e8 is
			 * move.l _dlgbase,d0 / move.w i,d1 / asl.w #5,d1 / ext.l d1 /
			 * add.l d1,d0 / movea.l d0,a0 / movea.l (a0),a0, and .di_flag
			 * at 0xd96a is the same add then move.b 28(a0),d0.  Left alone
			 * the arms below index with the pointer as a long index
			 * register, d(An,A1.l), a form that is nowhere in the image.
			 * Only a scale the compiler made for the pointer arithmetic,
			 * which canon retypes to the pointer: *(UWORD *)(butdata +
			 * i * 4) has its multiply written out, still typed int, and
			 * the original indexes it (butpick.c, butenter.c).
			 */
			if (globsclflag && !globkeep && rtp->t_op == CINT
				&& ltp->t_op == ADD
				&& ltp->t_left->t_op == SYMBOL
				&& ltp->t_left->t_sc != REGOFF
				&& ltp->t_left->t_sc != REGISTER
				&& ISPOINTER(ltp->t_left->t_type)
				&& ISPOINTER(ltp->t_right->t_type)
				&& (ISWORDSHFT(ltp->t_right) || ISWORDMULT(ltp->t_right)))
				globkeep = 1;
			if (globsclflag && rtp->t_op != CINT
				&& ltp->t_op == SYMBOL
				&& ltp->t_sc != REGOFF
				&& ltp->t_sc != REGISTER
				&& ISPOINTER(ltp->t_type)
				&& ISPOINTER(rtp->t_type)
				&& (ISWORDSHFT(rtp) || ISWORDMULT(rtp)))
				keepadd = 1;
			/*
			 * -@globz: -@globadd with no constant on top.  *(syndat + off),
			 * syndat an extern char pointer, is added up in a data register
			 * and moved to a0 at 0x77e0 and 0x7bde: move.l _syndat,d0 /
			 * move.w off,d3 / ext.l d3 / add.l d3,d0 / movea.l d0,a0 /
			 * move.b (a0),d0.
			 */
			if (globzflag && rtp->t_op != CINT
				&& ltp->t_op == SYMBOL
				&& ltp->t_sc != REGOFF
				&& ltp->t_sc != REGISTER
				&& ISPOINTER(ltp->t_type)
				&& BASETYPE(type) == CHAR
				&& ISINTIDX(rtp))
				keepadd = 1;
			if (globkeep)
				off = rtp->t_value;
			if (keepadd || globkeep || (rtp->t_op == CINT && ((off = rtp->t_value) < -128 || off > 127
									  || ltp->t_op != ADD
									  || (leaidxflag
										  && ltp->t_right->t_op == CINT))))
			{
				/*
				 * -@leaidx: p->member[k].  The member offset belongs to the
				 * base, which reaches an address register with a lea of its
				 * own, and the subscript is the displacement on top of it.
				 * The image has this shape at 0x185e6, 0x18614, 0x18648 and
				 * 0x24b74; a plain pointer subscript still folds, so the
				 * rule is specifically that a member array keeps its base.
				 */
				leabase = (leaidxflag && ltp->t_op == ADD
						   && ltp->t_right->t_op == CINT);
				/*
				 * -G: the newer cluster never folds a negative constant into a
				 * d(An) displacement -- OMEGA.PRG has 1385 positive ones on an
				 * address register below 0x2f3e0 and not a single negative, while
				 * all four negative ones sit in the library cluster above it.
				 * Keep the whole ADD instead, so the address is computed in a
				 * register and dereferenced with no displacement at all.
				 */
				gsub = keepadd || (Gflag && off < 0);
				if (gsub)
				{
					ltp = tp->t_left;
					off = 0;
				}
				tp = snalloc(type, AUTO, (int32_t) off, 0, 0);
				if (leabase && !gsub)
				{
					int32_t kval = ltp->t_right->t_value;

					{
						short saveidx = idxfreereg;

						/*
						 * -@idxfree reaches the member array's base too: it
						 * indexes from the data register the value is headed
						 * for, as the plain arm below does -- movea.l
						 * 0(a0,d1.w),a0 / lea 9(a0),a0 / move.b (a0),d1 at
						 * 0x186e8.
						 */
						if (idxfreeflag && Bflag && !ISAREG(reg) && !a0live)
							idxfreereg = DREG(reg);
						r = codegen(ltp->t_left, FORREG,
									(Bflag && !ISAREG(reg) && !a0live)
									? AREG(0) : AREG(reg));
						idxfreereg = saveidx;
					}
					if (ISDREG(r))
					{
						outmovr(r, AREG(r), ltp);
						r = AREG(r);
					}
					oprintf("lea %ld(R%d),R%d\n", (long) kval, r, r);
					tp->t_reg = r;
				} else if (indexreg(ltp))
				{
					tp->t_reg = ltp->t_reg;
				} else
				{
					/*
					 * -B reaches here too.  smatch's arm applies the rule
					 * to a skeleton's own address operand; this base is
					 * compiled recursively, so it took AREG(reg) and for a
					 * value headed to the next data register that is a1.
					 * The evidence in smatch's comment is about exactly
					 * this shape -- a moveal feeding a load into d1 is a0
					 * everywhere in the game code and a1 only above the
					 * cluster boundary -- so the rule belongs here as well,
					 * with the same guard against stealing a base that an
					 * enclosing lea has already left in a0.
					 */
					{
						short bredir = (!gsub && Bflag && !ISAREG(reg)
										&& !a0live);
						short saveidx = idxfreereg;

						if (idxfreeflag && bredir)
							idxfreereg = DREG(reg);
						r = codegen(ltp, FORREG,
									(gsub || globkeep) ? DREG(reg)
									: (bredir ? AREG(0) : AREG(reg)));
						idxfreereg = saveidx;
					}
					/*
					 * -B for the kept add too: the address worked out in a
					 * data register goes to a0, whichever data register
					 * that was -- movea.l d1,a0 / move.b (a0),d1 at 0x17258.
					 */
					if (ISDREG(r) && keepadd && Bflag && !a0live && r != 0)
					{
						outmovr(r, AREG(0), ltp);
						r = 0;
					} else if (ISDREG(r))
						outmovr(r, AREG(r), ltp);
					tp->t_reg = AREG(r);
				}
			} else if (memarraflag && rtp->t_op == CINT && !a0live
					   && (ISMEMARRI(ltp) || ISMEMARR(ltp)))
			{
				/*
				 * -@memarra: t[i].m[k].f read for its value.  The member
				 * array's address is one lea -- ucodegen's -@memarra arm --
				 * and the field offset is the displacement on top of it:
				 * lea 6(a0,d0.w),a0 / move.w 4(a0),d0 at 0x12b3a.  The arm
				 * below takes the member offset for an index and the row
				 * address for a base, loads the constant into the data
				 * register and then computes the base over it -- move #6,d0
				 * / move 10(a6),d0 -- which is wrong code.
				 */
				r = codegen(ltp, FORREG, ISAREG(reg) ? reg : AREG(reg));
				if (ISDREG(r))
				{
					outmovr(r, AREG(r), ltp);
					r = AREG(r);
				}
				tp = snalloc(type, AUTO, (int32_t) off, 0, 0);
				tp->t_reg = r;
			} else
			{
				if (rtp->t_op == CINT)
				{
					rtp = ltp->t_right;
					ltp = ltp->t_left;
				}
				if (indexreg(rtp) || (!(indexreg(ltp)) && (ISREG(rtp))))
				{
					xtp = ltp;
					ltp = rtp;
					rtp = xtp;
				}
				xtp = atp = 0;
				if (indexreg(ltp))
				{
					ar = ltp->t_reg;
					if ((ISREG(rtp)) && rtp->t_type != CHAR)
					{
						xr = rtp->t_reg;
						xt = rtp->t_type;
					} else
					{
						xtp = rtp;
					}
				} else if ((ISREG(ltp)) && ltp->t_type != CHAR && (lflag || rtp->t_op != ADDR))
				{
					xr = ltp->t_reg;
					xt = ltp->t_type;
					atp = rtp;
				} else if (pflag && (ISARRBASE(ltp) || ISARRBASE(rtp)))
				{
					/*
					 * -p: t[i].m.  The array is the base and goes in the
					 * address register with a lea; the scaled index stays in
					 * a data register, so the access is d(An,Dn.w).  Left to
					 * itself the code below picks the *index* as the base and
					 * puts the array in the index register as a long, giving
					 * d(An,An.l) -- a form that appears nowhere in OMEGA.PRG.
					 *
					 * A static or extern array is the same case as a frame
					 * one and was reaching the wrong arm only because the
					 * test named the frame.  The index is still a word: the
					 * scaled subscript of anything this addresses is well
					 * inside 32K.
					 */
					if (ISARRBASE(ltp))
					{
						atp = ltp;
						xtp = rtp;
					} else
					{
						atp = rtp;
						xtp = ltp;
					}
					dxreg = 1;
					dxstat = ISSTATICADDR(atp);
				} else if (pflag && rtp->t_op != ADDR && ltp->t_op != ADDR
						   && ((LONGORPTR(ltp->t_type) && ISPTRIDX(rtp))
							   || (LONGORPTR(rtp->t_type) && ISPTRIDX(ltp))))
				{
					/*
					 * p[i] with p a pointer held in the frame.  Same rule as
					 * the array above and the same wrong answer without it:
					 * the arm below picks the *index* as the base and puts
					 * the pointer in the index register as a long.  The
					 * pointer is the base and reaches the address register
					 * with a move.l, where an array's address needs a lea.
					 */
					if (LONGORPTR(ltp->t_type) && ISPTRIDX(rtp))
					{
						atp = ltp;
						xtp = rtp;
					} else
					{
						atp = rtp;
						xtp = ltp;
					}
					dxreg = 1;
				} else if (rtp->t_op == ADDR)
				{
					atp = ltp;
					xtp = rtp;
				} else
				{
					atp = rtp;
					xtp = ltp;
				}
				nr = 0;
				/*
				 * -@idxreg: the base only costs a data register when it is
				 * going to one.  Under dxreg it goes to a0 -- the arm
				 * below says so itself, "No r++ here: the index is a data
				 * register and the base an address one" -- but the budget
				 * charged two anyway, so with HICREG at 2 anything
				 * targeted above d0 fell out of the indexed arm and was
				 * added up by hand instead.  The original indexes from d1
				 * and d2 as freely as from d0.
				 */
				if (atp && !(idxregflag && dxreg))
					nr++;
				/*
				 * Nor does the index, under dxreg: it is compiled into
				 * DREG(reg) itself, not into a register beyond it, so the
				 * highest data register this form uses is reg.  Counting it
				 * cost the indexed form at d2 exactly as counting the base
				 * cost it at d1 -- the original indexes with d2 at four
				 * sites in lstdraw alone.
				 */
				if (xtp && (xtp->t_op != ADDR || lflag)
					&& !(idxregflag && dxreg))
					nr++;
				/*
				 * -@idxadd: d(An,Dn.w) is for a real base and a plain
				 * subscript.  Where either half is an expression of its
				 * own -- a row address that has to be worked out, or an
				 * index that is itself a load -- the original adds the
				 * address up and dereferences it with no index at all.
				 */
				if (idxaddflag
					&& ((atp && !(atp->t_op == ADDR || ADDRESSABLE(atp)))
						|| (xtp && !(xtp->t_op == ADDR || ADDRESSABLE(xtp)))))
					nr = HICREG + 1;
				/*
				 * -@idxaddb: the narrow half of -@idxadd.  Only a byte
				 * array's unscaled subscript that is an expression of its
				 * own is added up -- armour[tnkptr[t]->tr_part[0] - 1] at
				 * 0x18702 -- while a scaled subscript still folds, however
				 * it was computed: cpuspd[curtnk->tr_part[2]] at 0x185f8.
				 */
				if (idxaddbflag && dxreg && xtp
					&& xtp->t_op != LSH && xtp->t_op != MULT
					&& !(xtp->t_op == INT2L && ADDRESSABLE(xtp->t_left))
					&& !ADDRESSABLE(xtp))
					nr = HICREG + 1;
				if (DREG(nr + reg) <= HICREG)
				{
					r = reg;
					if (dxreg && xtp)
					{
						/*
						 * The original computes the index before the lea,
						 * and indexes with the word: a frame array is well
						 * inside 32K, so the scaled index needs no more.
						 *
						 * canon retyped the scaled index to the pointer type
						 * it was added to, so the node says long and the
						 * product gets extended.  The addressing mode uses
						 * the word (xt = INT below), so the extend is dead:
						 * compile the index at the width both its operands
						 * still have.
						 */
						/*
						 * -@leaadd: the subscript of a member array stays a
						 * long and indexes with the long, which is what the
						 * d(An,Dn.l) at 0x247c4 and 0x249aa says.
						 */
						/*
						 * -@ptrscale: p[i] with a wide element.  The scaled
						 * subscript of a pointer is worked out in long --
						 * ext.l then asl.l -- and indexes with the long,
						 * which is what the four d(An,Dn.l) in OMEGA.PRG
						 * say; the word form belongs to a frame array,
						 * whose scaled subscript cannot leave 32K.
						 */
						if (ptrscaleflag && !ISINTIDX(xtp)
							&& (xtp->t_op == LSH || xtp->t_op == MULT)
							&& LONGORPTR(xtp->t_type)
							&& ISWORDIDX(xtp->t_left))
						{
							if (xtp->t_left->t_op != INT2L)
								xtp->t_left = tnalloc(INT2L, LONG, 0, 0,
													  xtp->t_left, 0L);
							xr = codegen(xtp, FORREG, DREG(r));
							xt = LONG;
							xtp = 0;
							goto leaadd_base;
						}
						if (leaaddflag)
						{
							if (xtp->t_op == CINT)
							{
								xtp->t_lvalue = (int32_t) xtp->t_value;
								xtp->t_op = CLONG;
								xtp->t_type = LONG;
							}
							xr = codegen(xtp, FORREG, DREG(r));
							xt = LONG;
							xtp = 0;
							goto leaadd_base;
						}
						if (xtp->t_op == INT2L)
							xtp = xtp->t_left;
						else if ((xtp->t_op == LSH || xtp->t_op == MULT)
								 && LONGORPTR(xtp->t_type)
								 && ISWORDIDX(xtp->t_left)
								 && ISWORDIDX(xtp->t_right))
							xtp->t_type = INT;
						/* -@longsub: a long subscript indexes with the long */
						xt = ISLONGSUB(xtp) ? LONG : INT;
						xr = codegen(xtp, FORREG,
									 (idxfreeflag && ISAREG(reg)
									  && idxfreereg >= 0)
									 ? idxfreereg : DREG(r));
						/* the base is a0, not AREG(r) */
						xtp = 0;
						/*
						 * No r++ here: the index is a data register and the
						 * base an address one, so they cannot collide, and
						 * stepping r puts the base in a1 where the original
						 * has a0.
						 */
					}
				  leaadd_base:
					if (atp && leaaddflag && dxreg && atp->t_op == ADD
						&& atp->t_right->t_op == CINT)
					{
						ar = codegen(atp->t_left, FORREG, AREG(0));
						if (ISDREG(ar))
						{
							outmovr(ar, AREG(ar), atp->t_left);
							ar = AREG(ar);
						}
						oprintf("lea %ld(R%d),R%d\n",
								(long) atp->t_right->t_value, ar, ar);
						atp = 0;
					}
					if (atp)
					{
						/*
						 * -B reaches here too.  smatch's arm applies the
						 * rule to a skeleton's own address operand; a
						 * sub-tree compiled recursively for the next data
						 * register took AREG(r) and so landed in a1.  The
						 * evidence in smatch's comment is about this very
						 * shape -- a moveal feeding a load into d1 -- so
						 * the same rule belongs here, with the same guard
						 * against stealing a base a lea has already left.
						 */
						ar = codegen(atp, FORREG,
									 (dxreg || (Bflag && !ISAREG(reg)
											    && !a0live))
									 ? AREG(0) : AREG(r));
						if (ISDREG(ar))
						{
							outmovr(ar, AREG(ar), atp);
							ar = AREG(ar);
						}
						r++;
					}
					if (xtp && xtp->t_op == ADDR && !lflag)
					{
						tp = xtp->t_left;
						tp->t_sc += (EXTOFF - EXTERNAL);
						tp->t_offset += off;
						tp->t_reg = ar;
					} else
					{
						if (xtp)
						{
							xr = codegen(xtp, FORREG, AREG(r));
							xt = xtp->t_type;
						}
						tp = xnalloc(type, ar, (int32_t) off, xr, xt);
					}
				}
			}
		}
		if ((ISAREG(reg)) && tp->t_type == CHAR)
			reg = DREG(reg);
		tp = tnalloc(LOAD, tp->t_type, SU_EASY, 0, tp, &null);
		PUTEXPR((cflag > 1), "loadexpr final", tp);
		/*
		 * -p: a word-sized field of a frame array is never pushed straight
		 * from memory.  fs_ld's addressable rows would render it as
		 * move d(An,Dn.w),-(sp), and the original has no such instruction:
		 * in the whole of OMEGA.PRG every indexed push off a frame base is
		 * either a long, which does go direct, or is loaded to a data
		 * register first.  Static arrays are unaffected -- 17 of those push
		 * a word straight from memory -- so this hangs off dxreg, which is
		 * set only by the frame-array arm above.
		 */
		/*
		 * A static array is exempt, which is what the comment below says
		 * and what the code stopped doing: the arm above was widened from
		 * ISFRAMEADDR to ISBASEADDR, so dxreg is set for static and extern
		 * bases too and this guard began catching the very case it names.
		 * scrinit and screxit both push syspal[i] straight from memory.
		 */
		if (dxreg && !dxstat && cookie == FORSTACK
			&& !LONGORPTR(type) && BASETYPE(type) != CHAR)
		{
			r = codegen(tp, FORREG, DREG(reg));
			oprintf("move");
			outtype(type);
			oputchar(' ');
			outcreg(r);
			oprintf(",-(sp)\n");
			stacksize++;
			return r;
		}
		return codegen(tp, cookie, reg);
	}
	return -1;
}


/*
 * -N: the two arms of ?: share one register, so a char arm has to be widened
 * to agree with a sibling that is not char.  Without it the byte arm leaves
 * the register's upper byte stale where the other arm wrote a whole word.
 *
 * This only shows with -b: the stock byte arm is a move.w plus an ext.w and
 * already agrees.  -b narrows the move to a byte immediate and drops the ext.w
 * with it, which is right for a value that stays a char and wrong here.
 * OMEGA.PRG has 27 sites shaped `move.b #imm' / bra / `move.w #imm', and the
 * widening tracks the construct rather than the module: 0x27df2 and 0x27e14
 * are 34 bytes apart, the first a pair of return statements with no ext.w and
 * the second a ?: stored to a char local with one.
 */
static int noref PROTO((struct tnode *tp, int reg));

static VOID qmwiden(P(struct tnode *) tp, P(struct tnode *) other, P(int) r)
PP(struct tnode *tp;)
PP(struct tnode *other;)
PP(int r;)
{
	if (!Nflag || !ISDREG(r))
		return;
	if (BASETYPE(tp->t_type) == CHAR && BASETYPE(other->t_type) != CHAR)
		oprintf("ext.w R%d\n", r);
}

/* cqmark - compile question mark operator */
/*	This does the compilation of the question mark operator. */
static int cqmark(P(struct tnode *) tp, P(int) cookie, P(int) reg)					/* returns reg or -1 */
PP(struct tnode *tp;)
PP(int cookie;)
PP(int reg;)
{
	register short lab1, lab2, savestk, r;
	register short acookie;
	register struct tnode *a1, *a2;

	if (tp->t_op == QMARK && cookie != FORCC)
	{
		/*
		 * -Q: an argument that is a ?: is worked out in a register and
		 * pushed once, where the kit pushes from inside each arm.  Over the
		 * whole text 106 value-producing if-else joins land in a data
		 * register and are pushed after the join, every one of them below
		 * 0x2f3e0; the two that push inside both arms are at 0x306b2 and
		 * 0x3074c, in the library doprint.  So this is the newer cluster's
		 * shape, and the kit's stays behind the flag.
		 */
		acookie = (Qflag && cookie == FORSTACK) ? FORREG : cookie;
		a1 = tp->t_right->t_left;
		a2 = tp->t_right->t_right;
		lab1 = nextlabel++;
		condbr(tp->t_left, FALSE, lab1, reg);
		savestk = stacksize;
		r = scodegen(a1, acookie, reg);
		outmovr(r, reg, tp);
		qmwiden(a1, a2, r);
		stacksize = savestk;
		lab2 = nextlabel++;
		OUTGOTO(lab2);
		OUTLAB(lab1);
		r = scodegen(a2, acookie, reg);
		outmovr(r, reg, tp);
		qmwiden(a2, a1, r);
		OUTLAB(lab2);
		if (acookie != cookie)
		{
			oprintf("move");
			outtype(tp->t_type);
			oputchar(' ');
			outcreg(reg);
			oprintf(",-(sp)\n");
			stacksize++;
		}
		return reg;
	}
	return -1;
}


/*
 * sccrel - emit the Scc and the tst.b for one relational
 *
 * brtab already maps a relational and its signedness onto a branch mnemonic,
 * and every m68k branch name becomes its Scc by swapping the leading b, so the
 * two tables cannot drift apart.  The tst.b is what lets an enclosing && or ||
 * short-circuit off the byte Scc just set, since Scc itself sets no flags.
 */
static int sccrel(P(struct tnode *) tp, P(short) op, P(int) reg, P(int) inlog)
PP(struct tnode *tp;)
PP(short op;)
PP(int reg;)
PP(int inlog;)
{
	register short optype;

	optype = 0;
	/*
	 * -F: the newer cluster compares a pointer as a signed long.  After a
	 * cmp.l OMEGA.PRG branches signed 76 times against once below 0x2f3e0,
	 * and unsigned 6 against 3 above it.
	 */
	if (Fflag ? (UNSIGN(tp->t_left->t_type) || UNSIGN(tp->t_right->t_type))
		  : (UNORPTR(tp->t_left->t_type) || UNORPTR(tp->t_right->t_type)))
		optype++;
	optype = brtab[op - EQUALS][optype];
	oprintf("s%s R%d\n", mnemonics[optype] + 1, reg);
	/*
	 * Scc sets no flags, so a && or || that has to branch on this operand
	 * needs the tst.b.  A relational standing on its own does not: the
	 * and #1 that normalises it sets the flags itself.
	 */
	if (inlog)
		oprintf("tst.b R%d\n", reg);
	return TRUE;
}



/*
 * -@relkl: a relational written with the constant on the left, `0 == x'.
 * -C keeps commute from moving it, and no compare skeleton takes a constant
 * left operand -- they print `cmp R0,#0', which as68 refuses.  Origin's
 * revision turns such a compare round when it generates it, after -v has
 * looked for `x == 0' on the right, so the operand is loaded, widened and
 * compared with the immediate: move.b _edmode,d0 / ext.w d0 / cmp.w #0,d0 /
 * seq d0 at 0x1d14 is the image's only ext.w/cmp.w #0/seq, where the
 * `x == 0' form is move.b/seq at a dozen sites.
 */
static VOID relkswap(P(struct tnode *) tp)
PP(struct tnode *tp;)
{
	struct tnode *s;
	short lconst;

	if (relklflag && RELOP(tp->t_op)
		&& constant(tp->t_left, &lconst) != NULL
		&& constant(tp->t_right, &lconst) == NULL)
	{
		s = tp->t_left;
		tp->t_left = tp->t_right;
		tp->t_right = s;
		tp->t_op = swaprel[tp->t_op - EQUALS];
	}
}

/*
 * sccval - a relational used as a value, Origin's way
 *
 * The stock revision materialises a boolean by branching around a load of 0
 * and a load of 1.  Origin's sets the byte with Scc and normalises once with
 * and #1 at the end, and lets && and || short-circuit off the flags rather
 * than off a loaded constant.  Selected by -v.
 *
 * Returns TRUE when the value has been left in reg, FALSE when only the
 * condition codes are set -- which happens when the last operand evaluated was
 * not a relational, a call for instance, and the caller then needs an sne to
 * turn those flags into the value.
 */
static int sccval(P(struct tnode *) tp, P(int) reg, P(int) inlog)
PP(struct tnode *tp;)
PP(int reg;)
PP(int inlog;)
{
	register struct tnode *ltp, *p;
	register short op, lab1;
	register int v, lv;
	short islong;

	op = tp->t_op;
	switch (op)
	{
	case LAND:
	case LOR:
		lab1 = nextlabel++;
		lv = sccval(tp->t_left, reg, TRUE);
		oprintf("%s L%d\n", op == LAND ? "beq" : "bne", lab1);
		v = sccval(tp->t_right, reg, TRUE);
		OUTLAB(lab1);
		/*
		 * -H: the newer cluster re-establishes the flags where the two
		 * arms of a && or || join, so an enclosing one can branch on the
		 * byte the Scc left.  Only when there is an enclosing one: inlog
		 * is false for the outermost and the original emits nothing there.
		 * OMEGA.PRG has 33 of these paired tst.b's below 0x2f3e0, none above.
		 *
		 * The sne is only wanted when the register does not already hold a
		 * byte.  Either arm may reach the join, so both have to have left
		 * one; where they have, the tst.b alone is what the original emits.
		 */
		/*
		 * -@notcc: the promise the join makes to the caller is the same
		 * one the -H cluster above tests -- either arm may reach it, so
		 * the register holds a byte only when both arms left one.  The
		 * outermost join returns that, and hardrel's sne supplies the
		 * byte when it does not.
		 */
		if (notccflag)
			v = (lv && v);
		if (Hflag && inlog)
		{
			if (!(lv && v))
			{
				oprintf("sne R%d\n", reg);
				v = TRUE;
			}
			oprintf("tst.b R%d\n", reg);
		}
		return v;

	case NOT:
		ltp = tp->t_left;
		if (RELOP(ltp->t_op))
		{
			scodegen(ltp, FORCC, reg);
			return sccrel(ltp, invrel[ltp->t_op - EQUALS], reg, inlog);
		}
		/*
		 * -@notcc: -v's "a value just produced is its own condition"
		 * does not reach inside a !.  The operand is generated for its
		 * value and then tested, which is where the tst.w before the
		 * seq comes from at 0x20740 and 0x205bc -- the image's only two.
		 */
		if (notccflag)
		{
			outmovr(scodegen(ltp, FORREG, reg), reg, ltp);
			outcmp0(reg, ltp);
		} else
			sccval(ltp, reg, inlog);
		oprintf("seq R%d\n", reg);
		oprintf("tst.b R%d\n", reg);
		return TRUE;

	default:
		if (RELOP(op))
		{
			/*
			 * -v: x == 0 and x != 0 are the value's own flags.  The
			 * original loads the operand and sets on that, where a
			 * FORCC would test it in memory in place.
			 */
			/*
			 * -@vzchar: not for a char inside a && or ||.  The original
			 * widens it and compares with an immediate zero -- move.b
			 * 0(a0,d0.w),d0 / ext.w d0 / cmp.w #0,d0 / seq d0 / tst.b d0
			 * at 0xaa1e, `... && cybspcl[i] == 0'.
			 */
			if ((op == EQUALS || op == NEQUALS)
				&& (p = constant(tp->t_right, &islong)) != NULL
				&& !islong && p->t_value == 0
				&& !(vzcharflag && inlog && tp->t_left->t_type == CHAR))
			{
				ltp = tp->t_left;
				if (ltp->t_type == CHAR)
					vnoextw++;
				outmovr(scodegen(ltp, FORREG, reg), reg, ltp);
				vnoextw = 0;
				vextdrop();
				oprintf("s%s R%d\n", op == EQUALS ? "eq" : "ne", reg);
				if (inlog)
					oprintf("tst.b R%d\n", reg);
				return TRUE;
			}
			relkswap(tp);			/* -@relkl */
			op = tp->t_op;
			if (tp->t_left->t_type == CHAR && tp->t_right->t_type == CHAR)
				vnoextw++;
			scodegen(tp, FORCC, reg);
			vnoextw = 0;
			vextdrop();
			return sccrel(tp, op, reg, inlog);
		}
		/*
		 * Not a relational -- a call, most often.  Generate it for its
		 * value rather than FORCC: Origin's revision does not re-test
		 * the result, because the addq.l that cleans the arguments off
		 * the stack names an address register and so leaves the CCR
		 * alone.  A FORCC here would add the tst.w the original omits.
		 */
		/*
		 * -H: a char standing on its own inside a && or || is wanted for
		 * its flags, not its value, so the byte load's own flags serve and
		 * the widening goes -- the rule the relational arm above applies.
		 */
		if (Hflag && inlog && tp->t_type == CHAR)
			vnoextw++;
		outmovr(scodegen(tp, FORREG, reg), reg, tp);
		vnoextw = 0;
		vextdrop();
		return FALSE;
	}
}


/* hardrel - do relationals returning a value */
static int hardrel(P(struct tnode *) tp, P(int) cookie, P(int) reg)				/* returns reg or -1 */
PP(struct tnode *tp;)						/* pointer to tree */
PP(int cookie;)								/* cookie for code generation */
PP(int reg;)								/* low register */
{
	register struct tnode *p;
	register short op, lab1, lab2;
	short islong;

#ifdef DEBUG
	if (cflag)
		oprintf("hardrel: cookie=%d op=%d reg=%d\n", cookie, tp->t_op, reg);
#endif
	op = tp->t_op;
	if (RELOP(op) && tp->t_left->t_type == CHAR && (p = constant(tp->t_right, &islong)) != NULL)
	{
		if (islong)
			tp->t_left = tnalloc(LOAD, LONG, SU_EASY, 0, tp->t_left, &null);
		else if (p->t_value > 255 || p->t_value < -128)
			tp->t_left = tnalloc(LOAD, INT, SU_EASY, 0, tp->t_left, &null);
	}									/* if char compared to large constant.... */
	if (cookie != FORCC && (RELOP(op) || op == LOR || op == LAND || op == NOT))
	{
		if (vflag)
		{
			if (!sccval(tp, reg, FALSE))
				oprintf("sne R%d\n", reg);
			oprintf("and #1,R%d\n", reg);
			return cookie == FORREG ? reg : fixresult(tp, cookie, reg);
		}
		lab1 = nextlabel++;
		condbr(tp, TRUE, lab1, reg);
		p = canon(cnalloc(INT, 0));
		codegen(p, cookie, reg);
		lab2 = nextlabel++;
		OUTGOTO(lab2);
		OUTLAB(lab1);
		p = canon(cnalloc(INT, 1));
		codegen(p, cookie, reg);
		OUTLAB(lab2);
		return reg;
	}
	return -1;
}


/*
 * ucodegen - generate code for tree given cookie and starting register
 *		Handles the matching of the expression tree node with the
 *		corresponding code generation table.  When a match is found,
 *		expand is called to expand the code skeleton macro.
 */
static int ucodegen(P(struct tnode *) tp, P(int) cookie, P(int) reg)				/* returns reg result is in */
PP(struct tnode *tp;)						/* pointer to expression tree */
PP(int cookie;)								/* (FORCC,FOREFF,FORREG,FORSTACK) */
PP(int reg;)								/* first available register */
{
	register short r;
	register struct tnode *p;
	register struct tnode *ltp;
	register struct tnode *rtp;
	short lconst;
	register const struct skeleton *skp;

	PUTEXPR(cflag, "ucodegen", tp);
	/*
	 * -@memarr: p->member reaches an address register with a lea of its
	 * own, the same shape -@leaidx gives a constant subscript.
	 */
	if ((memarrflag || memarraflag) && cookie == FORREG
		&& (ISAREG(reg) || memarraflag)
		&& !(globptrflag && ISDREG(reg) && ISGLOBVAL(tp))
		&& (ISMEMARR(tp) || (memarraflag && ISMEMARRI(tp))))
	{
		/*
		 * -@memarra: the member offset is the lea's own displacement, and
		 * where the base is an indexed element the row index is the lea's
		 * index register -- `lea _a,a0 / lea k(a0,d1.w),a0', one
		 * instruction for both.  The address is wanted for a register, not
		 * necessarily an address one: the original still builds it with a
		 * lea and leaves it in an address register.
		 */
		ltp = tp->t_left;
		if (memarraflag && ltp->t_op == ADD && ISBASEADDR(ltp->t_left))
		{
			short xr, ar;
			struct tnode *xtp = ltp->t_right;

			if (xtp->t_op == INT2L)
				xtp = xtp->t_left;
			else if ((xtp->t_op == LSH || xtp->t_op == MULT)
					 && LONGORPTR(xtp->t_type)
					 && ISWORDIDX(xtp->t_left) && ISWORDIDX(xtp->t_right))
				xtp->t_type = INT;
			xr = codegen(xtp, FORREG, DREG(reg));
			ar = codegen(ltp->t_left, FORREG, AREG(0));
			if (ISDREG(ar))
			{
				outmovr(ar, AREG(ar), ltp->t_left);
				ar = AREG(ar);
			}
			p = xnalloc(tp->t_type, ar, (int32_t) tp->t_right->t_value, xr, INT);
			oprintf("lea ");
			outaexpr(p, A_NOIMMED);
			oprintf(",R%d\n", ar);
			return ar;
		}
		r = codegen(tp->t_left, FORREG, ISAREG(reg) ? reg : AREG(0));
		if (ISDREG(r))
		{
			outmovr(r, AREG(r), tp);
			r = AREG(r);
		}
		oprintf("lea %ld(R%d),R%d\n", (long) tp->t_right->t_value, r, r);
		return r;
	}
	/*
	 * -@memval: the same lea where the value is headed for a data register.
	 * The base goes into a0, the member offset is leaed onto it and the
	 * address is moved across -- movea.l 0(a0,d0.w),a0 / lea 168(a0),a0 /
	 * move.l a0,d0 at 0x1f142, where the plain add renders move.l into the
	 * data register and add.l #168 on top of it.
	 */
	/*
	 * -@submem: ct_submem's right operand.  The member address is built in
	 * a0 -- the base loaded through the index register smatch reserved,
	 * then the lea -- and stays there for the sub.l.
	 */
	if (submemflag && cookie == FORREG && ISAREG(reg) && ISMEMVAL(tp))
	{
		r = codegen(tp->t_left, FORREG, AREG(0));
		if (ISDREG(r))
		{
			outmovr(r, AREG(r), tp);
			r = AREG(r);
		}
		oprintf("lea %ld(R%d),R%d\n", (long) tp->t_right->t_value, r, r);
		return r;
	}
	if ((memvalflag || globptrflag) && cookie == FORREG && ISDREG(reg)
		&& (ISMEMVAL(tp) || (globptrflag && ISGLOBVAL(tp))))
	{
		short saveidx = idxfreereg;

		idxfreereg = idxfreeflag ? DREG(reg) : saveidx;
		r = codegen(tp->t_left, FORREG, AREG(0));
		idxfreereg = saveidx;
		if (ISDREG(r))
		{
			outmovr(r, AREG(r), tp);
			r = AREG(r);
		}
		oprintf("lea %ld(R%d),R%d\n", (long) tp->t_right->t_value, r, r);
		outmovr(r, reg, tp);
		return reg;
	}
	switch (tp->t_op)
	{
	case ADDR:
		ltp = tp->t_left;
		if (cookie == FORCC && ltp->t_op == SYMBOL && (ltp->t_sc == EXTERNAL || ltp->t_sc == STATIC))
		{
			warning(_("function existence test"));
			oprintf("move.l #");
			outaexpr(ltp, A_NOIMMED);
			oprintf(",-(sp)\ntst.l (sp)+\n");
			return reg;
		}
		if (pflag && ltp->t_op == SYMBOL
			&& (ltp->t_sc == REGOFF || ltp->t_sc == EXTERNAL || ltp->t_sc == STATIC))
		{
			if (cookie == FORREG)
			{
				/*
				 * -p: a static's address is a lea too, not a move.l of the
				 * immediate.  770 `lea _sym,An' in the game code against
				 * none in the library, whose one instance of taking a
				 * static's address, at 0x2f62e, is the move.l.
				 */
				/*
				 * -B again: the scratch address register is a0 whatever
				 * data register the value is headed for.  fs_name + 8 at
				 * 0x2e7ca leas into a0 with q already in d0.
				 *
				 * Only when the caller wanted a data register.  Asked for
				 * an address register, it has one because a0 is already
				 * carrying something -- an indexed load puts the scaled
				 * index there first -- and forcing a0 here overwrites it,
				 * which is wrong code rather than a longer instruction.
				 */
				r = (Bflag && !ISAREG(reg)) ? AREG(0) : AREG(reg);
				oprintf("lea ");
				outaexpr(ltp, A_NOIMMED);
				oprintf(",R%d\n", r);
				outmovr(r, reg, tp);	/* no-op when the caller wanted an areg */
				return fixresult(tp, cookie, reg);
			}
			if (ltp->t_sc != REGOFF)
				break;					/* only a frame address below */
			if (cookie == FORSTACK || cookie == FORSP)
			{
				/*
				 * Bound for the stack it is a pea.  OMEGA.PRG has 672 of
				 * them in the game code and not one anywhere else; the
				 * library's form is the stock one below -- push the frame
				 * register and add the displacement to it in place, which
				 * happens 16 times, all above 0x2f3e0.
				 */
				oprintf("pea ");
				outaexpr(ltp, A_NOIMMED);
				oputchar('\n');
				stacksize++;
				return reg;
			}
			/* Not bound for the stack: hand it to the ADD skeletons the way
			   canon.c would, then fall through to the match below. */
			tp->t_op = ADD;
			tp->t_right = (struct tnode *) cnalloc(INT, (short) ltp->t_offset);
			ltp->t_type = tp->t_type;
			ltp->t_sc = REGISTER;
			ltp->t_offset = 0;
		}
		break;

	case TOCHAR:
		ltp = tp->t_left;
		if (bflag && ltp->t_op == CINT)
		{
			/* Converting a constant needs no ext.w: the byte is known here.
			   The move sets the condition codes, so FORCC needs no tst. */
			oprintf("move.b #%d,R%d\n", ltp->t_value, reg);
			if (cookie == FORCC)
				return reg;
			/*
			 * -W: except that this revision promotes it anyway once it is
			 * in a register.  fs_match returns (BYTE) -1 four times and
			 * every one is a move.b and an ext.w.  -N is the same widening
			 * arrived at from the other side, for a module that does it
			 * only where a ?: forces the two arms to agree, so the two are
			 * not passed together.
			 *
			 * vnoextw still wins.  -1 sets it for a char return value, and
			 * a module can hold both: ldfont pushes (BYTE)-1 to addext and
			 * returns (BYTE)-1 from its own callback, and c068 emits the
			 * same icode for the two, so only the cookie separates them.
			 * The skeleton EXTW in smatch.c already honours the flag; this
			 * arm printed the widening directly and did not.
			 */
			if (Wflag && !vnoextw)
				oprintf("ext.w R%d\n", DREG(reg));
			return fixresult(tp, cookie, reg);
		}
		break;

	case ASSIGN:
		if ((BASETYPE(tp->t_left->t_type) == CHAR) && cookie == FORREG && ISAREG(reg))
			reg = DREG(reg);
		/*
		 * -8: evaluate the right side in the destination.  Where that is a
		 * data register variable the original builds the value there --
		 * move.w d6,d5 / ext.l d5 / asl.l #1,d5 -- rather than in d0 and
		 * copying across.  Only for a computed right side: a plain load is
		 * a move.b with no widening, and adopting it adds one.
		 */
		/*
		 * -@ptridx: an indexed load through a pointer is a computed right
		 * side too -- the subscript has to be widened and scaled before the
		 * element can be reached -- and the original builds it in the
		 * destination register exactly as -8's arithmetic does.
		 */
		/*
		 * -@adoptld widens -8's adopt to an indexed load, so
		 * lmask = lftmask[x1 & 15] builds its subscript in the
		 * destination register rather than d0.  The image has 53 indexed
		 * loads whose index register is the destination and is not d0,
		 * against 2 that index through d0 into another register.
		 */
		if (((eightflag && BINOP(tp->t_right->t_op))
			 || (adoptldflag && tp->t_right->t_op == INDR)
			 || (ptridxflag && idxptr(tp->t_right)))
			&& cookie == FOREFF
			&& tp->t_left->t_op == SYMBOL
			&& tp->t_left->t_sc == REGISTER
			&& ISDREG(tp->t_left->t_reg)
			&& noref(tp->t_right, tp->t_left->t_reg))
		{
			register short saveadopt;

			saveadopt = adoptreg;
			adoptreg = tp->t_left->t_reg;
			r = codegen(tp->t_right, FORREG, adoptreg);
			if (r != tp->t_left->t_reg)
				outmovr(r, tp->t_left->t_reg, tp->t_right);
			adoptreg = saveadopt;
			return reg;
		}
		/*
		 * -p: assigning a static's address goes through the lea as well.
		 * The assignment skeletons render an ADDR as their immediate source
		 * operand, so the ADDR arm above never sees it; this is the same
		 * rule, applied where it is reachable.  A push is untouched: the
		 * original's `pea _sym' is the immediate, and only the 770 leas are
		 * the register form.
		 */
		if (pflag && cookie == FOREFF
			&& (rtp = tp->t_right)->t_op == ADDR
			&& rtp->t_left->t_op == SYMBOL
			&& (rtp->t_left->t_sc == EXTERNAL || rtp->t_left->t_sc == STATIC)
			&& tp->t_left->t_op == SYMBOL
			&& (tp->t_left->t_sc == REGOFF || tp->t_left->t_sc == EXTERNAL
				|| tp->t_left->t_sc == STATIC))
		{
			r = AREG(reg);
			oprintf("lea ");
			outaexpr(rtp->t_left, A_NOIMMED);
			oprintf(",R%d\nmove.l R%d,", r, r);
			outaexpr(tp->t_left, A_NOIMMED);
			oputchar('\n');
			return reg;
		}
		/*
		 * -@leaareg: the same rule for an address register variable.
		 * save = gmimage at 0x2b1f8 is lea _gmimage,a0 / movea.l a0,a4;
		 * movea.l #sym,An stands in the image only in the switch
		 * dispatch, never for an assignment.
		 */
		if (leaaregflag && pflag && cookie == FOREFF
			&& (rtp = tp->t_right)->t_op == ADDR
			&& rtp->t_left->t_op == SYMBOL
			&& (rtp->t_left->t_sc == EXTERNAL || rtp->t_left->t_sc == STATIC)
			&& tp->t_left->t_op == SYMBOL
			&& tp->t_left->t_sc == REGISTER
			&& ISAREG(tp->t_left->t_reg))
		{
			r = AREG(reg);
			oprintf("lea ");
			outaexpr(rtp->t_left, A_NOIMMED);
			oprintf(",R%d\nmove.l R%d,R%d\n", r, r, tp->t_left->t_reg);
			return reg;
		}
		/*
		 * -@leaind: and for a destination reached through a pointer.  The
		 * address is formed first and parked in the data register while
		 * the destination's own address takes a0 -- kbdvbas[4] = mousvec
		 * at 0x2b760 is lea _mousvec,a0 / move.l a0,d0 / movea.l
		 * _kbdvbas,a0 / move.l d0,16(a0).  Only for a destination whose
		 * address is a plain pointer load, so nothing else wants d0.
		 */
		if ((leaindflag || leapincflag) && pflag && cookie == FOREFF && ISDREG(reg)
			&& (rtp = tp->t_right)->t_op == ADDR
			&& rtp->t_left->t_op == SYMBOL
			&& (rtp->t_left->t_sc == EXTERNAL || rtp->t_left->t_sc == STATIC)
			&& tp->t_left->t_op == INDR
			&& LONGORPTR(tp->t_left->t_type)
			&& (ltp = tp->t_left->t_left) != NULL
			&& ((leaindflag
				 && (ltp->t_op == SYMBOL
					 || (ltp->t_op == ADD && ltp->t_left->t_op == SYMBOL
						 && (ltp->t_right->t_op == CINT || ltp->t_right->t_op == CLONG))))
				/*
				 * -@leapinc: *p++ = &static.  The pointer's load and its
				 * addq on memory want no data register either, and
				 * LOADAGO.PRG builds the address in d0 the same way --
				 * *p++ = ovltab at text 0x424 is lea _ovltab,a0 /
				 * move.l a0,d0 / movea.l -8(a6),a0 / addq.l #4,-8(a6) /
				 * move.l d0,(a0), and *p++ = hunktab at 0x436.
				 */
				|| (leapincflag && ltp->t_op == POSTINC
					&& (ltp = ltp->t_left)->t_op == SYMBOL))
			&& (ltp->t_op == SYMBOL ? ltp : ltp->t_left)->t_sc != REGISTER)
		{
			r = AREG(reg);
			oprintf("lea ");
			outaexpr(rtp->t_left, A_NOIMMED);
			oprintf(",R%d\nmove.l R%d,R%d\n", r, r, reg);
			tp->t_right = snalloc(tp->t_left->t_type, REGISTER, (int32_t) reg, 0, 0);
			codegen(tp, FOREFF, reg + 1);
			return reg;
		}
		/*
		 * -b: storing a (BYTE) cast of a constant is a byte immediate
		 * straight to the destination.  The TOCHAR arm above cannot see
		 * that, since it is handed the same FORREG the loads get; folding
		 * the cast here lets the ordinary assignment skeletons take the
		 * constant as their source operand.  fs_has_ext = TRUE at 0x2e78a
		 * is one move.b #-1 to memory, with no register in between.
		 */
		if (bflag && (ltp = tp->t_right)->t_op == TOCHAR
			&& ltp->t_left->t_op == CINT)
			tp->t_right = (struct tnode *) cnalloc(CHAR, ltp->t_left->t_value);
		/*
		 * -@bconst: a constant assigned to a char that has to stay in a
		 * register takes the destination's width, and is not widened after
		 * the load.  The kit's revision loads the int constant -- move.w
		 * #0,d0 -- and stores the low byte; Origin's types the constant
		 * from the char it is going into, so `lpart = rpart = 0' is
		 * move.b #0,d0 and two byte stores.  Only a chained assignment
		 * reaches here: a plain `c = 0' is FOREFF and goes straight to
		 * memory.  19 sites in the image load a byte constant and store it
		 * twice; not one loads a word constant and does.
		 */
		/*
		 * -@asgext: a char assignment whose value is wanted at int width
		 * widens after the store -- the way a char load's own skeleton
		 * widens whatever it leaves in a register.  The ASSIGN node is
		 * typed INT while its destination is CHAR, which is what tells
		 * `i = c = 0' apart from `c1 = c2 = 0': the latter stays all byte
		 * and is what -@bconst alone already renders.
		 */
		if (cookie == FORREG
			&& BASETYPE(tp->t_left->t_type) == CHAR
			&& ((bconstflag && tp->t_right->t_op == CINT)
				|| (asgextflag && BASETYPE(tp->t_type) != CHAR)))
		{
			short savext;
			short wantext;

			wantext = asgextflag && BASETYPE(tp->t_type) != CHAR;
			if (bconstflag && (ltp = tp->t_right)->t_op == CINT)
			{
				tp->t_right = (struct tnode *) cnalloc(CHAR, ltp->t_value);
				sucomp(tp, reg, 1);
			}
			savext = vnoextw;
			/*
			 * -@asgext keeps the operands' widening where the value
			 * stored is a relational's truth value, not a byte: `nl =
			 * *edcur == '\n'' as an argument is move.b / ext.w / cmp.w /
			 * seq / and.w / move.b / ext.w at 0x103c0 -- only the final
			 * ext.w is the assignment's own.
			 */
			ltp = tp->t_right;
			if (ltp->t_op == TOCHAR)
				ltp = ltp->t_left;
			/*
			 * -@asgxadr: the byte comes through a computed address.
			 * vnoextw would reach every char load inside the address as
			 * well and drop their widenings; build the address first, as
			 * the image does anyway -- `(c = BLKCELL(...)) >= 0' at 0x2520
			 * widens row, block and column on the way, then move.b (a0),d0
			 * / move.b d0,-3(a6) / ext.w d0.
			 */
			if (wantext && asgxadrflag && ltp->t_op == INDR
				&& !ADDRESSABLE(ltp->t_left) && ltp->t_left->t_op == ADD)
			{
				short ar;

				ar = codegen(ltp->t_left, FORREG, DREG(reg));
				ltp->t_left = snalloc(ltp->t_left->t_type, REGISTER, (int32_t) ar, 0, 0);
				sucomp(tp, reg, 1);
			}
			if (!(wantext && RELOP(ltp->t_op)))
				vnoextw++;					/* the byte is the value, not an int */
			skp = match(tp, cookie, reg);
			r = skp ? expand(tp, cookie, reg, skp) : reg;
			vnoextw = savext;
			if (!vnoextw)
			vextdrop();
			if (wantext)
				oprintf("ext.w R%d\n", r);
			return r;
		}
		break;

	case STASSIGN:
		outstrcpy(codegen(tp->t_left, FORREG, AREG(reg)), codegen(tp->t_right, FORREG, AREG(reg + 1)), tp->t_type);
		return reg;

	case SYMBOL:
		if (cookie == FOREFF)
			return reg;
		break;

	case LSH:
		if ((ISAREG(reg)) && (p = constant(tp->t_right, &lconst)) != NULL &&
			!(UNSIGN(tp->t_left->t_type)) &&
			((!lconst && (p->t_value == 1 || p->t_value == 2)) || (lconst && (p->t_lvalue == 1 || p->t_lvalue == 2))))
		{
			r = codegen(tp->t_left, FORREG, reg);
			outmovr(r, reg, tp->t_left);
			if (p->t_value == 2)
				OUTADDR(reg, reg, tp);
			OUTADDR(reg, reg, tp);
			fixresult(tp, cookie, reg);
			return reg;
		}
		break;

	case EQMULT:
	case EQDIV:
	case LEQMULT:
	case LEQDIV:
	case EQMOD:
	case LEQMOD:
	case EQRSH:
	case EQLSH:
	case EQAND:
	case EQOR:
	case EQXOR:
		if (indexreg(tp->t_left))
		{
			reg = DREG(reg);
			outmovr(r = tp->t_left->t_reg, reg, tp);
			tp->t_left->t_reg = reg;
			codegen(tp, cookie, reg + 1);
			outmovr(reg, r, tp);
			return reg;
		}
		if (cookie == FORREG && ISAREG(reg))
		{
			reg = DREG(reg);
			codegen(tp, cookie, reg);
			return reg;
		}
		break;

	case ADD:
	case EQADD:
		/*
		 * -@addk: nor does it turn an add of a small negative constant into
		 * a subtraction of its negation.  The one add.w #-6,d0 in the image
		 * -- 0x2182e, beside the add.w #0 above it -- is the whole of the
		 * evidence, and -i already says the mirror of this for a source
		 * subtraction, which keeps `x - 1' a subq in the same function.
		 */
		if (addkflag)
			break;
		if ((p = constant(tp->t_right, &lconst)))
		{
			if (!lconst && (p->t_value < 0 && p->t_value >= -QUICKVAL))
			{
				p->t_value = -p->t_value;
				tp->t_op += (SUB - ADD);
			} else if (lconst && p->t_lvalue < 0 && p->t_lvalue >= -QUICKVAL)
			{
				p->t_lvalue = -p->t_lvalue;
				tp->t_op += (SUB - ADD);
			}
		}
		break;
	}									/* end of case statement..... */

	sucomp(tp, reg, 1);
	if ((r = loadexpr(tp, cookie, reg)) >= 0)
		return r;
	if ((r = cqmark(tp, cookie, reg)) >= 0)
		return r;
	if ((r = hardrel(tp, cookie, reg)) >= 0)
		return r;
	if (cookie == FORCC && (skp = match(tp, FOREFF, reg)) != 0)
	{
		r = expand(tp, FOREFF, reg, skp);
		if (ISASGOP(tp->t_op) && indexreg(tp->t_left))
			outcmp0(tp->t_left->t_reg, tp->t_left);
	} else if ((skp = match(tp, cookie, reg)) != NULL)
	{
		r = expand(tp, cookie, reg, skp);
	} else if (cookie != FORREG)
	{
		r = fixresult(tp, cookie, ucodegen(tp, FORREG, reg));
	} else
	{
		if (tp->t_type != STRUCT)
			error(_("no code table for %s"), opname[tp->t_op]);
		else
			error(_("illegal structure operation"));
	}
	return r;
}


static int noref(P(struct tnode *) tp, P(int) reg)							/* 4.0 change */
PP(struct tnode *tp;)						/* returns 1 if no reference in tree to reg */
PP(int reg;)
{
	if (LEAFOP(tp->t_op))
	{
		if (tp->t_op == SYMBOL && tp->t_sc == REGISTER && tp->t_reg == reg)
			return 0;
		return 1;
	}
	if (!noref(tp->t_left, reg))
		return 0;
	if (BINOP(tp->t_op))
		return noref(tp->t_right, reg);
	return 1;
}


static short rcgdepth;			/* rcodegen nesting: above 1 the value is used */

static int rcgen(P(struct tnode **) tpp, P(int) cookie, P(int) reg)					/* returns changed flag */
PP(struct tnode **tpp;)						/* pointer to tree */
PP(int cookie;)								/* code generation goals */
PP(int reg;)								/* register to use */
{
	register struct tnode *tp, *p, *ltp, *rtp;
	register short op, change;

	change = 0;
	for (tp = *tpp; BINOP(op = tp->t_op); *tpp = tp = canon(tp), change++)
	{
		ltp = tp->t_left;
		if (ltp->t_op != SYMBOL)
			break;
		rtp = tp->t_right;
		switch (op)
		{
		case ASSIGN:
			if (ltp->t_sc != REGISTER)
				return change;
			/*
			 * -@asgvind: a load through a pointer stored into a data
			 * register whose value is wanted stays whole.  mouplot's
			 * *save++ = w = *sv at 0x2b368 is move.w (a5),d0 / move.w
			 * d0,d7 / move.w d0,(a4)+ -- the value built in d0 and copied
			 * across -- not the split's move.w (a5),d7 / move.w d7,(a4)+.
			 */
			if (asgvindflag && (rcgdepth > 1 || cookie != FOREFF) && ISDREG(ltp->t_reg)
				&& (rtp->t_op == INDR
					|| (rtp->t_op == SYMBOL && rtp->t_sc == REGOFF)))
				return change;
			switch (rtp->t_op)
			{
			case DIV:
			case MOD:
				if (rtp->t_left->t_type == LONG && ltp->t_type == INT)
					return change;
				/* fall through */
			case MULT:
				if ((rtp->t_left->t_type == INT || rtp->t_left->t_op == INT2L)
					&& (rtp->t_right->t_type == INT || rtp->t_right->t_op == INT2L) && ltp->t_type == LONG)
					return change;
				/* fall through */
			case AND:
			case OR:
			case XOR:
			case LSH:
			case RSH:
				if (ISAREG(ltp->t_reg))
					return change;
				/* fall through */
			case ADD:
			case SUB:
				p = rtp->t_right;
				if (!ADDRESSABLE(ltp) || !noref(rtp->t_right, ltp->t_reg))
					return change;
				p = rtp->t_left;
				/*
				 * -@callspl: leave the assignment whole where the value the
				 * split would load into the destination first is a call's.
				 * A call leaves its result in d0 whatever the destination,
				 * so `reg = A' is a move across and the op= that follows
				 * then works in reg; the original builds the whole right
				 * side in d0 and stores once at the end.  The image has 3
				 * sites of that shape -- 0x29266, 0x294d6, 0x2954a -- and
				 * none at all of the split's.
				 */
				if (callsplflag)
				{
					register struct tnode *q;

					for (q = rtp; q->t_op != CALL && q->t_op != NACALL
						 && BINOP(q->t_op) && q->t_left; q = q->t_left)
						;
					if (q->t_op == CALL || q->t_op == NACALL)
						return change;
				}
				/*
				 * -8: leave the assignment whole.  The split is what stops
				 * the destination being usable as the evaluation register:
				 * once the tree is an EQOP there is no assignment left for
				 * the ASSIGN arm below to adopt, which is why suppressing
				 * the split and adopting have to be the same flag.
				 */
				if (eightflag && ISDREG(ltp->t_reg))
					return change;
				/*
				 * -Z: rcgen turns `reg = A op B' into `reg = A; reg op= B'.
				 * Origin's revision keeps that only where the whole right
				 * side can be built in the destination: a data register
				 * whose left operand is something else, as in
				 * `skip = linewds - wide' -> move.w _linewds,d4 / sub.w d6,d4.
				 *
				 * It does not do it into an address register -- there is no
				 * compiler-generated `movea.l a3,a4 / adda.l d0,a4' anywhere
				 * in the image, only hand-written ones -- and it does not do
				 * it for a shift of a register by itself, where `w = w >> 1'
				 * loads, shifts and stores back rather than shifting in
				 * place.  LSH and RSH reach here by falling through.
				 */
				if (Zflag)
				{
					register short same;

					same = (p->t_op == SYMBOL && p->t_sc == REGISTER
						&& p->t_reg == ltp->t_reg);
					if (ISAREG(ltp->t_reg)
					    ? !same
					    : (same && (rtp->t_op == LSH || rtp->t_op == RSH)))
						break;
				}
				if (p->t_op != SYMBOL || p->t_sc != REGISTER || p->t_reg != ltp->t_reg)
				{
					tp->t_right = p;
					PUTEXPR((cflag > 1), "rcgen", tp);
					codegen(tp, FOREFF, reg);
				}
				tp->t_right = rtp->t_right;
				tp->t_op = rtp->t_op + (EQADD - ADD);
				continue;
			}
		case EQLSH:
		case EQRSH:
			if (ltp->t_sc != REGISTER)
				return change;
			/* fall through */
		case EQADD:
		case EQSUB:
		case EQAND:
		case EQOR:
		case EQXOR:
			PUTEXPR((cflag > 1), "rcgen EQOP", tp);
			/*
			 * -@ldzmov: a zero stored into a data register variable whose
			 * value is wanted -- `n = i = 0' -- is loaded with move #0.
			 * The same zero stored for effect alone stays a clr.
			 */
			if (ldzmovflag && op == ASSIGN && rcgdepth > 1
				&& ISDREG(ltp->t_reg) && rtp->t_op == CINT
				&& rtp->t_value == 0 && ltp->t_type == INT)
			{
				oprintf("move #0,R%d\n", ltp->t_reg);
				tp = ltp;
				continue;
			}
			if (ltp->t_type == CHAR)
			{
#ifdef DEBUG
				if (cflag > 1)
					oprintf("exiting rcgen with ltp type CHAR change %d\n", change);
#endif
				return change;
			}
			ucodegen(tp, FOREFF, reg);
			tp = ltp;
			continue;

		case PREDEC:
		case PREINC:
			if (cookie == FORCC || ltp->t_type == CHAR)
				return change;
			ucodegen(tp, FOREFF, reg);
			tp = ltp;
			continue;
		}
		break;
	}
	return change;
}


static int rcodegen(P(struct tnode **) tpp, P(int) cookie, P(int) reg)				/* returns changed flag */
PP(struct tnode **tpp;)						/* pointer to tree */
PP(int cookie;)								/* code generation cookie */
PP(int reg;)								/* register to use for code */
{
	register short change, op;
	register struct tnode *tp;

	tp = *tpp;
	op = tp->t_op;
	change = 0;
	rcgdepth++;
	if (!LEAFOP(op) && op != COMMA && op != QMARK && op != LAND && op != LOR &&
		op != LESS && op != LESSEQ && op != GREAT && op != GREATEQ)
	{
		change += rcodegen(&tp->t_left, cookie, reg);
		if (BINOP(op))
			change += rcodegen(&tp->t_right, cookie, reg);
		change += rcgen(tpp, cookie, reg);
	}									/* stop getting to this code on <, >, <=, >= */
	rcgdepth--;
	if (change)
		*tpp = canon(*tpp);
	return change;
}


/* cdsize - compute size of data item */
static int cdsize(P(struct tnode *) tp)								/* returns data size in bytes */
PP(struct tnode *tp;)
{
	register short type;

	type = tp->t_type;
	if (SUPTYPE(type))
		return PTRSIZE;
	switch (type)
	{
	case INT:
	case CHAR:
	case UCHAR:
	case UNSIGNED:
		return INTSIZE;

	case LONG:
	case ULONG:
	case FLOAT:
		return LONGSIZE;
	}
	error(_("cdsize: invalid type %d"), type);
	return 0;
}


static short dofarg(P(struct tnode *) tp)								/* returns number of bytes pushed */
PP(struct tnode *tp;)						/* pointer to expression tree */
{
	register short nb;

	nb = 0;
	if (tp->t_op == SYMBOL && tp->t_sc == STRUCT)
	{
		error(_("structure operation not implemented"));
	} else if (stacksize || !hasslot)
	{
		/* The last argument goes in the (sp) slot when the frame has one --
		   any size, since OMEGA.PRG puts a long in it as often as a word.
		   A module compiled with -s has no slot, so everything is pushed. */
		codegen(tp, FORSTACK, 0);
		nb = cdsize(tp);
	} else
	{
		codegen(tp, FORSP, 0);
	}
	return nb;
}


/* dobitadd - do bit operation address checking and fixup */
static int dobitadd(P(struct tnode *) tp, P(int) bitno)						/* returns -1 if can't or bitno */
PP(struct tnode *tp;)
PP(int bitno;)
{
	register short offset;

	if (tp->t_type == CHAR)
		offset = 0;
	else
		offset = cdsize(tp) - (bitno / BITSPBYTE) - 1;
	if (tp->t_op == SYMBOL)
	{
		switch (tp->t_sc)
		{
		case REGISTER:
			if (ISDREG(tp->t_reg))
				return bitno;
			/* fall through */
		default:
			return -1;

		case EXTERNAL:
		case STATIC:
		case REGOFF:
		case STATOFF:
		case EXTOFF:
			tp->t_offset += offset;
			return (bitno % BITSPBYTE);
		}
	} else if (tp->t_op == INDR)
	{
		tp->t_left = tnalloc(ADD, tp->t_left->t_type, 0, 0, tp->t_left, cnalloc(INT, offset));
		return (bitno % BITSPBYTE);
	}
	return -1;
}


static int isonebit(P(struct tnode *) tp)							/* returns -1 if not 1 bit, else bitno */
PP(struct tnode *tp;)						/* pointer to tree */
{
	short lconst;
	int32_t bvalue;

	if (!(tp = constant(tp, &lconst)))
		return -1;
	bvalue = lconst ? tp->t_lvalue : (int32_t) tp->t_value;
	return onebit(bvalue);
}


/*
 * codegen - generate code for expression
 * This calls up rcodegen, which prunes off any special register
 * optimization code, then calls ucodegen (unrecursive) code
 * generation.
 * returns reg result is in
 */
short codegen(P(struct tnode *) tp, P(int) cookie, P(int) reg)
PP(struct tnode *tp;)						/* tree pointer */
PP(int cookie;)								/* code generation goals */
PP(register int reg;)						/* first available register */
{
	register short savestk, ssize, i;
	register short callcr;
	register struct tnode *rtp;

#ifdef DEBUG
	if (cflag)
		oprintf("codegen op=%d cookie=%d reg=%d\n", tp->t_op, cookie, reg);
#endif
	/*
	 * -@bopvh / -@mulvh: the RREST directive hands a sub-tree whose operand is
	 * already the register it is to be computed in.  Without this the load
	 * skeleton prints move Rn,Rn, which no pass removes.
	 */
	if ((bopvhflag || mulvhflag) && tp->t_op == SYMBOL && tp->t_sc == REGISTER
		&& cookie == FORREG && tp->t_reg == reg)
		return reg;
	/*
	 * -@prevh: the value of a pre-increment or pre-decrement handed to a call is worked
	 * out in a data register and pushed from there, where the kit does the
	 * operation for effect and then pushes the destination itself.
	 */
	if (prevhflag && cookie == FORSTACK
		&& (tp->t_op == PREINC || tp->t_op == PREDEC)
		&& tp->t_left->t_type != CHAR)
	{
		reg = codegen(tp, FORREG, reg);
		return fixresult(tp, FORSTACK, reg);
	}
	switch (tp->t_op)
	{
	case CALL:
	case NACALL:
		ssize = 0;
		savestk = stacksize;
		if (tp->t_left->t_op != SYMBOL)
			stacksize++;
		if (tp->t_op == CALL)
		{
			rtp = tp->t_right;
			while (rtp->t_op == COMMA)
			{
				ssize += dofarg(rtp->t_right);
				rtp = rtp->t_left;
			}
			ssize += dofarg(rtp);
		}
		tp->t_op = FJSR;				/* generate JSR (unary op) */
		codegen(tp, FORREG, reg);
		popstack(ssize);
		stacksize = savestk;
		reg = 0;						/* result in R0 */
		fixresult(tp, cookie, reg);
		return reg;

	case COMMA:
		codegen(tp->t_left, FOREFF, reg);
		return codegen(tp->t_right, cookie, reg);

	case AND:
		if (cookie == FORCC && (i = isonebit(tp->t_right)) >= 0 && (i = dobitadd(tp->t_left, i)) >= 0)
		{
			if (CONVOP(tp->t_right->t_op))
				tp->t_right = tp->t_right->t_left;
			tp->t_right->t_value = i;
			tp->t_right->t_op = CINT;
			tp->t_right->t_type = INT;
			tp->t_op = BTST;
			tp = canon(tp);
			sucomp(tp, reg, 1);
		}
		break;
	}
	if (rcodegen(&tp, cookie, reg))
	{
		if (cookie == FORCC && tp->t_op == SYMBOL && tp->t_sc == REGISTER && ISDREG(tp->t_reg))
			return reg;
	}
	return ucodegen(tp, cookie, reg);
}


/* idxframe - is this t[i].m, a frame array plus a scaled index? */
/*
 * idxptr - p[i] where p is a computed pointer rather than an array's address.
 *
 * idxframe below wants one side of the ADD to be an object's address, which a
 * pointer worked out at run time never is.  The addressing mode is the same
 * either way: the base in an address register and the subscript in a data one.
 * The subscript may still be wearing canon's widening to the pointer type.
 */
int idxptr(P(struct tnode *) tp)
PP(struct tnode *tp;)
{
	register struct tnode *p;

	if (tp->t_op != INDR)
		return 0;
	p = tp->t_left;
	if (p->t_op == ADD && p->t_right->t_op == CINT)
		p = p->t_left;
	if (p->t_op != ADD)
		return 0;
	/*
	 * -@ptridx: the subscript may also be the scaled product itself.  For a
	 * frame array canon's widening still shows as an INT2L, but for a
	 * pointer it retypes the whole MULT -- which power2 then turns into an
	 * LSH -- so neither half of ISINTIDX can see a word index any more.
	 */
#define ISSCALEIDX(q)	(ISINTIDX(q) \
						 || (ptridxflag && (ISWORDSHFT(q) || ISWORDMULT(q))))
	/*
	 * -@leaidx, on the store side.  A constant subscript on a member array is
	 * not an index register: the member offset reaches an address register
	 * with a lea of its own -- which is what -@memarr does, and ISARRBASE is
	 * false without it -- and the subscript is the displacement on top of
	 * that.  This is the rule the load path already carries; declining the
	 * index here sends the destination through the plain S_INDR path, where
	 * that lea builds the base.  `clr.b 40(a0)' behind `lea 70(a0),a0' at
	 * 0x1e3c6 is the shape; the kit loads the member offset into a data
	 * register and writes clr.b 40(a0,d0.w) instead.
	 */
	if (leaidxflag && ISARRBASE(p))
		return 0;
	/*
	 * -@lmulidx: symtab[(LONG) (v + numlbl) * 14 + 10] = 0 is lmul, then
	 * movea.l _symtab,a0 / clr.b 10(a0,d0.l) at 0xb7a8 -- the long product
	 * indexes with the long and the constant term is the displacement.
	 */
	if (ISLMULIDX(p->t_right) && LONGORPTR(p->t_left->t_type)
		&& p->t_left->t_op == SYMBOL)
		return 1;
	return (LONGORPTR(p->t_left->t_type) && ISSCALEIDX(p->t_right))
		|| (LONGORPTR(p->t_right->t_type) && ISSCALEIDX(p->t_left));
}


/*
 * idxsimple - t[i] whose subscript, scale and widening aside, is a plain
 * operand.  -@idxsimp: the original folds such a subscript into d(An,Dn.w)
 * for an in-place store or test, but a subscript that is an expression of
 * its own -- tmlive[tkteams[simcur] & 15]-- at 0x1869a -- is added up.
 */
/*
 * memcol - -@idx2dm: a column subscript that is a plain operand, scale and
 * widening aside.
 */
int memcol(P(struct tnode *) tp)
PP(struct tnode *tp;)
{
	register struct tnode *x = tp;

	if (x->t_op == INT2L)
		x = x->t_left;
	if ((x->t_op == LSH || x->t_op == MULT)
		&& (x->t_right->t_op == CINT || x->t_right->t_op == CLONG))
		x = x->t_left;
	if (x->t_op == INT2L)
		x = x->t_left;
	return x->t_op != CINT && x->t_op != CLONG && ADDRESSABLE(x);
}


int idxsimple(P(struct tnode *) tp)
PP(struct tnode *tp;)
{
	register struct tnode *p, *x;

	if (tp->t_op != INDR)
		return 0;
	p = tp->t_left;
	if (p->t_op == ADD && p->t_right->t_op == CINT)
		p = p->t_left;
	if (p->t_op != ADD)
		return 0;
	x = ISARRBASE(p->t_left) ? p->t_right : p->t_left;
	if (x->t_op == INT2L)
		x = x->t_left;
	if ((x->t_op == LSH || x->t_op == MULT)
		&& (x->t_right->t_op == CINT || x->t_right->t_op == CLONG))
		x = x->t_left;
	if (x->t_op == INT2L)
		x = x->t_left;
	return ADDRESSABLE(x);
}


int idxframe(P(struct tnode *) tp)
PP(struct tnode *tp;)
{
	register struct tnode *p;

	if (tp->t_op != INDR)
		return 0;
	p = tp->t_left;
	if (p->t_op == ADD && p->t_right->t_op == CINT)
		p = p->t_left;
	if (p->t_op != ADD)
		return 0;
	/*
	 * A static array is as good a base as a frame one; it reaches the
	 * address register with the same lea, from a symbol rather than a
	 * frame offset.  loadexpr's own arm was widened this way already.
	 */
	return ISARRBASE(p->t_left) || ISARRBASE(p->t_right);
}


/* hascall - does the tree make a call? */
int hascall(P(struct tnode *) tp)
PP(register struct tnode *tp;)
{
	if (tp == 0)
		return 0;
	if (tp->t_op == CALL || tp->t_op == NACALL || tp->t_op == FJSR)
		return 1;
	if (LEAFOP(tp->t_op))
		return 0;
	return hascall(tp->t_left) || (BINOP(tp->t_op) && hascall(tp->t_right));
}


/*
 * idxcall - is this an indexed element whose subscript makes a call?
 * (-@idxcall)  lftmask[pixfrac(cliplft - x)] at 0x173e2 and 0x1746a is
 * asl #1 / lea / ext.l d0 / add.l a0,d0 / movea.l d0,a0 / move.w (a0),d(a6):
 * the address added up, where ct_asgsrc folds it into 0(a0,d0.w).  Forced
 * onto every module, 0 of 307 objects change.
 */
int idxcall(P(struct tnode *) tp)
PP(struct tnode *tp;)
{
	register struct tnode *p;

	if (!idxframe(tp))
		return 0;
	p = tp->t_left;
	if (p->t_op == ADD && p->t_right->t_op == CINT)
		p = p->t_left;
	return hascall(ISARRBASE(p->t_left) ? p->t_right : p->t_left);
}


/* idxeasy - can an indexed destination's subscript be computed in one register? (-@asgadd) */
int idxeasy(P(struct tnode *) tp)
PP(register struct tnode *tp;)
{
	register struct tnode *p, *x;

	p = tp->t_left;
	if (p->t_op == ADD && p->t_right->t_op == CINT)
		p = p->t_left;
	x = ISARRBASE(p->t_left) ? p->t_right : p->t_left;
	if (x->t_op == INT2L)
		x = x->t_left;
	if (x->t_op == CINT || ADDRESSABLE(x) || LEAFOP(x->t_op) || !BINOP(x->t_op))
		return 1;
	/* hard only when the subscript's own right operand needs a register */
	return x->t_right->t_op == CINT || ADDRESSABLE(x->t_right);
}


/* coffset - check offset for addressable node */
struct tnode *coffset(P(struct tnode *)tp)						/* returns ptr to const off node */
PP(struct tnode *tp;)						/* pointer to node */
{
	register struct tnode *rtp;

	if (tp->t_op == ADD)
	{
		rtp = tp->t_right;
		if (rtp->t_op == CINT)
			return rtp;
		if (!lflag)
		{
			if (rtp->t_op == ADDR)
				return rtp->t_left;
			rtp = tp->t_left;
			if (rtp->t_op == ADDR)
			{
				tp->t_left = tp->t_right;
				tp->t_right = rtp;
				return rtp->t_left;
			}
		}
	}
	return NULL;
}


/*
 * condbr - handle conditional branch code generation
 *		This handles the conditional branch code generation, handling
 *		the special cases for constants, ||, &&, ! and generating the
 *		correct conditional branch instruction.
 */
VOID condbr(P(struct tnode *) tp, P(int) dir, P(int) lab, P(int) reg)
PP(struct tnode *tp;)
PP(int dir;)
PP(int lab;)
PP(int reg;)
{
	register struct tnode *ltp, *rtp;
	register short lab1, optype, op, subdir;
	short r;

	ltp = tp->t_left;
	rtp = NULL;
	op = tp->t_op;
	if (BINOP(op))
		rtp = tp->t_right;
	subdir = dir;						/* set up for LOR */
#ifdef DEBUG
	if (cflag)
		oprintf("condbr: dir = %d, lab = %d, reg = %d\n", dir, lab, reg);
#endif
	switch (op)
	{
	case CINT:
		/*
		 * -O: the newer revision does not fold a constant condition.  It
		 * loads the constant and branches on it, so `while (TRUE)' keeps
		 * its test where the kit's revision turns it into a plain bra.
		 * OMEGA.PRG has 24 such sites -- 23 of them `move.b #-1,Dn', which
		 * is Origin's own TRUE, and the `move.w #1,d0' at 0x2e7ec -- and
		 * every one is in the game code below 0x2f3e0.  `for (;;)' is not
		 * affected: c068 emits a bare bra for an empty condition, so it
		 * never reaches here.
		 */
		if (Oflag)
			goto notconst;
		if (!tp->t_value)
		{
			if (dir == FALSE)
				OUTGOTO(lab);
		} else if (dir != FALSE)
		{
			OUTGOTO(lab);
		}
		break;

	case NOT:
		condbr(ltp, !dir, lab, reg);
		break;

	case LAND:
		dir = !dir;
		/* fall through */
	case LOR:
		if (dir == FALSE)
		{
			lab1 = nextlabel++;
			condbr(ltp, !subdir, lab1, reg);
			condbr(rtp, subdir, lab, reg);
			OUTLAB(lab1);
		} else
		{
			condbr(ltp, subdir, lab, reg);
			condbr(rtp, subdir, lab, reg);
		}
		break;

	case COMMA:
		scodegen(tp->t_left, FOREFF, reg);
		condbr(tp->t_right, dir, lab, reg);
		break;

	default:
		if (relklflag && RELOP(op))
		{
			relkswap(tp);		/* -@relkl */
			op = tp->t_op;
			ltp = tp->t_left;
			rtp = tp->t_right;
		}
		if (outdbra(dir, op, ltp, rtp, lab))
			break;
	  notconst:
		if (RELOP(op) && ltp->t_op == AUTOINC && rtp->t_op == AUTOINC && ltp->t_type == rtp->t_type)
		{
			outcmpm(tp);
		/*
		 * -@asgcc: -v's "do not re-test a value just produced" also
		 * swallowed an assignment used as a condition, giving
		 * load/ext.w/store/branch.  Excluding ASSIGN restores the FORCC
		 * route -- move.b _scrshow,d(fp) branching on the store's own
		 * flags.  22 sites in the image do that; none shows -v's shape.
		 */
		} else if (vflag && !RELOP(op) && !(asgccflag && op == ASSIGN))
		{
			/*
			 * -v: Origin's revision does not re-test a value it has
			 * just produced.  A call's result is left as the callee
			 * set it -- the addq.l that cleans the arguments off the
			 * stack names an address register, so the flags survive --
			 * and a byte or word load sets them itself, where FORCC
			 * would test the memory in place instead.  An address
			 * register sets no flags, so that one still needs the
			 * compare.
			 */
			ltp = tp;
			if (ltp->t_type == CHAR && (ltp->t_op == INDR || LEAFOP(ltp->t_op)))
				vnoextw++;			/* the byte load sets the flags, so the
									   promotion to int is not wanted here */
			/*
			 * -@ccbconst: the same for a (BYTE) constant standing as a
			 * whole condition.  -O keeps `while ((BYTE) -1)' as a real
			 * test, and the move.b that loads it sets the flags itself,
			 * so -W's promotion buys nothing -- all 23 of the image's
			 * `move.b #-1,Dn' constant conditions go without an ext.w.
			 * The two rules only meet in a module that also pushes a
			 * (BYTE) constant as an argument, which is what -W is for.
			 */
			else if (ccbconstflag && ltp->t_type == CHAR
					 && ltp->t_op == TOCHAR && ltp->t_left->t_op == CINT)
				vnoextw++;
			/*
			 * -@callcr: a call used as a condition while the enclosing
			 * expression is still accumulating in R0.  The arm below
			 * compiles the call and moves its result up to REG, but the
			 * call has already destroyed R0 on the way.  The original
			 * spills R0 long before the arguments go down, delivers the
			 * result with the same move.l ctbop06c and ctbop06w write out
			 * by hand, and brings R0 back -- which is why the branch that
			 * follows tests the restored accumulator rather than the
			 * call's result.
			 */
			if (callcrflag && DREG(reg) != DREG(0)
				&& (ltp->t_op == CALL || ltp->t_op == NACALL))
			{
				oprintf("move.l R0,-(sp)\n");
				stacksize++;
				r = scodegen(ltp, FORREG, reg);
				stacksize--;
				vnoextw = 0;
				vextdrop();
				oprintf("move.l R%d,R%d\n", DREG(r), DREG(reg));
				oprintf("move.l (sp)+,R0\n");
			} else
			{
			short savevx = vextopflag;

			if (vextccflag)
				vextopflag = 1;		/* -@vextcc */
			r = scodegen(ltp, FORREG, reg);
			vextopflag = savevx;
			vnoextw = 0;
			vextdrop();
			if (ISDREG(r))
				outmovr(r, reg, ltp);
			else
				outcmp0(r, ltp);
			}
		} else
		{
			/*
			 * -v: a char compared with a char is done at byte width all
			 * through, so the operand loads do not widen either.
			 */
			if (vflag && RELOP(op) && ltp->t_type == CHAR && rtp->t_type == CHAR)
				vnoextw++;
			relswap = 0;
			scodegen(tp, FORCC, reg);
			vnoextw = 0;
			vextdrop();
			if (relswap && RELOP(op))
				op = swaprel[op - EQUALS];
			relswap = 0;
		}
		optype = 0;
		if (RELOP(op))
		{
			if (Fflag ? (UNSIGN(ltp->t_type) || UNSIGN(rtp->t_type))
				  : (UNORPTR(ltp->t_type) || UNORPTR(rtp->t_type)))
				optype++;
		} else
		{
			op = NEQUALS;
		}
		if (!dir)
			op = invrel[op - EQUALS];
		optype = brtab[op - EQUALS][optype];
		oprintf("%s L%d\n", mnemonics[optype], lab);
		break;
	}
}
