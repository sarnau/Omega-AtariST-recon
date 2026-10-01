/*
	Copyright 1982
	Alcyon Corporation
	8716 Production Ave.
	San Diego, Ca.  92121
*/

/* Code Skeleton expansion and matching */

#include "cgen.h"

/* p->member[k] under -@leaidx: INDR(ADD(ADD(base, CINT), CINT)) */
#define ISLEAMEMK(q)	((q)->t_op == INDR && (q)->t_left->t_op == ADD \
					 && (q)->t_left->t_right->t_op == CINT \
					 && (q)->t_left->t_left->t_op == ADD \
					 && (q)->t_left->t_left->t_right->t_op == CINT)

int hascall(P(struct tnode *));

#define	SK_TYPE(x)	(x&017)


/*
 * -@ymdefer: the -Y shape, `c & 255' with c a char.  The load and the mask are
 * two instructions and the original splits them: the load stays at the left
 * operand's place and the mask lands after the right sub-tree, exactly where
 * -4 puts a deferred ext.w.
 */
/*
 * -@relmask: the same shape -- `c & 255' with c a char -- standing as the left
 * operand of a relational.  -K renders an immediate against a computed value
 * as cmpi; after a byte mask the original writes cmp.  Over the whole 199568-
 * byte text an `and.w #255,Dn' feeding a compare of that register against an
 * immediate is cmp.w 27 times and cmpi.w not once, and 0x1e2dc is inside a
 * function that needs -K for the cmpi.w at 0x1e26e, so the two coexist and
 * the split is the mask itself.  -@ymdefer is not required: the rule is the
 * mask's, not the deferral's.
 */
#define YMASK(t) (Yflag && (t) != NULL && (t)->t_op == AND \
	&& (t)->t_right != NULL && (t)->t_right->t_op == CINT \
	&& (t)->t_right->t_value == 255 && (t)->t_left != NULL \
	&& BASETYPE((t)->t_left->t_type) == CHAR)

#define YMASKAND(t) (Yflag && ymdeferflag && (t) != NULL && (t)->t_op == AND \
	&& (t)->t_right != NULL && (t)->t_right->t_op == CINT \
	&& (t)->t_right->t_value == 255 && (t)->t_left != NULL \
	&& BASETYPE((t)->t_left->t_type) == CHAR)

/*
 * -z: Origin's long helpers are not Alcyon's.  The divide at 0x30a82 hands
 * the quotient back through the argument slot and keeps every register, so
 * it cannot be Alcyon's ldiv at 0x30996, which the library's doprint calls
 * under that name; the multiply has a signed routine (0x30af4) and an
 * unsigned twin (0x30b4e) that only sndplay's ULONG product calls.  One
 * symbol cannot name two routines, so Origin's compiler wrote different
 * names.  The originals are lost with the symbol table; `sldiv' and `ulmul'
 * are the names omega/sldiv.s and omega/ulmul.s define.  A product is
 * unsigned when both operands are unsigned words widened to long -- the
 * only way this compiler, whose long has no unsigned twin, sees one.
 */
static short zulmul;		/* set by OPCALL: the product is unsigned */

#define ISUEXT(p) ((p)->t_op == INT2L && UNSIGN((p)->t_left->t_type))

/* op_expand - printf out the subroutine being called */
static VOID op_expand(P(int) op, P(int) type, P(int) ltype)
PP(int op;)
PP(int type;)
PP(int ltype;)
{
	if (ISFLOAT(type) || ISFLOAT(ltype))
	{
		switch (op)
		{
		case ADD:
		case EQADD:
		case PREINC:
		case POSTINC:
			oprintf("_fpadd");
			break;

		case SUB:
		case EQSUB:
		case PREDEC:
		case POSTDEC:
			oprintf("_fpsub");
			break;

		case MULT:
		case EQMULT:
			oprintf("_fpmult");
			break;

		case DIV:
		case EQDIV:
			oprintf("_fpdiv");
			break;

		case UMINUS:
		case EQNEG:
			oprintf("_fpneg");
			break;

		case FLOAT2L:
		case FLOAT2I:
			oprintf("_fpftol");
			break;

		case LONG2F:
		case INT2F:
			oprintf("_fpltof");
			break;

		case EQUALS:
		case NEQUALS:
		case GREAT:
		case GREATEQ:
		case LESS:
		case LESSEQ:
			oprintf("_fpcmp");
			break;

		default:
			error("invalid floating point op %d\n", op);
			break;
		}
	} else
	{
		switch (op)
		{
		case MULT:
		case LMULT:
			oprintf(zflag && zulmul ? "ulmul" : "lmul");
			break;

		case DIV:
		case LDIV:
			oprintf(zflag ? "sldiv" : "ldiv");
			break;

		case MOD:
		case LMOD:
			oprintf("lrem");
			break;

		default:
			error("opcall bad op %d", op);
			break;
		}
	}
}


static short eqscrlnr;		/* -@eqscrl: the next ct_bopidx2 leaves NR free */

/*
 * expand - code skeleton expansion
 * Handles the expansion of code skeleton macros.
 * returns register result is in.
 */
int expand(P(struct tnode *) tp, P(int) cookie, P(int) freg, P(const struct skeleton *) skp)
PP(struct tnode *tp;)						/* pointer to expression tree */
PP(int cookie;)								/* goal of expression tree */
PP(int freg;)								/* register to leave results in */
PP(const struct skeleton *skp;)				/* pointer to code skeleton */
{
	register short op, nreg, reg;
	short savext;
	register short c;
	register short extf, i2f;
	register struct tnode *ltp, *rtp;
	struct tnode *oltp;
	struct tnode *rcore;
	short arc, arn, arcount;			/* address registers S_INDR handed out */
	short savea0;						/* a0live on entry, restored on exit */
	register struct tnode *p;
	register short i, sreg, flag, subtrees, scookie;
	struct tnode *xcp, *xbp, *xip;
	short xcoff, xxr, xar, xdone, xptr, xlmul;
	short xtgt;							/* where an S_INDR sub-tree is compiled */
	short vmaskdefer = 0;				/* -@ymdefer: the EXTW slot owes a byte mask */
	register const char *macro;

	/*
	 *	This is a kludge because not all of the arithmetic operators
	 *	will work on address registers - the 68000 clone strikes again
	 */
	op = tp->t_op;
#ifdef DEBUG
	if (eflag)
		oprintf("expand op=%d left=0x%x right=0x%x skp=%p\n", op, skp->sk_left, skp->sk_right, skp);
#endif
	if (((op >= MULT && op <= COMPL) || (op >= LMULT && op <= LMOD)) || tp->t_type == CHAR)
		freg = DREG(freg);
	/*
	 * -@idx2d: the accumulator is a data register even when the address this
	 * add feeds wants one of its own.  ctbop06 reaches the same state by
	 * accident -- it compiles the left operand into CR, the sub-tree comes
	 * back in a data register and the adoption below moves CR onto it --
	 * but ctbop06d compiles the left into NR, so nothing would pull CR off
	 * a0 and the column index would be loaded straight into it.
	 */
	if (skp->sk_def == ct_bopidx2)
		freg = DREG(freg);
	macro = skp->sk_def;
	/*
	 * ctrelmv brings the right operand into CR, so it computes right minus
	 * left where every other compare skeleton computes left minus right.
	 * condbr has to swap the relation before it picks the branch, or an
	 * ordered comparison comes out inverted.  Equality does not care, which
	 * is why this went unnoticed until a > reached it.
	 */
	if (skp->sk_def == ct_relmove)
		relswap = 1;
	i2f = extf = 0;
	xcoff = xxr = xar = xdone = xptr = 0;
	xcp = xbp = xip = 0;
	rcore = NULL;
	rtp = ltp = oltp = tp->t_left;
	arc = arn = -1;
	arcount = 0;
	savea0 = a0live;			/* a0 held by an enclosing skeleton, not this */
	subtrees = 1;
	if (BINOP(op))
	{
		subtrees++;
		rtp = tp->t_right;
		if ((LONGORPTR(tp->t_type)) && (op == DIV || op == MOD ||
			(op != MULT && (ISDREG(freg)) &&
			 !(LONGORPTR(ltp->t_type)) && !(LONGORPTR(rtp->t_type)))))
			extf++;
		switch (op)
		{
		case RSH:
		case LSH:
		case EQLSH:
		case EQRSH:
			if (UNSIGN(ltp->t_type))
				i2f++;
			break;

		case MULT:
		case EQMULT:
		case DIV:
		case MOD:
		case EQDIV:
		case EQMOD:
			if (UNSIGN(ltp->t_type) || UNSIGN(rtp->t_type))
				i2f++;
			break;
		}
	}
	nreg = freg + 1;
	/*
	 * -@eqscrl: the destination address of a long op= whose right operand
	 * waits for the scratch register.  The original puts the row address of
	 * a two-level subscript one register further up than a plain load does
	 * -- move.w _Tcurlib,d2 ... add.l d2,d0 / movea.l d0,a0 at 0x163f4 --
	 * as though NR were still held for the right operand.
	 */
	if (eqscrlnr && skp->sk_def == ct_bopidx2)
	{
		nreg = freg + 2;
		eqscrlnr = 0;
	}
	/*
	 * -@rightnr: the counterpart of -@rightcr.  A reordering skeleton
	 * computes its right operand before the left, so CR is still free while
	 * that operand is compiled; the original uses it as the sub-tree's own
	 * scratch rather than climbing past NR.  Without this the shift in
	 * `sy1 + (i * dy + (n >> 1)) / n' lands in d2 where the original has d0.
	 */
	if ((rightnrflag || eqopnrflag) && crfreereg >= 0
		&& DREG(freg) == DREG(crfreereg) + 1)
		nreg = crfreereg;
	while ((c = *macro++) != 0)
	{
		c &= 0xff;
		switch (c)
		{
		default:
			oputchar(c);
			break;

		case POP:
			stacksize--;
			oprintf("(sp)+");
			break;

		case POP4:
			stacksize--;
			popstack(4);
			break;

		case POP8:
			stacksize -= 2;
			popstack(8);
			break;

		case PSH:
			if (cookie == FORSP)		/* don't affect sp */
				oprintf("(sp)");
			else
				oprintf("-(sp)");
			stacksize++;
			break;

		case EXTW:
			if (vmaskdefer)
			{
				/*
				 * -@ymdefer: the deferred promotion is the byte mask the
				 * source wrote, not a sign extension.
				 */
				vmaskdefer = 0;
				oprintf("and #255,");
				outcreg(freg);
				oprintf("\n");
				while (*macro && *macro != '\n')
					macro++;
				if (*macro)
					macro++;
				break;
			}
			if (vnoextw && vextopflag)
			{
				/*
				 * -@vextop: hold this widening rather than dropping it.
				 * The one -v means is the sub-tree's last, and an indexed
				 * char load emits its subscript's first; anything printed
				 * after this lets the held line out again, and the end of
				 * the window throws away whatever is still held.
				 */
				if (!vextcap)
				{
					vextflush();
					vextcap = 1;
				}
			} else if (vnoextw)
			{
				/*
				 * -v: a char-valued condition wants the flags the byte
				 * load already set, not the promoted int, so drop this
				 * whole line of the skeleton.
				 */
				while (*macro && *macro != '\n')
					macro++;
				if (*macro)
					macro++;
				break;
			}
			oprintf("%s", strtab[c - 128]);
			break;

		case MOV:
		case MOVL:
		case JSR:
		case CLR:
		case CLRL:
		case EXTL:
		case LEA:
		case STK:
			if (c == EXTL && vextdefer && addcharflag)
			{
				/* -@addchar: the held ext.w goes in front of the ext.l */
				vextdefer = 0;
				vextflush();
			}
			oprintf("%s", strtab[c - 128]);
			break;

		case OPCALL:
			zulmul = (op == MULT || op == LMULT) && ISUEXT(ltp) && ISUEXT(rtp);
			op_expand(op, tp->t_type, ltp->t_type);
			break;

		case TLEFT:
			outtype(LEAFOP(op) ? tp->t_type : ltp->t_type);
			break;

		case TLEFTL:
			outatype(LEAFOP(op) ? tp->t_type : ltp->t_type);
			break;

		case TEITHER:
			if (LONGORPTR(rtp->t_type) || LONGORPTR(ltp->t_type))
				outtype(LONG);
			/*
			 * -@relvh at char width: neither operand was widened, so a
			 * char against a char is a byte compare -- terundo.c's teuprep
			 * at 0x35cc, `teuop != (BYTE) teumark(0)': jsr / move.l d0,d1 /
			 * move.b / cmp.b d1,d0, the only such site in the image.  TEITHER
			 * left it a bare word cmp over two unwidened bytes.
			 */
			else if (skp->sk_def == ct_relvh
					 && BASETYPE(ltp->t_type) == CHAR
					 && BASETYPE(rtp->t_type) == CHAR)
				outtype(CHAR);
			break;

		case TRIGHT:
			outtype(rtp->t_type);
			break;

		case OP:
		case AOP:
			if (c == AOP || i2f)
				i = optab[op][1];
			else
				i = optab[op][0];
			oprintf(mnemonics[i]);
			break;

		case LADDR:
		case RADDR:
			p = ((c == RADDR) ? rtp : ltp);
			if (*macro == '+')
			{
				macro++;
				outaexpr(p, A_DOPOST | A_DOIMMED);
			} else if (*macro == '-')
			{
				macro++;
				outaexpr(p, A_DOPRE | A_DOIMMED);
			} else
			{
				outaexpr(p, A_DOIMMED | A_DOPRE | A_DOPOST);
			}
			break;

		case CR:
			outcreg(freg);
			break;

		case NR:
			outcreg(nreg);
			break;

		case SCR:
			/*
			 * -S: the shift count's register, outside the compiler's own
			 * temporaries -- HICREG is 2 -- so it is named rather than
			 * allocated, and outcreg would reject it.
			 */
			oprintf("R%d", SHFTCREG);
			break;

		case CAR:
			outcreg(arc >= 0 ? arc : AREG(freg));
			break;

		case NAR:
			outcreg(arn >= 0 ? arn : AREG(nreg));
			break;

		case EXL:
			outextend(ltp, LONG, freg);
			break;

		case EXRL:
		case EXRLN:
			/*
			 * -@cvtchar: the right operand's own widening was held back
			 * while the left operand was compiled; this is where the
			 * original has it.  outextend itself only fires for a long
			 * target, so a word promotion could never come from here.
			 */
			if (vextdefer)
			{
				vextdefer = 0;
				vextflush();
			}
			outextend(rtp, ltp->t_type, c == EXRL ? freg : nreg);
			break;

		case RCORE:
			/*
			 * -@bopvh: the right operand is a binop hanging off a call.  Render
			 * only the call here, into CR, so the MOVL CR,NR / MOVL POP,CR
			 * pair that follows can restore the spilled left operand as soon
			 * as the call's result is out of CR -- which is where OMEGA.PRG
			 * puts it.  RREST below finishes the right operand in NR.
			 */
			rcore = rtp;
			sreg = codegen(rtp->t_left, FORREG, freg);
			if (sreg != freg && ISDREG(sreg) == ISDREG(freg))
				freg = sreg;
			break;

		case RCOREM:
			rcore = rtp;
			sreg = codegen(rtp->t_right, FORREG, freg);
			break;

		case N2R:
			outcreg(nreg + 1);
			break;

		case RRESTM:
			{
				struct tnode *rr;

				rr = tnalloc(rcore->t_op, rcore->t_type, rcore->t_su, 0,
							 rcore->t_left,
							 snalloc(rcore->t_right->t_type, REGISTER,
									 (int32_t) DREG(nreg + 1), SU_REG, 0));
				codegen(rr, FORREG, DREG(nreg));
			}
			break;

		case RLNR:
			/* -@addzvh: the right operand's constant, into NR */
			codegen(rtp->t_left, FORREG, DREG(nreg));
			break;

		case RRCR:
			/* -@addzvh: the right operand's hard half, into CR */
			sreg = codegen(rtp->t_right, FORREG, freg);
			if (sreg != freg && ISDREG(sreg) == ISDREG(freg))
				freg = sreg;
			break;

		case RRESTR:
			{
				struct tnode *rr;

				/* -@muldivr: rcore's left operand over the call's result
				   in CR, computed in NR */
				rr = tnalloc(rcore->t_op, rcore->t_type, rcore->t_su, 0,
							 rcore->t_left,
							 snalloc(rcore->t_right->t_type, REGISTER,
									 (int32_t) DREG(freg), SU_REG, 0));
				codegen(rr, FORREG, DREG(nreg));
			}
			break;

		case RREST:
			{
				struct tnode *rr;

				rr = tnalloc(rcore->t_op, rcore->t_type, rcore->t_su, 0,
							 snalloc(rcore->t_left->t_type, REGISTER,
									 (int32_t) DREG(nreg), SU_REG, 0),
							 rcore->t_right);
				codegen(rr, FORREG, DREG(nreg));
			}
			break;

		case EXRSCR:
			/*
			 * The word-to-long promotion into the scratch register, routed
			 * through outextend rather than printing ext.l, so an unsigned
			 * operand gets -y's and.l #65535 mask like everywhere else.
			 */
			outextend(rtp, LONG, SHFTCREG);
			break;

		case EXLR:
		case EXLRN:
			/*
			 * -@relzaext: canon types every char assignment INT, so the
			 * extend never fires for ct_relzasg's left operand and the
			 * ext.w had to come from -@asgext -- which also widens a
			 * chained `c1 = c2 = k'.  Widen from the destination here.
			 * teclik's if ((t = palpick(r, c)) >= 0) at 0x1424 is move.b
			 * d0,-5(a6) / ext.w d0 / cmp.w #0,d0, in the same file as
			 * teinit's move.b #1,d0 / move.b d0,_curcol / move.b d0,_currow.
			 */
			if (relzaextflag && !asgextflag && skp->sk_def == ct_relzasg
				&& ltp->t_op == ASSIGN
				&& BASETYPE(ltp->t_left->t_type) == CHAR
				&& BASETYPE(rtp->t_type) != CHAR)
				oprintf("ext.w R%d\n", c == EXLR ? freg : nreg);
			else
				outextend(ltp, rtp->t_type, c == EXLR ? freg : nreg);
			break;

		case LEFT:
		case RIGHT:
			subtrees--;
			/* fall through */
		case TREE:
			p = (c == LEFT ? ltp : c == RIGHT ? rtp : tp);
			flag = *macro++;
			scookie = FORREG;
			if (flag & S_STACK)
			{
				if (cookie == FORSP)
					scookie = FORSP;
				else
					scookie = FORSTACK;
			} else if (flag & S_FORCC)
			{
				scookie = FORCC;
			}
			if (flag & S_NEXT)
				reg = nreg;
			else
				reg = freg;
			/*
			 * -@scrind: the sub-tree's value belongs in the scratch
			 * register, which is outside the allocator's three, so it is
			 * named here the way SCR names it in a body.
			 */
			if (flag & S_SCR)
				reg = DREG(SHFTCREG);
			/*
			 * -@right: the reordered operand is the first thing this
			 * skeleton computes, so CR is still free and the original uses
			 * it.  S_NEXT is only how the body remembers where the value
			 * ended up; it does not mean the sub-tree has to start above
			 * CR.  Compiling it in NR instead costs a register all the way
			 * down and is what put the menu bar's `x <= mx + tab[i].w' on
			 * d2 where the original has d0.
			 */
			if (rightcrflag && c == RIGHT && (flag & S_NEXT)
				&& (skp->sk_def == ct_bopright || skp->sk_def == ct_relright))
				reg = freg;
			if ((flag & S_AOK) && skp->sk_def == ct_submem)
				idxfreereg = DREG(reg);		/* -@submem: the index goes in NR */
			if (flag & S_AOK)
				reg = AREG(0);		/* let codegen's lea keep its own,
									   in a0 as every -p arm does */
			xtgt = reg;
			/*
			 * -@idx2dr: the scaled column is a word shift canon typed long;
			 * compile it at its own width and let EXRL widen it after the
			 * row address.
			 */
			if ((flag & S_CVT) != 0 && skp->sk_def == ct_bopidx2r
				&& c == RIGHT && ISWORDSHFT(p))
				p->t_type = INT;
			if ((flag & S_CVT) != 0 && p->t_op == INT2L
				&& (UNSIGN(p->t_left->t_type) || skp->sk_def == ct_bopidx2r))
			{
				/*
				 * -q: compile the operand as the word it is and leave the
				 * widening to the EXRLN below, which is where the original
				 * puts it -- after the other operand's code rather than
				 * before it.  Retargeting rtp/ltp as well keeps the extend
				 * and TEITHER looking at the same node this does.
				 */
				p = p->t_left;
				if (c == RIGHT)
					rtp = p;
				else if (c == LEFT)
					ltp = p;
			}
			if (flag & S_INDR)
			{
				/*
				 * From the untouched subtree: a skeleton that compiles the
				 * destination address twice -- once to load the member and
				 * again to store it back -- would otherwise find ltp already
				 * replaced by the INDEXED node the first descent built.
				 */
				if (c == LEFT)
					p = oltp;
				if (p->t_op != INDR)
					error("code skeleton error: %d\n", op);
				p = p->t_left;			/* skip INDR */
				/*
				 * -G reaches a skeleton's own address operand too: a
				 * negative constant stays in the ADD, so the address is
				 * computed and dereferenced with no displacement.
				 * txtword's str[-1] = 0 at 0x3f48 is move.l 8(a6),d0 /
				 * subq.l #1,d0 / movea.l d0,a0 / clr.b (a0).
				 */
				if ((xcp = coffset(p)) != 0 && !GNEGOFF(xcp))
				{
					xcoff = xcp->t_value;
					p = p->t_left;
					if (LONGORPTR(p->t_type) == 0 && (flag & S_STACK) != 0)
					{
						p = tnalloc(INT2L, LONG, 0, 0, p, NULL);
					}
				}
				/*
				 * -B: the newer cluster's scratch address register is a0 whatever
				 * data register the value lands in.  In OMEGA.PRG a moveal into an
				 * address register feeding a load into d1 is a0 44 times and a1
				 * five, and the two sets do not overlap: every a0 is at 0x2f286 or
				 * below and every a1 at 0x2fc42 or above, which is the boundary
				 * between the game code and the library cluster above it.  The
				 * older revision pairs, and the corpus confirms it -- so this is
				 * off by default and only the newer-cluster modules pass it.
				 */
				/*
				 * -@idxown: a load that lands in CR indexes from CR itself.
				 * ctlbump's delta = val - *ctlold[idx] at 0x11f0 is move.w
				 * -6(a6),d1 / asl.w #2,d1 / lea _ctlold,a0 / movea.l
				 * 0(a0,d1.w),a0 / move.w (a0),d1.
				 */
				if (idxfreeflag && Bflag && arcount == 0 && !a0live
					&& !ISAREG(reg))
					idxfreereg = (idxownflag && !(flag & S_NEXT))
						? DREG(freg) : DREG(nreg);
				reg = (Bflag && arcount == 0 && !a0live) ? AREG(0) : AREG(reg);
				/*
				 * -U: an address that has to be added up is arithmetic, and
				 * the original does arithmetic in a data register and moves
				 * the result across with movea.l -- the whole image has 7
				 * moveaw into an address register and no adda.l at all that
				 * feeds a store.  Keeping the data register this sub-tree
				 * was already given is what leaves the other operand alone:
				 * the value being stored is in CR, so the address lands in
				 * NR.  The S_INDR arm below moves it over.
				 */
				/*
				 * -@asgpnr: ct_asgptr computes the value into CR first and
				 * then builds the destination address.  Where that address
				 * is arithmetic -- fldmap[row][col] = c ? 0 : 82 at 0x23ea
				 * -- the kit hands it a0, whose data twin is CR, and the
				 * column load overwrites the value before it is stored.
				 * The original adds the address up in NR (row d2, column
				 * d1) and moves it across: movea.l d1,a0 / move.b d0,(a0).
				 */
				if (asgpnrflag && skp->sk_def == ct_asgptr
					&& p->t_op == ADD && !ISAREG(xtgt))
					xtgt = DREG(nreg);
				else if (!(Uflag && p->t_op == ADD))
					xtgt = reg;
				if (flag & S_NEXT)
					arn = reg;
				else
					arc = reg;
				arcount++;
				if (skp->sk_def == ct_asgidx || skp->sk_def == ct_asgstor
					|| skp->sk_def == ct_asgvidx
					|| skp->sk_def == ct_asgcalll
					|| skp->sk_def == ct_asgcallc
					|| skp->sk_def == ct_asgvidx2
					|| skp->sk_def == ct_asguext
					|| skp->sk_def == ct_bopidx
					|| skp->sk_def == ct_bopidxl
					|| skp->sk_def == ct_bopscri
					|| skp->sk_def == ct_bopscrx
					|| skp->sk_def == ct_eqopidx
					|| skp->sk_def == ct_loadidx
					|| skp->sk_def == ct_eqidx || skp->sk_def == ct_asgcall
					|| skp->sk_def == ct_asgsrc || skp->sk_def == ct_clridx
					|| skp->sk_def == ct_tstidx
					|| skp->sk_def == ct_rellidx
					|| skp->sk_def == ct_relidx
					|| skp->sk_def == ct_relcidx)
				{
				  if (memarraflag && (ISMEMARRI(p) || ISMEMARR(p)))
				  {
					/*
					 * -@memarra: the operand is a field of a member array's
					 * element, `t[i].m[k].f' or `p->m[k].f'.  The member
					 * offset is a constant, not a subscript: ucodegen's
					 * -@memarra arm builds the member array's address in a0
					 * with one lea -- lea 6(a0,d1.w),a0 at 0x12b50, lea
					 * 6(a0),a0 at 0x12c58 -- and the field offset is the
					 * displacement on top.  The subscript arm below takes the
					 * constant for the index and computes the base over it:
					 * move #6,d1 / move.l _p,d1, wrong code.  A row index goes
					 * in the register the subscript arm would give it.
					 */
					struct tnode *xqp0;

					xar = codegen(p, FORREG,
								  ISMEMARR(p) ? AREG(0)
								  : AREG((skp->sk_def == ct_asgidx
										  || (flag & S_NEXT) != 0)
										 ? nreg : freg));
					if (ISDREG(xar))
					{
						outmovr(xar, AREG(0), p);
						xar = AREG(0);
					}
					xqp0 = snalloc((c == RIGHT) ? rtp->t_type : ltp->t_type,
								   REGOFF, (int32_t) xcoff, 0, 0);
					xqp0->t_reg = xar;
					xqp0->t_su = SU_ADDR;
					if (c == RIGHT)
						rtp = xqp0;
					else
						ltp = xqp0;
					xdone = 1;
				  } else if (p->t_op == ADD
					  && !(leaidxflag && skp->sk_def == ct_bopidx
						   && p->t_right->t_op == CINT))
				  {
					/*
					 * t[i].m = x.  The scaled index goes in a data
					 * register and the array's address in this one, so
					 * the LADDR below renders d(An,Dn.w).  Index first,
					 * which is the order the original has, and as a word:
					 * a frame array is well inside 32K.
					 */
					xbp = ISANYBASE(p->t_left) ? p->t_left : p->t_right;
					xip = (xbp == p->t_left) ? p->t_right : p->t_left;
					xlmul = 0;
					if (xcoff == 0 && xbp == p->t_left && ISLMULIDX(xip)
						&& xbp->t_op == SYMBOL)
					{
						xlmul = 1;		/* -@lmulidx */
						xcoff = xip->t_right->t_op == CLONG
							? (short) xip->t_right->t_lvalue
							: xip->t_right->t_value;
						xip = xip->t_left;
					}
					/*
					 * canon retyped the scaled index to the pointer type it
					 * was added to, so the node says pointer while both its
					 * operands are still int and the product gets extended.
					 * The addressing mode uses the word, so that extend is
					 * dead -- the same retype loadexpr's own arm undoes.
					 */
					/*
					 * -@leaadd: a member array's subscript stays a long and
					 * indexes with the long -- clr.b 12(a0,d0.l) at 0x249aa.
					 */
					/*
					 * -@ptridx: p[i] with p a register pointer.  The base
					 * is the register the pointer already lives in, so no
					 * address has to be worked out at all, and the
					 * subscript keeps canon's widening: it is extended and
					 * then scaled long, and the mode is d(An,Dn.l).  The
					 * one site is move.w 0(a5,d5.l),d5 at 0x2a346, the
					 * image's only long index that is not a0/d0.
					 */
					xptr = ptridxflag && indexreg(xbp);
					if (xptr)
					{
						if ((xip->t_op == LSH || xip->t_op == MULT)
							&& LONGORPTR(xip->t_type)
							&& ISWORDIDX(xip->t_left))
							xip->t_left = tnalloc(INT2L, LONG, 0, 0,
												  xip->t_left,
												  (struct tnode *) 0);
					} else if (leaaddflag && xip->t_op == CINT)
					{
						xip->t_lvalue = (int32_t) xip->t_value;
						xip->t_op = CLONG;
						xip->t_type = LONG;
					} else if (xip->t_op == INT2L)
						xip = xip->t_left;
					else if ((xip->t_op == LSH || xip->t_op == MULT)
							 && LONGORPTR(xip->t_type)
							 && ISWORDIDX(xip->t_left)
							 && ISWORDIDX(xip->t_right))
						xip->t_type = INT;
					if (idx2dmflag && memarraflag && !xptr && xcoff == 0
						&& ISMEMARRI(xbp) && memcol(xip))
					{
						/*
						 * -@idx2dm on a skeleton's own operand: the member
						 * array's address first, into the register past the
						 * column's, then the column, then the add.
						 */
						short xt = (skp->sk_def == ct_asgidx
									|| (flag & S_NEXT) != 0)
								   ? DREG(nreg) : DREG(freg);

						xar = codegen(xbp, FORREG, AREG(xt + 1));
						if (ISAREG(xar))
							oprintf("move.l R%d,R%d\n", xar, DREG(xt + 1));
						else if (xar != DREG(xt + 1))
							oprintf("move.l R%d,R%d\n", xar, DREG(xt + 1));
						xxr = codegen(xip, FORREG, xt);
						oprintf("ext.l R%d\n", xxr);
						oprintf("add.l R%d,R%d\n", DREG(xt + 1), xxr);
						xar = AREG(0);
						oprintf("move.l R%d,R%d\n", xxr, xar);
						if (c == RIGHT)
						{
							rtp = snalloc(rtp->t_type, AUTO, 0L, 0, 0);
							rtp->t_reg = xar;
						} else
						{
							ltp = snalloc(ltp->t_type, AUTO, 0L, 0, 0);
							ltp->t_reg = xar;
						}
						xdone = 1;
						goto xplain;
					}
					xxr = codegen(xip, FORREG,
								  (skp->sk_def == ct_asgidx
								   || (flag & S_NEXT) != 0)
								  ? DREG(nreg) : DREG(freg));
					/*
					 * -@leaadd takes the base itself into an address
					 * register and leas the member offset onto it, which is
					 * what lets the subscript stay a long in the data
					 * register.  It must be tried before ISARRBASE, whose
					 * -@memarr arm renders the same node the other way.
					 */
					if (xptr)
					{
						xar = xbp->t_reg;
					} else if (leaaddflag && xbp->t_op == ADD
						&& xbp->t_right->t_op == CINT)
					{
						xar = codegen(xbp->t_left, FORREG, AREG(0));
						if (ISDREG(xar))
						{
							outmovr(xar, AREG(0), xbp->t_left);
							xar = AREG(0);
						}
						oprintf("lea %ld(R%d),R%d\n",
								(long) xbp->t_right->t_value, xar, xar);
					} else if (ptrbaseflag && !ISARRBASE(xbp)
							   && ADDRESSABLE(xbp))
					{
						/*
						 * -@ptrbase: the base is a pointer variable, not an
						 * address worked out at run time.  One movea.l puts
						 * it in a0, so it goes straight there -- the arm
						 * below hands it DREG(nreg), the very register the
						 * subscript was just compiled into, and the index is
						 * gone before the mode that uses it is written.
						 * codegen's own indexed arm already asks for AREG(0)
						 * under dxreg; this is the same rule on the skeleton
						 * path.
						 */
						xar = codegen(xbp, FORREG, AREG(0));
						if (ISDREG(xar))
						{
							outmovr(xar, AREG(0), xbp);
							xar = AREG(0);
						}
					} else if (ISARRBASE(xbp))
					{
						/*
						 * -@memarra: a member array whose base is an indexed
						 * element needs a data register of its own for the
						 * row index, and the subscript is already in one.
						 * Hand it the next pair; the lea still lands in a0.
						 */
						xar = codegen(xbp, FORREG,
									  AREG((memarraflag && ISDREG(xxr)
											&& ISMEMARRI(xbp)) ? xxr + 1 : 0));
					} else
					{
						/*
						 * A pointer worked out at run time cannot go
						 * straight into the address register -- it is
						 * arithmetic, and it must not land in the one the
						 * subscript is already using.  The original computes
						 * it in the next data register and moves it over.
						 */
						xar = codegen(xbp, FORREG, DREG(nreg));
						if (ISDREG(xar))
						{
							outmovr(xar, AREG(0), xbp);
							xar = AREG(0);
						}
					}
					/*
					 * -@idx2dld, for the shape -@memarra reaches: the row
					 * address of `t[i].m[j]' is a whole sub-expression, and
					 * the original does not make it the base of a d(An,Dn).
					 * It adds the column subscript into the address and
					 * dereferences with no index at all -- ext.l/add.l/
					 * movea.l, the 48-site shape ct_bopidx2 already names.
					 */
					if (idx2dldflag && memarraflag && ISMEMARRI(xbp)
						&& xcoff == 0 && ISDREG(xxr) && ISAREG(xar))
					{
						oprintf("ext.l R%d\n", xxr);
						oprintf("add.l R%d,R%d\n", xar, xxr);
						oprintf("move.l R%d,R%d\n", xxr, xar);
						if (c == RIGHT)
						{
							rtp = snalloc(rtp->t_type, AUTO, 0L, 0, 0);
							rtp->t_reg = xar;
						} else
						{
							ltp = snalloc(ltp->t_type, AUTO, 0L, 0, 0);
							ltp->t_reg = xar;
						}
						xdone = 1;
						goto xplain;
					}
					/*
					 * The indexed operand replaces whichever side was
					 * descended: for an indexed *source* that is the right.
					 */
					/*
					 * -@longsub: a subscript that is a long of its own was
					 * worked out in long -- move.l / asl.l -- and indexes
					 * with the long.  hunk = hunktab[hunk] with LONG hunk in
					 * LOADAGO.PRG is move.l (a0,d0.l),-8(a6) at text 0x1d2,
					 * while hunktab[i] with WORD i keeps (a0,d0.w) at 0x4e4.
					 */
					if (c == RIGHT)
						rtp = xnalloc(rtp->t_type, xar, (int32_t) xcoff, xxr,
									  (xptr || leaaddflag || xlmul
									   || ISLONGSUB(xip)) ? LONG : INT);
					else
						ltp = xnalloc(ltp->t_type, xar, (int32_t) xcoff, xxr,
									  (xptr || leaaddflag || xlmul
									   || ISLONGSUB(xip)) ? LONG : INT);
					xdone = 1;
				  xplain:
					;
				  } else
				  {
					/*
					 * The same rows with no subscript at all: the operand is
					 * a member reached through a pointer variable, so the
					 * base is the whole address and the member offset is the
					 * mode's displacement -- d(An), not d(An,Dn.w).  Without
					 * this the descent leaves the untouched INDR as the
					 * operand and RADDR cannot render it.
					 */
					struct tnode *xqp;

					if (leaidxflag && skp->sk_def == ct_bopidx
						&& p->t_op == ADD && p->t_right->t_op == CINT)
					{
						xar = codegen(p->t_left, FORREG, AREG(0));
						if (ISDREG(xar))
						{
							outmovr(xar, AREG(0), p->t_left);
							xar = AREG(0);
						}
						oprintf("lea %ld(R%d),R%d\n",
								(long) p->t_right->t_value, xar, xar);
					} else if (ptrbaseflag && !ISARRBASE(p) && ADDRESSABLE(p))
						xar = codegen(p, FORREG, AREG(0));
					else
						xar = codegen(p, FORREG, ISAREG(reg) ? reg : AREG(0));
					if (ISDREG(xar))
					{
						outmovr(xar, AREG(0), p);
						xar = AREG(0);
					}
					xqp = snalloc((c == RIGHT) ? rtp->t_type : ltp->t_type,
								  REGOFF, (int32_t) xcoff, 0, 0);
					xqp->t_reg = xar;
					xqp->t_su = SU_ADDR;
					if (c == RIGHT)
						rtp = xqp;
					else
						ltp = xqp;
					xdone = 1;
				  }
				}
#ifdef DEBUG
				if (eflag)
					oprintf("reg = %d, nreg = %d, freg = %d\n", reg, nreg, freg);
#endif
			}
			if (xdone)
			{
				xdone = 0;
				break;				/* the INDEXED node is the operand now */
			}
			/*
			 * -@cvtchar: a char right operand of a word binop is compiled
			 * as the byte it is, and ctbop06v's EXRLN widens it -- after
			 * the left operand's code rather than before it.  S_CVT
			 * already does exactly this for -q's unsigned INT2L; a char
			 * has no conversion node to strip, so the load's own widening
			 * is withheld instead.  40 + tab[i] comes out move.b / move
			 * #40,d0 / ext.w / add, which is what the image has.
			 */
			/*
			 * -@cvtbop: the same, for the arithmetic rows only.  The design
			 * screen's `7 + parts[sel].pt_cnt' defers its ext.w past the
			 * move #7,d0 (0xad42) while `i < parts[sel].pt_cnt' in the same
			 * function widens at the load, before i is fetched (0xad20).
			 */
			if (addcharflag && c == RIGHT && op == ADD
				&& BASETYPE(p->t_type) == CHAR
				&& ltp != NULL && LONGORPTR(ltp->t_type))
			{
				/*
				 * -@addchar: `tab[c]' added up by hand, c a char -- -@idxaddb's
				 * hexdig[cybpart[i]]   at 0x09694.  The byte is loaded as
				 * it is, the table's lea follows, and only then is it widened:
				 * move.b / lea / ext.w / ext.l / add.l.  The load's own ext.w
				 * is held back with -@cvtchar's deferral and let out by the
				 * skeleton's EXTL, in front of the ext.l.
				 */
				short savevx = vextopflag;

				vextopflag = 1;
				savext = vnoextw;
				vnoextw++;
				sreg = codegen(p, scookie, xtgt);
				vnoextw = savext;
				vextopflag = savevx;
				vextdefer = 1;
			} else
			if (((cvtcharflag || cvtbopflag) && c == RIGHT && (flag & S_NEXT)
				&& (skp->sk_def == ct_bopright
					|| (skp->sk_def == ct_relright && !cvtbopflag)
					|| skp->sk_def == ct_bopnrv)
				&& BASETYPE(p->t_type) == CHAR
				&& ltp != NULL && BASETYPE(ltp->t_type) == INT)
				|| (cvtccflag && c == RIGHT && (flag & S_NEXT)
				&& skp->sk_def == ct_bopright
				&& BASETYPE(p->t_type) == CHAR
				&& ltp != NULL && BASETYPE(ltp->t_type) == CHAR))
			{
				/*
				 * -@cvtcc: the same deferral where the left operand is a
				 * char too -- `currow + posdy[dir]' at 0x17fcc is move.b
				 * tab(i),d1 / move.b currow,d0 / ext.w d0 / ext.w d1 / add.
				 * Holding the widening needs -@vextop's capture, so it is
				 * turned on for this one operand.
				 */
				short savevx = vextopflag;

				if (cvtccflag && BASETYPE(ltp->t_type) == CHAR)
					vextopflag = 1;
				savext = vnoextw;
				vnoextw++;
				sreg = codegen(p, scookie, xtgt);
				vnoextw = savext;
				vextopflag = savevx;
				vextdefer = 1;		/* it comes out at the EXRLN below */
			} else if (eqbyteflag && c == RIGHT
					   && skp->sk_def == ct_eqbyte
					   && BASETYPE(p->t_type) == CHAR)
			{
				/*
				 * -@eqbyte: the byte loaded for a char op= is the
				 * operand itself; nothing reads it as a word.
				 */
				savext = vnoextw;
				vnoextw++;
				sreg = codegen(p, scookie, xtgt);
				vnoextw = savext;
				if (!vnoextw)
					vextdrop();
			} else if (asgbyteflag && c == RIGHT
					   && skp->sk_def == ct_asgidx
					   && BASETYPE(p->t_type) == CHAR
					   && ltp != NULL && BASETYPE(ltp->t_type) == CHAR)
			{
				/*
				 * -@asgbyte: `t[i] = u[j]' between two char elements.  The
				 * value the load leaves is stored as a byte and nothing
				 * else reads it, so the promotion ctlod02 prints is dead;
				 * the original never widens there.  ctasg05v's own EXRL
				 * slot is where a deferred widening would come out, and
				 * this one is thrown away instead.
				 */
				savext = vnoextw;
				vnoextw++;
				sreg = codegen(p, scookie, xtgt);
				vnoextw = savext;
				if (!vnoextw)
					vextdrop();
			} else if (Yflag && c == LEFT && rtp != NULL && op == AND
				&& rtp->t_op == CINT && rtp->t_value == 255
				&& BASETYPE(p->t_type) == CHAR)
			{
				/*
				 * -Y: a char load feeding a byte mask is not widened -- the
				 * mask throws the sign extension away.  OMEGA.PRG has 30
				 * sites of move.b straight into and.w #255 against three
				 * that keep the ext.w.
				 */
				savext = vnoextw;
				vnoextw++;
				sreg = codegen(p, scookie, xtgt);
				vnoextw = savext;
				if (!vnoextw)
				vextdrop();
			} else if ((skp->sk_def == ct_bopdefer && c == LEFT
					   && YMASKAND(p))
					   || (skp->sk_def == ct_relmdef && c == LEFT)
					   || ((skp->sk_def == ct_asgmdef || skp->sk_def == ct_asgmdefb)
						   && c == RIGHT))
			{
				/*
				 * -@ymdefer: emit the char load here and leave the mask to
				 * the skeleton's EXTW slot, after the right sub-tree.
				 */
				savext = vnoextw;
				vnoextw++;
				sreg = codegen(p->t_left, scookie, xtgt);
				vnoextw = savext;
				if (!vnoextw)
				vextdrop();
				vmaskdefer = 1;
			} else if (skp->sk_def == ct_mulhard && c == RIGHT)
			{
				/*
				 * -@mulhard: the left operand is live in CR across the
				 * divisor's call.  Spill it long, deliver the call's result
				 * into the register above NR, bring CR back, and divide the
				 * dividend in NR by it.
				 */
				struct tnode *rr;

				oprintf("move.l R%d,-(sp)\n", DREG(freg));
				stacksize++;
				sreg = scodegen(p->t_right, FORREG, DREG(nreg + 1));
				stacksize--;
				vextdrop();
				if (DREG(sreg) != DREG(nreg + 1))
					oprintf("move.l R%d,R%d\n", DREG(sreg), DREG(nreg + 1));
				oprintf("move.l (sp)+,R%d\n", DREG(freg));
				rr = tnalloc(p->t_op, p->t_type, p->t_su, 0, p->t_left,
							 snalloc(p->t_right->t_type, REGISTER,
									 (int32_t) DREG(nreg + 1), SU_REG, 0));
				sreg = codegen(rr, FORREG, DREG(nreg));
			} else if (skp->sk_def == ct_reldefh && c == RIGHT)
			{
				/*
				 * -@reldefh: the char left is live in CR across the call.
				 * Spill it long, deliver the call's result into NR by hand
				 * as -@callcr does, bring CR back, and only then store the
				 * assignment from NR.
				 */
				oprintf("move.l R%d,-(sp)\n", DREG(freg));
				stacksize++;
				sreg = scodegen(p->t_right, FORREG, reg);
				stacksize--;
				vextdrop();
				oprintf("move.l R%d,R%d\n", DREG(sreg), DREG(reg));
				oprintf("move.l (sp)+,R%d\n", DREG(freg));
				oprintf("move R%d,", DREG(reg));
				outaexpr(p->t_left, A_NOIMMED);
				oprintf("\n");
				sreg = reg;
			} else if ((skp->sk_def == ct_bopdefer || skp->sk_def == ct_reldefer
						|| skp->sk_def == ct_reldefh)
					   && c == LEFT)
			{
				/*
				 * -4: the left operand's load does not widen; the skeleton
				 * emits the ext.w itself, after the right sub-tree.  EXLR
				 * cannot do this -- outextend only fires when the target is
				 * long, so for a word promotion it emits nothing at all and
				 * the ext.w seen here comes from the char load.
				 */
				savext = vnoextw;
				vnoextw++;
				sreg = codegen(p, scookie, xtgt);
				vnoextw = savext;
				if (!vnoextw)
				vextdrop();
			} else if (shfcharflag && c == RIGHT
					   && (op == LSH || op == RSH || op == EQLSH || op == EQRSH)
					   && BASETYPE(p->t_type) == CHAR)
			{
				/*
				 * -@shfchar: a char shift count is not widened -- the
				 * shift reads six bits of the register.  0x18710 and
				 * 0x18874 are move.b / move.w / asr.w d1,d0 with no ext.w.
				 */
				savext = vnoextw;
				vnoextw++;
				sreg = codegen(p, scookie, xtgt);
				vnoextw = savext;
				if (!vnoextw)
				vextdrop();
			} else if (skp->sk_def == ct_negchar && c == LEFT)
			{
				/*
				 * -2: the operand of a byte complement is not widened --
				 * not.b works on the byte the load already placed.
				 */
				savext = vnoextw;
				vnoextw++;
				sreg = codegen(p, scookie, xtgt);
				vnoextw = savext;
				if (!vnoextw)
				vextdrop();
			} else if ((skp->sk_def == ct_bopaddr
						|| skp->sk_def == ct_bopadrh
						/*
						 * -@adrleft sends the same subscript through the
						 * two-register body instead; it is still the word
						 * arithmetic the address node's type hides, and the
						 * widening belongs after the multiply.
						 */
						|| (adrleftflag && BINOP(tp->t_op)
							&& ISSTATICADDR(tp->t_left))) && c == RIGHT
					   && (p->t_op == LSH || p->t_op == MULT)
					   && LONGORPTR(p->t_type)
					   && ISWORDIDX(p->t_left) && ISWORDIDX(p->t_right))
			{
				/*
				 * The subscript is word arithmetic even though the node is
				 * typed long for the address it feeds -- the same retype the
				 * indexed rows already do before rendering RIGHT.
				 */
				p->t_type = INT;
				sreg = codegen(p, scookie, xtgt);
			} else if (skp->sk_def == ct_asgthru && c == RIGHT)
			{
				/*
				 * -R: the value is on its way to a destination of the same
				 * width, so the byte load does not promote.  The original's
				 * copy is move.b (a0),d0 / move.b d0,(a0) with no ext.w
				 * between them.
				 */
				savext = vnoextw;
				vnoextw++;
				sreg = codegen(p, scookie, xtgt);
				vnoextw = savext;
				if (!vnoextw)
				vextdrop();
			} else if (((rightnrflag
						 && (skp->sk_def == ct_bopright
							 || skp->sk_def == ct_relright
							 || skp->sk_def == ct_bopnrv))
						|| (eqopnrflag && skp->sk_def == ct_eqopreg))
					   && c == RIGHT && (flag & S_NEXT)
					   && scookie == FORREG && ISDREG(reg) && reg == nreg)
			{
				/*
				 * -@eqopnr: cteop05r (-U's char op= row) is a reordering
				 * skeleton too -- it computes the right operand into NR
				 * before the destination is loaded into CR, so CR is free
				 * for that sub-tree's own scratch.  Every
				 * `c |= 1 << (w - k)' and `c &= ~(1 << (w - k))' on a char
				 * member in OMEGA.PRG (0xc2c8, 0xc30c, 0xd33a, 0xd35c,
				 * 0x232b0, 0x232d2, 0x2335e, 0x23402) is move #1,d1 /
				 * move w,d0 / sub #k,d0 / asl d0,d1: the count in d0,
				 * under the value in d1.
				 */
				/*
				 * -@rightnr: CR is free for the length of this sub-tree.
				 */
				short savecr;

				savecr = crfreereg;
				crfreereg = freg;
				sreg = codegen(p, scookie, xtgt);
				crfreereg = savecr;
			} else if (flag & S_SCR)
			{
				/*
				 * -@scrind: the scratch register is outside the compiler's
				 * three temporaries, so outcreg would call it too complex.
				 * adoptreg is the same door -8 opens for an assignment
				 * evaluated into its own destination.
				 */
				short saveadopt;

				saveadopt = adoptreg;
				adoptreg = DREG(SHFTCREG);
				sreg = codegen(p, scookie, xtgt);
				adoptreg = saveadopt;
			} else
			{
				if (skp->sk_def == ct_eqscrl && (flag & S_INDR))
					eqscrlnr = 1;
				sreg = codegen(p, scookie, xtgt);	/* code for subtree */
				eqscrlnr = 0;
			}
			idxfreereg = -1;
			/*
			 * A sub-tree that left its value in a0 keeps it there while the
			 * other sub-tree is compiled, so the -B rule below must not hand
			 * a0 out again in the meantime: the base of an indexed access
			 * would be overwritten by whatever the index loaded, and the
			 * index added to that instead.  It is only live for the rest of
			 * this skeleton -- expand restores the flag on the way out, and
			 * a lea that is consumed within one operand never sets it.
			 */
			if (sreg == AREG(0))
				a0live = 1;
			if (scookie == FORREG)
			{
				if (flag & S_INDR)
				{
					if (ISDREG(sreg))
						outmovr(sreg, AREG(reg), p);
				} else if (flag & S_NEXT)
				{
					nreg = sreg;
					/*
					 * -@idx2dm: the member array's address came back in
					 * a0; the add is long data arithmetic, so it is parked
					 * in the data register it was meant for.
					 */
					if (idx2dmflag && c == LEFT && skp->sk_def == ct_bopidx2
						&& ISAREG(sreg) && ISMEMARRI(p))
					{
						oprintf("move.l R%d,R%d\n", sreg, DREG(reg));
						nreg = DREG(reg);
						if (sreg == AREG(0))
							a0live = savea0;
					}
					/*
					 * -@right: the reordered operand landed in CR, so CR
					 * moves up for the operand still to come.
					 */
					if (rightcrflag && c == RIGHT
						&& (skp->sk_def == ct_bopright
							|| skp->sk_def == ct_relright)
						&& DREG(freg) == DREG(nreg))
						freg = nreg + 1;
					/*
					 * -@relvh: a bare call on the right lands in d0, which
					 * is CR, and the left then overwrote it -- cmp.w d0,d0.
					 * Move the result to the register above CR, long, as
					 * ctbop06w does (catclik 0x1493e).
					 */
					else if (relvhflag && c == RIGHT
						&& skp->sk_def == ct_relvh
						&& ISDREG(sreg) && DREG(sreg) == DREG(freg))
					{
						oprintf("move.l R%d,R%d\n", sreg, DREG(freg) + 1);
						nreg = DREG(freg) + 1;
					}
				} else if ((flag & S_AOK) != 0 && ISAREG(sreg))
				{
					freg = sreg;	/* CR is that address register now */
				} else if (sreg != reg)
				{
					/*
					 * result was not in expected register, if remaining sub-tree can be
					 * compiled using the remaining registers, update current and next
					 * registers, saving us the trouble of moving the register.
					 */
					/*
					 * -@relvh: a call does not lend its result register to
					 * the rest of the tree.  The adoption below would let
					 * the sub-tree that landed in d0 keep d0, so the
					 * arithmetic hung off the call is applied there and NR
					 * collapses onto CR -- cmp.w d0,d0.  The original moves
					 * the result out and goes on working in NR, and does it
					 * with a move.l, the same long move ctbop06c and
					 * ctbop06w write out by hand.  By codegen time the node
					 * is FJSR, so gating on CALL alone is inert.
					 *
					 * This is deliberately not narrowed to ct_relvh, the row
					 * the flag exists for: restricting it that way takes
					 * simscrl from 152/0 to 150/38, so the suppression is
					 * wanted at a site where the skeleton being expanded is
					 * some other one.  It stays behind the flag, which no
					 * module takes unless it needs exactly this, and the
					 * right scope is worth pinning down before any module
					 * outside this screen uses it.
					 */
					if (relvhflag
						&& (p->t_op == CALL || p->t_op == NACALL
							|| p->t_op == FJSR)
						&& ISDREG(sreg) && ISDREG(freg))
					{
						oprintf("move.l R%d,R%d\n", sreg, DREG(freg));
					} else if (c == TREE || ((ISDREG(sreg)) && subtrees > 0 &&
									  ((c == LEFT &&
										sucomp(rtp, sreg, 0) <= skp->sk_right &&
										sucomp(rtp, sreg, 1) <= SU_ANY) ||
									   (c == RIGHT &&
										sucomp(ltp, sreg, 0) <= skp->sk_left && sucomp(ltp, sreg, 1) <= SU_ANY))))
					{
						freg = DREG(sreg);
						nreg = freg + 1;
					} else
					{
						outmovr(sreg, DREG(freg), p);
					}
				}
			}
			break;

		case LOFFSET:
		case ROFFSET:
			p = (c == LOFFSET) ? ltp->t_left : rtp->t_left;
			if ((p = coffset(p)) != 0 && (p->t_op != CINT || p->t_value != 0)
				&& !GNEGOFF(p))
				outaexpr(p, A_NOIMMED);
			break;

		case MODSWAP:
			switch (op)
			{
			case LMOD:
			case LEQMOD:
				extf++;
				/* fall through */
			case MOD:
			case EQMOD:
				OUTSWAP(freg);
				break;
			}
			break;
		}
	}
	if (extf && cookie == FORREG && (ISDREG(freg)))
	{
		if (UNSIGN(ltp->t_type) || UNSIGN(rtp->t_type))
		{
			if (yflag)			/* -y: mask, do not swap-clear-swap */
				oprintf("and.l #65535,R%d\n", freg);
			else
				OUTUEXT(freg);
		} else
		{
			OUTEXT(freg);
		}
	}
#ifdef DEBUG
	if (eflag)
		oprintf("ending expand skp=%p\n", skp);
#endif
	a0live = savea0;
	return freg;
}


/*
 * -@rightsu: a load through an address whose address has a subscript that
 * is not a constant somewhere down its chain of adds --
 * `edbufp->eb_mk[n].mk_pos' is INDR(ADD(ADD(ADD(_edbufp, 6), n << 2), 0)),
 * where `edbufp->eb_mk[2].mk_pos' folds to constants all the way down.  The
 * base must be a pointer VALUE: editscr.c's `edbufs[i - 1].eb_size' off the
 * static array's address keeps -@scridx's d3 and its left-first order at
 * 0xfdbe.
 */
/*
 * -@rightsa: isvarelem's static-array twin.  `(lx >> 2) + lists[t].l_top'
 * at 0x26650 and 0x26736 loads the element into d1 first and shifts in d0:
 * move.w 12(a0,d1.w),d1 / move.w -2(a6),d0 / asr.w #2,d0 / add.w d1,d0.
 * Only a word left operand that is itself computed, never a plain load --
 * `lists[t].l_y + lists[t].l_h' beside it keeps -@bopidx's fold.
 */
static int issaelem(P(struct tnode *) tp)
PP(struct tnode *tp;)
{
	register int var = 0;

	if (tp->t_op != INDR || ADDRESSABLE(tp))
		return 0;
	for (tp = tp->t_left; tp->t_op == ADD; tp = tp->t_left)
		if (tp->t_right->t_op != CINT && tp->t_right->t_op != CLONG)
			var = 1;
	return var && ISSTATICADDR(tp);
}

static int isvarelem(P(struct tnode *) tp)
PP(struct tnode *tp;)
{
	register int var = 0;

	if (tp->t_op != INDR || ADDRESSABLE(tp))
		return 0;
	for (tp = tp->t_left; tp->t_op == ADD; tp = tp->t_left)
		if (tp->t_right->t_op != CINT && tp->t_right->t_op != CLONG)
			var = 1;
	return var && tp->t_op == SYMBOL && LONGORPTR(tp->t_type);
}


/*
 * skelmatch - sub-tree type matching for match
 * This checks a subtree for type compatibility in match.
 */
static int skelmatch(P(struct tnode *) tp, P(int) skinfo)
PP(struct tnode *tp;)
PP(int skinfo;)
{
	register short type, unsignf;
	register int isconstant;
	register short stype;

	if (tp->t_su > skinfo || ((skinfo & T_INDR) && tp->t_op != INDR))
		return FALSE;
	stype = SK_TYPE(skinfo);
	type = tp->t_type;
	if (ISFUNCTION(type))
		type = BTYPE(type);
	if ((unsignf = UNSIGN(type)) != 0)
		type = BASETYPE(type);
	isconstant = FALSE;

	switch (tp->t_op)
	{
	case CFLOAT:
	case CLONG:
		if (tp->t_su > SU_CONST)
			break;
		/* fall through */
	case CINT:
		isconstant++;
		break;
	}
	switch (stype)
	{
	case T_CHAR:
		return type == CHAR;

	case T_ANY:						/* either short or char */
		if (type == CHAR)
			return TRUE;
		/* fall through */
	case T_INT:
		return type == INT || isconstant;

	case T_UNSN:
	case T_UANY:
	case T_UCHAR:
	case T_ULONG:
		return unsignf;

	case T_LONG:
		return LONGORPTR(type);

	case T_FLOAT:
		return ISFLOAT(type);

	default:
		error("skelmatch type: 0x%x", stype);
		return FALSE;
	}
}


/*
 * match - try to match expression tree with code skeleton
 *		Given the expression tree, tries to match the given tree with
 *		the appropriate code skeleton.  The code skeleton list is
 *		gotten from the root operator and the cookie value.  The code
 *		skeleton list is then searched, checking the Sethy-Ullman numbers
 *		of the sub-trees against the Sethy-Ullman numbers in the code
 *		skeleton list.  If the Sethy-Ullman numbers are OK, then the
 *		left and right sub-trees are checked for compatibility, e.g.
 *		integer pointers, etc.  If a match is found, the code skeleton
 *		list pointer is returned.
 * returns ptr to code skeleton, or 0 if no skeleton
 */
const struct skeleton *match(P(struct tnode *) tp, P(int) cookie, P(int) reg)
PP(struct tnode *tp;)						/* pointer to tree */
PP(int cookie;)								/* goal for code expansion */
PP(int reg;)								/* register to use */
{
	register const struct skeleton *skp;
	register short op, bop;
	register short i;
	register struct tnode *ltp, *rtp;

#ifdef DEBUG
	if (mflag)
		oprintf("match op=%d bop=%d cookie=%d reg=%d\n", tp->t_op, BINOP(tp->t_op), cookie, reg);
#endif
	rtp = 0;
	PUTEXPR(mflag, "match", tp);
	if ((op = tp->t_op) >= LCGENOP)
		return 0;
	if (LEAFOP(op))
		ltp = tp;
	else
		ltp = tp->t_left;
	if ((bop = BINOP(op)) != 0)
	{
		rtp = tp->t_right;
		if (CONVOP(ltp->t_op))
		{
			/*
			 * -5: the long twin of -X.  Stripping the conversion off the
			 * left leaves a plain word symbol, so fc_rel falls to ctbop08
			 * and the call's result goes through the stack; kept, the left
			 * is SU_EASY|T_LONG and ct_bopreg renders the original's
			 * move.l d0,d1 / cmp.l d1,d0.  cskels.c's comment on the -X
			 * rows documents the identical hole for the word case.
			 */
			if (op != LSH && !CONVOP(rtp->t_op)
				&& !(fiveflag && (rtp->t_op == CALL || rtp->t_op == NACALL)
					 && LONGORPTR(rtp->t_type))
				&& cookie != FORSTACK && cookie != FORSP && cookie != FORCREG
				&& !(keepltoiflag && RELOP(op) && ltp->t_op == LONG2I))
			{
				if (!(UNSIGN(ltp->t_left->t_type)) || op == ASSIGN)
				{
					tp->t_left = ltp->t_left;
					if ((skp = match(tp, cookie, reg)) != NULL)
						return skp;
					tp->t_left = ltp;
				}
			}
		} else if (CONVOP(rtp->t_op))
		{
			/*
			 * -3: offer the operand under the conversion to the skeleton
			 * even when it is unsigned.  The stock guard strips an INT2L
			 * only over a signed operand, so a UWORD one is expanded as a
			 * conversion sub-tree of its own -- ctitl02v, which renders
			 * into CR -- while a WORD one is absorbed by the operator's own
			 * row.  That is why linewds lands in a temporary where curplan
			 * lands in the -P scratch register, for the same expression
			 * shape.  BASETYPE folds UNSIGNED to INT, so the existing rows
			 * match the stripped operand without changes.
			 */
			/*
			 * -@keepltoi: the same for a subtract, `w - (WORD)(p - q)' --
			 * move.w w,d0 / move.l p,d1 / sub.l q,d1 / sub.w d1,d0 at
			 * 0x105ca -- and, in the left arm above, for a relational's
			 * left operand: `(WORD)(edend - edbase) >= edbufp->eb_size' is
			 * cmp.w 4(a0),d0 at 0x101ba.
			 */
			/*
			 * -@relltoi: `w >= (WORD)(p - q)' compares words.  Stripping
			 * the LONG2I lets a mixed int/long row widen the left with
			 * ext.l and compare long; the original computes the long, keeps
			 * its low word and emits cmp.w -- oplab at 0x184a6.
			 */
			if ((!(UNSIGN(rtp->t_left->t_type)) || op == ASSIGN || threeflag)
				&& !(relltoiflag && RELOP(op) && rtp->t_op == LONG2I)
				&& !(keepltoiflag && op == SUB && rtp->t_op == LONG2I)
				/*
				 * -@asgltoi: `l = (WORD)(p - q)' widens the word it kept.
				 * Stripping INT2L and then LONG2I left a plain long store;
				 * the original computes the long, keeps it as a word and
				 * extends it back -- sub.l a0,d0 / ext.l d0 at 0x6894 and
				 * 0x68f0, wrtbatl turning tr_pc and tr_seg[] into offsets.
				 */
				&& !(asgltoiflag && op == ASSIGN && rtp->t_op == INT2L
					 && rtp->t_left->t_op == LONG2I))
			{
				tp->t_right = rtp->t_left;
				if ((skp = match(tp, cookie, reg)) != 0)
					return skp;
				tp->t_right = rtp;
			}
		}
	}

	switch (cookie)
	{
	case FORCC:
		i = 3;
		break;

	case FOREFF:
		i = 2;
		break;

	case FORSTACK:
	case FORSP:
		if (pflag && bop)
		{
			/*
			 * -p: the newer revision never works on (sp) in place.  It
			 * computes into a data register and lets fixresult() push, 31
			 * times below 0x2f3e0; the 28 sites that add to (sp) -- 27
			 * addi.l and one addq.l -- are every one of them above it.
			 */
			return 0;
		}
		if (rflag && bop && !ADDRESSABLE(ltp))
		{
			/* The stack skeletons work on (sp) in place, and the original
			   does use them -- OMEGA.PRG pushes the address of a local that
			   way 27 times, move.l %fp,(sp) then addi.l #off,(sp).  What it
			   will not do is drive one from a hard left operand: for a
			   function call it evaluates into a register instead and lets
			   the caller's fixresult() push.  So the test is the operand
			   class, not the cookie. */
			return 0;
		}
		i = 4;
		break;

	case FORREG:
		i = 5;
		break;

	default:
		error("match cookie=%d\n", cookie);
		return 0;
	}
#ifdef DEBUG
	if (mflag)
		oprintf("match op=%d i=%d ", op, i);
#endif
	if ((i = optab[op][i]) == 0)
	{
#ifdef DEBUG
		if (mflag)
			oprintf("no codeskel\n");
#endif
		return 0;
	}
	skp = codeskels[i];
#ifdef DEBUG
	if (mflag)
		oprintf("codeskels[%d]=%p\n", i, skp);
#endif
#ifdef DEBUG
	if (mflag)
	{
		oprintf("match LEFT ");
		puttsu(ltp);
		if (bop)
		{
			oprintf(" RIGHT ");
			puttsu(rtp);
		}
		oputchar('\n');
	}
#endif
	for (; skp->sk_left != 0; skp++)
	{
		if ((skp->sk_def == ct_relchar || skp->sk_def == ct_bophard) && !vflag)
			continue;			/* these two rows are Origin's, not the kit's */
		if (skp->sk_def == ct_eqbyte && !eqbyteflag)
			continue;			/* -@eqbyte */
		if (skp->sk_def == ct_ldzchar && bconstflag)
			continue;			/* -@bconst: a char zero is clr.b, not clr */
		/*
		 * -@memarr: a pointer's member array is an address a lea leaves in
		 * an address register too, so this row applies to it as well -- the
		 * register the lea left it in is the source of the move to memory,
		 * with no data register in between.  ISARRBASE is false without
		 * -@memarr/-@memarra, so this arm belongs to them.
		 */
		if (skp->sk_def == ct_asgaddr
			&& !(pflag && (ISFRAMEADDR(rtp) || ISARRBASE(rtp))))
			continue;			/* only a lea has an address register to keep */
		if (skp->sk_def == ct_helpmulk
			&& !(zflag && bop && (op == LMULT || op == LEQMULT)
				 && (rtp->t_op == CINT || rtp->t_op == CLONG)))
			continue;			/* the constant-multiplier head */
		if (skp->sk_def == ct_helpmul
			&& !(zflag && (op == LMULT || op == LEQMULT)))
			continue;			/* only the helpers that drop a slot themselves */
		if (skp->sk_def == ct_asgcall && !(pflag && idxframe(ltp)))
			continue;			/* an indexed frame destination, value in a register */
		if (skp->sk_def == ct_eqidx && !(uflag && pflag && idxframe(ltp)))
			continue;			/* an indexed destination, and only for op= */
		if (skp->sk_def == ct_eqscrl
			&& !(eqscrlflag && (rtp->t_op == INT2L
								|| BASETYPE(rtp->t_type) == INT
								|| BASETYPE(rtp->t_type) == UNSIGNED)))
			continue;			/* -@eqscrl */
		if (skp->sk_def == ct_divexl && !divexlflag)
			continue;			/* -@divexl: ext.l after the right operand */
		if (skp->sk_def == ct_eqopadr && !eqopadrflag)
			continue;			/* -@eqopadr: the right operand stays in place */
		if (skp->sk_def == ct_eqopadl && !eqopadlflag)
			continue;			/* -@eqopadl: the same for a long destination */
		if (skp->sk_def == ct_asgextl && !extlastflag)
			continue;			/* -@extlast: widen after the pointer */
		if (skp->sk_def == ct_eqopwrd && !Uflag)
			continue;			/* the same, for a word destination */
		if (skp->sk_def == ct_eqopreg && !Uflag)
			continue;			/* the register form of the indexed op= */
		if (skp->sk_def == ct_eqload
			&& !(uflag && op != POSTINC && op != POSTDEC
				 && op != PREINC && op != PREDEC))
			continue;			/* ++ and -- stay in place; op= does not */
		if ((skp->sk_def == ct_addzchr || skp->sk_def == ct_addzero)
			&& addkflag)
			continue;			/* -@addk: x + 0 adds the zero */
		if (skp->sk_def == ct_bopidx2r
			&& !(idx2drflag && bop && op == ADD && LONGORPTR(ltp->t_type)
				 && ltp->t_op == ADD && ISARRBASE(ltp->t_left)
				 && ltp->t_right->t_op != CINT
				 && (rtp->t_op == INT2L || ISWORDSHFT(rtp))
				 && rtp->t_left->t_op == INDR)
			/*
			 * -@idx2dmr: -@idx2dr for a member array's element, t[i].m[j]
			 * with a column that is itself a loaded element -- the column
			 * first, into CR, then the member array's lea with the row in
			 * NR, then the add: move.b 0(a0,d0.w),d0 / ext.w d0 / asl.w
			 * #2,d0 / move i,d1 / muls #76,d1 / lea _parts,a0 / lea
			 * 10(a0,d1.w),a0 / ext.l d0 / add.l a0,d0 at 0xa682, and the
			 * same at 0xa82c and 0xab7c.  -@idx2dm's plain column keeps
			 * the member array first.
			 */
			&& !(idx2dmrflag && bop && op == ADD && ISMEMARRI(ltp)
				 && (rtp->t_op == INT2L || ISWORDSHFT(rtp))
				 && rtp->t_left->t_op == INDR))
			continue;			/* -@idx2dr: only a column that is itself a
						   loaded element goes first -- tlbread.c's
						   toffset[g][i - 1] keeps the row first */
		if (skp->sk_def == ct_bopidx2
			&& !((idx2dflag && bop && LONGORPTR(ltp->t_type)
				 && ltp->t_op == ADD
				 && ((ISARRBASE(ltp->t_left)
					  && ltp->t_right->t_op != CINT)
					 || (memvalflag && ISMEMVAL(ltp)))
				 && (ISWORDIDX(rtp)
					 || ((memvalflag || ISARRBASE(ltp->t_left))
						 && (ISWORDSHFT(rtp)
										|| ISWORDMULT(rtp)))))
				/* -@mulglob: canon.c's power2() rewrites a multiply by a
				   power of two into LSH before this test is reached, so a
				   CONSTANT multiplier never satisfies ISWORDMULT.  The
				   shifted form is the same shape and takes the same row. */
				|| (idx2dmflag && bop && op == ADD
					&& LONGORPTR(ltp->t_type) && ISMEMARRI(ltp)
					&& rtp->t_op != CINT && memcol(rtp))
				|| (mulglobflag && bop
					&& (ISWORDMULT(ltp) || ISWORDSHFT(ltp))
					&& !ADDRESSABLE(ltp) && ISGLOBIDX(rtp))))
			continue;			/* -@idx2d: only a[i][j]'s outer add.
						   -@mulglob: the same body for a word
						   multiply added to one element of an array
						   member reached through a global pointer --
						   -@globidx's operand, on the right.  The
						   product takes NR and the element the
						   accumulator, so the add reads NR,CR with
						   the multiply still emitted first. */
		/*
		 * -@adrleft: &staticarr[i] where the address itself is the value.
		 * ct_bopaddr makes the subscript the accumulator and adds the lea's
		 * address register into it; the other revision loads the base into
		 * the accumulator first and gives the subscript NR --
		 * lea _edwins,a0 / move.l a0,d0 / move n,d1 / muls #22,d1 /
		 * ext.l d1 / add.l d1,d0, winset at 0x0ff1a.  The image has three of
		 * this shape -- 0x0ff1a, 0x10ada (edbufp = &edbufs[n] in edsel) and
		 * 0x10b72 -- against 47 `lea abs.l,a0 / ext.l d0 / add.l a0,d0',
		 * so it is a per-module property and off by default.
		 */
		if ((skp->sk_def == ct_bopaddr || skp->sk_def == ct_bopadrh)
			&& adrleftflag && ISSTATICADDR(ltp))
			continue;
		if (skp->sk_def == ct_bopaddr
			/*
			 * -q was incidental to the modules this row was derived from,
			 * and requiring it makes two rules that a single module can
			 * need both of mutually exclusive: -q also turns on
			 * ct_bopright's constant-left arm, which is unconditional, and
			 * that flips `8057 + i * 4' to evaluate the shift first where
			 * the original loads the constant.  Dropping -q here costs
			 * nothing measurable -- see the corpus and object checks.
			 */
			&& !(pflag && (adrmemflag ? ISBASEADDR(ltp) : ISARRBASE(ltp))
				 && (ISWORDMULT(rtp) || ISWORDSHFT(rtp) || ISWORDIDX(rtp))))
			continue;			/* and only where the left operand is a lea:
						   a static array's is as much a lea as a
						   frame one's, and a char array's index
						   carries no MULT to scale it */
		/*
		 * -@relmask, the zero row.  The flag already says that a -Y byte
		 * mask standing as a relational's left operand is compared rather
		 * than believed: -K renders such a compare cmp.w and not cmpi.w.
		 * Against zero the same mask is not believed either -- the two rows
		 * below branch on the mask's own flags, or on -M reload and tst,
		 * and the original writes cmp.w #0,Dn.  All three sites in
		 * OMEGA.PRG are `and.w #255,Dn' feeding cmp.w #0,Dn (0x1cfe8,
		 * 0x1d05a, 0x1d342) and there is no and.w #255 feeding a bare
		 * branch or a tst anywhere in the text, so the mask never stands
		 * for its own condition codes.  Skipping the zero rows here drops
		 * the compare through to the immediate row that #171 and #254
		 * already take.
		 */
		if ((skp->sk_def == ct_relzcc || skp->sk_def == ct_relzero)
			&& relmaskflag && YMASK(ltp) && bop && RELOP(op))
			continue;
		if (skp->sk_def == ct_relzero
			&& !(Mflag && (op >= GREAT && op <= LESSEQ
						   || (relzcallflag && (op == EQUALS || op == NEQUALS)
							   && ltp->t_op == ASSIGN
							   && (ltp->t_right->t_op == CALL
								   || ltp->t_right->t_op == NACALL))))
			/*
			 * -@relzbop: a bare `if (x & MASK)' branches on the and's own
			 * flags -- 150 of the image's 156 and-immediate-then-branch
			 * sites do -- but `(x & MASK) != 0' builds a relational and
			 * reloads.  ISASGOP is excluded so this does not overlap
			 * -@relzcall, and ADDRESSABLE so a leaf like `butword == 0'
			 * keeps its tst in memory.
			 */
			&& !(relzbopflag && (op == EQUALS || op == NEQUALS)
				 && BINOP(ltp->t_op) && !RELOP(ltp->t_op)
				 && !ISASGOP(ltp->t_op) && !ADDRESSABLE(ltp)))
			continue;			/* ordered only: equality may use the flags --
						   -@relzcall: except where the value is a
						   call's result stored into a variable */
		if (skp->sk_def == ct_relreg
			&& !(Mflag && bop && (rtp->t_sc == REGISTER || relregmflag)))
			continue;			/* the register-to-register half --
						   -@relregm: and the memory right operand
						   too, which ct_relmove renders the other
						   way round */
		if (skp->sk_def == ct_relmove
			&& !(Mflag && bop && rtp->t_sc != REGISTER))
			continue;			/* and only for a real memory operand:
						   two register variables compared with
						   each other are a separate question */
		if (skp->sk_def == ct_relrimm
			&& !(Kflag && bop && ltp->t_sc == REGISTER
				 && (rtp->t_op == CINT || rtp->t_op == CLONG)))
			continue;			/* a register variable, any comparison */
		/*
		 * -@usizeof reaches here too: an unsigned immediate -- what c068 -S
		 * makes of sizeof -- is compared with cmp.w #k,Dn and not cmpi, the
		 * same split the in-place arm below already carries.  0x1f016 has
		 * both inside one function: sizeof against cmp at 0x1f048 and
		 * 0x1f134, plain literals against cmpi at 0x1f06c, 0x1f0ac and
		 * 0x1f222.
		 */
		if (skp->sk_def == ct_relext
			&& !(relextflag && Kflag && bop && RELOP(op)
				 && (rtp->t_op == CINT || rtp->t_op == CLONG)))
			continue;			/* -@relext: a promoted computed char */
		if (skp->sk_def == ct_relimm
			&& !(Kflag && bop && RELOP(op)
				 && (rtp->t_op == CINT || rtp->t_op == CLONG)
				 && !(usizeofflag && UNSIGN(rtp->t_type))
				 && !(relmaskflag && YMASK(ltp))
				 /*
				  * -@relcasg: a char assignment's value, widened after
				  * the store, is compared the way -E's promoted char
				  * loads are -- with cmp.  if ((varmap[idx] = numlbl++)
				  * >= 32) at 0x6c84 is move.b d0,0(a0,d1.w) / ext.w d0 /
				  * cmp.w #32,d0.
				  */
				 && !(relcasgflag && ltp->t_op == ASSIGN
					  && BASETYPE(ltp->t_left->t_type) == CHAR)))
			continue;			/* only an immediate, and only a relational */
		if (skp->sk_def == ct_rellidx
			&& !(Iflag && idxtstflag && bop && RELOP(op)
				 && (rtp->t_op == CLONG || rtp->t_op == DCLONG)))
			continue;			/* -I -@idxtst: ct_rellong's indexed twin */
		if (skp->sk_def == ct_rellong
			&& !(Iflag && bop
				 && (rtp->t_op == CLONG || rtp->t_op == DCLONG)))
			continue;			/* only a long constant: the row renders the
						   right operand in place, and memory
						   against memory is not an instruction */
		if (skp->sk_def == ct_relzasg
			&& !(relzasgflag && bop && RELOP(op) && ltp->t_op == ASSIGN
				 && BASETYPE(ltp->t_left->t_type) == CHAR))
			continue;			/* -@relzasg: only a char assignment */
		if (skp->sk_def == ct_relzext
			&& !(relzextflag && bop && RELOP(op) && ltp->t_op == TOCHAR
				 && ltp->t_left->t_op == ASSIGN))
			continue;			/* -@relzext: only (BYTE)(w = c) against zero */
		if (skp->sk_def == ct_relzchar && !Eflag)
			continue;			/* a char against zero promotes too */
		if (skp->sk_def == ct_relprom && !Eflag)
			continue;			/* only the newer cluster promotes */
		/*
		 * -@relpchr: and it promotes a char only.  The T_INDR row is typed
		 * T_ANY, so under -E an int through a pointer is loaded before it is
		 * compared too; the original compares that in place --
		 * cmpi.w #1,2(a0) for p[1] != 1 at 0x6eaa.
		 */
		if (skp->sk_def == ct_relprom && relpchrflag
			&& BASETYPE(ltp->t_type) != CHAR)
			continue;
		if (skp->sk_def == ct_relmdef
			&& !(mdeferflag && Jflag && bop && YMASKAND(ltp)))
			continue;			/* -@mdefer: the mask after the address */
		if (skp->sk_def == ct_asgmdefb
			&& !(mdefbflag && mdeferflag && rtp != NULL && YMASKAND(rtp)
				 && BASETYPE(ltp->t_type) == CHAR))
			continue;			/* -@mdefb: the byte store, value wanted */
		if (skp->sk_def == ct_asgmdef
			&& !(mdeferflag && rtp != NULL && YMASKAND(rtp)
				 && BASETYPE(ltp->t_type) == INT))
			continue;			/* -@mdefer: the store's twin */
		if (skp->sk_def == ct_relmem && !Jflag)
			continue;			/* the in-place form of the indirect compare */
		/*
		 * -@usizeof: an unsigned comparison against an immediate is not
		 * done in place.  `i < sizeof x' takes this row and renders
		 * cmpi.w #k,d(a6); the original loads the left operand and
		 * writes cmp.w #k,d0, which is the ctbop05 row further down,
		 * and branches bcc.  A signed `i < 2' keeps the in-place form,
		 * so the two coexist inside one function -- 0x2198c against
		 * 0x219d4.  Pairs with c068 -S, which types sizeof unsigned;
		 * with sizeof an int no constant here is unsigned and the flag
		 * is inert.
		 */
		if (skp->sk_def == ct_relinpl && usizeofflag && bop && RELOP(op)
			&& (rtp->t_op == CINT || rtp->t_op == CLONG)
			&& UNSIGN(rtp->t_type))
			continue;
		if (skp->sk_def == ct_relcidx && !(relcidxflag && vflag))
			continue;			/* -@relcidx: the char compare's indexed operand */
		/*
		 * -@memarra reaches ct_relidx too: a field of a member array's
		 * element on the right is one lea away, and the original compares
		 * it in place -- lea 6(a0,d1.w),a0 / cmp.w 4(a0),d0 at 0x12b50 --
		 * while a plain indexed element in the same function is loaded
		 * first under -@right (0x12b9a).
		 */
		if (skp->sk_def == ct_relidx && !(cmpidxflag && Jflag)
			&& !(memarraflag && bop && rtp->t_op == INDR
				 && rtp->t_left->t_op == ADD
				 && rtp->t_left->t_right->t_op == CINT
				 && (ISMEMARRI(rtp->t_left->t_left)
					 || ISMEMARR(rtp->t_left->t_left))))
			continue;			/* and only where it is an indexed element */
		if (skp->sk_def == ct_submem
			&& !(submemflag && pflag && bop && op == SUB && ISMEMVAL(rtp)))
			continue;			/* -@submem: a member-array address subtracted */
		if (skp->sk_def == ct_bopsub
			&& !(subsymflag && pflag && bop && op == SUB
				 && rtp->t_op == ADDR
				 && (rtp->t_left->t_sc == EXTERNAL
					 || rtp->t_left->t_sc == STATIC)))
			continue;			/* -@subsym: a long subtract's static address */
		if (skp->sk_def == ct_bopsym
			&& !(pflag && bop && rtp->t_op == ADDR
				 && (rtp->t_left->t_sc == EXTERNAL
					 || rtp->t_left->t_sc == STATIC)))
			continue;			/* only a static's or function's address */
		/*
		 * -@bopauto: the same rule for a FRAME object's address.  A local
		 * array's address as the right operand of a long compare is a lea,
		 * which scores SU_EASY rather than the SU_ADDR a static's address
		 * gets, so ct_bopsym's row cannot reach it; this is that row at
		 * SU_EASY.  The original compares against the lea's address
		 * register directly -- lea -50(a6),a0 / cmp.l a0,d0 at 0x1222a,
		 * the only `lea d(a6),An' feeding a `cmp.l An,Dn' in OMEGA.PRG,
		 * and the copy-through-a-data-register shape stands nowhere.
		 */
		if (skp->sk_def == ct_subfrm
			&& !(subautoflag && pflag && bop && op == SUB
				 && rtp->t_op == ADDR && rtp->t_left->t_op == SYMBOL
				 && rtp->t_left->t_sc == REGOFF))
			continue;			/* -@subauto: a long subtract's frame address */
		if (skp->sk_def == ct_bopfrm
			&& !(bopautoflag && pflag && bop && rtp->t_op == ADDR
				 && rtp->t_left->t_sc == REGOFF))
			continue;			/* only a frame object's address */
		if (skp->sk_def == ct_shfcals
			&& !(bop && DREG(reg) == DREG(0)
				 && (rtp->t_op == CALL || rtp->t_op == NACALL)
				 && hascall(ltp)))
			continue;			/* both the value and the count make calls */
		if (skp->sk_def == ct_shfcall
			&& !(bop && DREG(reg) == DREG(0)
				 && (rtp->t_op == CALL || rtp->t_op == NACALL)
				 && !hascall(ltp)))
			continue;			/* a shift counted by a bare call */
		if (skp->sk_def == ct_shfcalr
			&& !(bop && DREG(reg) != DREG(0)
				 && (rtp->t_op == CALL || rtp->t_op == NACALL)))
			continue;			/* the same, left not addressable, CR above d0 */
		if (skp->sk_def == ct_eqshcall
			&& !(bop && (rtp->t_op == CALL || rtp->t_op == NACALL)))
			continue;			/* only a call, which is the broken case */
		if (skp->sk_def == ct_bopcall
			&& !(Xflag && bop
				 && (rtp->t_op == CALL || rtp->t_op == NACALL)))
			continue;			/* only a call, which is what the nine are --
						   NACALL as well as CALL, since the ones
						   that turned this up take no arguments */
		if (skp->sk_def == ct_bopaddc
			&& !(bopaddcflag && bop
				 && (rtp->t_op == CALL || rtp->t_op == NACALL)
				 && ltp->t_op == ADD && ADDRESSABLE(ltp->t_left)
				 && ltp->t_right->t_op == CINT))
			continue;			/* -@bopaddc: ct_bopcall with the left operand
						   an addressable value plus a constant */
		if (skp->sk_def == ct_bopglobi
			&& !(globidxflag && bop && ISGLOBIDX(ltp)
				 && (rtp->t_op == CALL || rtp->t_op == NACALL)))
			continue;			/* -@globidx: ct_bopcall with the left operand
						   one element of an array member reached
						   through a global pointer */
		if (skp->sk_def == ct_shfvh
			&& !(shfvhflag && !ADDRESSABLE(ltp) && !ADDRESSABLE(rtp)
				 && BINOP(rtp->t_op) && ADDRESSABLE(rtp->t_left)
				 && (rtp->t_right->t_op == CALL || rtp->t_right->t_op == NACALL)
				 && DREG(reg) + 2 <= HICREG))
			continue;			/* -@shfvh: k - f() as a shift count */
		if (skp->sk_def == ct_suhvk
			&& !(suhardflag && bopvhflag && bop && ltp->t_su == SU_EASY
				 && !ADDRESSABLE(rtp) && BINOP(rtp->t_op)
				 && (rtp->t_left->t_op == CALL || rtp->t_left->t_op == NACALL)
				 && ADDRESSABLE(rtp->t_right)))
			continue;			/* -@suhard: an easy left, k * n + (f() >> 1) */
		if (skp->sk_def == ct_suhcl
			&& !(suhardflag && bopvhflag && bop && ltp->t_su == SU_EASY
				 && (rtp->t_op == CALL || rtp->t_op == NACALL)))
			continue;			/* -@suhard: an easy left, k * n + f() */
		if (skp->sk_def == ct_bopvhk
			&& !(bopvhkflag && bop && ltp->t_op == CINT
				 && !ADDRESSABLE(rtp) && BINOP(rtp->t_op)
				 && (rtp->t_left->t_op == CALL || rtp->t_left->t_op == NACALL)
				 && ADDRESSABLE(rtp->t_right)))
			continue;			/* -@bopvhk: k - f() * n */
		if (skp->sk_def == ct_bopregw && !bopvhflag)
			continue;			/* -@bopvh: ct_bopreg's word twin */
		if (skp->sk_def == ct_bopvhc
			&& !(bopvhflag && bop && !ADDRESSABLE(rtp) && BINOP(rtp->t_op)
				 && (rtp->t_left->t_op == CALL || rtp->t_left->t_op == NACALL)
				 && ADDRESSABLE(rtp->t_right)))
			continue;			/* -@bopvh: a call with arithmetic on it */
		if (skp->sk_def == ct_bopnr
			&& !(bopnrflag && bop && !ADDRESSABLE(ltp) && !ADDRESSABLE(rtp)))
			continue;
		if (skp->sk_def == ct_bopnrv
			&& !((bopnrflag || bopnrvflag) && bop
				 && ADDRESSABLE(ltp) && !ADDRESSABLE(rtp)))
			continue;
		if (skp->sk_def == ct_bopadrh
			&& !(adrnrflag && pflag && ISARRBASE(ltp) && !ADDRESSABLE(rtp)
				 && (ISWORDMULT(rtp) || ISWORDSHFT(rtp) || ISWORDIDX(rtp))))
			continue;			/* -@adrnr: ct_bopaddr, hard subscript */
		if (skp->sk_def == ct_bopvhcl
			&& !(bopvhflag && bop
				 && (rtp->t_op == CALL || rtp->t_op == NACALL)))
			continue;			/* -@bopvh: a bare call on the right */
		if (skp->sk_def == ct_muldivr
			&& !(muldivrflag && bop && DREG(reg) == DREG(0)
				 && (ltp->t_op == CINT) && !ADDRESSABLE(rtp)
				 && (rtp->t_op == DIV || rtp->t_op == MOD)
				 && (rtp->t_right->t_op == CALL || rtp->t_right->t_op == NACALL)
				 && ADDRESSABLE(rtp->t_left)))
			continue;			/* -@muldivr: k * (x / f()) */
		if (skp->sk_def == ct_mulhard
			&& !(mulhardflag && bop && !ADDRESSABLE(ltp) && !hascall(ltp)
				 && !LONGORPTR(ltp->t_type) && !LONGORPTR(rtp->t_type)
				 && (rtp->t_op == DIV || rtp->t_op == MOD)
				 && (rtp->t_right->t_op == CALL || rtp->t_right->t_op == NACALL)
				 && ADDRESSABLE(rtp->t_left)))
			continue;			/* -@mulhard: hard left, calling divisor */
		if (skp->sk_def == ct_reldefer
			&& !(reldeferflag && bop && RELOP(op)
				 && BASETYPE(ltp->t_type) == CHAR && ADDRESSABLE(ltp)
				 && BASETYPE(rtp->t_type) == INT && !ADDRESSABLE(rtp)))
			continue;			/* -@reldefer: char left, computed word right */
		if (skp->sk_def == ct_reldefh
			&& !(reldefhflag && bop && RELOP(op)
				 && BASETYPE(ltp->t_type) == CHAR
				 && BASETYPE(rtp->t_type) == INT && rtp->t_op == ASSIGN
				 && (rtp->t_right->t_op == CALL || rtp->t_right->t_op == NACALL)
				 && ADDRESSABLE(rtp->t_left)))
			continue;			/* -@reldefh: char left, v = f() right */
		if (skp->sk_def == ct_mulcallv
			&& !(mulvhflag && bop && !ADDRESSABLE(rtp) && BINOP(rtp->t_op)
				 && (rtp->t_left->t_op == CALL || rtp->t_left->t_op == NACALL)
				 && ADDRESSABLE(rtp->t_right)))
			continue;			/* -@mulvh: a call with arithmetic, easy left */
		if (skp->sk_def == ct_addzvh
			&& !(addzvhflag && bop && op == ADD && ltp->t_op == CLONG
				 && rtp->t_op == ADD && rtp->t_left->t_op == CLONG
				 && rtp->t_right->t_su == SU_VHARD
				 && DREG(reg) == DREG(0)))
			continue;			/* -@addzvh: k + (k + hard) */
		if (skp->sk_def == ct_idxl3
			&& !(idxl3flag && bop && op == ADD && LONGORPTR(tp->t_type)
				 && (ltp->t_op == INT2L || ltp->t_op == CLONG)
				 && rtp->t_op == ADD && LONGORPTR(rtp->t_type)
				 && (rtp->t_left->t_op == LMULT || rtp->t_left->t_op == CLONG)
				 && rtp->t_right->t_su == SU_VHARD))
			continue;			/* -@idxl3: c + (r * k + hard) */
		if (skp->sk_def == ct_pstext
			&& !(pstextflag && (op == POSTINC || op == POSTDEC)
				 && BASETYPE(ltp->t_type) == CHAR
				 && BASETYPE(tp->t_type) == INT && cookie != FOREFF))
			continue;			/* -@pstext: widen a char x++ used as a word */
		if (skp->sk_def == ct_bopreg && !qflag)
			continue;			/* two hard operands, kept in registers */
		if (skp->sk_def == ct_bopregl
			&& !(bopvhlflag && qflag && bop
				 && (rtp->t_op == CALL || rtp->t_op == NACALL)))
			continue;			/* -@bopvhl: ct_bopreg's long twin */
		if (skp->sk_def == ct_bopidx && !bopidxflag)
			continue;			/* -@bopidx: the indexed operand folds in */
		if (skp->sk_def == ct_bopidxl
			&& !(bopidxlflag && bop && rtp->t_op == INDR
				 && rtp->t_left->t_op == ADD
				 && (ISBASEADDR(rtp->t_left->t_left)
					 || ISBASEADDR(rtp->t_left->t_right))))
			continue;			/* -@bopidxl: the same at long width */
		if (skp->sk_def == ct_eqopidx && !eqopidxflag)
			continue;			/* -@eqopidx: the same, for op= */
		if (skp->sk_def == ct_relright
			&& !(rightflag && qflag && bop && rtp->t_op != QMARK
				 && ADDRESSABLE(ltp) && !ADDRESSABLE(rtp)))
			continue;			/* -@right, the relational half */
		if (skp->sk_def == ct_relnr
			&& !(relnrflag && bop && !ADDRESSABLE(ltp) && !ADDRESSABLE(rtp)))
			continue;			/* -@relnr: both operands hard */
		if (skp->sk_def == ct_relcnr
			&& !(relnrflag && bop && !ADDRESSABLE(ltp) && !ADDRESSABLE(rtp)))
			continue;			/* -@relnr: both operands hard, at char width */
		if (skp->sk_def == ct_relvh
			&& !(relvhflag && bop && !ADDRESSABLE(rtp)))
			continue;			/* -@relvh: a hard right operand */
		if (skp->sk_def == ct_relld
			&& !(relldflag && bop && RELOP(op)
				 && !ADDRESSABLE(ltp) && ADDRESSABLE(rtp)
				 && rtp->t_op == SYMBOL && rtp->t_sc != REGISTER))
			continue;			/* -@relld: an addressable right operand is
						   loaded rather than compared in place */
		if (skp->sk_def == ct_bopright
			&& !(qflag && !(rightflag && rtp->t_op == QMARK)
				/* -@leftmd: a constant left operand against a word multiply,
				   divide or modulo that makes no call still goes first --
				   move #4,d0 / move -2(a6),d1 / divs #4,d1 / swap d1 /
				   sub d1,d0, the editor's tab stop, at 0x10a2c, 0x11590,
				   0x11956 and 0x12a70.  With a call inside, the right is
				   first: 0xe5a8. */
				/* -@leftsh: the same for a shift or an and -- dlgbtn's
				   4000 + (c2 >> 1) and 9 | di_color & 0xf0 at 0xc624, 0xc6b2 */
				&& !((leftmdflag || leftshflag) && bop
					 && (ltp->t_op == CINT || ltp->t_op == CLONG)
					 && !LONGORPTR(rtp->t_type)
					 && ((leftmdflag && (rtp->t_op == MULT || rtp->t_op == DIV
						 || rtp->t_op == MOD))
						 || (leftshflag && (rtp->t_op == RSH
							|| rtp->t_op == LSH || rtp->t_op == AND)))
					 && !hascall(rtp))
				&& ((ltp->t_op == CINT || ltp->t_op == CLONG)
				|| (rightflag && ADDRESSABLE(ltp) && !ADDRESSABLE(rtp)
					&& !(leaidxflag && bopidxflag && ISLEAMEMK(rtp)))
				/* -@rightma: a member-array lea on the left and a plain word
				   load on the right -- the load comes first, into d1.  doscan's
				   `scantbl + 80 + *(WORD *)(...)' at 0x18ffc.  Narrowed to a plain
				   load: a wider gate broke branch.c's &curtnk->tr_mem[ofs & 0x7fff]. */
				|| (rightmaflag && bop && ISMEMARR(ltp) && !ADDRESSABLE(rtp)
					&& (rtp->t_op == INDR
						|| (rtp->t_op == INT2L && rtp->t_left->t_op == INDR)))
				/* -@rightvh: the binop half of -@right with no condition on the
				   left operand -- the right one being hard is enough.  The
				   relational half (ct_relright) stays off with it. */
				|| (rightvhflag && bop && !ADDRESSABLE(rtp)
					&& rtp->t_op != QMARK
					/* -@rightsc: not for a scaled word subscript added to a
					   pointer -- the pointer is loaded first, then the index
					   is shifted, extended and added: mnuproc's
					   `md->md_item + item->di_w - 1' at 0x27158.  An unscaled
					   index still goes first, as edmarks' `edbase +
					   mk[n].mk_pos' at 0x10620 does. */
					&& !(rightscflag && ISPOINTER(rtp->t_type)
						 && (rtp->t_op == LSH || rtp->t_op == MULT)))
				/* -@rightsu: -@rightvh for a right operand that is an element
				   load under a computed subscript, not an arithmetic result.  `(WORD)(edend - edbase) - mk[n].mk_pos'
				   at 0x105f6 and `edbase + mk[n].mk_pos' at 0x10620 load the
				   element into d1 first; `mk[n].mk_pos - (WORD)(edcur -
				   edbase)' at 0x105ba keeps the element on the left first,
				   where -@rightvh would take the subtract first. */
				|| (rightsuflag && bop && isvarelem(rtp))
				|| (rightsaflag && bop && op == ADD
					&& !LONGORPTR(tp->t_type) && ltp->t_op == RSH
					&& !ADDRESSABLE(ltp) && issaelem(rtp)))))
			continue;			/* -q evaluates the right operand first, but
						   only to get a constant left operand out
						   from in front of it: a left operand with
						   code of its own still goes first */
		if (skp->sk_def == ct_asgvidx && !(Rflag && pflag && idxframe(ltp)))
			continue;			/* the value in CR, the subscript in NR */
		if (skp->sk_def == ct_asgcnst && !Rflag)
			continue;			/* the constant at the destination's width */
		if (skp->sk_def == ct_asgptr && !Rflag)
			continue;			/* reload the destination, do not stack it */
		if ((skp->sk_def == ct_asgthru || skp->sk_def == ct_asgmem)
			&& ((skp->sk_def == ct_asgthru && !Rflag)
				|| (idxthruflag && pflag && idxframe(ltp))))
			continue;			/* memory to memory is the older form.
						   -@idxthru: both bodies render LOFFSET(CAR),
						   which carries no index register, so an
						   indexed destination has to fall through to
						   ct_asgcall -- t[i] = u[j] otherwise builds
						   the whole address into the register the
						   subscript also wants, and as68 rejects it */
		if (skp->sk_def == ct_asgnar && !asgnarflag)
			continue;			/* -@asgnar: the widths stay apart */
		if ((skp->sk_def == ct_xorreg || skp->sk_def == ct_xorscr
			 || skp->sk_def == ct_xoreqscr) && !xoropflag)
			continue;			/* -@xorop: eor's register-only right operand */
		/*
		 * -@xorop: a constant is not a register either.  It scores below
		 * SU_REG, so ct_xorreg took it and wrote eori -- which stands
		 * nowhere below 0x2f3e0.  It goes through the scratch register
		 * like memory does: txtrule's colour ^ 1 at 0x3ca6 is move.w
		 * #1,d3 / eor.w d3,d0, the only constant eor in the game code.
		 */
		if (skp->sk_def == ct_xorreg && rtp->t_op == CINT)
			continue;
		if (skp->sk_def == ct_bopscr
			&& !(Pflag && bop && BASETYPE(rtp->t_type) == CHAR
				 && !LONGORPTR(ltp->t_type)))
			continue;			/* the byte-to-word form, and arithmetic
						   only: a compare keeps its temporary */
		if (skp->sk_def == ct_bopscrl
			&& !(Pflag && !(scrwordflag && ltp->t_op == ADD
							&& ISARRBASE(ltp->t_left)
							&& ltp->t_right->t_op != CINT)
				 && bop && LONGORPTR(ltp->t_type)
				 && !(scrcnstflag && (rtp->t_op == CINT
									  || rtp->t_op == CLONG))
				 && (rtp->t_op == INT2L || BASETYPE(rtp->t_type) == INT)))
			continue;			/* the word-to-long form of the same rule.
						   -@scrcnst: a constant right operand never
						   took it -- `move.w #k,Dn / ext.l Dn' occurs
						   nowhere in OMEGA.PRG, while edend - 1 at
						   0x108c6 is subq.l and dst + len + 1 at
						   0x1092a is addq.l, both beside the row's
						   own move.w len,d3 / ext.l d3 / add.l d3,d0. */
		if (skp->sk_def == ct_bopregc
			&& !(jflag && bop && rtp->t_op == SYMBOL
				 && rtp->t_sc == REGISTER && ISDREG(rtp->t_reg)
				 && BASETYPE(rtp->t_type) == CHAR
				 && !LONGORPTR(ltp->t_type)))
			continue;			/* a char in a data register, arithmetic
						   only, the same split the -P row makes */
		if ((skp->sk_def == ct_eqreg || skp->sk_def == ct_eqareg) && xflag)
			continue;			/* -x: no register-operand short form */
		if (skp->sk_def == ct_eqopcr && !eqopcrflag)
			continue;			/* -@eqopcr: op= into a char takes its right
						   operand out of the call register */
		if (skp->sk_def == ct_negchar && !twoflag)
			continue;			/* the byte-wide complement */
		if (skp->sk_def == ct_bopdefer
			&& !(bop && !LONGORPTR(rtp->t_type)
				 && ((fourflag && BASETYPE(ltp->t_type) == CHAR)
					 || YMASKAND(ltp))))
			continue;			/* the deferred left promotion, and only
						   where the left operand is itself a char
						   being loaded: an enclosing operator whose
						   left is already an int has no widening of
						   its own to defer, and letting it match
						   pushes the ext.w past both operators */
		if (skp->sk_def == ct_bopindr && !sixflag)
			continue;			/* the folded indirect member */
		if (skp->sk_def == ct_bopindl && !bopindlflag)
			continue;			/* -@bopindl: its long twin */
		if (skp->sk_def == ct_bopscri
			&& !(scridxflag
				 && !(rightsuflag && bop && isvarelem(rtp))))
			continue;			/* -@scridx: ct_bopscrl's indexed twin.
						   -@rightsu's element goes first, and is
						   already in a register when the add comes:
						   `edbase + mk[n].mk_pos' at 0x10620 is
						   move.w d(a0,d1.w),d1 / move.l _edbase,d0 /
						   ext.l d1 / add.l d1,d0, no scratch d3 */
		if (skp->sk_def == ct_bopscrx && !scrbidxflag)
			continue;			/* -@scrbidx: ct_bopscr's indexed twin */
		if (skp->sk_def == ct_bopscrm
			&& !(scrmaskflag && Pflag && bop && (op == ADD || op == SUB)
				 && YMASK(rtp) && !LONGORPTR(ltp->t_type)))
			continue;			/* -@scrmask: ct_bopscr for a byte mask */
		if (skp->sk_def == ct_bopscrn
			&& !(scrindflag && Pflag && bop
				 && BASETYPE(rtp->t_type) == CHAR && !LONGORPTR(ltp->t_type)))
			continue;			/* -@scrind: ct_bopscr's indirect twin */
		if (skp->sk_def == ct_helpwv
			&& !(helpvhflag && zeroflag && zflag && bop
				 && !ADDRESSABLE(rtp)))
			continue;			/* -@helpvh: the word right operand has code
						   of its own, so it goes into NR first */
		if ((skp->sk_def == ct_divadrw || skp->sk_def == ct_divadrl)
			&& !(divadrflag && zflag && bop))
			continue;			/* -@divadr: the long divide over an
						   addressable right pushes the left first */
		if ((skp->sk_def == ct_helpwm || skp->sk_def == ct_helpwd)
			&& !(zeroflag && zflag))
			continue;			/* the helper's word right operand, and only
						   with -z: the slot return is Origin's */
		if (skp->sk_def == ct_shftcnt && !Sflag)
			continue;			/* the shift count's fixed register */
		if (skp->sk_def == ct_helpslot && !zflag)
			continue;			/* the slot return is Origin's runtime */
		if (skp->sk_def == ct_asgmask && !yflag)
			continue;			/* the same rule, via the assignment */
		if (skp->sk_def == ct_itlmask && !yflag)
			continue;			/* the mask is Origin's, not the kit's */
		if (skp->sk_def == ct_itlpush && itlextflag)
			continue;			/* -@itlext: a pushed word widens in a data
						   register with ext.l, not by movea.w --
						   LOADAGO.PRG text 0x114 */
		if (skp->sk_def == ct_asgind && asgindflag
			&& rtp->t_op == INDR && rtp->t_left->t_op == ADD
			&& rtp->t_left->t_left->t_op == SYMBOL
			&& rtp->t_left->t_left->t_sc == EXTERNAL
			&& rtp->t_left->t_right->t_op != CINT)
			continue;			/* -@asgind: off = *(synofs + idx) at
						   0x750e reads the word into d0 and
						   stores it, not move (a0),d(a6) */
		if (skp->sk_def == ct_asgsrc
			&& (!(pflag && bop && (idxframe(rtp)
								   || (ptrbaseflag && idxptr(rtp))))
				|| (idxcallflag && idxcall(rtp))))
			continue;			/* an indexed source, straight to memory;
						   -@idxcall: not where the subscript makes a call */
		if (skp->sk_def == ct_clridx
			&& !(pflag && (idxframe(ltp) || idxptr(ltp))))
			continue;			/* an indexed destination for a clear */
		if (skp->sk_def == ct_ldzmov && !ldzmovflag)
			continue;			/* -@ldzmov: the move #0 zero load */
		if (skp->sk_def == ct_asgcalll
			&& !(idxlongflag && pflag && idxframe(ltp)))
			continue;			/* -@idxlong: the long-typed indexed store */
		if (skp->sk_def == ct_asguext
			&& !(asguextflag && pflag && idxframe(ltp)
				 && LONGORPTR(ltp->t_type)
				 && !LONGORPTR(rtp->t_type) && UNSIGN(rtp->t_type)))
			continue;			/* -@asguext: widen after the index */
		if (skp->sk_def == ct_asgvidx2
			&& !(asgvidxflag && pflag && idxframe(ltp)))
			continue;			/* -@asgvidx: the valued indexed char store */
		if (skp->sk_def == ct_asgcallc
			&& !(idxcharflag && pflag && idxframe(ltp)))
			continue;			/* -@idxchar: the char-typed indexed store */
		if (skp->sk_def == ct_asgstor
			/*
			 * -@ptrbase reaches the folded store as it already reaches
			 * ct_asgsrc's source and ct_clridx: dst[len] = ' ' through a
			 * frame pointer is move.w len,d0 / movea.l dst,a0 /
			 * move.b #32,0(a0,d0.w) at 0x10904, beside dst[cnt] = 0's
			 * clr.b 0(a0,d0.w) at 0x10962.
			 */
			&& !(idxstoreflag && pflag
				 && (idxframe(ltp) || (ptrbaseflag && idxptr(ltp)))
				 && !(idxsimpflag && !idxsimple(ltp))))
			continue;			/* -@idxstore: the folded destination */
		if (skp->sk_def == ct_tstidx
			&& !(idxtstflag && pflag && idxframe(ltp)
				 && !(idxsimpflag && !idxsimple(ltp))))
			continue;			/* -@idxtst: tst d(An,Dn.w) */
		if (skp->sk_def == ct_asgidx && !(pflag && idxframe(ltp)))
			continue;			/* only an indexed frame destination */
		/*
		 * -@asgadd: the store twin of -@idxadd.  p->m[k + (i & 31)] = x, a
		 * subscript that is an expression of its own, is not rendered as
		 * d(An,Dn.w): the original adds the address up (ext.l / add.l /
		 * movea.l, with -U) and stores through (An) -- opset at 0x1843e.
		 */
		if (skp->sk_def == ct_asgidx && asgaddflag && !idxeasy(ltp))
			continue;
		if (skp->sk_def == ct_loadidx &&
			!(pflag && (idxframe(ltp)
						|| (ptridxflag && idxptr(ltp)))
			  && BASETYPE(ltp->t_type) != CHAR))
			continue;			/* and only where ct14d's clr is redundant */
#ifdef DEBUG
		if (mflag > 1)
			oprintf("sk_left=0x%x sk_right=0x%x\n", skp->sk_left, skp->sk_right);
#endif
		if (!skelmatch(ltp, skp->sk_left))
			continue;
		if (bop && !(skelmatch(rtp, skp->sk_right)))
			continue;
#ifdef DEBUG
		if (mflag)
			oprintf("match found skp=%p (%d) left=0x%x right=0x%x\n", skp, (int)(skp - codeskels[i]), skp->sk_left, skp->sk_right);
#endif
		return skp;
	}
	return NULL;
}
