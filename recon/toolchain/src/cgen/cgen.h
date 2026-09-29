/*
	Copyright 1983
	Alcyon Corporation
	8716 Production Ave.
	San Diego, Ca.  92121
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "../util/util.h"

#define BINEXACT 1

#include "icode.h"
#include "cskel.h"

#define _(x) x

#define	QUICKVAL		8
#define	LEP				14
#define	FORCC			1
#define	FOREFF			2
#define	FORSTACK		3
#define	FORCREG			4
#define	FORSP			5
#define	FORREG			4
#define	HICREG			2
#define	SHFTCREG		3		/* -S: where a loaded shift count goes */
#define	NCREGS			3
#define	AREGLO			8
#define	NOTLOFFSET		0

/* tcopy + outaexpr flags - generate prefix operators, postfix operators */
#define	A_DOPRE			1
#define	A_DOPOST		2
#define	A_DOIMMED		4
#define	A_NOIMMED		0

#define PATHSIZE		128

extern char const brtab[][2];
extern short const invrel[];
extern short const swaprel[];
extern const char *const strtab[];
extern const char *const opname[];


#ifdef VAX11
#define LW_LITTLE 1
#endif
#ifdef __i386__
#define LW_LITTLE 1
#endif
#ifdef __x86_64__
#define LW_LITTLE 1
#endif
#ifdef LW_LITTLE
struct words { short loword; short hiword; };
#else
struct words { short hiword; short loword; };
#endif

struct xlsym {
	short sc;						/* storage class */
	int32_t offset;					/* register offset */
	short reg;						/* register number */
	short label;					/* label number if static */
};

struct xesym {
	short sc;						/* storage class */
	int32_t offset;					/* register offset */
	short reg;						/* register number */
	char symbol[SSIZE];				/* symbol name if external */
};

/* 68000 special - indexed symbol node, used to generate a An(off,Xn.type) address */
struct xxsym {
	short sc;						/* storage class */
	int32_t offset;					/* register offset */
	short reg;						/* register number */
	short xreg;
	short xtype;
};

union tval {
	struct {
		struct tnode *left;			/* left sub-tree */
		struct tnode *right;		/* right sub-tree (undefined if unary) */
	} t;
	struct words w;
	short s;						/* value or label number */
	int32_t l;						/* value or label number */
	struct xlsym lsym;
	struct xesym esym;
	struct xxsym xsym;
};


/* operator tree node for unary and binary operators */
struct tnode {
	short t_op;						/* operator */
	short t_type;					/* data type of result */
	short t_su;						/* Sethy-Ullman number */
	short t_ssp;
	union tval v;
};

#define t_value v.s
#define t_lvalue v.l
#define t_left v.t.left
#define t_right v.t.right
#define t_sc v.lsym.sc
#define t_offset v.lsym.offset
#define t_reg v.lsym.reg
#define t_label v.lsym.label
#define t_symbol v.esym.symbol
#define t_xreg v.xsym.xreg
#define t_xtype v.xsym.xtype

extern struct tnode null;

/* Code generation argument flags */
extern short m68010; /* bool: generate code for m68010 */
extern short dflag; /* bool: include line numbers in assembly output */
extern short cflag; /* bool: debug code reader */
extern short eflag; /* bool: debug skeleton expansion */
extern short mflag; /* bool: debug skeleton match */
extern short oflag; /* bool: debug operators */
extern short gflag; /* bool: generate line labels for cdb */
extern short sflag; /* bool: -s, only a word fits the (sp) argument slot */
extern short pflag; /* bool: -p, &frameobj via a scratch address register */
/* the address of a frame object: the base of an indexed access */
#define ISFRAMEADDR(p)	((p)->t_op == ADDR && (p)->t_left->t_op == SYMBOL \
						 && (p)->t_left->t_sc == REGOFF)

/*
 * The address of a static or extern object, which is a base for an indexed
 * access exactly as a frame object's is -- it reaches the register with the
 * same lea, from a symbol rather than a frame offset.
 */
#define ISSTATICADDR(p)	((p)->t_op == ADDR && (p)->t_left->t_op == SYMBOL \
						 && ((p)->t_left->t_sc == EXTERNAL \
							 || (p)->t_left->t_sc == STATIC))

/*
 * -@fold1: has this static symbol absorbed its one constant?  A negative
 * t_ssp is -@memchr's: the symbol holds only a char member's offset,
 * -1 - t_ssp, and counts as the bare member.
 */
#define FOLDED(s)	((s)->t_ssp < 0 ? (s)->t_offset != -1 - (s)->t_ssp \
					 : ((s)->t_offset || (s)->t_ssp))
#define ISBASEADDR(p)	(ISFRAMEADDR(p) || ISSTATICADDR(p))

/*
 * -@memarr: p->member, an array member reached through a pointer variable
 * held in the frame.  canon cancels the ADDR against the INDR, so it arrives
 * as ADD(SYMBOL/REGOFF, CINT) exactly as -@peaptr's pea operand does.
 */
/*
 * -@memarra: the same member array, where its own base is not a pointer
 * variable in the frame -- a global pointer, or a static's address.  The
 * instruction is the same one: OMEGA.PRG has 393 `lea k(An),An' against nine
 * `adda.l #k,An', and not one of the nine is a0 or a1.
 */
#define ISMEMARR(p)	((p)->t_op == ADD && (p)->t_right->t_op == CINT \
						 && LONGORPTR((p)->t_left->t_type) \
						 && ((memarraflag && (((p)->t_left->t_op == SYMBOL \
											   && (p)->t_left->t_sc != REGOFF \
											   && !(memnegflag && (p)->t_right->t_value < 0)) \
											  || ((p)->t_left->t_op == ADDR \
												  && !(memnegflag && ISFRAMEADDR((p)->t_left))))) \
							 || (memarrflag && (p)->t_left->t_op == SYMBOL \
								 && (p)->t_left->t_sc == REGOFF)))
/* the same, where the member array's own base is an indexed array element */
#define ISMEMARRI(p)	((p)->t_op == ADD && (p)->t_right->t_op == CINT \
						 && LONGORPTR((p)->t_left->t_type) \
						 && (p)->t_left->t_op == ADD \
						 && ISBASEADDR((p)->t_left->t_left))
#define ISARRBASE(p)	(ISBASEADDR(p) || ((memarrflag || memarraflag) && ISMEMARR(p)) \
						 || (memarraflag && ISMEMARRI(p)))


/*
 * -@memval: p->member where p is any pointer-valued expression, not only a
 * pointer variable sitting in the frame.  tnkptr[t]->tr_mem at 0x1f142 is
 * the shape: the base is an indexed load, and the original still takes it
 * into an address register and leas the member offset onto it.
 */
/*
 * -@globptr: a pointer variable that lives in bss rather than in the frame.
 * The instructions are the ones every other arm already knows -- movea.l the
 * pointer into an address register, then lea or pea the member offset onto
 * it -- but -@peaptr and ISMEMVAL both key on SYMBOL/REGOFF, so a global
 * pointer falls past them and the offset is added in a data register
 * instead.  curtnk at 0x36eea, the tank interpreter's base pointer, is
 * reloaded from bss at every use and is the first of its shape.
 */
#define ISGLOBPTR(p)	((p)->t_op == SYMBOL && ISPOINTER((p)->t_type) \
						 && ((p)->t_sc == EXTERNAL || (p)->t_sc == STATIC))
#define ISGLOBVAL(p)	((p)->t_op == ADD && (p)->t_right->t_op == CINT \
						 && (p)->t_right->t_value != 0 \
						 && ISGLOBPTR((p)->t_left))

/*
 * -@globidx: one element of an array member reached through a global pointer
 * -- curtnk->tr_reg[19], the tank interpreter's register file.  ISGLOBVAL
 * covers the member itself; this is that member subscripted by a constant,
 * which is an extra ADD and so scores SU_EASY rather than SU_ADDR.  The
 * whole operand still renders into CR through a scratch *address* register
 * and never touches NR, which is the only thing the register-form binop
 * bodies need of a left operand.
 */
#define ISGLOBIDX(p)	((p)->t_op == INDR && (p)->t_left->t_op == ADD \
						 && (p)->t_left->t_right->t_op == CINT \
						 && ISGLOBVAL((p)->t_left->t_left))

#define ISMEMVAL(p)	((p)->t_op == ADD && (p)->t_right->t_op == CINT \
					 && (p)->t_right->t_value != 0 \
					 && LONGORPTR((p)->t_left->t_type) \
					 && (p)->t_left->t_op == INDR)

/* an int subscript, before or after canon's widening to the pointer type */
#define ISINTIDX(p)		((p)->t_type == INT || (p)->t_op == INT2L)

/* either kind of base: an array's address, or a pointer value */
#define ISANYBASE(p)	(ISBASEADDR(p) || LONGORPTR((p)->t_type))

/*
 * An index operand narrow enough that the scaled product needs no extend.
 * An int is the common case, but a char subscript is just as narrow: it
 * reaches the register through move.b/ext.w, so the product is still a word.
 */
#define ISWORDIDX(p)	((p)->t_op == INT2L || !LONGORPTR((p)->t_type))

/*
 * A word multiply: canon retypes a scaled index to the pointer type it is
 * being added to, so the node itself says long, but both its operands are
 * still int and the original extends the product all the same.
 */
#define ISWORDSHFT(p)	((p)->t_op == LSH \
						 && ISWORDIDX((p)->t_left) \
						 && ISWORDIDX((p)->t_right))
#define ISWORDMULT(p)	((p)->t_op == MULT \
						 && ISWORDIDX((p)->t_left) \
						 && ISWORDIDX((p)->t_right))

/*
 * -@ptrscale: p[i] where the element is wider than a byte.  The arm below
 * wants the subscript still typed INT, but cvopgen types the scaling MULT
 * with the pointer's own type and power2 turns it into an LSH, so the
 * subscript is LONG by the time the base is chosen and the pointer lands in
 * the index register as a long -- d(An,An.l), a form OMEGA.PRG never uses.
 */
#define ISPTRIDX(q)	((q)->t_type == INT \
					 || (ptrscaleflag && (ISWORDSHFT(q) || ISWORDMULT(q))))

extern short idxfreeflag; /* -@idxfree */
extern short eqscrlflag; /* -@eqscrl */
extern short memvalflag; /* -@memval */
extern short bopindlflag; /* -@bopindl */
extern short vextopflag; /* -@vextop */
extern short pstextflag; /* -@pstext */
extern short idxl3flag; /* -@idxl3 */
extern const char *const ct_pstext; /* -@pstext */
extern const char *const ct_idxl3; /* -@idxl3 */
extern short cvtcharflag;
extern short cvtbopflag;
extern short idx2dmrflag; /* -@idx2dmr */
extern short vzcharflag; /* -@vzchar */
extern short relklflag; /* -@relkl */
extern short addzvhflag; /* -@addzvh */
extern const char *const ct_addzvh;
extern short bopvhkflag; /* -@bopvhk */
extern const char *const ct_bopvhk;
extern const char *const ct_suhvk; /* -@suhard */
extern const char *const ct_suhcl; /* -@suhard */
extern short cvtccflag;
extern short addcharflag;
extern short scrwordflag;
extern short scrbidxflag; /* -@scrbidx */ /* -@cvtchar */
extern short vextcap; /* -@vextop: an ext.w line is being held */
extern short vextdefer; /* -@cvtchar: the held line waits for the other operand */
VOID vextflush PROTO((NOTHING));
VOID vextdrop PROTO((NOTHING));
extern short relmaskflag; /* -@relmask: a -Y byte mask as a relational's left operand compares with cmp */
extern short idxthruflag; /* -@idxthru */
extern short idxtstflag; /* -@idxtst */
extern short idxsimpflag; /* -@idxsimp */
extern short idxaddbflag; /* -@idxaddb */
extern short idxnestflag; /* -@idxnest */
extern short shfcharflag; /* -@shfchar */
extern const char *const ct_tstidx; /* -@idxtst */
int idxsimple PROTO((struct tnode *tp));
int memcol PROTO((struct tnode *tp));
extern short eqbyteflag; /* -@eqbyte */
extern short asgxadrflag; /* -@asgxadr */
extern short suhardflag; /* -@suhard */
extern short asgvindflag; /* -@asgvind */
extern short leaaregflag; /* -@leaareg */
extern short leaofsflag; /* -@leaofs */
extern short argofsflag; /* -@argofs */
extern short memchrflag; /* -@memchr */
extern short memofsflag; /* -@memofs */
#define MEMCHR 0x4d43 /* the same, for a char array member (-@memchr) */
#define MEMOFS 0x4d4f /* t_ssp of a member offset constant, from c068 */
extern short leaindflag; /* -@leaind */
extern short asgbyteflag; /* -@asgbyte */
extern short idxcallflag; /* -@idxcall */
extern short globptrflag; /* -@globptr */
extern short scrcnstflag; /* -@scrcnst */
extern short globaddflag; /* -@globadd */
extern short globzflag; /* -@globz */
extern short mdefbflag; /* -@mdefb */
extern short mdeferflag; /* -@mdefer */
extern short asgindflag; /* -@asgind */
extern short globsclflag; /* -@globscl */
extern short andnegflag; /* -@andneg */
extern short subsymflag; /* -@subsym */
extern short submemflag; /* -@submem */
extern short vextccflag; /* -@vextcc */
extern short reldeferflag; /* -@reldefer */
extern short reldefhflag; /* -@reldefh */
extern short muldivrflag; /* -@muldivr */
extern const char *const ct_reldefer; /* -@reldefer */
extern const char *const ct_reldefh; /* -@reldefh */
extern const char *const ct_muldivr; /* -@muldivr */
extern const char *const ct_mulhard; /* -@mulhard */
extern short mulhardflag; /* -@mulhard */
extern short relzaextflag; /* -@relzaext */
extern short idxownflag; /* -@idxown */
extern short relzasgflag; /* -@relzasg */
extern short lmulidxflag; /* -@lmulidx */
#define ISLMULIDX(q)	(lmulidxflag && (q)->t_op == ADD \
						 && ((q)->t_right->t_op == CLONG || (q)->t_right->t_op == CINT) \
						 && LONGORPTR((q)->t_left->t_type) \
						 && !ISWORDMULT((q)->t_left) \
						 && ((q)->t_left->t_op == MULT || (q)->t_left->t_op == LMULT))
extern const char *const ct_submem;
extern const char *const ct_relzasg;
extern short globidxflag; /* -@globidx */
extern short mulglobflag; /* -@mulglob */
extern short bopautoflag; /* -@bopauto */
extern short adrleftflag; /* -@adrleft */
extern short leftmdflag; /* -@leftmd */
extern short leftshflag; /* -@leftsh */
extern short eqopadrflag; /* -@eqopadr */
extern short itlextflag; /* -@itlext */
extern short longsubflag; /* -@longsub */
/*
 * -@longsub: the subscript, scaled or not, is a long of its own -- not a word
 * canon widened, which is what the plain d(An,Dn.w) assumes.
 */
#define ISLONGSUB(x)	(longsubflag && LONGORPTR((x)->t_type) \
						 && (((x)->t_op == LSH || (x)->t_op == MULT) \
							 ? !ISWORDIDX((x)->t_left) : (x)->t_op != INT2L))
extern short eqopadlflag; /* -@eqopadl */
extern short extlastflag; /* -@extlast */
extern short leapincflag; /* -@leapinc */
extern const char *const ct_itlpush; /* the movea.w push of a widened word */
extern const char *const ct_eqopadl; /* -@eqopadl */
extern const char *const ct_asgextl; /* -@extlast */
extern short divexlflag; /* -@divexl */
extern short ptrbaseflag; /* -@ptrbase: a pointer variable is as good an indexed base as an array's address */
extern short idxfreereg;
extern short bflag; /* bool: -b, (char)const is a byte immediate */
extern short hasslot; /* bool: this frame reserves the (sp) arg slot */
extern short rflag; /* bool: -r, stack-bound binary ops go via a register */
extern short kflag; /* bool: -k, lea for stack cleanup past 8 bytes */
extern short wflag; /* bool: -w, narrow a long divide assigned to an int to divs */
extern short vflag; /* bool: -v, a relational used as a value goes through Scc */
extern short iflag; /* bool: -i, a subtraction by a constant stays a sub */
extern short vnoextw; /* bool: drop the char->int widening in a condition */
extern const char *const ct_relchar; /* the -v char-vs-char compare skeleton */
extern const char *const ct_ldzchar; /* the kit's untyped clr for a char zero */
extern const char *const ct_relprom; /* the -E promoted char compare */
extern const char *const ct_relmove; /* the -M memory-through-CR compare */
extern const char *const ct_relreg; /* the -M register-through-CR compare */
extern const char *const ct_relzero; /* the -M reload-and-test against zero */
extern const char *const ct_relzcc; /* branch on the operand's own flags */
extern const char *const ct_bophard; /* the -v two-hard-operand binop skeleton */
extern const char *const ct_bopregw; /* -@bopvh: ct_bopreg's word twin */
extern const char *const ct_bopvhc; /* -@bopvh: the arithmetic two-hard row */
extern const char *const ct_shfvh; /* -@shfvh: shift by k - f() */
extern const char *const ct_mulcallv; /* -@mulvh: ctmul03 with arithmetic on the call */
extern const char *const ct_bopright; /* the -q right-before-left binop skeleton */
extern const char *const ct_bopnr;
extern const char *const ct_bopnrv;
extern short bopnrflag;
extern short callcrflag;
extern const char *const ct_bopreg;
extern const char *const ct_bopcall;
extern const char *const ct_bopglobi; /* -@globidx */
extern const char *const ct_bopaddc; /* -@bopaddc */
extern short bopaddcflag;
extern const char *const ct_shfcall;
extern const char *const ct_shfcalr;
extern const char *const ct_shfcals; /* value with a call, shifted by a call */
extern const char *const ct_eqshcall; /* op= whose count is a call */
extern const char *const ct_bopsym;   /* a compare against a symbol's address */ /* op= whose count is a call */ /* the -X word compare against a call */
extern const char *const ct_bopsub;   /* -@subsym: ct_bopsym in the arithmetic table */
extern const char *const ct_bopfrm;   /* -@bopauto: the same, a frame object's */
extern const char *const ct_relmem;  /* the -J compare in place, any left */
extern const char *const ct_relinpl; /* -@usizeof: the in-place compare row */
extern const char *const ct_relcidx; /* -@relcidx: ct_relidx at char width */
extern const char *const ct_relidx;  /* the -9 compare in place, indexed */
extern const char *const ct_bopaddr; /* the -p lea-as-added-operand binop */
extern const char *const ct_bopidx2; /* -@idx2d: the outer add of a 2-D subscript */
extern const char *const ct_bopadrh; /* -@adrnr: ct_bopaddr with a hard right operand */
extern const char *const ct_bopvhcl; /* -@bopvh: ctbop09v for a bare call on the right */
extern const char *const ct_asgaddr; /* the -p lea-stored-direct assignment */
extern const char *const ct_eqload; /* the -u load/operate/store compound assign */
extern const char *const ct_eqidx; /* the -u load/operate/store, indexed */
extern const char *const ct_helpmul;
extern const char *const ct_helpwm;
extern const char *const ct_helpwd;
extern const char *const ct_divadrw;
extern const char *const ct_divadrl;
extern short divadrflag;
extern const char *const ct_helpwv;
extern const char *const ct_eqopreg; /* the -U indexed op= skeleton */
extern const char *const ct_rellidx; /* -I -@idxtst: cmpi.l #k,d(An,Dn.w) */
extern const char *const ct_eqscrl; /* -@eqscrl */
extern const char *const ct_eqopwrd; /* the -U non-char indirect op= skeleton */
extern const char *const ct_eqopadr; /* -@eqopadr */
extern const char *const ct_divexl; /* -@divexl */
extern const char *const ct_negchar; /* the -2 byte-wide complement */
extern const char *const ct_bopdefer; /* the -4 deferred left promotion */
extern const char *const ct_helpmulk; /* the -z multiply helper, no discard */
extern const char *const ct_asgcall; /* the -p indexed store of a register */
extern short lflag; /* bool: assume long address variables */
extern short aesflag; /* bool: hack for TOS 1.x AES */

/* expression tree storage */
#define EXPSIZE     4096
extern char exprarea[EXPSIZE];
extern char *opap;

/* Miscellaneous variables */
extern short lineno;
extern short errcnt;
extern short onepass;
extern short bol;
extern short const opinfo[];
extern short nextlabel;
extern char const optab[][6];
extern const char *const mnemonics[];
extern const struct skeleton *const codeskels[];
extern short stacksize;

/* general define macros */
#define ISTYPEDEF(sp)		(sp->s_attrib & STYPEDEF)
#define WALIGN(add)			((add + 1) & (~1))
#define ISARRAY(type)		(((type) & SUPTYP) == ARRAY)
#define ISFUNCTION(type)	(((type) & SUPTYP) == FUNCTION)
#define ISPOINTER(type)		(((type) & SUPTYP) == POINTER)
#define ISFLOAT(type)		((type) == FLOAT)
#define BTYPE(type)			((type) & TYPE)
#define SUPTYPE(type)		((type) & SUPTYP)
#define ISALLTYPE(type)		((type) & (SUPTYP|TYPE))
#define OPPRIORITY(op)		(opinfo[op] & OPPRI)
#define ISASGOP(op)			((opinfo[op] & OPASSIGN) != 0)
#define RELOP(op)			((opinfo[op] & OPREL) != 0)
#define COMOP(op)			((opinfo[op] & OPCOM) != 0)
#define LINTEGRAL(op)		((opinfo[op] & OPLWORD) != 0)
#define RINTEGRAL(op)		((opinfo[op] & OPRWORD) != 0)
#define RASOP(op)			((opinfo[op] & OPRAS) != 0)
#define BINOP(op)			((opinfo[op] & OPBIN) != 0)
#define UNARYOP(op)			((opinfo[op] & (OPBIN|OPTERM)) == 0)
#define LEAFOP(op)			((opinfo[op] & OPTERM) != 0)
#define LVALOP(op)			((opinfo[op] & OPLVAL) != 0)
#define COMMOP(op)			((opinfo[op] & OPCOM) != 0)
#define CONVOP(op)			((opinfo[op] & OPCONVS) != 0)
#define SIMPLE_TYP(typ)		((typ >= CHAR) && (typ <= DOUBLE))

#undef MAX
#undef MIN
#define	MAX(a,b)		((a) > (b) ? (a) : (b))
#define MIN(a,b)		((a) < (b) ? (a) : (b))

/* one line routines turned into defines for speed */

#if BINEXACT
/*
 * Note: these two macros are actually buggy and create side-effects
 * when used in codegen.c, but can't be fixed when we want to
 * create binary exact output
 */
/* outgoto - output "bra L[labno]" */
#define OUTGOTO(lab)	if (lab > 0) oprintf("bra L%d\n",lab)
/* outlab - output "L[labno]:" */
#define OUTLAB(lab)		if (lab > 0) oprintf("L%d:",lab)
#else
/* outgoto - output "bra L[labno]" */
#define OUTGOTO(lab)	if ((lab) > 0) oprintf("bra L%d\n",lab)
/* outlab - output "L[labno]:" */
#define OUTLAB(lab)		if ((lab) > 0) oprintf("L%d:",lab)
#endif

/* outext - output register sign extension */
#define OUTEXT(reg)		oprintf("ext.l R%d\n",reg)
/* outuext - output unsigned to long register extension */
#define OUTUEXT(reg)	oprintf("swap R%d\nclr R%d\nswap R%d\n",reg,reg,reg)
/* outswap - output swap register instruction */
#define OUTSWAP(reg)	oprintf("swap R%d\n",reg)
/* outaddr - output "add [type] R1 R2" instruction */
#define OUTADDR(r1,r2,tp)	outrr("add",r1,r2,(tp))
/* outccsave - ouput instruction to move cc's to register */
#define OUTSRSAVE(reg)	oprintf("move sr,R%d\n",reg)
#define OUTCCSAVE(reg)	oprintf("move ccr,R%d\n",reg)
/* outccrestore - output instruction to restore cc's from register */
#define OUTCCRESTORE(reg)	oprintf("move R%d,ccr\n",reg)
/* basetype - get the btype info sans unsigned */
#define BASETYPE(type)	((type == UNSIGNED) ? INT : type)
#define UNSIGN(type)	((type) == UNSIGNED)
#define LONGORPTR(type)	(type == LONG || (type & SUPTYP))
#define UNORPTR(type)	(type == UNSIGNED || (type & SUPTYP))
#define DREG(reg)		((reg) & (~AREGLO))
#define AREG(reg)		((reg) | AREGLO)
#define ISAREG(reg)		((reg) >= AREGLO)
#define ISDREG(reg)		((reg) < AREGLO)
#define ISREG(tp)		((tp)->t_op == SYMBOL && (tp)->t_sc == REGISTER)

#define CONSTZERO(ltyp,p) ((ltyp && !p->t_lvalue) || (!ltyp && !p->t_value))
#define SETVAL(ltyp,p,val) if (ltyp) p->t_lvalue = val; else p->t_value = val

#define BFOFFS(su) (((su) >> 8) & 0xff)
#define BFLEN(su)  (((su)     ) & 0xff)

#ifdef DEBUG
#	define PUTEXPR(cond,id_str,node_ptr)	if (cond) putexpr(id_str,node_ptr)
#else
#	define PUTEXPR(cond,id_str,node_ptr)
#endif

/* Functions pre-declared */

/*
 * canon.c
 */
struct tnode *canon PROTO((struct tnode *tp));
struct tnode *constant PROTO((struct tnode *tp, short *lconst));
int indexreg PROTO((struct tnode *tp));
int onebit PROTO((int32_t val));

/*
 * codegen.c
 */
int scodegen PROTO((struct tnode *tp, int cookie, int reg));
short codegen PROTO((struct tnode *tp, int cookie, int reg));
struct tnode *coffset PROTO((struct tnode *tp));
int idxframe PROTO((struct tnode *tp));
int idxcall PROTO((struct tnode *tp));
int idxeasy PROTO((struct tnode *tp));
int idxptr PROTO((struct tnode *tp));
extern const char *const ct_eqbyte; /* -@eqbyte */
extern const char *const ct_asgidx; /* the -p indexed-destination assign */
extern const char *const ct_loadidx; /* the -p indexed-source load, non-char */
extern const char *const ct_itlmask; /* the -y masked UWORD widening */
extern const char *const ct_asgmask; /* the -y masked widening, in an assignment */
extern const char *const ct_shftcnt;
extern const char *const ct_bopscr;
extern const char *const ct_xorreg;
extern const char *const ct_xorscr;
extern const char *const ct_xoreqscr;
extern const char *const ct_asgnar;
extern const char *const ct_bopindr;
extern const char *const ct_bopindl;
extern const char *const ct_bopidx; /* the -@bopidx indexed fold */
extern const char *const ct_bopscri; /* -@scridx: ct_bopscrl's indexed twin */
extern const char *const ct_bopscrx; /* -@scrbidx: ct_bopscr's indexed twin */
extern const char *const ct_bopscrn; /* -@scrind: ct_bopscr's indirect twin */
extern const char *const ct_bopscrm; /* -@scrmask: ct_bopscr for a -Y byte mask */
extern const char *const ct_eqopidx; /* -@eqopidx: an op= off an indexed element */
extern const char *const ct_bopregl; /* -@bopvhl: ct_bopreg's long twin */
extern const char *const ct_bopregc;
extern const char *const ct_eqreg;
extern const char *const ct_eqopcr; /* -@eqopcr: op= into a char takes CR straight */
extern const char *const ct_eqareg;
extern const char *const ct_bopscrl; /* the -P promoted arithmetic operand */
extern const char *const ct_asgthru;
extern const char *const ct_relmdef; /* -@mdefer */
extern const char *const ct_asgmdef; /* -@mdefer */
extern const char *const ct_asgmdefb; /* -@mdefb */
extern const char *const ct_asgind; /* -@asgind: ctasg17 */
extern const char *const ct_asgmem; /* the plain memory-to-memory assign */
extern const char *const ct_asgptr;
extern const char *const ct_asgcnst;
extern const char *const ct_asgvidx; /* -R: n = t[i].m = x, value in CR, subscript in NR */
extern const char *const ct_asgsrc;
extern const char *const ct_clridx;
extern const char *const ct_rellong;
extern const char *const ct_relimm;
extern const char *const ct_relrimm; /* a register variable against an immediate */
extern const char *const ct_relzchar;
extern const char *const ct_helpslot; /* the -z slot-returning long helper */
extern short zflag; /* bool: -z, the long helpers return through the slot */
extern short hflag; /* bool: -h, apply a postfix at the operand, not at the end */
extern short Cflag; /* bool: -C, do not commute a commutable tree */
extern short qflag; /* bool: -q, evaluate a binop's right operand first */
extern short uflag; /* bool: -u, a compound assignment is not in place */
extern short Bflag; /* bool: -B, the scratch address register is always a0 */
extern short Eflag; /* bool: -E, promote a char before comparing it */
extern short Fflag; /* bool: -F, compare a pointer as a signed long */
extern short Gflag; /* bool: -G, no negative d(An) displacement */
extern short Hflag; /* bool: -H, re-establish the flags at a logical join */
extern short Mflag; /* bool: -M, compare memory through CR */
extern short Nflag; /* bool: -N, widen a char arm of ?: to match its sibling */
extern short Sflag; /* bool: -S, a loaded shift count goes in d3 */
extern short Oflag; /* bool: -O, a constant condition is not folded */
extern short Rflag; /* bool: -R, no memory-to-memory assignment */
extern short Wflag; /* bool: -W, a byte immediate in a register is promoted */
extern short Iflag; /* bool: -I, a long immediate compares against memory */
extern short Yflag; /* bool: -Y, a char load feeding a byte mask is not widened */
extern short Jflag; /* bool: -J, an indirect compare renders in place */
extern short Zflag; /* bool: -Z, an assignment to a register variable is not split */
extern short nflag; /* bool: -n, a widened product keeps its ext.l */
extern short jflag; /* bool: -j, a char register variable promotes in place */
extern short xflag; /* bool: -x, op= has no register-operand short form */
extern short oneflag; /* bool: -1, a char return keeps its byte width */
extern short cfortype;
extern short twoflag; /* bool: -2, ~ on a char complements the byte */
extern short threeflag; /* bool: -3, an unsigned operand under a conversion is offered too */
extern short fourflag; /* bool: -4, the left promotion waits for the right sub-tree */
extern short sixflag; /* bool: -6, an indirect member folds into the operator */
extern short sevenflag; /* bool: -7, a pointer-difference quotient is not widened */
extern short eightflag; /* bool: -8, an assignment evaluates into its destination */
extern short nineflag; /* bool: -9, a static's address folds when it is an index base */
extern short fiveflag; /* bool: -5, a long compare keeps a call's result in a register */
extern short zeroflag; /* bool: -0, the long helper takes a word right operand */
extern short adoptreg; /* the register variable CR may name while -8 is active */
extern short Xflag; /* bool: -X, a word compare against a call keeps it in a register */
extern short Vflag; /* bool: -V, a frame address is not folded with a constant */
extern short Qflag; /* bool: -Q, a ?: argument is pushed once from a register */
extern short Pflag; /* bool: -P, a promoted memory operand goes in the scratch register */
extern short cmpidxflag; /* bool: -9, an indexed compare operand folds into the instruction */
extern short Uflag; /* bool: -U, an indexed op= keeps its right operand in a register */
extern short Kflag; /* bool: -K, an immediate against a computed value is cmpi */
extern short rightmaflag; /* -@rightma */
extern short rightvhflag; /* -@rightvh */
extern short rightscflag; /* -@rightsc */
extern short rightflag; /* -@right: a hard right operand is evaluated first */
extern short bopidxflag; /* -@bopidx: an indexed element folds into a binop */
extern short scridxflag; /* -@scridx: a promoted indexed word goes to the scratch */
extern short scrindflag; /* -@scrind: a promoted member byte goes to the scratch */
extern short bfzeroflag; /* -@bfzero */
#define BFZMARK 0x5a5a /* t_ssp of the zero shift -@bfzero keeps */
extern short scrmaskflag; /* -@scrmask */
extern short eqopidxflag; /* -@eqopidx: an op= off an indexed element */
extern short bopvhlflag; /* -@bopvhl: ct_bopreg's long twin */
extern short eqopnrflag; /* -@eqopnr */
extern short rightnrflag; /* -@rightnr: CR is the reordered operand's scratch */
extern short crfreereg;
extern short peaptrflag; /* -@peaptr: pea d(An) off a pointer variable */
extern short leaidxflag; /* -@leaidx: a member array keeps its own base lea */
extern short leaaddflag; /* -@leaadd: the same, where the address itself is the value */
extern short bopvhflag; /* -@bopvh: two hard operands stay in registers */
extern short shfvhflag; /* -@shfvh */
extern short mulvhflag; /* -@mulvh: a multiply's hard right operand stays in a register */
extern short relvhflag; /* -@relvh: a hard right operand stays in a register */
extern short relregmflag; /* -@relregm: -M's register-left relational loads
									 the left operand, memory right included */
extern short adoptldflag; /* -@adoptld: -8's adopt covers an indexed load */
extern short ldzmovflag; /* -@ldzmov: a zero load is move #0, not clr */
extern short asgccflag; /* -@asgcc: an assignment as a condition keeps FORCC */
extern short xoropflag;
/* -G: a negative constant offset is not a d(An) displacement */
#define GNEGOFF(c)	(Gflag && (c)->t_op == CINT && (c)->t_value < 0)
extern short asgnarflag;
extern short callsplflag; /* -@asgcc: an assignment as a condition keeps FORCC */
extern const char *const ct_ldzmov; /* the -@ldzmov zero load */
extern short idxlongflag; /* -@idxlong: a long value stored into an indexed word */
extern const char *const ct_asgcalll; /* the -@idxlong long-typed indexed store */
extern short retcastflag; /* -@retcast */
extern short relcasgflag; /* -@relcasg */
extern short relpchrflag; /* -@relpchr */
extern short asgvidxflag; /* -@asgvidx: a valued store into an indexed char */
extern const char *const ct_asgvidx2; /* its body */
extern short idxcharflag; /* -@idxchar: a hard value stored into an indexed char */
extern const char *const ct_asgcallc; /* the -@idxchar char-typed indexed store */
extern const char *const ct_asguext; /* the -@asguext widening indexed store */
extern short asguextflag; /* -@asguext */
extern short helpvhflag; /* -@helpvh: the helper's hard word right operand first */
extern const char *const ct_relvh; /* the -@relvh relational row */
extern const char *const ct_relnr; /* the -@relnr relational reorder */
extern const char *const ct_relcnr; /* -@relnr's char twin */
extern const char *const ct_relld; /* -@relld: the memory right operand is loaded */
extern short usizeofflag; /* -@usizeof */
extern short relextflag; /* -@relext */
extern short relzextflag; /* -@relzext */
extern const char *const ct_relzext; /* -@relzext: ext.w / tst.w */
extern short idx2drflag; /* -@idx2dr */
extern const char *const ct_bopidx2r; /* -@idx2dr: the column first */
extern const char *const ct_relext; /* -@relext: ctbop02 under -K */
extern short relcidxflag; /* -@relcidx */
extern short idx2dmflag;
extern short idx2dldflag; /* -@idx2dld: a 2-D subscript's row address is not an index base */
extern short idxregflag; /* -@idxreg: an indexed base costs no data register */
extern short idxstoreflag; /* -@idxstore: a folded indexed destination */
extern short memarrflag; /* -@memarr: a pointer's array member is a base */
extern short memarraflag; /* -@memarra: -@memarr for a base that is not a frame pointer */
extern short asgextflag; /* -@asgext: a char assignment's value widens after the store */
extern short fold1flag;
extern short ymdeferflag; /* -@ymdefer: -Y's byte mask is the deferred left promotion */
extern short bconstflag; /* -@bconst: a constant assigned to a char loads at byte width */
extern short ptridxflag; /* -@ptridx: p[i] indexes off the pointer's own register */
extern short ccbconstflag; /* -@ccbconst: a (BYTE) constant condition is not promoted */
extern short notccflag; /* -@notcc */
extern short asgpnrflag; /* -@asgpnr */
extern short eqopcrflag; /* -@eqopcr */
extern short idxaddflag; /* -@idxadd: a hard base or index is added up, not indexed */
extern short idx2dflag; /* -@idx2d: the second subscript of a 2-D array is the accumulator */
extern short relzbopflag; /* -@relzbop: a computed expression compared with zero reloads and tests */
extern short relzcallflag; /* -@relzcall */
extern short relnrflag; /* -@relnr: a relational with two hard operands reorders */
extern short relldflag; /* -@relld: a relational loads its addressable right operand */
extern short addkflag; /* -@addk: an add of a constant is emitted as written */
extern const char *const ct_addzchr; /* -@addk: x + 0 as a clr, char */
extern const char *const ct_addzero; /* -@addk: x + 0 as a clr */
extern short prevhflag; /* -@prevh */
extern short bopnrvflag; /* -@bopnrv */
extern short adrnrflag; /* -@adrnr */
extern short adrmemflag; /* -@adrmem */
extern short asgaddflag; /* -@asgadd */
extern short relltoiflag; /* -@relltoi */
extern short memnegflag; /* -@memneg */
extern short subautoflag; /* -@subauto */
extern short keepltoiflag; /* -@keepltoi */
extern short asgltoiflag; /* -@asgltoi */
extern short memvaddflag; /* -@memvadd */
extern short memvidxflag; /* -@memvidx */
extern short bopidxlflag; /* -@bopidxl */
extern const char *const ct_bopidxl;
extern short rightsuflag; /* -@rightsu */
extern short rightsaflag; /* -@rightsa */
extern const char *const ct_subfrm;   /* -@subauto */
extern short rightcrflag; /* -@rightcr: -@right leaves the reordered operand in CR */
extern short ptrscaleflag; /* -@ptrscale: a scaled subscript still names the pointer as base */
extern const char *const ct_relright; /* the -@right relational twin */
extern const char *const ct_asgstor;  /* the -@idxstore folded destination */
extern short a0live; /* a lea has left a base in a0 for this skeleton */
extern short eflag; /* -e: pea d(An) off a static base */
extern short relswap; /* bool: the last compare reversed its operands */
extern short yflag; /* bool: -y, widen a UWORD by masking, not clearing */
VOID condbr PROTO((struct tnode *tp, int dir, int lab, int reg));

/*
 * interf.c
 */
VOID outexpr PROTO((struct tnode *tp));
VOID outifgoto PROTO((struct tnode *tp, int dir, int lab));
VOID outcforreg PROTO((struct tnode *tp));
VOID outinit PROTO((struct tnode *tp));
struct tnode *snalloc PROTO((int type, int sc, int32_t offset, int dp, int ssp));
VOID outline PROTO((NOTHING));


/*
 * main.c
 */
VOID error PROTO((const char *s, ...)) __attribute__((format(__printf__, 1, 2)));
VOID warning PROTO((const char *s, ...)) __attribute__((format(__printf__, 1, 2)));
VOID fatal PROTO((const char *s, ...)) __attribute__((format(__printf__, 1, 2)));
struct tnode *tnalloc PROTO((int op, int type, int info, int dummy, struct tnode *left, struct tnode *right));
struct tnode *cnalloc PROTO((int type, int value));
struct tnode *lcnalloc PROTO((int type, int32_t value));
struct tnode *fpcnalloc PROTO((int type, int32_t value));
struct tnode *talloc PROTO((int size));

VOID oputchar PROTO((char c));
VOID oprintf PROTO((const char *s, ...)) __attribute__((format(__printf__, 1, 2)));

/*
 * putexpr.c
 */
VOID putexpr PROTO((const char *name, struct tnode *tp));
VOID puttsu PROTO((struct tnode *tp));


/*
 * smatch.c
 */
int expand PROTO((struct tnode *tp, int cookie, int freg, const struct skeleton *skp));
const struct skeleton *match PROTO((struct tnode *tp, int cookie, int reg));


/*
 * sucomp.c
 */
short sucomp PROTO((struct tnode *tp, int nregs, int flag));


/*
 * util.c
 */
struct tnode *xnalloc PROTO((int type, int ar, int32_t off, int xr, int xt));
struct tnode *tcopy PROTO((struct tnode *tp, int autof));
VOID outaexpr PROTO((struct tnode *tp, int flags));
VOID outtype PROTO((int type));
VOID outatype PROTO((int type));
VOID outextend PROTO((struct tnode *tp, int type, int reg));
VOID outrr PROTO((const char *ins, int r1, int r2, struct tnode *tp));
VOID outmovr PROTO((int r1, int r2, struct tnode *tp));
VOID outcreg PROTO((int reg));
VOID outcmp0 PROTO((int reg, struct tnode *tp));
VOID outrpush PROTO((int reg, struct tnode *tp, int pflag));
int outdbra PROTO((int dir, int op, struct tnode *ltp, struct tnode *rtp, int lab));
struct tnode *cenalloc PROTO((int type, int sc, const char *sym));
VOID popstack PROTO((int nb));
VOID outcmpm PROTO((struct tnode *tp));
