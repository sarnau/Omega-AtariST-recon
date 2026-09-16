/*
	Copyright 1982
	Alcyon Corporation
	8716 Production Ave.
	San Diego, Ca.  92121
*/

#include "cgen.h"




static int exprok(P(struct tnode *) tp)
PP(struct tnode *tp;)
{
	if ((char *)tp < exprarea || (char *)tp > &exprarea[EXPSIZE])
		return 0;
	if (LEAFOP(tp->t_op))
		return 1;
	if (BINOP(tp->t_op) && !exprok(tp->t_right))
		return 0;
	return exprok(tp->t_left);
}


/* outexpr - output expression */
VOID outexpr(P(struct tnode *) tp)
PP(struct tnode *tp;)
{
	outline();
	if (exprok(tp))
	{
#ifdef DEBUG
		if (cflag)
			oprintf("outexpr 1: type is %d\n", tp->t_type);
#endif
		scodegen(canon(tp), FOREFF, 0);
#ifdef DEBUG
		if (cflag)
			oprintf("outexpr 2: type is %d\n", tp->t_type);
#endif
	}
}


VOID outifgoto(P(struct tnode *) tp, P(int) dir, P(int) lab)
PP(struct tnode *tp;)
PP(int dir;)
PP(int lab;)
{
	outline();
	if (exprok(tp))
		condbr(canon(tp), dir, lab, 0);
}


VOID outcforreg(P(struct tnode *) tp)
PP(struct tnode *tp;)
{
	outline();
	if (exprok(tp))
	{
		/*
		 * -1: a char return value is the byte the load already put in d0.
		 * c068 emits the same CFORREG over a char whether the function is
		 * declared BYTE or WORD, so the icode carries no widening request,
		 * and the char load skeleton widens whatever it puts in a register
		 * -- which ends every such function with an ext.w.  In OMEGA.PRG
		 * that ext.w is the exception: 24 byte returns go without it and 2
		 * with, and both of those are WORD functions returning a char,
		 * where the widening is correct.
		 *
		 * The flag is a digit because c168's 52 letters are used up.
		 */
		/*
		 * -@retcast: except a (BYTE) cast of a computed value.  In a BYTE
		 * function such a cast says nothing, so it marks a WORD function
		 * returning a char, where the widening is correct -- and vnoextw
		 * over the whole tree would also drop the widenings inside it.
		 * chkopd's return ((BYTE) (perrcod = err)) at 0x6df4 is move.b /
		 * ext.w / move.w d0,_perrcod / ext.w.
		 */
		/*
		 * Not for a switch value: c068 types that CFORREG int, and the
		 * original widens it -- txtword's switch (*str++) is move.b /
		 * ext.w at 0x3f40 in a module whose (BYTE) -1 return at 0x3f62
		 * is a bare move.b.
		 */
		if (oneflag && BASETYPE(tp->t_type) == CHAR
			&& BASETYPE(cfortype) == CHAR
			&& !(retcastflag && tp->t_op == TOCHAR
				 && tp->t_left->t_op != CINT
				 && BASETYPE(tp->t_left->t_type) != CHAR))
			vnoextw++;
		outmovr(scodegen(canon(tp), FORREG, 0), 0, tp);
		vnoextw = 0;
		vextdrop();
	}
}


VOID outinit(P(struct tnode *) tp)
PP(struct tnode *tp;)
{
	register short typeout;

	outline();
	if (exprok(tp))
	{
		short savep;

		typeout = tp->t_type;
		/*
		 * An initialiser is one relocatable constant, so -p's refusal to
		 * fold a static's address with a constant -- a code-shape rule --
		 * does not apply: fsinit.c's dskitms is { selblk + 81, ... } and
		 * its drive menu { drvtxt[1], ... }, single longs in the image.
		 */
		savep = pflag;
		pflag = 0;
		tp = canon(tp);
		pflag = savep;
		if (tp->t_op == ADDR)
			tp = tp->t_left;
		if (tp->t_op == CINT || tp->t_op == CLONG || tp->t_op == SYMBOL)
		{
			if (tp->t_op != CINT)
				oprintf(".dc.l ");
			else
			{
				oprintf(".dc");
				outtype(typeout);
				oputchar(' ');
			}
			outaexpr(tp, A_NOIMMED);	/* not immed... */
		} else
		{
			error("invalid initialization");
		}
		oputchar('\n');
	}
}


VOID outline(NOTHING)
{
	if (onepass && !bol)
		oputchar('\n');
	if (!gflag)
		oprintf("*line %d\n", lineno);
	else
		oprintf("~_lN%d:\n", lineno);
}
