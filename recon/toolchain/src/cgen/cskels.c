#include "cgen.h"

static char const cteqa01[] = {
	LEA, ' ', RADDR, ',', LADDR, '-', '\n',
	MOVL, ' ', LADDR, '+', ',', CR, '\n',
	0
};

static char const cteqa02[] = {
	LEA, ' ', RADDR, ',', CAR, '\n',
	MOVL, ' ', CAR, ',', LADDR, '\n',
	MOVL, ' ', CAR, ',', CR, '\n',
	0
};

static char const cteqa03[] = {
	LEFT, S_NEXT | S_INDR,
	LEA, ' ', RADDR, ',', CAR, '\n',
	MOVL, ' ', CAR, ',', LOFFSET, '(', NAR, ')', '\n',
	MOVL, ' ', CAR, ',', CR, '\n',
	0
};

static struct skeleton const fr_eqaddr[] = {
	{ SU_AREG | T_LONG, SU_ANY | T_ANY, cteqa01 },
	{ SU_AREG | T_LONG, SU_ANY | T_LONG, cteqa01 },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, cteqa02 },
	{ SU_ADDR | T_LONG, SU_ANY | T_LONG, cteqa02 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_ANY, cteqa03 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_LONG, cteqa03 },
	{ 0, 0, NULL }
};

static char const cteqa04[] = {
	LEA, ' ', RADDR, ',', LADDR, '\n',
	0
};

static char const cteqa05[] = {
	LEA, ' ', RADDR, ',', CAR, '\n',
	MOVL, ' ', CAR, ',', LADDR, '\n',
	0
};

static char const cteqa06[] = {
	LEFT, S_NEXT | S_INDR,
	LEA, ' ', RADDR, ',', CAR, '\n',
	MOVL, ' ', CAR, ',', LOFFSET, '(', NAR, ')', '\n',
	0
};

static struct skeleton const fe_eqaddr[] = {
	{ SU_AREG | T_LONG, SU_ANY | T_ANY, cteqa04 },
	{ SU_AREG | T_LONG, SU_ANY | T_LONG, cteqa04 },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, cteqa05 },
	{ SU_ADDR | T_LONG, SU_ANY | T_LONG, cteqa05 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_ANY, cteqa06 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_LONG, cteqa06 },
	{ 0, 0, NULL }
};

static char const ctcal01[] = {
	JSR, ' ', LADDR, '\n',
	0
};

static char const ctcal02[] = {
	LEFT, S_INDR,
	JSR, ' ', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ctcal03[] = {
	LEFT, 0,
	MOV, TLEFT, ' ', CR, ',', CAR, '\n',
	JSR, ' ', '(', CAR, ')', '\n',
	0
};

static struct skeleton const fr_call[] = {
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, ctcal01 },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, ctcal01 },
	{ SU_ANY | T_ANY | T_INDR, SU_ANY | T_ANY, ctcal02 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_ANY, ctcal02 },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctcal03 },
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ctcal03 },
	{ 0, 0, NULL }
};

static char const ctlod00[] = {
	CLR, ' ', CR, '\n',
	0
};

/*
 * -@ldzmov: a constant zero loaded into a data register as a value is
 * move #0, not clr.  optimize -r already rewrites the kit's clr wherever the
 * register is scratch, so this shows only where the destination is a register
 * variable, which clr2mvi leaves alone.  Two sites in the image -- 0x297ba in
 * fillrec's ?: arm and 0x15d70 -- while the register clr's nearby are
 * effect-only assignments, including one four words away that stays a clr.
 */
static char const ctlod01m[] = {
	MOV, TLEFT, ' ', '#', '0', ',', CR, '\n',
	0
};

const char *const ct_ldzmov = ctlod01m;

static char const ctlod01[] = {
	CLR, TLEFT, ' ', CR, '\n',
	0
};

/*
 * -@bconst: the untyped clr this row prints for a char zero.  Origin's
 * revision has no such row -- a char zero loads through the ordinary char
 * skeleton as clr.b, which optimize -r then writes move.b #0,Rn.  0x29b86
 * in scrlrec is one; the shape never appears with a word constant.
 */
const char *const ct_ldzchar = ctlod00;

static char const ct11d[] = {
	CLR, ' ', CR, '\n',
	MOV, TLEFT, ' ', LADDR, ',', CR, '\n',
	0
};

static char const ctlod02[] = {
	MOV, TLEFT, ' ', LADDR, ',', CR, '\n',
	EXTW, ' ', CR, '\n',
	0
};

static char const ctlod03[] = {
	MOV, TLEFT, ' ', LADDR, ',', CR, '\n',
	0
};

static char const ct14d[] = {
	LEFT, S_INDR,
	CLR, ' ', CR, '\n',
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	0
};

/*
 * -p: the load-side twin of ctasg05v, and without ct14d's clr.
 *
 * ct14d serves { SU_ANY | T_UCHAR | T_INDR, ... }, written for an unsigned
 * *char*: clr.w then move.b zero-extends the byte.  But skelmatch's T_UCHAR
 * arm is only `return unsignf', so an unsigned WORD load matches the row as
 * well, and there TLEFT is a word -- the clr zeroes exactly the bits the move
 * then overwrites, and is redundant.  The original has no clr at those sites
 * for that reason, not because a mask follows.  So this fires only for a
 * non-char load, where dropping the clr is safe whatever else is on.
 *
 * Dropping it is also forced: a load indexes with its own destination
 * register, so clearing that register first would destroy the index.
 */
static char const ct14dv[] = {
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LADDR, ',', CR, '\n',
	0
};

const char *const ct_loadidx = ct14dv;

static char const ctlod04[] = {
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	EXTW, ' ', CR, '\n',
	0
};

static char const ctlod05[] = {
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	0
};

static struct skeleton const fr_ld[] = {
	{ SU_ZERO | T_INT, SU_ANY | T_ANY, ctlod01m },
	{ SU_ZERO | T_LONG, SU_ANY | T_ANY, ctlod01m },
	{ SU_ZERO | T_CHAR, SU_ANY | T_ANY, ctlod00 },
	{ SU_ZERO | T_INT, SU_ANY | T_ANY, ctlod01 },
	{ SU_ZERO | T_LONG, SU_ANY | T_ANY, ctlod01 },
	{ SU_ADDR | T_UCHAR, SU_ANY | T_ANY, ct11d },
	{ SU_ADDR | T_CHAR, SU_ANY | T_ANY, ctlod02 },
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, ctlod03 },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, ctlod03 },
	{ SU_ADDR | T_FLOAT, SU_ANY | T_ANY, ctlod03 },
	{ SU_ANY | T_UCHAR | T_INDR, SU_ANY | T_ANY, ct14dv },
	{ SU_ANY | T_UCHAR | T_INDR, SU_ANY | T_ANY, ct14d },
	{ SU_ANY | T_CHAR | T_INDR, SU_ANY | T_ANY, ctlod04 },
	{ SU_ANY | T_INT | T_INDR, SU_ANY | T_ANY, ctlod05 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_ANY, ctlod05 },
	{ SU_ANY | T_FLOAT | T_INDR, SU_ANY | T_ANY, ctlod05 },
	{ 0, 0, NULL }
};

static char const ct17d[] = {
	CLR, ' ', PSH, '\n',
	0
};

static char const ctlod06[] = {
	CLR, TLEFT, ' ', PSH, '\n',
	0
};

static char const ctlod07[] = {
	LEFT, 0,
	MOV, ' ', CR, ',', PSH, ' ', '\n',
	0
};

static char const ctlod08[] = {
	MOV, TLEFT, ' ', LADDR, ',', PSH, '\n',
	0
};

static char const ctlod09[] = {
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', PSH, '\n',
	0
};

static struct skeleton const fs_ld[] = {
	{ SU_ZERO | T_CHAR, SU_ANY | T_ANY, ct17d },
	{ SU_ZERO | T_INT, SU_ANY | T_ANY, ctlod06 },
	{ SU_ZERO | T_LONG, SU_ANY | T_ANY, ctlod06 },
	{ SU_ADDR | T_CHAR, SU_ANY | T_ANY, ctlod07 },
	{ SU_ADDR | T_INT, SU_ANY | T_ANY, ctlod08 },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, ctlod08 },
	{ SU_ADDR | T_FLOAT, SU_ANY | T_ANY, ctlod08 },
	{ SU_ANY | T_INT | T_INDR, SU_ANY | T_ANY, ctlod09 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_ANY, ctlod09 },
	{ SU_ANY | T_FLOAT | T_INDR, SU_ANY | T_ANY, ctlod09 },
	{ 0, 0, NULL }
};

static char const ctpst03[] = {
	MOVL, ' ', '#', '1', ',', PSH, '\n',
	JSR, ' ', '_', 'f', 'p', 'l', 't', 'o', 'f', '\n',
	POP4, MOVL, ' ', 'D', '0', ',', PSH, '\n',
	LEFT, S_INDR,
	MOVL, ' ', LOFFSET, '(', CAR, ')', ',', PSH, '\n',
	JSR, ' ', OPCALL, '\n',
	POP8, MOVL, ' ', 'D', '0', ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ctpst02[] = {
	MOVL, ' ', '#', '1', ',', PSH, '\n',
	JSR, ' ', '_', 'f', 'p', 'l', 't', 'o', 'f', '\n',
	POP4, MOVL, ' ', 'D', '0', ',', PSH, '\n',
	MOVL, ' ', LADDR, '-', ',', PSH, '\n',
	JSR, ' ', OPCALL, '\n',
	POP8, MOVL, ' ', 'D', '0', ',', LADDR, '+', '\n',
	0
};

static char const ctpst01[] = {
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	OP, TLEFT, ' ', RADDR, ',', LADDR, '+', '\n',
	0
};

static char const ctpst04[] = {
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	OP, TLEFT, ' ', RADDR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

/*
 * -@pstext: a char x++ whose value is used as a word.  canon types every
 * binop int, so the postfix node carries INT over a char operand and ctpst01
 * hands back the byte unwidened -- the upper half of CR is whatever was
 * there.  The original widens after the increment: move.b -3(a6),d0 /
 * addq.b #1,-3(a6) / ext.w d0 / move.w d0,-(sp) at 0x2c66, Tdraw's glyph
 * argument in the terrain editor's palette.
 */
static char const ctpst01e[] = {
	MOV, TLEFT, ' ', LADDR, ',', CR, '\n',
	OP, TLEFT, ' ', RADDR, ',', LADDR, '\n',
	EXTW, ' ', CR, '\n',
	0
};

const char *const ct_pstext = ctpst01e;

static struct skeleton const fr_postop[] = {
	{ SU_ADDR | T_CHAR, SU_ANY | T_ANY, ctpst01e },
	{ SU_ANY | T_FLOAT | T_INDR, SU_ANY | T_ANY, ctpst03 },
	{ SU_ANY | T_FLOAT, SU_ANY | T_ANY, ctpst02 },
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, ctpst01 },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, ctpst01 },
	{ SU_ANY | T_ANY | T_INDR, SU_ANY | T_ANY, ctpst04 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_ANY, ctpst04 },
	{ 0, 0, NULL }
};

static char const ctneg01[] = {
	LEFT, 0,
	OP, ' ', CR, '\n',
	0
};

/*
 * -2: ~ on a char complements the byte.  ctneg01 above prints the operator
 * with no type, and the assembler reads a bare not as not.w, so the stock
 * path widens the operand and complements a word.  The original does
 * move.b d6,d1 / not.b d1 and leaves the upper half stale -- harmless,
 * because every reader either stores a byte or extends again first.
 *
 * Two things are needed and neither works alone: the type on the operator,
 * which is all this skeleton adds, and dropping the widening on the operand
 * load, which the LEFT arm in smatch.c does the way -Y already does it.
 */
static char const ctneg01b[] = {
	LEFT, 0,
	OP, TLEFT, ' ', CR, '\n',
	0,
	0							/* not ctneg02: identical bodies would merge */
};

const char *const ct_negchar = ctneg01b;

static char const ctneg02[] = {
	LEFT, 0,
	OP, TLEFT, ' ', CR, '\n',
	0
};

static char const ctneg03[] = {
	LEFT, S_STACK,
	JSR, ' ', OPCALL, '\n',
	POP4,
	0
};

static struct skeleton const fr_neg[] = {
	{ SU_ANY | T_CHAR, SU_ANY | T_ANY, ctneg01b },
	{ SU_ANY | T_CHAR, SU_ANY | T_ANY, ctneg01 },
	{ SU_ANY | T_INT, SU_ANY | T_ANY, ctneg02 },
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ctneg02 },
	{ SU_ANY | T_FLOAT, SU_ANY | T_ANY, ctneg03 },
	{ 0, 0, NULL }
};

static char const ctasg01[] = {
	CLRL, ' ', CR, '\n',
	MOV, TRIGHT, ' ', RADDR, ',', CR, '\n',
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

/*
 * -y at the assignment: a UWORD stored into a ULONG.  ctasg01 above clears the
 * long and moves the word into it; the newer cluster moves the word and masks.
 * Below 0x2f3e0 OMEGA.PRG has 27 of the mask and one of the clear, and that one
 * is inside the hand-written copy protection; above it, seven clears and no
 * masks.  Same rule -y already carries for fr_itl, reached by a different route
 * -- which is why -y appeared to do nothing on this construct.
 */
static char const ctasg01v[] = {
	MOV, TRIGHT, ' ', RADDR, ',', CR, '\n',
	'a', 'n', 'd', '.', 'l', ' ', '#', '6', '5', '5', '3', '5', ',', CR, '\n',
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

const char *const ct_asgmask = ctasg01v;

static char const ctasg02[] = {
	RIGHT, 0,
	EXRL,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

static char const ctasg03[] = {
	LEFT, S_INDR,
	CLRL, ' ', CR, '\n',
	MOV, TRIGHT, ' ', RADDR, ',', CR, '\n',
	OP, TLEFT, ' ', LOFFSET, '(', NAR, ')', ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', NAR, ')', '\n',
	0
};

/*
 * -R: a constant stored through a pointer whose value is wanted as well.
 * ctasg04 below takes the address first and loads the constant at the source's
 * width; the original loads it at the destination's, which is the width it is
 * about to be stored at, and only then works out where it goes.
 * fs_sep = buf[2] = '/' at 0x2ebde is move.b #47,d0 and two byte stores, and
 * *tokoff = *tokid = 0 at 0x2d5be is move.w #0,d0 and two word ones -- the
 * rule is the same at every width, so the row has a twin for each.
 */
static char const ctasg04v[] = {
	MOV, TLEFT, ' ', RADDR, ',', CR, '\n',
	LEFT, S_INDR,
	OP, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

const char *const ct_asgcnst = ctasg04v;

/*
 * -R, an indexed destination whose assignment is itself a value --
 * n = t[g].m = x with x addressable.  ctasg04v loads the value into CR and
 * then lets LEFT build the destination address in CR as well, so the value
 * is gone before the store (wrong code, not a longer instruction).  The
 * original loads the value into d0 and indexes with d1:
 * move.w d0,8(a0,d1.w) / move.w d0,-198(a6) at 0x1659e (TLoad).
 */
static char const ctasg04i[] = {
	MOV, TLEFT, ' ', RADDR, ',', CR, '\n',
	LEFT, S_NEXT | S_INDR,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

const char *const ct_asgvidx = ctasg04i;

static char const ctasg04[] = {
	LEFT, S_INDR,
	MOV, TRIGHT, ' ', RADDR, ',', CR, '\n',
	EXRL,
	OP, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ctasg05[] = {
	RIGHT, 0,
	EXRL,
	LEFT, S_NEXT | S_INDR,
	OP, TLEFT, ' ', CR, ',', LOFFSET, '(', NAR, ')', '\n',
	0
};

/*
 * -p: t[i].m = x with the array in the frame.  Same order as ctasg05 -- the
 * value first, then the destination address -- but rendered with LADDR,
 * because the LEFT below rewrites the destination into an INDEXED node and
 * outaexpr turns that into d(An,Dn.w).
 */
static char const ctasg05v[] = {
	RIGHT, 0,
	EXRL,
	LEFT, S_INDR,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

const char *const ct_asgidx = ctasg05v;

/*
 * -@extlast: ctasg05 with the widening after the destination address.  A
 * word stored through a pointer into a long is loaded, the pointer is loaded
 * (and stepped, for *p++), and only then is the word extended:
 * LOADAGO.PRG's *p++ = fh at text 0x414 and 0x4aa is move.w -10(a6),d0 /
 * movea.l -8(a6),a0 / addq.l #4,-8(a6) / ext.l d0 / move.l d0,(a0), where
 * ctasg05 puts the ext.l straight after the load.
 */
static char const ctasg05e[] = {
	RIGHT, 0,
	LEFT, S_NEXT | S_INDR,
	EXRL,
	OP, TLEFT, ' ', CR, ',', LOFFSET, '(', NAR, ')', '\n',
	0
};

const char *const ct_asgextl = ctasg05e;

static char const ctasg06[] = {
	LEFT, S_STACK | S_INDR,
	RIGHT, 0,
	EXRL,
	MOVL, ' ', POP, ',', CAR, '\n',
	OP, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

/*
 * -@asgvidx: the same indexed char store where the assignment's value is
 * wanted -- if ((varmap[idx] = numlbl++) >= 32) at 0x6c84 is move.b / addq.b
 * / move.w idx,d1 / lea varmap,a0 / move.b d0,0(a0,d1.w) / ext.w d0.
 * fr_assign has no indexed row for a value that needs a register, so the
 * kit adds the address up and stores through (a0).  Distinct body so smatch
 * can guard it.
 */
static char const ctasg23r[] = {
	RIGHT, 0,
	LEFT, S_INDR | S_NEXT,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0, 0						/* distinct body: the linker must not merge */
};

const char *const ct_asgvidx2 = ctasg23r;

/*
 * -@mdefb: -@mdefer's store for a byte destination whose value is wanted as
 * well.  `pcount = (*dst = (BYTE) 0 & 255) & 255' at 0x7e06 is move.b #0,d0 /
 * movea.l dst,a0 / and.w #255,d0 / move.b d0,(a0) / and.w #255,d0: the load
 * at its place, the destination's address, and only then the mask.  The
 * same body as ctasg23cm, in fr_assign; dead unless -@mdefb is passed.
 */
static char const ctasg23cb[] = {
	RIGHT, 0,
	LEFT, S_INDR,
	EXTW, ' ', CR, '\n',
	OP, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0, 0, 0						/* distinct from ctasg23cm: must not merge */
};

const char *const ct_asgmdefb = ctasg23cb;

static struct skeleton const fr_assign[] = {
	{ SU_ANY | T_CHAR | T_INDR, SU_ANY | T_ANY, ctasg23cb },
	{ SU_ADDR | T_LONG, SU_ADDR | T_UNSN, ctasg01 },
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, ctasg02 },
	{ SU_ADDR | T_ANY, SU_ANY | T_LONG, ctasg02 },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, ctasg02 },
	{ SU_ADDR | T_LONG, SU_ANY | T_LONG, ctasg02 },
	{ SU_ADDR | T_FLOAT, SU_ANY | T_FLOAT, ctasg02 },
	{ SU_ANY | T_LONG | T_INDR, SU_ADDR | T_UNSN, ctasg03 },
	{ SU_ANY | T_CHAR | T_INDR, SU_ADDR | T_INT, ctasg04i },
	{ SU_ANY | T_INT | T_INDR, SU_ADDR | T_INT, ctasg04i },
	{ SU_ANY | T_LONG | T_INDR, SU_ADDR | T_LONG, ctasg04i },
	{ SU_ANY | T_CHAR | T_INDR, SU_ADDR | T_INT, ctasg04v },
	{ SU_ANY | T_INT | T_INDR, SU_ADDR | T_INT, ctasg04v },
	{ SU_ANY | T_LONG | T_INDR, SU_ADDR | T_LONG, ctasg04v },
	{ SU_ANY | T_ANY | T_INDR, SU_ADDR | T_INT, ctasg04 },
	{ SU_ANY | T_ANY | T_INDR, SU_ADDR | T_LONG, ctasg04 },
	{ SU_ANY | T_LONG | T_INDR, SU_ADDR | T_INT, ctasg04 },
	{ SU_ANY | T_LONG | T_INDR, SU_ADDR | T_LONG, ctasg04 },
	{ SU_ANY | T_FLOAT | T_INDR, SU_ADDR | T_FLOAT, ctasg04 },
	{ SU_ANY | T_CHAR | T_INDR, SU_ANY | T_ANY, ctasg23r },	/* -@asgvidx */
	{ SU_EASY | T_ANY | T_INDR, SU_EASY | T_ANY, ctasg05 },
	{ SU_EASY | T_ANY | T_INDR, SU_EASY | T_LONG, ctasg05 },
	{ SU_EASY | T_LONG | T_INDR, SU_EASY | T_LONG, ctasg05 },
	{ SU_EASY | T_LONG | T_INDR, SU_EASY | T_ANY, ctasg05 },
	{ SU_ANY | T_ANY | T_INDR, SU_ANY | T_ANY, ctasg06 },
	{ SU_ANY | T_ANY | T_INDR, SU_ANY | T_LONG, ctasg06 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_ANY, ctasg06 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_LONG, ctasg06 },
	{ SU_ANY | T_FLOAT | T_INDR, SU_ANY | T_FLOAT, ctasg06 },
	{ 0, 0, NULL }
};

static char const ctasg07[] = {
	AOP, TLEFT, ' ', LADDR, '\n',
	0
};

/*
 * -p: the same clear with an indexed destination.  ctasg08 below works the
 * address out into an address register and clears through it; the original
 * keeps the subscript in a data register and clears the element in place.
 * The label table's terminator at 0x2d134 is one clr.b d(An,Dn.w).
 */
static char const ctasg08x[] = {
	LEFT, S_INDR,
	AOP, TLEFT, ' ', LADDR, '\n',
	0
};

const char *const ct_clridx = ctasg08x;

static char const ctasg08[] = {
	LEFT, S_INDR,
	AOP, TLEFT, ' ', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ctasg09[] = {
	OP, TLEFT, ' ', RADDR, ',', LADDR, '\n',
	0
};

/*
 * -@usizeof names this body so the unsigned-immediate rule can skip it; it
 * is an alias, not a second row, so nothing else about ctasg09 changes.
 */
const char *const ct_relinpl = ctasg09;

/*
 * -I: the same row for a long constant.  The kit's fc_rel only offers the
 * in-place compare when the constant is an int, so a long one goes through a
 * register first.  OMEGA.PRG compares a long immediate against memory in place
 * five times and every one is below 0x2f3e0; the header magic at 0x2de2a is
 * one cmpi.l against the frame.
 */
static char const ctasg09l[] = {
	OP, TLEFT, ' ', RADDR, ',', LADDR, '\n',
	0,
	0							/* not ctasg09: identical bodies would merge */
};

const char *const ct_rellong = ctasg09l;

/*
 * -u: a compound assignment is not a read-modify-write.  The original leaves
 * ++ and -- in place -- ap++ is addq.l #2,d(a6) and i++ is addq.w #1,d(a6) --
 * but loads the destination, operates on the register and stores it back for
 * src += 2 and for t[i].m += x.  Both reach this table, so the two are told
 * apart by the operator itself rather than by the row.
 */
static char const ctasg09v[] = {
	MOV, TLEFT, ' ', LADDR, ',', CR, '\n',
	OP, TLEFT, ' ', RADDR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

const char *const ct_eqload = ctasg09v;

static char const ctasg0a[] = {
	CLRL, ' ', CR, '\n',
	MOV, TRIGHT, ' ', RADDR, ',', CR, '\n',
	MOVL, ' ', CR, ',', LADDR, '\n',
	0
};

static char const ctasg10[] = {
	RIGHT, 0,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

static char const ctasg0b[] = {
	CLR, TLEFT, ' ', LADDR, '\n',
	MOV, TRIGHT, ' ', RADDR, ',', LADDR, '\n',
	0
};

static char const ctasg11[] = {
	OP, TRIGHT, ' ', RADDR, ',', LADDR, '\n',
	EXTW, ' ', LADDR, '\n',
	0
};

static char const ctasg12[] = {
	OP, TRIGHT, ' ', RADDR, ',', LADDR, '\n',
	EXTW, ' ', LADDR, '\n',
	EXTL, ' ', LADDR, '\n',
	0
};

static char const ctasg13[] = {
	CLRL, ' ', CR, '\n',
	MOV, TRIGHT, ' ', RADDR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

/*
 * -M: a memory operand compared against a value held in a register variable
 * goes through CR first.  OMEGA.PRG never compares memory against anything but
 * d0: of 512 compiler-generated comparisons with a memory operand, the 439
 * written cmp <mem>,Dn all name d0, and the other 73 load the memory into d0
 * and compare register to register.  There is no counterexample -- the four
 * cmp <mem>,d6 in the file are all inside the hand-written copy protection.
 */
static char const ctrelmv[] = {
	MOV, TLEFT, ' ', RADDR, ',', CR, '\n',
	OP, TLEFT, ' ', LADDR, ',', CR, '\n',
	0
};

const char *const ct_relmove = ctrelmv;

/*
 * -M, the other half: two register variables compared with each other.  The
 * destination is d0 there too -- 272 of the register-to-register comparisons
 * in OMEGA.PRG name d0 and 15 more move an operand into it first, against two
 * in compiled code that do not (the other five all sit in hand-written
 * assembly, in the copy protection and in snd_playback).  The left operand is
 * the one that moves, because unlike the memory case the direction matters:
 * i < n has to come out i - n.
 */
static char const ctrelrv[] = {
	MOV, TLEFT, ' ', LADDR, ',', CR, '\n',
	OP, TLEFT, ' ', RADDR, ',', CR, '\n',
	0
};

const char *const ct_relreg = ctrelrv;

static char const ctasg22[] = {
	OP, TRIGHT, ' ', RADDR, ',', LADDR, '\n',
	0
};

/*
 * -x: the register-operand short forms of op=, which Origin's revision does
 * not have.  Where a compound assignment's other side is a register variable
 * the kit operates between the two directly -- sub.w d5,d4, adda.w d5,a4 --
 * and Origin's goes through a temporary instead, move.w d5,d0 / sub.w d0,d4
 * and move.w d5,d0 / ext.l d0 / add.l d0,a4, which is what fe_eqop's
 * ctasg02 and cteop07 rows further down render.
 *
 * adda.w Dn,An occurs twice in the whole image, both inside the already
 * byte-identical memmove_src2dest, and not once below 0x2f3e0.  Of the 117
 * sub.w Dy,Dx below that line, 116 take their source from d0-d3, a temporary
 * or the -S scratch; the one exception is a plain assignment that goes
 * through fe_bop, not here.  So the rows are right for the library the
 * corpus checks and wrong for the game code, which is why they are a flag
 * and not a deletion.
 *
 * Separate bodies so the two can be named in the gate: identical ones would
 * merge, and ctasg09 is shared with a dozen rows that must keep firing.
 */
static char const ctasg09r[] = {
	OP, TLEFT, ' ', RADDR, ',', LADDR, '\n',
	0,
	0							/* not ctasg09: identical bodies would merge */
};

const char *const ct_eqreg = ctasg09r;

static char const ctasg22r[] = {
	OP, TRIGHT, ' ', RADDR, ',', LADDR, '\n',
	0,
	0							/* not ctasg22: identical bodies would merge */
};

const char *const ct_eqareg = ctasg22r;

static char const ctasg14[] = {
	OP, TRIGHT, ' ', RADDR, ',', LADDR, '\n',
	EXTL, ' ', LADDR, '\n',
	0
};

static char const ctasg15[] = {
	MOV, ' ', RADDR, ',', CAR, '\n',
	OP, TLEFT, ' ', CAR, ',', LADDR, '\n',
	0
};

static char const ctasg16[] = {
	LEFT, S_INDR,
	CLRL, ' ', CR, '\n',
	OP, TRIGHT, ' ', RADDR, ',', CR, '\n',
	OP, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

/*
 * -p: an assignment whose source is an indexed array element, straight into
 * memory.  ctasg17 below reaches the element by working its address out into
 * an address register; the original renders it as the operand it is, so the
 * whole statement is one move.  p = tab[i] at 0x2d15c is move.w i,d0 /
 * asl.w #2,d0 / lea tab,a0 / move.l 0(a0,d0.w),d(a6).
 */
static char const ctasg17x[] = {
	RIGHT, S_INDR,
	OP, TLEFT, ' ', RADDR, ',', LADDR, '\n',
	0
};

const char *const ct_asgsrc = ctasg17x;

static char const ctasg17[] = {
	RIGHT, S_INDR,
	OP, TLEFT, ' ', ROFFSET, '(', CAR, ')', ',', LADDR, '\n',
	0
};

const char *const ct_asgind = ctasg17;

static char const ctasg18[] = {
	RIGHT, 0,
	EXRL,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

/*
 * -p: p = &frameobj.  The lea's address register is the source of a move to
 * memory, which the 68000 takes directly, so the original does not copy it
 * into a data register first: 17 sites in OMEGA.PRG store a lea straight to
 * memory and none of them goes through Dn.  S_AOK asks for the address
 * register and adopts it as CR.
 */
static char const ctasg18v[] = {
	RIGHT, S_AOK,
	EXRL,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

const char *const ct_asgaddr = ctasg18v;

/*
 * -@idxstore: a memory value stored into an indexed destination folds the
 * index into the instruction.  ctasg19 below renders LOFFSET(CAR) by hand
 * and so cannot carry an index register; this one lets LADDR render the
 * INDEXED node smatch builds.
 */
static char const ctasg19v[] = {
	LEFT, S_INDR,
	OP, TLEFT, ' ', RADDR, ',', LADDR, '\n',
	0
};

const char *const ct_asgstor = ctasg19v;

static char const ctasg19[] = {
	LEFT, S_INDR,
	OP, TLEFT, ' ', RADDR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

/*
 * -R: the newer revision never moves memory to memory.  ctasg20 below builds
 * an address register for each side and copies between them; OMEGA.PRG has
 * one such instruction in the whole image, in strcpy at 0x2fd4a, and that is
 * in the library above 0x2f3e0.  The game code loads the source into a data
 * register first, which also frees the scratch address register so that both
 * sides can use a0 -- see -B.
 */
static char const ctasg20v[] = {
	RIGHT, 0,
	LEFT, S_INDR,
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

const char *const ct_asgthru = ctasg20v;

static char const ctasg20[] = {
	LEFT, S_INDR,
	RIGHT, S_NEXT | S_INDR,
	OP, TLEFT, ' ', ROFFSET, '(', NAR, ')', ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

const char *const ct_asgmem = ctasg20;


static char const ctasg23[] = {
	RIGHT, S_STACK,
	LEFT, S_INDR,
	OP, TLEFT, ' ', POP, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

/*
 * -p: t[i].m = <something needing a register>.  ctasg23 pushes the value and
 * pops it into memory, and the original never does that: of the 80 places it
 * pops the stack, 70 go into a register, five restore the status register in
 * hand-written code, three go to an absolute and two are the helper tails
 * above.  Not one is a store through an address register.  So the value stays
 * in CR and the destination is the indexed store, with the scaled index in
 * NR's register as every -p store has it.
 */
static char const ctasg23v[] = {
	RIGHT, 0,
	LEFT, S_INDR | S_NEXT,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

const char *const ct_asgcall = ctasg23v;

/*
 * -@idxlong: the same indexed store where the value is long-typed -- a call
 * returning LONG assigned into a word array element, scrpal[i] = _xbios(...)
 * at 0x28ea6.  canon leaves the LONG2I conversion in place but the ASSIGN's
 * right operand is still the long node, so the fe_assign row above cannot
 * see it and the store falls to ct_asgptr, which builds the whole
 * destination address in one address register and then asks the subscript
 * for the same one -- code as68 rejects outright.  The body is ctasg23v's;
 * it is aliased here only so smatch can guard the extra row.
 */
static char const ctasg23l[] = {
	RIGHT, 0,
	LEFT, S_INDR | S_NEXT,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

const char *const ct_asgcalll = ctasg23l;

/*
 * -@idxchar: the same indexed store where the *destination* is char-typed --
 * id[i] = toupper(...) at 0x1e610.  fe_assign offers ctasg23v for T_INT and
 * T_LONG destinations only, so a char element assigned a value that needs a
 * register falls to ct_asgptr, which builds the whole address in one address
 * register and then asks the subscript for the same one: move.w into an
 * address register followed by ext.l on it, which as68 rejects outright.  The
 * body is ctasg23v's; it is aliased here only so smatch can guard the extra
 * row.
 */
static char const ctasg23b[] = {
	RIGHT, 0,
	LEFT, S_INDR | S_NEXT,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

const char *const ct_asgcallc = ctasg23b;

/*
 * -@asguext: an unsigned word stored into an indexed long element.  ctasg05v
 * widens the value before the destination's index is compiled; the original
 * computes the word, then the index and the array's lea, and masks last --
 * move.w -4(a6),d0 / addq.w #2,d0 / move.w _curgrp,d1 / muls.w #388,d1 /
 * lea _toffset,a0 / and.l #65535,d0 / move.l d0,0(a0,d1.w) at 0x16160 and
 * 0x165aa, the only two word-to-long indexed stores in the image.
 */
static char const ctasg23u[] = {
	RIGHT, 0,
	LEFT, S_INDR | S_NEXT,
	EXRL,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0,
	0,
	0,
	0,
	0,
	0							/* distinct body: the linker must not merge */
};

const char *const ct_asguext = ctasg23u;

/*
 * -R: the same skeleton for a plain pointer destination.  ctasg06 below saves
 * the destination address on the stack across the right operand's code and
 * pops it back into an address register; OMEGA.PRG has no movea.l (sp)+,An at
 * all, in either cluster.  Recomputing the address after the call is what it
 * does instead -- buf[0] = ... at 0x2eb88 is one moveal of the parameter.
 */
static char const ctasg23c[] = {
	RIGHT, 0,
	LEFT, S_INDR,
	OP, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

const char *const ct_asgptr = ctasg23c;

/*
 * -@mdefer: ctasg23c with the byte mask deferred past the destination's
 * address.  `*code = *(syndat + off + 1) & 0xFF' at 0x7906 is move.b 1(a0),d0
 * / movea.l code,a0 / and.w #255,d0 / move.w d0,(a0).
 */
static char const ctasg23cm[] = {
	RIGHT, 0,
	LEFT, S_INDR,
	EXTW, ' ', CR, '\n',
	OP, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0,
	0
};

const char *const ct_asgmdef = ctasg23cm;


/*
 * -@asgnar: a data register stored into a narrower destination is loaded into
 * a compiler temporary at its own width first.  ctasg09 renders the register
 * straight as the source of the store -- move.b d6,(a3) -- and fe_assign
 * offers it for SU_REG|T_INT against a left operand of any width at all.  The
 * original keeps the two widths apart: move.w d6,d0 then move.b d0,(a3), at
 * 0x2927a, 0x294fa and 0x29518.  The image's six move.b Dn,(An) with n above
 * 2 are two in gfxasm.s, two more hand-written, memset's own char register
 * variable and one misaligned word -- not one of them this shape.
 */
static char const ctasgnar[] = {
	RIGHT, 0,
	EXRL,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0,
	0,
	0,
	0,
	0							/* distinct body: the linker must not merge */
};

const char *const ct_asgnar = ctasgnar;

static struct skeleton const fe_assign[] = {
	{ SU_ADDR | T_ANY, SU_ZERO | T_ANY, ctasg07 },
	{ SU_ADDR | T_LONG, SU_ZERO | T_ANY, ctasg07 },
	{ SU_ANY | T_ANY | T_INDR, SU_ZERO | T_ANY, ctasg08x },
	{ SU_ANY | T_ANY | T_INDR, SU_ZERO | T_ANY, ctasg08 },
	{ SU_ADDR | T_CHAR, SU_ADDR | T_CHAR, ctasg09 },
	{ SU_ADDR | T_INT, SU_ADDR | T_INT, ctasg09 },
	{ SU_ADDR | T_LONG, SU_ADDR | T_LONG, ctasg09 },
	{ SU_ADDR | T_ANY, SU_CONST | T_INT, ctasg09 },
	{ SU_ADDR | T_LONG, SU_CONST | T_INT, ctasg09 },
	{ SU_ADDR | T_CHAR, SU_REG | T_INT, ctasgnar },
	{ SU_ADDR | T_ANY, SU_REG | T_INT, ctasg09 },
	{ SU_ADDR | T_ANY, SU_REG | T_LONG, ctasg09 },
	{ SU_ADDR | T_FLOAT, SU_ADDR | T_FLOAT, ctasg09 },
	{ SU_AREG | T_LONG, SU_ADDR | T_UCHAR, ctasg0a },
	{ SU_AREG | T_ANY, SU_ADDR | T_UCHAR, ctasg0a },
	{ SU_AREG | T_LONG, SU_ADDR | T_CHAR, ctasg10 },
	{ SU_AREG | T_ANY, SU_ADDR | T_CHAR, ctasg10 },
	{ SU_REG | T_LONG, SU_ADDR | T_UNSN, ctasg0b },
	{ SU_REG | T_LONG, SU_ADDR | T_UCHAR, ctasg0b },
	{ SU_REG | T_INT, SU_ADDR | T_UCHAR, ctasg0b },
	{ SU_REG | T_INT, SU_ADDR | T_CHAR, ctasg11 },
	{ SU_REG | T_LONG, SU_ADDR | T_CHAR, ctasg12 },
	{ SU_AREG | T_LONG, SU_ADDR | T_UCHAR, ctasg13 },
	{ SU_AREG | T_LONG, SU_ADDR | T_INT, ctasg22 },
	{ SU_REG | T_LONG, SU_ADDR | T_INT, ctasg14 },
	{ SU_ADDR | T_LONG, SU_ADDR | T_UNSN, ctasg01v },
	{ SU_ADDR | T_LONG, SU_ADDR | T_UNSN, ctasg01 },
	{ SU_ADDR | T_LONG, SU_ADDR | T_INT, ctasg15 },
	{ SU_ANY | T_LONG | T_INDR, SU_ADDR | T_UNSN, ctasg16 },
	{ SU_ADDR | T_CHAR, SU_ANY | T_CHAR | T_INDR, ctasg17x },
	{ SU_ADDR | T_INT, SU_ANY | T_INT | T_INDR, ctasg17x },
	{ SU_ADDR | T_LONG, SU_ANY | T_LONG | T_INDR, ctasg17x },
	{ SU_ADDR | T_CHAR, SU_ANY | T_CHAR | T_INDR, ctasg17 },
	{ SU_ADDR | T_INT, SU_ANY | T_INT | T_INDR, ctasg17 },
	{ SU_ADDR | T_LONG, SU_ANY | T_LONG | T_INDR, ctasg17 },
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, ctasg18v },
	{ SU_ADDR | T_ANY, SU_ANY | T_LONG, ctasg18v },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, ctasg18v },
	{ SU_ADDR | T_LONG, SU_ANY | T_LONG, ctasg18v },
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, ctasg18 },
	{ SU_ADDR | T_ANY, SU_ANY | T_LONG, ctasg18 },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, ctasg18 },
	{ SU_ADDR | T_LONG, SU_ANY | T_LONG, ctasg18 },
	{ SU_ANY | T_INT | T_INDR, SU_ADDR | T_INT, ctasg19v },
	{ SU_ANY | T_CHAR | T_INDR, SU_ADDR | T_CHAR, ctasg19v },
	{ SU_ANY | T_LONG | T_INDR, SU_ADDR | T_LONG, ctasg19v },
	{ SU_ANY | T_INT | T_INDR, SU_ADDR | T_INT, ctasg19 },
	{ SU_ANY | T_CHAR | T_INDR, SU_ADDR | T_CHAR, ctasg19 },
	{ SU_ANY | T_LONG | T_INDR, SU_ADDR | T_LONG, ctasg19 },
	/*
	 * -@idxstore reaches a plain assignment of a constant too: id[i] =
	 * '0' at 0x1e61e.  The same two arms fe_eqop already carries for
	 * t[i] &= 15; without them ctasg19 renders LOFFSET(CAR) and the
	 * destination address is built by hand into the address register
	 * the subscript also wants.  Dead unless -@idxstore is passed.
	 */
	{ SU_ANY | T_ANY | T_INDR, SU_CONST | T_INT, ctasg19v },
	{ SU_ANY | T_LONG | T_INDR, SU_CONST | T_INT, ctasg19v },
	{ SU_ANY | T_ANY | T_INDR, SU_CONST | T_INT, ctasg19 },
	{ SU_ANY | T_LONG | T_INDR, SU_CONST | T_INT, ctasg19 },
	{ SU_ANY | T_FLOAT | T_INDR, SU_ADDR | T_FLOAT, ctasg19 },
	{ SU_ANY | T_INT | T_INDR, SU_ANY | T_ANY, ctasg23cm },
	{ SU_EASY | T_CHAR | T_INDR, SU_EASY | T_CHAR | T_INDR, ctasg20v },
	{ SU_EASY | T_INT | T_INDR, SU_EASY | T_INT | T_INDR, ctasg20v },
	{ SU_EASY | T_LONG | T_INDR, SU_EASY | T_LONG | T_INDR, ctasg20v },
	{ SU_EASY | T_CHAR | T_INDR, SU_EASY | T_CHAR | T_INDR, ctasg20 },
	{ SU_EASY | T_INT | T_INDR, SU_EASY | T_INT | T_INDR, ctasg20 },
	{ SU_EASY | T_LONG | T_INDR, SU_EASY | T_LONG | T_INDR, ctasg20 },
	{ SU_EASY | T_LONG | T_INDR, SU_EASY | T_ANY, ctasg23u },
	{ SU_EASY | T_LONG | T_INDR, SU_EASY | T_INT, ctasg05e },	/* -@extlast only */
	{ SU_EASY | T_ANY | T_INDR, SU_EASY | T_ANY, ctasg05v },
	{ SU_EASY | T_ANY | T_INDR, SU_EASY | T_LONG, ctasg05v },
	{ SU_EASY | T_LONG | T_INDR, SU_EASY | T_ANY, ctasg05v },
	{ SU_EASY | T_LONG | T_INDR, SU_EASY | T_LONG, ctasg05v },
	{ SU_EASY | T_ANY | T_INDR, SU_EASY | T_ANY, ctasg05 },
	{ SU_EASY | T_ANY | T_INDR, SU_EASY | T_LONG, ctasg05 },
	{ SU_EASY | T_LONG | T_INDR, SU_EASY | T_ANY, ctasg05 },
	{ SU_EASY | T_LONG | T_INDR, SU_EASY | T_LONG, ctasg05 },
	{ SU_ANY | T_CHAR | T_INDR, SU_ANY | T_ANY, ctasg23b },
	{ SU_ANY | T_INT | T_INDR, SU_ANY | T_ANY, ctasg23v },
	{ SU_ANY | T_INT | T_INDR, SU_ANY | T_LONG, ctasg23l },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_LONG, ctasg23v },
	{ SU_ANY | T_ANY | T_INDR, SU_ANY | T_ANY, ctasg23c },
	{ SU_ANY | T_ANY | T_INDR, SU_ANY | T_LONG, ctasg23c },
	/*
	 * -R: the two rows below push the value and pop it into memory through
	 * an address register.  OMEGA.PRG stores that way twice and both are
	 * above 0x2f3e0; the game code never does, so the -R rows go first and
	 * their own gate leaves these to the library.
	 */
	{ SU_ANY | T_INT | T_INDR, SU_ANY | T_ANY, ctasg23 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_LONG, ctasg23 },
	{ SU_ANY | T_ANY | T_INDR, SU_ANY | T_ANY, ctasg06 },
	{ SU_ANY | T_ANY | T_INDR, SU_ANY | T_LONG, ctasg06 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_ANY, ctasg06 },
	{ SU_ANY | T_FLOAT | T_INDR, SU_ADDR | T_FLOAT, ctasg06 },
	{ 0, 0, NULL }
};

static char const ctbop00[] = {
	LEFT, 0,
	CLR, ' ', CR, '\n',
	0
};

static char const ctbop01[] = {
	LEFT, 0,
	CLR, TLEFT, ' ', CR, '\n',
	0
};

/*
 * -@addk: these two rows turn x + 0 into a clr of the register the left
 * operand was just loaded into, which is wrong for an add and only ever
 * unreachable because canon deletes the zero term first.  With the zero kept
 * they have to go, and the match falls to ctbop02's plain immediate add.
 */
const char *const ct_addzchr = ctbop00;
const char *const ct_addzero = ctbop01;

/*
 * -@relext: ctbop02 under -K.  A computed char value -- an int assignment
 * whose source is a char, re-promoted as the relational's left operand --
 * is widened and then compared with cmpi, the same encoding ct_relimm gives
 * a computed int.  dofire 0x19624, and 0x2d4ba.
 */
static char const ctbop02k[] = {
	LEFT, 0,
	EXLR,
	'c', 'm', 'p', 'i', TRIGHT, ' ', RADDR, ',', CR, '\n',
	0
};
const char *const ct_relext = ctbop02k;

/*
 * -@relzext: ct_relext's zero row.  A computed char -- (BYTE)(w = c), an int
 * assignment of a char, re-promoted -- tested against zero is widened and
 * tested at int width, ext.w / tst.w, where ctrel01 tests the byte.  TSave
 * 0x1677e and 0xbc6e are the only two ext.w-tst.w pairs in the image.
 */
static char const ctrelzt[] = {
	LEFT, 0,
	EXLR,
	't', 's', 't', TRIGHT, ' ', CR, '\n',
	0,
	0							/* distinct body: identical ones would merge */
};
const char *const ct_relzext = ctrelzt;

static char const ctbop02[] = {
	LEFT, 0,
	EXLR,
	OP, TRIGHT, ' ', RADDR, ',', CR, '\n',
	0
};

static char const ctbop03[] = {
	LEFT, 0,
	CLRL, ' ', NR, '\n',
	MOV, TRIGHT, ' ', RADDR, ',', NR, '\n',
	OP, TLEFT, ' ', NR, ',', CR, '\n',
	0
};

static char const ctbop04[] = {
	CLRL, ' ', CR, '\n',
	MOV, TLEFT, ' ', LADDR, ',', CR, '\n',
	RIGHT, S_NEXT,
	OP, TRIGHT, ' ', NR, ',', CR, '\n',
	0
};

/*
 * -K: comparing a computed value against an immediate is cmpi, not cmp with an
 * immediate source.  Both encodings are four bytes and mean the same thing;
 * OMEGA.PRG has 764 of the cmp form and 136 of the cmpi, and the two coexist
 * inside one function -- parser_find_token has eight and two.  The cmp ones
 * there are -E's promoted char loads and the compare chain c168 never sees,
 * outswitch writing "cmp" itself; the cmpi ones are a value already sitting in
 * CR, from an assignment expression at 0x2d4ba and from an and at 0x2d4e0.
 * That is this row, the one that compiles the left operand and then compares.
 */
static char const ctbop05i[] = {
	LEFT, 0,
	'c', 'm', 'p', 'i', TLEFT, ' ', RADDR, ',', CR, '\n',
	0
};

const char *const ct_relimm = ctbop05i;

/*
 * A register variable compared against an immediate is cmpi, always.
 *
 * ct_relimm above says the same thing for a computed value and hangs off -K,
 * but it can never reach a register variable: an addressable left operand is
 * taken first by the ctasg09 row near the head of fc_rel, which renders the
 * compare in place as cmp.  Over the whole image, compare an immediate
 * against d4..d7 -- the registers Alcyon gives to register variables, since
 * HICREG is 2 -- and the original writes cmpi 19 times and cmp not once.
 * The nine cmp #imm,d4..d7 that a scan does find are eight inside the
 * hand-written copyprot.s and one at 0x309de in the library.
 *
 * Unlike ct_relimm this is not restricted to a relational: 0x2972e is an
 * equality and still cmpi.  It does hang off -K, whose meaning it extends
 * from a computed value to a register variable: left ungated the corpus
 * falls from 62 byte-identical objects to 49, so the kit's own revision
 * really does write cmp here and the choice stays per module.
 */
static char const ctrel05r[] = {
	'c', 'm', 'p', 'i', TLEFT, ' ', RADDR, ',', LADDR, '\n',
	0
};
const char *const ct_relrimm = ctrel05r;

static char const ctbop05[] = {
	LEFT, 0,
	OP, TLEFT, ' ', RADDR, ',', CR, '\n',
	0
};

/*
 * -v: compare two chars as bytes.  ctbop05 wants the right addressable, and an
 * indirection through a pointer variable is not -- sucomp bumps it to SU_EASY,
 * which is why the { SU_ANY | T_CHAR, SU_ADDR | T_CHAR } row above cannot be
 * reached and the generic ctbop06 loads both operands into registers instead.
 * This is ctrel02's shape with the left evaluated first, so the pointer is
 * materialised with S_INDR the way every other T_INDR row does it.
 */
/*
 * -E: the newer cluster promotes a char to an int before comparing it with a
 * constant, where the older one compares the byte in place.  The split is
 * total: OMEGA.PRG has 25 cmpi.b #imm,(An) and every one is at 0x2f3e0 or
 * above, against 69 moveb / extw / cmpw #imm and every one below it.
 */
static char const ctrelcv[] = {
	LEFT, 0,
	OP, TRIGHT, ' ', RADDR, ',', CR, '\n',
	0
};

const char *const ct_relprom = ctrelcv;

/*
 * -@relnr at char width: ctrel06n's char twin.  The
 * { SU_ANY|T_CHAR, SU_ANY|T_CHAR|T_INDR } rows below render the right operand
 * inside the cmp -- ctrelc as ROFFSET(CAR) and ctrelcx as RADDR -- so a byte
 * compare whose right operand is an indexed array element never reaches the
 * reordering rows the int width has.  The four HQ-position opcodes (0x1a268,
 * 0x1a324, 0x1a462, 0x1a4fc) compare curtnk->tr_reg[k] against strty[n] or
 * strtx[n], and the original computes the table element first, into NR, then
 * the member into CR and cmp.b NR,CR -- ctrel06n's shape at byte width, where
 * TLEFT keeps the compare a cmp.b and ctrel06n's TEITHER would widen it.  The
 * distinct trailing zeroes keep this body from being merged with ctrel06n's:
 * the gate tests sk_def by pointer.
 */
static char const ctrelcn[] = {
	RIGHT, S_NEXT | S_CVT,
	LEFT, 0,
	EXLR,
	EXRLN,
	OP, TLEFT, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0,
	0,
	0,
	0
};

const char *const ct_relcnr = ctrelcn;

/*
 * -@relcidx: ct_relidx's char twin.  The right operand is an indexed array
 * element and the compare is byte against byte, so the scaled subscript
 * folds into the effective address -- cmp.b 0(a0,d1.w),d0 -- instead of
 * being added up into an address register of its own.  ct_relidx carries
 * the same rule at int width and hangs off -@cmpidx and -J; the char row
 * had no twin, and its S_INDR operand came out as a plain (An).
 */
static char const ctrelcx[] = {
	LEFT, 0,
	RIGHT, S_INDR | S_NEXT,
	OP, TLEFT, ' ', RADDR, ',', CR, '\n',
	0
};

const char *const ct_relcidx = ctrelcx;

static char const ctrelc[] = {
	LEFT, 0,
	RIGHT, S_INDR,
	OP, TLEFT, ' ', ROFFSET, '(', CAR, ')', ',', CR, '\n',
	0
};

const char *const ct_relchar = ctrelc;

static char const ctbop06[] = {
	LEFT, 0,
	EXLR,
	RIGHT, S_NEXT,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0
};

/*
 * -q: the same skeleton with the two operands evaluated in the other order.
 * The original's revision computes the right before the left, which is what
 * puts a constant left operand after the right's own code rather than before
 * it.  The registers do not move: the right still goes to NR and the left to
 * CR, and both extends stay where they were relative to the operand they
 * widen.
 */
/*
 * -P: a memory operand that has to be promoted before an arithmetic op does
 * not take a compiler temporary -- it is loaded in place into the scratch
 * register, the same one -S uses for a shift count, and promoted there.
 *
 * add, sub, and and or all route to FR_ADD, so one row there covers the four
 * of them; xor is the only operator with a table of its own and needs the
 * row repeated in fr_xor.
 *
 * The split is arithmetic against comparison, not one register against
 * another.  Over the whole text, a promoted memory operand feeding add, sub
 * or and is in d3 at 92 sites (48 of them the byte-to-word form this row
 * renders) and in a compiler temporary at 3, one of which is in the library
 * cluster; feeding cmp it is in d1 at 79 sites and in d3 at none.  So the
 * -E rows, which are the compare side of the same question, are right to
 * keep using an ordinary register.
 */
static char const ctbop06s[] = {
	LEFT, 0,
	MOV, TRIGHT, ' ', RADDR, ',', SCR, '\n',
	EXTW, ' ', SCR, '\n',
	OP, TEITHER, ' ', SCR, ',', CR, '\n',
	0
};
const char *const ct_bopscr = ctbop06s;

/*
 * -6: an indirect member as the right operand of an arithmetic op folds into
 * the instruction -- add.w 22(a0),d0, not a load into a temporary and then
 * add.w d1,d0.  sucomp scores p->m as SU_EASY, and fr_add's folding row
 * ctbop02 needs SU_ADDR, so the operand never reaches it; fr_mult and fr_div
 * both carry the shape already (ctmul02, ctdiv4a) and the compare side has it
 * as ctrelc, whose body this is with the operator's own type.
 *
 * add.w d16(An),Dn stands 148 times in the image and every one is below
 * 0x2f3e0 -- none in the library the corpus checks, which is why this is a
 * flag and not an unconditional row.
 */
static char const ctbop02i[] = {
	LEFT, 0,
	RIGHT, S_INDR,
	OP, TLEFT, ' ', ROFFSET, '(', CAR, ')', ',', CR, '\n',
	0,
	0							/* not ctrelc: identical bodies would merge */
};
const char *const ct_bopindr = ctbop02i;

static char const ctbop02l[] = {
	LEFT, 0,
	RIGHT, S_INDR | S_NEXT,
	OP, TLEFT, ' ', ROFFSET, '(', NAR, ')', ',', CR, '\n',
	0,
	0,
	0							/* distinct body: identical ones would merge */
};
const char *const ct_bopindl = ctbop02l;

/*
 * -@bopidx: the same fold where the indirect operand is an indexed array
 * element.  ctbop02i renders ROFFSET(CAR) by hand and so has nowhere to put
 * an index register, which is why `x + t[i].m' comes out as a load into a
 * temporary and then an add.  RADDR renders the INDEXED node smatch builds,
 * giving the original's single `add.w d(An,Dn.w),Dm'.
 */
static char const ctbop02x[] = {
	LEFT, 0,
	RIGHT, S_INDR | S_NEXT,
	OP, TLEFT, ' ', RADDR, ',', CR, '\n',
	0,
	0,
	0						/* distinct body: the linker must not merge these */
};

const char *const ct_bopidx = ctbop02x;

/*
 * -@bopidxl: ct_bopidx at long width.  sub.l d(An,Dn.w),Dm -- the tank
 * block's length, tnkend[t] - tnkptr[t], at 0x683e.
 */
static char const ctbop02xl[] = {
	LEFT, 0,
	RIGHT, S_INDR | S_NEXT,
	OP, TLEFT, ' ', RADDR, ',', CR, '\n',
	0,
	0,
	0,
	0						/* distinct body: the linker must not merge these */
};

const char *const ct_bopidxl = ctbop02xl;

/*
 * -@scridx: ct_bopscrl's indexed twin.  ctbop06t promotes a memory word to
 * long in the scratch register before a long add, but it renders the right
 * operand inline and so only reaches one that is already addressable; an
 * indexed array element falls past it into ctbop06d and is loaded into the
 * next free data register instead.  Descending the right side the way
 * ct_bopidx does builds the INDEXED node, and RADDR then renders it, giving
 * the original's move.w d(An,Dn.w),d3 / ext.l d3 / add.l d3,Dm at 0x1d8a6
 * and 0x1d8ce -- and, with the same shape, at 0xaf60, 0xaf8a and 0xfdbe.
 */
static char const ctbop06ti[] = {
	LEFT, 0,
	RIGHT, S_INDR | S_NEXT,
	MOV, TRIGHT, ' ', RADDR, ',', SCR, '\n',
	EXRSCR,
	OP, TEITHER, ' ', SCR, ',', CR, '\n',
	0,
	0,
	0						/* distinct body: the linker must not merge these */
};

const char *const ct_bopscri = ctbop06ti;

/*
 * -@scrbidx: ct_bopscr's indexed twin, the byte-to-word counterpart of
 * ctbop06ti above.  ctbop06s promotes a memory byte into the scratch
 * register before a word add, but it renders the right operand inline and
 * so only reaches one that is already addressable; a table element whose
 * subscript is itself a load -- tab[p->part[2]] -- falls past it and is
 * loaded into the next free data register instead.  Descending the right
 * side the way ctbop06ti does builds the INDEXED node and RADDR renders it,
 * giving move.b d(An,Dn.w),d3 / ext.w d3 / add.w d3,Dm.  The row sits below
 * ctbop06v so a constant left operand still reaches -q's reordering.
 */
static char const ctbop06si2[] = {
	LEFT, 0,
	RIGHT, S_INDR | S_NEXT,
	MOV, TRIGHT, ' ', RADDR, ',', SCR, '\n',
	EXTW, ' ', SCR, '\n',
	OP, TEITHER, ' ', SCR, ',', CR, '\n',
	0,
	0,
	0						/* distinct body: the linker must not merge these */
};

const char *const ct_bopscrx = ctbop06si2;

/*
 * -@scrind: ct_bopscr's indirect twin.  ctbop06s promotes a memory byte in
 * the scratch register before a word add or sub, but it renders the right
 * operand inline and so only reaches one that is already addressable; a
 * member byte reached through a pointer -- p->m[k] -- is SU_EASY|T_INDR and
 * falls past it into the generic rows, which load it into the next free data
 * register instead.  Compiling the right sub-tree straight into the scratch
 * register, which S_SCR is, gives the original's move.b d16(An),d3 /
 * ext.w d3 / sub.w d3,Dm -- the ext comes from the sub-tree, so the body
 * carries no extend of its own.
 *
 * Same scan as ct_bopscr's, restricted to the indirect shape: move.b
 * d16(An),dN then ext.w dN then a word add/sub/and/or into another register
 * is in d3 at 24 sites in OMEGA.PRG (12 add, 12 sub) and in a compiler
 * temporary at none; in d1 the same shape appears 11 times and every one of
 * them feeds cmp, which is the compare side the -E rows own.
 */
static char const ctbop06si[] = {
	LEFT, 0,
	RIGHT, S_SCR,
	OP, TEITHER, ' ', SCR, ',', CR, '\n',
	0,
	0,
	0						/* distinct body: the linker must not merge these */
};

const char *const ct_bopscrn = ctbop06si;

/*
 * -@scrmask: ct_bopscr for a -Y byte mask.  Under -P a promoted memory byte
 * added to or subtracted from a word goes to the scratch register; the
 * original does the same when the promotion is written as `c & 0xff':
 * y + (p.p_y & 0xff) at 0x1709c is move.b -3(a6),d3 / and.w #255,d3 /
 * add.w d3,d0.  The mask is compiled whole into the scratch register.
 */
static char const ctbop06sm[] = {
	LEFT, 0,
	RIGHT, S_SCR,
	OP, TEITHER, ' ', SCR, ',', CR, '\n',
	0,
	0,
	0,
	0						/* distinct body: the linker must not merge these */
};

const char *const ct_bopscrm = ctbop06sm;

/*
 * -j: a char register variable as the right operand of an arithmetic op is
 * promoted where it sits.  The stock path evaluates the operand as a
 * sub-tree, which copies it into a temporary and extends that; the original
 * writes ext.w on the variable's own register and operates straight from it,
 * two bytes shorter and one register cheaper.  Sign-extending in place is
 * safe -- the low byte is the whole of a char and ext.w does not touch it --
 * and any later use re-extends before reading it as an int.
 *
 * There is no RIGHT directive here on purpose: naming the operand through
 * RADDR twice is what keeps it out of a sub-tree evaluation.
 */
static char const ctbop06j[] = {
	LEFT, 0,
	EXLR,
	EXTW, ' ', RADDR, '\n',
	OP, TEITHER, ' ', RADDR, ',', CR, '\n',
	0
};
const char *const ct_bopregc = ctbop06j;

/*
 * The same row one width up: a memory word promoted to long before an
 * arithmetic op goes to the scratch register too, not to a temporary.
 * EXTL renders as ext.l, or as the and.l #$ffff mask when -y says the
 * operand is unsigned -- which is the form linewds and nplanes take.
 *
 * Same scan as above, restricted to the word-to-long shape: move.w <mem>,dN
 * then ext.l dN then a long add/sub/and/or into another register is in d3 at
 * 49 sites and in d1 at 3, and all three of those are frame operands in the
 * library cluster.  It is the other half of the 92 the byte form left
 * unaccounted for.
 */
static char const ctbop06t[] = {
	LEFT, 0,
	MOV, TRIGHT, ' ', RADDR, ',', SCR, '\n',
	EXRSCR,
	OP, TEITHER, ' ', SCR, ',', CR, '\n',
	0
};
const char *const ct_bopscrl = ctbop06t;

/*
 * -4: the left operand's promotion waits for the right sub-tree.  ctbop06
 * above extends the left operand as soon as it is loaded, then computes the
 * right; the original computes the right first and extends the left after,
 * so *dp & ~m comes out move.b d6,d1 / not.b d1 / ext.w d0 rather than
 * ext.w d0 / move.b d6,d1 / not.b d1.  Same instructions, same length, the
 * order is the whole difference -- which is why no existing flag reaches it.
 */
static char const ctbop06x[] = {
	LEFT, 0,
	RIGHT, S_NEXT,
	EXTW, ' ', CR, '\n',
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0							/* not ctbop06: identical bodies would merge */
};

const char *const ct_bopdefer = ctbop06x;

static char const ctbop06v[] = {
	RIGHT, S_NEXT | S_CVT,
	LEFT, 0,
	EXLR,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0
};

const char *const ct_bopright = ctbop06v;

/*
 * -@right in a relational: the same body as ctbop06v, in its own array so the
 * two rows stay distinguishable to the gate in match().  The trailing second
 * zero keeps the linker from merging two identical bodies into one address.
 */
static char const ctrel06v[] = {
	RIGHT, S_NEXT | S_CVT,
	LEFT, 0,
	EXLR,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0
};

const char *const ct_relright = ctrel06v;

/*
 * -@relvh: ctrel06v's body once more, for a word relational whose right
 * operand is hard -- a call with arithmetic hung off it, which sucomp scores
 * SU_VHARD.  Every ctrel06v row above stops at SU_EASY on the right, so such
 * a compare falls past ctbop06c (left must be long), past ctbop06w (-X, left
 * SU_ADDR and right a bare call) and onto ctbop09, which stacks the left
 * operand across the call.  The -X comment already records this hole for the
 * bare-call case; this is its call-plus-arithmetic twin.
 */
static char const ctrel06vh[] = {
	RIGHT, S_NEXT | S_CVT,
	LEFT, 0,
	EXLR,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0
};

const char *const ct_relvh = ctrel06vh;

/*
 * -@reldefer: ctbop06x's deferred promotion in a relational.  A char left
 * operand against a computed word is loaded as a byte, the right operand is
 * worked out in NR, and only then is the left widened: move.b curtank,d0 /
 * move lsttop,d1 / addq #5,d1 / ext.w d0 / cmp d1,d0 at 0x882c, and the
 * same shape against numtank - 1 at 0x5804.  Distinct body so the gate in
 * match() can tell the row apart.
 */
static char const ctrel06x[] = {
	LEFT, 0,
	RIGHT, S_NEXT,
	EXTW, ' ', CR, '\n',
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0
};

const char *const ct_reldefer = ctrel06x;

/*
 * -@reldefh: ctrel06x for a hard right operand, `lastval[i] != (v = f())'.
 * The char left is loaded unwidened into CR, the assignment is worked out
 * in NR -- the call spills CR across itself -- and only then is the left
 * widened: move.b / move.l d0,-(sp) / jsr / move.l d0,d1 / move.l (sp)+,d0 /
 * move d1,v / ext.w d0 / cmp d1,d0 at 0x60d4, 0x6226, 0x641a and 0x6482,
 * the only four in the image.  Distinct body so match() can tell it apart.
 */
static char const ctrel06xh[] = {
	LEFT, 0,
	RIGHT, S_NEXT,
	EXTW, ' ', CR, '\n',
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0,
	0
};

const char *const ct_reldefh = ctrel06xh;

/*
 * -@relnr: the relational twin of -@bopnr's ctbop06vn.  ctrel06v above
 * reorders a hard right operand in front of the left, but only where the
 * left is addressable; when both operands are hard the relational table has
 * no reordering row at all and the compare falls onto ctbop06, which
 * evaluates the left first.  0x21a3c compares a pointer dereference against
 * an indexed table element four times over and the original computes the
 * table element first, into NR -- same instructions, same registers, the
 * order is the whole difference.  The trailing zeroes keep this body from
 * merging with ctrel06v's.
 */
static char const ctrel06n[] = {
	RIGHT, S_NEXT | S_CVT,
	LEFT, 0,
	EXLR,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0,
	0,
	0
};

const char *const ct_relnr = ctrel06n;

/*
 * -@relld: a relational whose left operand is computed and whose right is a
 * plain memory word.  The int table has carried { SU_ANY|T_INT, SU_ADDR|T_INT,
 * ctbop05 } since the start, which renders the right operand in place as
 * `cmp.w d(a6),d0'.  optchk at 0x202ac instead loads it -- `move.w 8(a6),d1 /
 * cmp.w d1,d0' -- for `(dspopt & mask) == mask'.  This is ctbop06's body,
 * which is where the compare already lands once the right operand has any code
 * of its own; the flag only lets an addressable one reach it.  The trailing
 * zeroes keep this body from merging with ctbop06's.
 */
static char const ctrel06a[] = {
	LEFT, 0,
	EXLR,
	RIGHT, S_NEXT,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0,
	0,
	0,
	0
};

const char *const ct_relld = ctrel06a;

/*
 * -q with two hard operands.  ctbop07 pushes the right operand and adds it
 * back off the stack, and OMEGA.PRG has no such instruction: 206 register to
 * register binops below 0x2f3e0, seven above, and not one add.l (sp)+,Dn
 * anywhere.  The right operand is moved to NR instead.
 *
 * The move has to be written out rather than asked for with S_NEXT, because
 * S_NEXT adopts whatever register the sub-tree used and a call leaves its
 * result in CR -- LEFT would then overwrite it.
 */
static char const ctbop06c[] = {
	RIGHT, 0,
	MOVL, ' ', CR, ',', NR, '\n',
	LEFT, 0,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0
};

const char *const ct_bopreg = ctbop06c;

/*
 * -@bopvhl: ct_bopreg's long twin.  The -q row in the binop table is
 * `{ SU_EASY | T_LONG, SU_ANY | T_ANY, ctbop06c }' -- a long left operand
 * against an *int* right one -- so `2L + t - timrd()', whose right operand
 * is a call returning a long, falls past it and past every other register
 * row (all of them T_ANY) onto ctbop08, which spills the call's result to
 * the stack and pops it back.  OMEGA.PRG has no arithmetic with (sp)+ as a
 * source; the result is moved to NR instead, which is this body.  The
 * relational table already carries the matching long/long row; the binop
 * table has only the T_ANY one, so this completes the pair.
 */
static char const ctbop06cl[] = {
	RIGHT, 0,
	MOVL, ' ', CR, ',', NR, '\n',
	LEFT, 0,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0,
	0					/* distinct body: the linker must not merge these */
};
const char *const ct_bopregl = ctbop06cl;

/*
 * -@addzvh: a long constant plus (a long constant plus a very hard operand),
 * `0L + (0L + (curblk * 25L + blkbuf))'.  The stock rows spill the inner sum
 * and then the outer one, add.l (sp)+,R0 twice.  The original loads the inner
 * constant into NR first, works the hard operand out in CR -- the lmul helper
 * leaves d1 alone -- adds CR to NR, and then loads the outer constant into CR
 * and adds NR: move.l #0,d1 / ... jsr lmul / move.l (sp)+,d0 / add.l
 * _blkbuf,d0 / add.l d0,d1 / move.l #0,d0 / add.l d1,d0, at 0x1d40 and
 * 0x2f68, the terrain editor's two block addresses.
 */
static char const ctaddzv[] = {
	RLNR,
	RRCR,
	OP, TEITHER, ' ', CR, ',', NR, '\n',
	LEFT, 0,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0,
	0,
	0							/* distinct body: identical ones would merge */
};
const char *const ct_addzvh = ctaddzv;

/*
 * -@idxl3: ctaddzv's body where the two outer operands are not constants --
 * BLKCELL(BLOCK(n), r, c) with a real row and column, (LONG) c + ((LONG) r *
 * 5 + ((LONG) n * 25 + blkbuf)).  The row product goes into NR, the block
 * address is worked out in CR (lmul leaves NR alone), CR is added to NR, the
 * column is loaded into CR and NR added to it.  Stored through, with the
 * value in d0: move.b -1(a6),d2 / ... / lmul into d2 / lmul into d1 / add.l
 * _blkbuf,d1 / add.l d1,d2 / move.b -2(a6),d1 / ... / ext.l d1 / add.l
 * d2,d1 / movea.l d1,a0 / move.b d0,(a0) at 0x2fb8, tecpblk's block copy.
 */
static char const ctaddzv3[] = {
	RLNR,
	RRCR,
	OP, TEITHER, ' ', CR, ',', NR, '\n',
	LEFT, 0,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0, 0, 0, 0, 0, 0, 0, 0, 0	/* distinct body: identical ones would merge */
};
const char *const ct_idxl3 = ctaddzv3;

/*
 * -X: the same register form for a word compare whose right operand is a
 * call.  The left operand must be SU_EASY or lower.  This skeleton parks the
 * call's result in NR and then compiles the left, and nothing tells the
 * allocator NR is taken -- a left that needs a register of its own gets NR
 * and destroys the result.  ctbop06c above had the same hole with SU_ANY on
 * the left, since this body is a copy of it; both are bounded now.  For a
 * hard left the original spills it long across the call anyway, which is what
 * the rows below already do.  The bound is SU_ADDR and not SU_EASY: a left
 * that needs two registers scores SU_EASY exactly, and sk_left matches on
 * <=, so SU_EASY still admitted it.  SU_ADDR is an addressable operand,
 * which is what all nine sites have.  The rows above cover the long case; this is its word twin, which
 * had none, so a word relational against a call fell through to ctbop09 and
 * parked the result on the stack instead.  Over the whole text the register
 * shape -- jsr, move.l d0,d1, move.w mem,d0, cmp.w d1,d0 -- stands at nine
 * sites, every one below 0x2f3e0, and the stack shape it replaces at none:
 * there is exactly one cmp.w (sp)+,d0 in the image and it is at 0x2fee0, in
 * the library.  Gated on the call because that is what all nine are; a row
 * broad enough to take any hard right operand would displace ctbop09v.
 */
static char const ctbop06w[] = {
	RIGHT, 0,
	MOVL, ' ', CR, ',', NR, '\n',
	LEFT, 0,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0
};
const char *const ct_bopcall = ctbop06w;

/*
 * -@globidx: ctbop06w's body for a left operand that is a constant element
 * of an array member reached through a global pointer -- curtnk->tr_reg[19].
 * The rows above stop at SU_ADDR because a left that needs a data register
 * of its own would be handed NR and destroy the call's result; this one
 * needs a scratch *address* register and nothing else, so the result is
 * safe in NR.  Without it `curtnk->tr_reg[19] - opval()' falls to ctbop09
 * and subtracts the call's result off the stack, and OMEGA.PRG has no
 * sub.w (sp)+,Dn anywhere.
 */
static char const ctbop06wg[] = {
	RIGHT, 0,
	MOVL, ' ', CR, ',', NR, '\n',
	LEFT, 0,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0,
	0,
	0					/* distinct body: identical ones would merge */
};
const char *const ct_bopglobi = ctbop06wg;

/*
 * -@bopaddc: ctbop06w's body once more, for a left operand that is an
 * addressable value plus a constant -- `col + 1 + wordwid(p)'.  sucomp scores
 * an ADD SU_EASY, so such a left falls past ctbop06w's SU_ADDR bound and the
 * binop lands on ctbop09, which pushes the call's result and pops it back.
 * OMEGA.PRG has no add.w (sp)+,Dn and no sub.w (sp)+,Dn anywhere in its text
 * (nor a long twin of either), so that shape is never the original's.  The
 * left here needs only CR -- a load and an addq -- so NR still holds the
 * call's result when the operator runs, which is the hole ctbop06w's SU_ADDR
 * bound is protecting against.
 */
static char const ctbop06wk[] = {
	RIGHT, 0,
	MOVL, ' ', CR, ',', NR, '\n',
	LEFT, 0,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0,
	0,
	0,
	0					/* distinct body: identical ones would merge */
};
const char *const ct_bopaddc = ctbop06wk;



/*
 * -p with -q: &t[i].  The left operand is a lea, and the original adds its
 * address register to the index rather than copying it into a data register
 * and adding the index to that -- so the right operand is the accumulator
 * here, and the widening applies to it, after the lea.
 */
/*
 * A static's or a function's address as the right operand of a compare: the
 * address goes into an address register with a lea and the compare is against
 * that, not against an immediate.  sucomp gives an ADDR node SU_ADDR, so the
 * ctbop05 rows render it inline as cmp.l #_sym,Dn -- a shape with no site at
 * all in the image, while the lea form stands at three: 0x2adbc, 0x2adf6 and
 * 0x2b04c, the supervisor-mode stack test in rhz200 and in the two sound
 * register writers.  codegen.c's -p arm already materialises exactly this
 * node as a lea; this is the compare table agreeing with it.
 */
static char const ctbop06y[] = {
	LEFT, 0,
	RIGHT, S_NEXT | S_AOK,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0
};
const char *const ct_bopsym = ctbop06y;

/*
 * -@bopauto: ctbop06y for a frame object's address.  Same body; a separate
 * skeleton so the table row can be gated on its own.
 */
static char const ctbop06ya[] = {
	LEFT, 0,
	RIGHT, S_NEXT | S_AOK,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0							/* distinct body: identical ones would merge */
};
const char *const ct_bopfrm = ctbop06ya;

/*
 * -@subsym: ctbop06y in the arithmetic table, for a long subtract.  A
 * static's address as the right operand goes into an address register with
 * a lea and is subtracted from there -- `edbufp - edbufs' is move.l
 * _edbufp,d0 / lea _edbufs,a0 / sub.l a0,d0 at 0x10aaa, and 0x1071a has
 * the same shape -- where ctbop02 renders sub.l #_edbufs,d0, which occurs
 * nowhere in OMEGA.PRG (no subi.l or addi.l against a data or bss address
 * at all).
 */
static char const ctbop06ys[] = {
	LEFT, 0,
	RIGHT, S_NEXT | S_AOK,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0,
	0,
	0							/* distinct body: identical ones would merge */
};
const char *const ct_bopsub = ctbop06ys;

/*
 * -@subauto: ctbop06ys for a FRAME object's address.  `(WORD) (p - buf)'
 * with buf a local array is move.l p,d0 / lea buf,a0 / sub.l a0,d0 at
 * 0x1014e and 0x1016a; the address scores SU_EASY, so ct_bopsub's SU_ADDR
 * row cannot reach it.
 */
static char const ctbop06yf[] = {
	LEFT, 0,
	RIGHT, S_NEXT | S_AOK,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0,
	0,
	0,
	0							/* distinct body: identical ones would merge */
};
const char *const ct_subfrm = ctbop06yf;

/*
 * -@submem: ctbop06ys for a pointer's member-array address.  `tr_pc -
 * tnkptr[t]->tr_mem' is move.l 32(a0),d0 / ... / movea.l 0(a0,d1.w),a0 /
 * lea 168(a0),a0 / sub.l a0,d0 at 0xb6f0: the member address stays in the
 * address register -memval builds it in, and is subtracted from there.
 */
static char const ctbop06ym[] = {
	LEFT, 0,
	RIGHT, S_NEXT | S_AOK,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0,
	0,
	0,
	0,
	0							/* distinct body: identical ones would merge */
};
const char *const ct_submem = ctbop06ym;

/*
 * -@idx2d: the outer add of a two-dimensional subscript.  The inner add is
 * ct_bopaddr's -- move the scaled row index into the accumulator, lea the
 * array base, ext.l, add the base in -- and the original then compiles that
 * whole row address into the SCRATCH register and makes the column index the
 * accumulator, so a[i][j] comes out
 *
 *	move i,d1 / asl #6,d1 / lea _a,a0 / ext.l d1 / add.l a0,d1
 *	move j,d0 / ext.l d0 / add.l d1,d0 / move.l d0,a0
 *
 * ctbop06 above renders the same instructions with d0 and d1 exchanged: it
 * evaluates the left operand into CR and the right into NR.  The body here
 * is ctbop06 with the two targets swapped, and the emission order kept --
 * the left sub-tree still goes first, which is what separates it from
 * ctbop06v (-q, right operand first) and ctbop06a (ct_bopaddr's own order).
 */
static char const ctbop06d[] = {
	LEFT, S_NEXT,
	EXLRN,
	RIGHT, 0,
	EXRL,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0,
	0							/* distinct body: identical ones would merge */
};

const char *const ct_bopidx2 = ctbop06d;

/*
 * -@idx2dr: a[i][j] where the scaled column subscript has code of its own --
 * an element of another array, not a plain variable.  The original computes
 * the column first, as the word it is, into the accumulator; then the row
 * address into NR; and only then widens the column.  TSave 0x166d6:
 *
 *	move 8(a0,d0.w),d0 / asl #2,d0 / move grp,d1 / muls #388,d1 /
 *	lea _toffset,a0 / ext.l d1 / add.l a0,d1 / ext.l d0 / add.l d1,d0
 */
static char const ctbop06r[] = {
	RIGHT, S_CVT,
	LEFT, S_NEXT,
	EXRL,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0,
	0,
	0							/* distinct body: identical ones would merge */
};

const char *const ct_bopidx2r = ctbop06r;

static char const ctbop06a[] = {
	RIGHT, 0,
	LEFT, S_NEXT | S_AOK,
	EXTL, ' ', CR, '\n',
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0
};

const char *const ct_bopaddr = ctbop06a;

/*
 * -@adrnr: ctbop06a once more, for an array base whose subscript is hard --
 * a call, say.  Every ctbop06a row above stops at SU_EASY on the right, so
 * `line[strlen(line)]' falls past them and the frame base is materialised
 * into CR while the call's result is pushed aside; the original renders it
 * exactly as the easy case, with the subscript in CR and the base added in
 * from the lea's address register.
 */
static char const ctbop06ah[] = {
	RIGHT, 0,
	LEFT, S_NEXT | S_AOK,
	EXTL, ' ', CR, '\n',
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0							/* distinct body: identical ones would merge */
};

const char *const ct_bopadrh = ctbop06ah;

/*
 * -@bopnr (experimental): ctbop06 / ctbop06v with the right operand allowed
 * to be hard.  The right subtree is compiled straight into NR and the call
 * inside it spills CR itself, rather than the whole operand going through
 * the stack (ctbop09) or being copied with an extra move.l (ctbop06c/cw).
 */
static char const ctbop06n[] = {
	LEFT, 0,
	EXLR,
	RIGHT, S_NEXT,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0
};
const char *const ct_bopnr = ctbop06n;

static char const ctbop06vn[] = {
	RIGHT, S_NEXT | S_CVT,
	LEFT, 0,
	EXLR,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0
};
const char *const ct_bopnrv = ctbop06vn;

static char const ctbop07[] = {
	RIGHT, 0,
	EXRL,
	MOVL, ' ', CR, ',', PSH, '\n',
	LEFT, 0,
	OP, TLEFT, ' ', POP, ',', CR, '\n',
	0
};

static char const ctbop08[] = {
	RIGHT, S_STACK,
	LEFT, 0,
	EXLR,
	OP, TRIGHT, ' ', POP, ',', CR, '\n',
	0
};

static char const ctbop09[] = {
	RIGHT, S_STACK,
	LEFT, 0,
	OP, ' ', POP, ',', CR, '\n',
	0
};

/*
 * -v: a binop whose two operands are both hard, two calls for instance.
 * ctbop09 above pushes the right operand at its own width and evaluates the
 * left into the register, so the compare pops.  Origin's revision does the
 * opposite: the left first, spilled long, then the right, which is moved aside
 * so the left can come back into the compare's own register.
 */
static char const ctbop09v[] = {
	LEFT, 0,
	MOVL, ' ', CR, ',', PSH, '\n',
	RIGHT, 0,
	MOVL, ' ', CR, ',', NR, '\n',
	MOVL, ' ', POP, ',', CR, '\n',
	OP, ' ', NR, ',', CR, '\n',
	0
};

const char *const ct_bophard = ctbop09v;

/*
 * -@bopvh: ctbop09v's body in the binop table, for the case ctbop09vc below
 * cannot take -- a bare call on the right, with no arithmetic hung off it,
 * so there is no RCORE/RREST split to make.  Without it such a binop falls
 * to ctbop09, which pushes the call's result at its own width and subtracts
 * it off the stack; OMEGA.PRG has no sub.w (sp)+,Dn anywhere.
 */
static char const ctbop09vb[] = {
	LEFT, 0,
	MOVL, ' ', CR, ',', PSH, '\n',
	RIGHT, 0,
	MOVL, ' ', CR, ',', NR, '\n',
	MOVL, ' ', POP, ',', CR, '\n',
	OP, ' ', NR, ',', CR, '\n',
	0,
	0							/* distinct body: identical ones would merge */
};

const char *const ct_bopvhcl = ctbop09vb;

/*
 * -@bopvh: ctbop06c's word twin.  The stock row bounds the left operand
 * at T_LONG, so `28 - strlen(s)' -- a word constant against a call -- falls
 * past it to ctbop09 and the call's result goes through the stack.
 */
static char const ctbop06cw[] = {
	RIGHT, 0,
	MOVL, ' ', CR, ',', NR, '\n',
	LEFT, 0,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0
};
const char *const ct_bopregw = ctbop06cw;

/*
 * -@bopvhk: ctbop06cw for a right operand that is arithmetic hung off a
 * call.  Only the call is rendered into CR; the result moves to NR at once
 * and the rest of the right operand is finished there, before the constant
 * left operand is loaded -- `8048 - strlen(s) * 2' at 0xa712 is jsr strlen /
 * move.l d0,d1 / asl.w #1,d1 / move #8048,d0 / sub.w d1,d0, where ctbop06cw
 * shifts in d0 and moves afterwards.
 */
static char const ctbop06ck[] = {
	RCORE,
	MOVL, ' ', CR, ',', NR, '\n',
	RREST,
	LEFT, 0,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0,
	0,
	0,
	0,
	0							/* distinct body: identical ones would merge */
};
const char *const ct_bopvhk = ctbop06ck;

/*
 * -@suhard: ctbop06ck and ctbop06cw for a left operand that is SU_EASY.  Their
 * rows stop at SU_ADDR because a left that needs two registers used to score
 * SU_EASY exactly and would be handed NR; under -@suhard such a left scores
 * SU_HARD, so an SU_EASY left needs CR alone and the call's result is safe in
 * NR.  scalexy's (y - 6000) * scale + (scrhigh() >> 1) at 0x2bec2 is jsr /
 * move.l d0,d1 / asr.w #1,d1 / move.w d7,d0 / sub.w / muls / add.w d1,d0, and
 * (y - 4000) * scale + scrhigh() at 0x2bee6 the same without the shift; the
 * hard lefts two rows up spill across the call instead.
 */
static char const ctbop06ke[] = {
	RCORE,
	MOVL, ' ', CR, ',', NR, '\n',
	RREST,
	LEFT, 0,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	/* distinct body: the linker must not merge */
};
const char *const ct_suhvk = ctbop06ke;

static char const ctbop06we[] = {
	RIGHT, 0,
	MOVL, ' ', CR, ',', NR, '\n',
	LEFT, 0,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	/* distinct body: the linker must not merge */
};
const char *const ct_suhcl = ctbop06we;

/*
 * -@bopvh: a binop whose right operand is a call with arithmetic hung off it.
 * fr_add's tail rows push one operand at its own width and take the other off
 * the stack -- add.w (sp)+,Dn -- and OMEGA.PRG has no such instruction: over
 * the whole 199568-byte text there is not one add/sub with (sp)+ as a source,
 * while movel (sp)+,Dn, the long spill this row restores with, stands at 67
 * sites.  The left operand is computed first and spilled long; the right
 * operand's call vacates CR as soon as it returns, the left comes straight
 * back, and the rest of the right operand is finished in NR.  That last part
 * is what RCORE/RREST express: ctbop09v, the relational twin of this row,
 * renders the whole right operand into CR and so puts the ext.l and divs
 * before the register shuffle where the original has them after.
 */
static char const ctbop09vc[] = {
	LEFT, 0,
	MOVL, ' ', CR, ',', PSH, '\n',
	RCORE,
	MOVL, ' ', CR, ',', NR, '\n',
	MOVL, ' ', POP, ',', CR, '\n',
	RREST,
	OP, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0
};
const char *const ct_bopvhc = ctbop09vc;

static char const ctbop12[] = {
	RIGHT, S_STACK,
	LEFT, S_STACK,
	JSR, ' ', OPCALL, '\n',
	POP8, 0
};

/*
 * -z: the long helpers hand their result back through the caller's own
 * argument slot rather than in a register, so the first four bytes come off
 * the stack as the value and only the other four are discarded.  That is what
 * 0x30a82 and 0x30b4e do -- they write into 8(a6) and 12(a6) and restore every
 * register they touched.
 */
static char const ctbop12v[] = {
	LEFT, 0,
	RIGHT, S_NEXT,
	MOVL, ' ', CR, ',', PSH, '\n',
	MOVL, ' ', NR, ',', CR, '\n',
	MOVL, ' ', CR, ',', PSH, '\n',
	JSR, ' ', OPCALL, '\n',
	MOVL, ' ', POP, ',', CR, '\n',
	POP4, 0
};

/*
 * -z: the same, for the multiply helpers only, which discard one argument
 * slot themselves.  0x30af4 and 0x30b4e both end
 *
 *		unlk %fp / movel %sp@+,%sp@ / tstl %sp@(4) / rts
 *
 * writing the return address over the first slot, so the caller's own
 * movel (sp)+ balances the stack and there is nothing left to throw away.
 * The divide helper at 0x30a82 has a plain rts and keeps the POP4: after it
 * the original discards four bytes at all five of its sites, and after the
 * multiply helpers at none of its twenty-two.
 */
/*
 * -z with a constant right operand: the left is pushed before the constant is
 * materialised, and both go through the same register.  Of the 30 calls to
 * the long multiply in OMEGA.PRG, 22 have `move.l #imm,d0' immediately before
 * the second push and four more materialise into d1 or d2 under pressure.
 * The rest have a right operand that is real work -- a masked load in
 * sndplay.c -- and those keep ctbop12m below, which evaluates it into the
 * next register before either push.  A constant needs no such register.
 */
static char const ctbop12k[] = {
	LEFT, 0,
	MOVL, ' ', CR, ',', PSH, '\n',
	RIGHT, 0,
	MOVL, ' ', CR, ',', PSH, '\n',
	JSR, ' ', OPCALL, '\n',
	MOVL, ' ', POP, ',', CR, '\n',
	0
};

const char *const ct_helpmulk = ctbop12k;

static char const ctbop12m[] = {
	LEFT, 0,
	RIGHT, S_NEXT,
	MOVL, ' ', CR, ',', PSH, '\n',
	MOVL, ' ', NR, ',', CR, '\n',
	MOVL, ' ', CR, ',', PSH, '\n',
	JSR, ' ', OPCALL, '\n',
	MOVL, ' ', POP, ',', CR, '\n',
	0
};

const char *const ct_helpmul = ctbop12m;

/*
 * -0: the long helpers called with a word right operand.  ctbop12m wants both
 * sides long, so `long op int' falls past it to ctmul06/ctdiv10, which push
 * right-then-left and take the eight-byte return.  The original pushes the
 * long left first and the widened word second, and takes the -z slot return:
 * movel (sp)+,d0, with lmul discarding its own slot so it needs no POP4 and
 * ldiv keeping one so it does.
 */
static char const ctbop12wm[] = {
	LEFT, 0,
	MOVL, ' ', CR, ',', PSH, '\n',
	RIGHT, 0,
	EXRL,
	MOVL, ' ', CR, ',', PSH, '\n',
	JSR, ' ', OPCALL, '\n',
	MOVL, ' ', POP, ',', CR, '\n',
	0
};

const char *const ct_helpwm = ctbop12wm;

static char const ctbop12wd[] = {
	RIGHT, S_NEXT,
	LEFT, 0,
	MOVL, ' ', CR, ',', PSH, '\n',
	MOV, TRIGHT, ' ', NR, ',', CR, '\n',
	EXRL,
	MOVL, ' ', CR, ',', PSH, '\n',
	JSR, ' ', OPCALL, '\n',
	MOVL, ' ', POP, ',', CR, '\n',
	POP4, 0
};

const char *const ct_helpwd = ctbop12wd;

/*
 * -@helpvh: the same row as ctbop12wm, but for a word right operand with
 * code of its own.  ctbop12wm evaluates the long left into CR and pushes it
 * before touching the right, which is what a plain variable on the right
 * gets; where the right is an expression the original computes it into NR
 * first, exactly as ctbop12wd does for the divide, and only the divide's
 * POP4 is missing -- lmul discards its own slot.
 */
static char const ctbop12wv[] = {
	RIGHT, S_NEXT,
	LEFT, 0,
	MOVL, ' ', CR, ',', PSH, '\n',
	MOV, TRIGHT, ' ', NR, ',', CR, '\n',
	EXRL,
	MOVL, ' ', CR, ',', PSH, '\n',
	JSR, ' ', OPCALL, '\n',
	MOVL, ' ', POP, ',', CR, '\n',
	0
};

const char *const ct_helpwv = ctbop12wv;

const char *const ct_helpslot = ctbop12v;

static struct skeleton const fr_add[] = {
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ctbop06r },
	{ SU_ANY | T_ANY, SU_EASY | T_INT | T_INDR, ctbop02i },
	/*
	 * -@bopindl: ct_bopindr at long width.  add.l d16(An),Dn stands at
	 * 0x1f16c and 0x1f1c8 among others, all below 0x2f3e0.
	 */
	{ SU_ANY | T_LONG, SU_EASY | T_LONG | T_INDR, ctbop02xl },
	{ SU_ANY | T_LONG, SU_EASY | T_LONG | T_INDR, ctbop02l },
	{ SU_ANY | T_ANY, SU_REG | T_CHAR, ctbop06j },
	{ SU_ANY | T_ANY, SU_ADDR | T_CHAR, ctbop06s },
	{ SU_ANY | T_LONG, SU_ADDR | T_INT, ctbop06t },
	{ SU_ANY | T_LONG, SU_EASY | T_INT | T_INDR, ctbop06ti },
	{ SU_ANY | T_ANY, SU_EASY | T_CHAR | T_INDR, ctbop06si },
	{ SU_ANY | T_ANY, SU_EASY | T_INT, ctbop06sm },
	{ SU_ANY | T_CHAR, SU_ZERO | T_ANY, ctbop00 },
	{ SU_ANY | T_INT, SU_ZERO | T_ANY, ctbop01 },
	{ SU_ANY | T_LONG, SU_ZERO | T_ANY, ctbop01 },
	{ SU_ANY | T_ANY, SU_ADDR | T_INT, ctbop02 },
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ctbop06ym },
	{ SU_ANY | T_LONG, SU_ADDR | T_LONG, ctbop06ys },
	{ SU_ANY | T_LONG, SU_EASY | T_LONG, ctbop06yf },
	{ SU_ANY | T_ANY, SU_ADDR | T_LONG, ctbop02 },
	{ SU_ANY | T_LONG, SU_ADDR | T_LONG, ctbop02 },
	{ SU_ANY | T_LONG, SU_ADDR | T_UNSN, ctbop03 },
	{ SU_ADDR | T_UNSN, SU_ANY | T_LONG, ctbop04 },
	{ SU_ANY | T_LONG, SU_CONST | T_INT, ctbop05 },
	{ SU_ANY | T_LONG, SU_ADDR | T_LONG, ctbop05 },
	{ SU_ANY | T_ANY, SU_EASY | T_ANY, ctbop06d },
	{ SU_ANY | T_ANY, SU_EASY | T_LONG, ctbop06d },
	{ SU_ANY | T_LONG, SU_EASY | T_ANY, ctbop06d },
	{ SU_ANY | T_LONG, SU_EASY | T_LONG, ctbop06d },
	{ SU_ANY | T_ANY, SU_EASY | T_ANY, ctbop06a },
	{ SU_ANY | T_ANY, SU_EASY | T_LONG, ctbop06a },
	{ SU_ANY | T_LONG, SU_EASY | T_ANY, ctbop06a },
	{ SU_ANY | T_LONG, SU_EASY | T_LONG, ctbop06a },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctbop06ah },
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ctbop06ah },
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ctbop06ah },
	{ SU_ANY | T_ANY, SU_EASY | T_ANY, ctbop06v },
	{ SU_ANY | T_ANY, SU_EASY | T_LONG, ctbop06v },
	{ SU_ANY | T_LONG, SU_EASY | T_ANY, ctbop06v },
	{ SU_ANY | T_LONG, SU_EASY | T_LONG, ctbop06v },
	{ SU_ANY | T_ANY, SU_EASY | T_CHAR | T_INDR, ctbop06si2 },
	{ SU_ANY | T_ANY, SU_EASY | T_INT | T_INDR, ctbop02x },
	{ SU_ANY | T_ANY, SU_EASY | T_ANY, ctbop06x },
	{ SU_ANY | T_ANY, SU_EASY | T_LONG, ctbop06x },
	{ SU_ANY | T_LONG, SU_EASY | T_ANY, ctbop06x },
	{ SU_ANY | T_LONG, SU_EASY | T_LONG, ctbop06x },
	{ SU_ANY | T_ANY, SU_EASY | T_ANY, ctbop06 },
	{ SU_ANY | T_ANY, SU_EASY | T_LONG, ctbop06 },
	{ SU_ANY | T_LONG, SU_EASY | T_ANY, ctbop06 },
	{ SU_ANY | T_LONG, SU_EASY | T_LONG, ctbop06 },
	{ SU_ANY | T_ANY, SU_EASY | T_LONG, ctbop06x },
	{ SU_ANY | T_LONG, SU_EASY | T_ANY, ctbop06x },
	{ SU_ANY | T_LONG, SU_EASY | T_LONG, ctbop06x },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctbop06vn },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctbop06n },
	{ SU_CONST | T_LONG, SU_ANY | T_LONG, ctaddzv },
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ctaddzv3 },
	{ SU_EASY | T_LONG, SU_ANY | T_LONG, ctbop06cl },
	{ SU_EASY | T_LONG, SU_ANY | T_ANY, ctbop06c },
	/*
	 * Bounded SU_ADDR for the reason ctbop06c and ctbop06w above are: the
	 * body leaves the left in CR with nothing telling the allocator NR is
	 * taken, so a left that needs a register of its own destroys the
	 * result.  Entered SU_EASY this row swallowed ctrtext's subtraction
	 * and clobbered d1.
	 */
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, ctbop06ck },
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, ctbop06cw },
	{ SU_EASY | T_ANY, SU_ANY | T_ANY, ctbop06ke },
	{ SU_EASY | T_ANY, SU_ANY | T_ANY, ctbop06we },
	{ SU_EASY | T_ANY, SU_ANY | T_ANY, ctbop06wg },
	{ SU_EASY | T_ANY, SU_ANY | T_ANY, ctbop06wk },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctbop09vc },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctbop09vb },
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, ctbop06w },
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ctbop07 },
	{ SU_ANY | T_ANY, SU_ANY | T_LONG, ctbop08 },
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ctbop08 },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctbop09 },
	{ SU_ANY | T_FLOAT, SU_ANY | T_FLOAT, ctbop12 },
	{ 0, 0, NULL }
};

static char const ctbop10[] = {
	LEFT, S_STACK,
	OP, TLEFTL, ' ', RADDR, ',', STK, '\n',
	0
};

static char const ctbop11[] = {
	LEFT, S_STACK,
	RIGHT, 0,
	OP, TLEFTL, ' ', CR, ',', STK, '\n',
	0
};

static struct skeleton const fs_op[] = {
	{ SU_ANY | T_ANY, SU_CONST | T_INT, ctbop10 },
	{ SU_ANY | T_LONG, SU_CONST | T_INT, ctbop10 },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctbop11 },
	{ 0, 0, NULL }
};

static char const ctxor01[] = {
	LEFT, S_STACK,
	RIGHT, 0,
	OP, ' ', CR, ',', STK, '\n',
	MOV, ' ', POP, ',', CR, '\n',
	0
};

static char const ct71r[] = {
	LEFT, S_STACK,
	RIGHT, 0,
	OP, TLEFT, ' ', CR, ',', STK, '\n',
	MOVL, ' ', POP, ',', CR, '\n',
	0
};

/*
 * -@xorop: eor is the one arithmetic operator whose right operand has to be a
 * data register, and fr_xor has no row that says so -- a word operand, a
 * register as much as a piece of memory, falls past every folding row to
 * ctbop06 and is copied into the next compiler temporary.  These are the two
 * shapes the original writes instead: a data register is eor'd in place, and
 * memory is loaded into the scratch register -P already uses.  All 16
 * eor.w Dn,Dm in the image are below 0x2f3e0; the source is d3 at 11 of them,
 * nine immediately after a move.w <mem>,d3, and it is never d1 or d2.
 */
static char const ctxor02r[] = {
	LEFT, 0,
	EXLR,
	OP, TRIGHT, ' ', RADDR, ',', CR, '\n',
	0,
	0,
	0							/* distinct body: the linker must not merge */
};

const char *const ct_xorreg = ctxor02r;

static char const ctxor06s[] = {
	LEFT, 0,
	MOV, TRIGHT, ' ', RADDR, ',', SCR, '\n',
	OP, TEITHER, ' ', SCR, ',', CR, '\n',
	0,
	0							/* distinct body: the linker must not merge */
};

const char *const ct_xorscr = ctxor06s;

static struct skeleton const fr_xor[] = {
	{ SU_ANY | T_ANY, SU_REG | T_CHAR, ctbop06j },
	{ SU_ANY | T_ANY, SU_REG | T_INT, ctxor02r },
	{ SU_ANY | T_ANY, SU_ADDR | T_INT, ctxor06s },
	{ SU_ANY | T_ANY, SU_ADDR | T_CHAR, ctbop06s },
	{ SU_ANY | T_LONG, SU_ADDR | T_INT, ctbop06t },
	{ SU_ANY | T_ANY, SU_EASY | T_ANY, ctbop06x },
	{ SU_ANY | T_ANY, SU_EASY | T_LONG, ctbop06x },
	{ SU_ANY | T_LONG, SU_EASY | T_ANY, ctbop06x },
	{ SU_ANY | T_LONG, SU_EASY | T_LONG, ctbop06x },
	{ SU_ANY | T_ANY, SU_EASY | T_ANY, ctbop06 },
	{ SU_ANY | T_ANY, SU_EASY | T_LONG, ctbop06 },
	{ SU_ANY | T_LONG, SU_EASY | T_ANY, ctbop06 },
	{ SU_ANY | T_LONG, SU_EASY | T_LONG, ctbop06 },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctxor01 },
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ct71r },
	{ 0, 0, NULL }
};

static char const ctshft00[] = {
	LEFT, 0,
	0
};

static char const ctshf01[] = {
	LEFT, 0,
	OP, TLEFTL, ' ', RADDR, ',', CR, '\n',
	0
};

static char const ctshf02[] = {
	LEFT, 0,
	RIGHT, S_NEXT,
	OP, TLEFTL, ' ', NR, ',', CR, '\n',
	0
};

/*
 * -S: a variable shift count that is a plain operand goes in d3, not in the
 * next free register.  Every dynamic shift in OMEGA.PRG whose count is loaded
 * straight from memory takes d3 -- twelve of them, with the shifted value in
 * d0, d1, d4, d5 and d6 -- so the count's register does not follow the rest of
 * the allocation.  A count that is itself computed stays where its own code
 * left it, which is what the ctshf02 rows below still do.
 */
static char const ctshf03[] = {
	LEFT, 0,
	MOV, TRIGHT, ' ', RADDR, ',', SCR, '\n',
	OP, TLEFTL, ' ', SCR, ',', CR, '\n',
	0
};

const char *const ct_shftcnt = ctshf03;

/*
 * -@shfvh: a hard value shifted by a count worked out off a call on the
 * count's right, `(n & m) << (3 - pixshft())'.  ctshf02 compiles the value
 * into CR and the count after it, and the call inside the count destroys CR:
 * wrong code.  Origin's revision computes the value first, spills it long,
 * takes the call's result out of CR into the register above NR, brings the
 * value back and finishes the count in NR -- the one site is 0x17264,
 * move.l d0,-(sp) / jsr / move.l d0,d2 / move.l (sp)+,d0 / move #3,d1 /
 * sub d2,d1 / asl d1,d0.
 */
static char const ctshf09m[] = {
	LEFT, 0,
	MOVL, ' ', CR, ',', PSH, '\n',
	RCOREM,
	MOVL, ' ', CR, ',', N2R, '\n',
	MOVL, ' ', POP, ',', CR, '\n',
	RRESTM,
	OP, TLEFTL, ' ', NR, ',', CR, '\n',
	0
};
const char *const ct_shfvh = ctshf09m;

/*
 * A shift whose count is a bare call: the call first, its result moved
 * aside into NR, then the left operand -- ctbop06w's order.  ctshf02 loads
 * the left first and the call destroys it (asr d0,d0).  0x17778.
 */
static char const ctshf05c[] = {
	RIGHT, 0,
	MOVL, ' ', CR, ',', NR, '\n',
	LEFT, 0,
	OP, TLEFTL, ' ', NR, ',', CR, '\n',
	0
};
const char *const ct_shfcall = ctshf05c;

/*
 * The same shift, where the left operand has code of its own and CR is not
 * d0: the call goes first and its result is used as the count straight from
 * d0 -- no move -- with the left operand loaded into CR after it.  ctshf02
 * loads the left first and the call destroys it.  Trect's
 * x + ((w & 0xff) << pixshft()) at 0x176c2.
 */
static char const ctshf05r[] = {
	RIGHT, S_NEXT,
	LEFT, 0,
	OP, TLEFTL, ' ', NR, ',', CR, '\n',
	0,
	0
};
const char *const ct_shfcalr = ctshf05r;

/*
 * A shift whose count is a bare call and whose value makes a call of its
 * own: ctshf05c's call-first order lets the value's call destroy the saved
 * count, and ctshf02's value-first order lets the count's call destroy the
 * value.  The original spills the value long across the call.  Tplot's
 * (x + (width << pixshft()) - cliprgt) >> pixshft() at 0x16e0a.
 */
static char const ctshf05s[] = {
	LEFT, 0,
	MOVL, ' ', CR, ',', PSH, '\n',
	RIGHT, 0,
	MOVL, ' ', CR, ',', NR, '\n',
	MOVL, ' ', POP, ',', CR, '\n',
	OP, TLEFTL, ' ', NR, ',', CR, '\n',
	0
};
const char *const ct_shfcals = ctshf05s;

static struct skeleton const fr_shft[] = {
	{ SU_ANY | T_ANY, SU_ZERO | T_ANY, ctshft00 },
	{ SU_ANY | T_LONG, SU_ZERO | T_ANY, ctshft00 },
	{ SU_ANY | T_ANY, SU_SMALL | T_INT, ctshf01 },
	{ SU_ANY | T_LONG, SU_SMALL | T_INT, ctshf01 },
	{ SU_ANY | T_ANY, SU_ADDR | T_ANY, ctshf03 },
	{ SU_ANY | T_ANY, SU_ADDR | T_LONG, ctshf03 },
	{ SU_ANY | T_LONG, SU_ADDR | T_ANY, ctshf03 },
	{ SU_ANY | T_LONG, SU_ADDR | T_LONG, ctshf03 },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctshf05s },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctshf05c },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctshf05r },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctshf09m },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctshf02 },
	{ SU_ANY | T_ANY, SU_ANY | T_LONG, ctshf02 },
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ctshf02 },
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ctshf02 },
	{ 0, 0, NULL }
};

static char const ctmul01[] = {
	LEFT, 0,
	OP, ' ', RADDR, ',', CR, '\n',
	0
};

static char const ctmul02[] = {
	LEFT, 0,
	RIGHT, S_NEXT | S_INDR,
	OP, ' ', ROFFSET, '(', NAR, ')', ',', CR, '\n',
	0
};

static char const ctmul03[] = {
	LEFT, 0,
	RIGHT, S_NEXT,
	OP, ' ', NR, ',', CR, '\n',
	0
};

static char const ctmul04[] = {
	RIGHT, S_STACK,
	LEFT, 0,
	OP, ' ', POP, ',', CR, '\n',
	0
};

static char const ctmul05[] = {
	MOVL, ' ', RADDR, ',', PSH, '\n',
	LEFT, S_STACK,
	JSR, ' ', OPCALL, '\n',
	POP8, 0
};

static char const ctmul06[] = {
	RIGHT, 0,
	EXRL,
	MOVL, ' ', CR, ',', PSH, '\n',
	LEFT, S_STACK,
	JSR, ' ', OPCALL, '\n',
	POP8, 0
};

static char const ctmul07[] = {
	LEFT, 0,
	EXLR,
	MOVL, ' ', CR, ',', PSH, '\n',
	RIGHT, S_STACK,
	JSR, ' ', OPCALL, '\n',
	POP8, 0
};

/*
 * -@mulvh: ctmul03's twin for a right operand that is a call with
 * arithmetic hung off it.  ctmul03 needs SU_EASY on the right, so a right
 * operand containing a call falls to ctmul04 and goes through the stack --
 * muls.w (sp)+,Dn, which OMEGA.PRG does not contain: over the whole text
 * there is no arithmetic instruction with (sp)+ as its source.  The call is
 * rendered into CR, parked in NR with the long move the image uses for this
 * everywhere, the rest of the right operand is finished in NR, and only
 * then is the left loaded:  move.l d0,d1 / addq.w #1,d1 / move.w #600,d0 /
 * muls.w d1,d0, which is what 0x1dfe4 and 0x1e114 both are.
 */
static char const ctmul03v[] = {
	RCORE,
	MOVL, ' ', CR, ',', NR, '\n',
	RREST,
	LEFT, 0,
	OP, ' ', NR, ',', CR, '\n',
	0,
	0,
	0
};
const char *const ct_mulcallv = ctmul03v;

/*
 * -@muldivr: a constant times a divide by a call, 5 * (delta / abs(delta)) at
 * 0x89c6.  The call goes into CR, the dividend is loaded into NR and divided
 * there by CR, and only then is the constant loaded: jsr abs / move d(a6),d1
 * / ext.l d1 / divs d0,d1 / move #5,d0 / muls d1,d0.  The only divs d0,d1 in
 * the image.
 */
static char const ctmul03r[] = {
	RCOREM,
	RRESTR,
	LEFT, 0,
	OP, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0
};
const char *const ct_muldivr = ctmul03r;

/*
 * -@mulhard: ctmul03 for a hard left operand against a divide whose divisor
 * is a call.  ctmul04 stacks the right operand and multiplies from (sp)+,
 * which the image never does; the original loads the left first, keeps it
 * over the call with move.l d0,-(sp) / move.l (sp)+,d0, and divides in NR.
 * ctlbump's ctlstep[idx] * (delta / abs(delta)) at 0x115c: move.w
 * 0(a0,d0.w),d0 / move.l d0,-(sp) / move.w 10(a6),-(sp) / jsr abs / addq.l
 * #2,sp / move.l d0,d2 / move.l (sp)+,d0 / move.w 10(a6),d1 / ext.l d1 /
 * divs d2,d1 / muls d1,d0.  The RIGHT arm is rendered by hand in smatch.c.
 */
static char const ctmul03h[] = {
	LEFT, 0,
	RIGHT, S_NEXT,
	OP, ' ', NR, ',', CR, '\n',
	0,
	0,
	0,
	0,
	0
};
const char *const ct_mulhard = ctmul03h;

static struct skeleton const fr_mult[] = {
	{ SU_ANY | T_CHAR, SU_ZERO | T_ANY, ctbop00 },
	{ SU_ANY | T_INT, SU_ZERO | T_ANY, ctbop01 },
	{ SU_ANY | T_LONG, SU_ZERO | T_ANY, ctbop01 },
	{ SU_ANY | T_ANY, SU_ADDR | T_INT, ctmul01 },
	{ SU_ANY | T_ANY, SU_EASY | T_INT | T_INDR, ctmul02 },
	{ SU_ANY | T_ANY, SU_EASY | T_ANY, ctmul03 },
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, ctmul03r },
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, ctmul03v },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctmul03h },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctmul04 },
	/*
	 * -z: the helper row goes above ctmul05..07, which all end in POP8.
	 * OMEGA.PRG calls the long multiply 30 times and every one of the 30
	 * is followed by move.l (sp)+,Dn -- the slot return -- and none by
	 * addq.l #8,sp, so those three rows are never what the original used.
	 * Below them the helper was unreachable whenever either operand was a
	 * small literal, since a constant matches SU_CONST and SU_ANY alike.
	 * Its own gate still keeps it out of the way when -z is off.
	 */
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ctbop12k },
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ctbop12m },
	{ SU_ANY | T_LONG, SU_CONST | T_INT, ctmul05 },
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ctbop12wv },
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ctbop12wm },
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ctmul06 },
	{ SU_ANY | T_ANY, SU_ANY | T_LONG, ctmul07 },
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ctbop12v },
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ctbop12 },
	{ SU_ANY | T_FLOAT, SU_ANY | T_FLOAT, ctbop12 },
	{ 0, 0, NULL }
};

static char const ctdiv00[] = {
	CLRL, ' ', CR, '\n',
	MOV, TLEFT, ' ', LADDR, ',', CR, '\n',
	OP, ' ', RADDR, ',', CR, '\n',
	MODSWAP, 0
};

static char const ctdif01[] = {
	LEFT, 0,
	OP, ' ', RADDR, ',', CR, '\n',
	MODSWAP, 0
};

static char const ctdiv02[] = {
	LEFT, 0,
	EXL,
	OP, ' ', RADDR, ',', CR, '\n',
	MODSWAP, 0
};

static char const ctdiv03[] = {
	RIGHT, S_INDR,
	CLRL, ' ', CR, '\n',
	MOV, TLEFT, ' ', LADDR, ',', CR, '\n',
	OP, ' ', ROFFSET, '(', CAR, ')', ',', CR, '\n',
	MODSWAP, 0
};

static char const ctdiv4a[] = {
	LEFT, 0,
	RIGHT, S_NEXT | S_INDR,
	OP, ' ', ROFFSET, '(', NAR, ')', ',', CR, '\n',
	MODSWAP, 0
};

static char const ctdiv04[] = {
	LEFT, 0,
	EXL,
	RIGHT, S_NEXT | S_INDR,
	OP, ' ', ROFFSET, '(', NAR, ')', ',', CR, '\n',
	MODSWAP, 0
};

static char const ctdiv05[] = {
	CLRL, ' ', CR, '\n',
	MOV, ' ', LADDR, ',', CR, '\n',
	RIGHT, S_NEXT,
	OP, ' ', NR, ',', CR, '\n',
	MODSWAP, 0
};

static char const ctdiv06[] = {
	LEFT, 0,
	EXL,
	RIGHT, S_NEXT,
	OP, ' ', NR, ',', CR, '\n',
	MODSWAP, 0
};

/*
 * -@divexl: ctdiv06 with the left operand's ext.l after the right operand
 * instead of before it -- LEFT, RIGHT into NR, ext.l CR, divs NR,CR.  The
 * button panel's layout at 0xe7da, 0xe82c and 0xe8c0 is the only word
 * divide by a computed register in OMEGA.PRG, and all three widen there.
 */
static char const ctdiv06x[] = {
	LEFT, 0,
	RIGHT, S_NEXT,
	EXL,
	OP, ' ', NR, ',', CR, '\n',
	MODSWAP, 0
};

const char *const ct_divexl = ctdiv06x;

static char const ctdiv07[] = {
	LEFT, 0,
	RIGHT, S_NEXT,
	OP, ' ', NR, ',', CR, '\n',
	MODSWAP, 0
};

static char const ctdiv08[] = {
	RIGHT, S_STACK,
	LEFT, 0,
	OP, ' ', POP, ',', CR, '\n',
	MODSWAP, 0
};

static char const ctdiv09[] = {
	RIGHT, S_STACK,
	LEFT, 0,
	EXL,
	OP, ' ', POP, ',', CR, '\n',
	MODSWAP, 0
};

static char const ctdiv10[] = {
	RIGHT, S_STACK,
	LEFT, 0,
	OP, ' ', POP, ',', CR, '\n',
	MODSWAP, 0
};

static struct skeleton const fr_div[] = {
	{ SU_ADDR | T_UNSN, SU_ADDR | T_INT, ctdiv00 },
	{ SU_ANY | T_LONG, SU_ADDR | T_INT, ctdif01 },
	{ SU_ANY | T_ANY, SU_ADDR | T_INT, ctdiv02 },
	{ SU_ADDR | T_UNSN, SU_EASY | T_INT | T_INDR, ctdiv03 },
	{ SU_ANY | T_LONG, SU_EASY | T_INT | T_INDR, ctdiv4a },
	{ SU_ANY | T_ANY, SU_EASY | T_INT | T_INDR, ctdiv04 },
	{ SU_ADDR | T_UNSN, SU_EASY | T_ANY, ctdiv05 },
	{ SU_ANY | T_ANY, SU_EASY | T_ANY, ctdiv06x },
	{ SU_ANY | T_ANY, SU_EASY | T_ANY, ctdiv06 },
	{ SU_ANY | T_LONG, SU_EASY | T_ANY, ctdiv07 },
	{ SU_ANY | T_LONG, SU_CONST | T_INT, ctdiv08 },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctdiv09 },
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ctdiv10 },
	{ SU_ANY | T_ANY, SU_ANY | T_LONG, ctmul07 },
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ctbop12v },
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ctbop12 },
	{ SU_ANY | T_FLOAT, SU_ANY | T_FLOAT, ctbop12 },
	{ 0, 0, NULL }
};

static char const ctldiv1[] = {
	RIGHT, 0,
	EXRL,
	MOVL, ' ', CR, ',', PSH, '\n',
	LEFT, S_STACK,
	JSR, ' ', OPCALL, '\n',
	POP8, 0
};

static char const ctldiv2[] = {
	RIGHT, S_NEXT | S_INDR,
	MOV, ' ', ROFFSET, '(', NAR, ')', ',', CR, '\n',
	EXRL,
	MOVL, ' ', CR, ',', PSH, '\n',
	LEFT, S_STACK,
	JSR, ' ', OPCALL, '\n',
	POP8, 0
};

static char const ctldiv3[] = {
	RIGHT, S_NEXT,
	EXRLN,
	MOVL, ' ', NR, ',', PSH, '\n',
	LEFT, S_STACK,
	JSR, ' ', OPCALL, '\n',
	POP8, 0
};

/*
 * -@divadr: Origin's divide helper over an addressable right operand.  The
 * kit's ctldiv1 pushes the widened right first and pops eight; ctbop12v loads
 * the right into NR before either push.  At both addressable sites in
 * OMEGA.PRG (rand, 0x15996 and 0x159e0) the left is loaded and pushed, then
 * the right is loaded into the same register and pushed.
 */
static char const ctdivadrw[] = {
	LEFT, 0,
	MOVL, ' ', CR, ',', PSH, '\n',
	RIGHT, 0,
	EXRL,
	MOVL, ' ', CR, ',', PSH, '\n',
	JSR, ' ', OPCALL, '\n',
	MOVL, ' ', POP, ',', CR, '\n',
	POP4, 0
};

static char const ctdivadrl[] = {
	LEFT, 0,
	MOVL, ' ', CR, ',', PSH, '\n',
	RIGHT, 0,
	MOVL, ' ', CR, ',', PSH, '\n',
	JSR, ' ', OPCALL, '\n',
	MOVL, ' ', POP, ',', CR, '\n',
	POP4, 0
};

const char *const ct_divadrw = ctdivadrw;
const char *const ct_divadrl = ctdivadrl;

static struct skeleton const fr_ldiv[] = {
	{ SU_ANY | T_LONG, SU_ADDR | T_INT, ctdivadrw },
	{ SU_ANY | T_LONG, SU_ADDR | T_LONG, ctdivadrl },
	{ SU_ADDR | T_UNSN, SU_ADDR | T_INT, ctdiv00 },
	{ SU_ANY | T_ANY, SU_ADDR | T_INT, ctdiv02 },
	{ SU_ANY | T_LONG, SU_ADDR | T_INT, ctldiv1 },
	{ SU_ADDR | T_UNSN, SU_EASY | T_INT | T_INDR, ctdiv03 },
	{ SU_ANY | T_ANY, SU_EASY | T_INT | T_INDR, ctdiv04 },
	{ SU_ANY | T_LONG, SU_EASY | T_INT | T_INDR, ctldiv2 },
	{ SU_ADDR | T_UNSN, SU_EASY | T_ANY, ctdiv05 },
	{ SU_ANY | T_ANY, SU_EASY | T_ANY, ctdiv06 },
	{ SU_ANY | T_LONG, SU_EASY | T_ANY, ctbop12wd },
	{ SU_ANY | T_LONG, SU_EASY | T_ANY, ctldiv3 },
	{ SU_ANY | T_LONG, SU_CONST | T_INT, ctmul05 },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctdiv09 },
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ctmul06 },
	{ SU_ANY | T_ANY, SU_ANY | T_LONG, ctmul07 },
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ctbop12v },
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ctbop12 },
	{ SU_ANY | T_FLOAT, SU_ANY | T_FLOAT, ctbop12 },
	{ 0, 0, NULL }
};

static char const ctreo01[] = {
	OP, TLEFT, ' ', RADDR, ',', LADDR, '-', '\n',
	MOV, TLEFT, ' ', LADDR, '+', ',', CR, '\n',
	0
};

static char const ctreo02[] = {
	CLRL, ' ', CR, '\n',
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	OP, TRIGHT, ' ', RADDR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctreo24[] = {
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	EXTW, ' ', CR, '\n',
	EXLR,
	OP, TRIGHT, ' ', RADDR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctreo03[] = {
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	EXLR,
	OP, TRIGHT, ' ', RADDR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctreo04[] = {
	RIGHT, S_INDR,
	CLRL, ' ', CR, '\n',
	MOV, TLEFT, ' ', LADDR, ',', CR, '\n',
	OP, TRIGHT, ' ', ROFFSET, '(', CAR, ')', ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

static char const ctreo26[] = {
	RIGHT, S_INDR,
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	EXTW, ' ', CR, '\n',
	EXLR,
	OP, TRIGHT, ' ', ROFFSET, '(', CAR, ')', ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctreo05[] = {
	RIGHT, S_INDR,
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	EXLR,
	OP, TRIGHT, ' ', ROFFSET, '(', CAR, ')', ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctreo06[] = {
	RIGHT, S_STACK,
	LEFT, S_STACK,
	JSR, ' ', OPCALL, '\n',
	POP8, MOV, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

static char const ctreo07[] = {
	CLRL, ' ', CR, '\n',
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	RIGHT, S_NEXT,
	EXRLN,
	OP, TRIGHT, ' ', NR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctreo27[] = {
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	EXTW, ' ', CR, '\n',
	EXLR,
	RIGHT, S_NEXT,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctreo08[] = {
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	EXLR,
	RIGHT, S_NEXT,
	EXRLN,
	OP, TEITHER, ' ', NR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctreo09[] = {
	RIGHT, S_STACK,
	CLRL, ' ', CR, '\n',
	MOV, TLEFT, ' ', LADDR, ',', CR, '\n',
	OP, TRIGHT, ' ', POP, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

static char const ctreo28[] = {
	RIGHT, S_STACK,
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	EXTW, '\n',
	EXLR,
	OP, TRIGHT, ' ', POP, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctreo10[] = {
	RIGHT, S_STACK,
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	EXLR,
	OP, TRIGHT, ' ', POP, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctreo11[] = {
	RIGHT, 0,
	EXRL,
	MOV, TLEFT, ' ', CR, ',', PSH, '\n',
	LEFT, 0,
	OP, TLEFT, ' ', POP, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

static char const ctreo12[] = {
	RIGHT, S_STACK,
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	EXTW, ' ', CR, '\n',
	OP, ' ', POP, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctreo13[] = {
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	EXTW, '\n',
	EXLR,
	OP, TRIGHT, ' ', RADDR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ctreo14[] = {
	LEFT, S_INDR,
	OP, TLEFT, ' ', RADDR, ',', LOFFSET, '(', CAR, ')', '\n',
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	0
};

static char const ctreo15[] = {
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	EXLR,
	OP, TRIGHT, ' ', RADDR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ctreo16[] = {
	LEFT, S_INDR,
	RIGHT, S_NEXT,
	EXRLN,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	EXLR,
	OP, TRIGHT, ' ', NR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ct35o[] = {
	LEFT, S_INDR,
	RIGHT, S_NEXT,
	CLR, TRIGHT, ' ', CR, '\n',
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	OP, TRIGHT, ' ', NR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ctreo17[] = {
	LEFT, S_INDR,
	RIGHT, S_NEXT,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	EXTW, '\n',
	EXLR,
	OP, TRIGHT, ' ', NR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ct37o[] = {
	LEFT, S_INDR,
	RIGHT, S_NEXT,
	CLR, ' ', CR, '\n',
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	OP, ' ', NR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ctreo18[] = {
	LEFT, S_INDR,
	RIGHT, S_NEXT,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	EXTW, '\n',
	OP, ' ', NR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ctreo19[] = {
	RIGHT, S_STACK,
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', PSH, '\n',
	JSR, ' ', OPCALL, '\n',
	POP8, MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ctreo20[] = {
	RIGHT, S_STACK,
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	EXLR,
	OP, TRIGHT, ' ', POP, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ct41o[] = {
	RIGHT, S_STACK,
	LEFT, S_INDR,
	CLRL, ' ', CR, '\n',
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	OP, TRIGHT, ' ', POP, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ctreo21[] = {
	RIGHT, S_STACK,
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	EXTW, '\n',
	EXLR,
	OP, TRIGHT, ' ', POP, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ctreo22[] = {
	RIGHT, 0,
	EXRL,
	MOV, TLEFT, ' ', CR, ',', PSH, '\n',
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	OP, TLEFT, ' ', POP, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ctreo23[] = {
	RIGHT, S_STACK,
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	EXTW, '\n',
	OP, ' ', POP, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static struct skeleton const fr_eqop[] = {
	{ SU_ANY | T_FLOAT | T_INDR, SU_ONE | T_ANY, ctpst03 },
	{ SU_ANY | T_FLOAT, SU_ONE | T_ANY, ctpst02 },
	{ SU_ADDR | T_ANY, SU_ZERO | T_ANY, ctreo01 },
	{ SU_ANY | T_LONG, SU_ZERO | T_ANY, ctreo01 },
	{ SU_ADDR | T_INT, SU_CONST | T_INT, ctreo01 },
	{ SU_ADDR | T_LONG, SU_CONST | T_INT, ctreo01 },
	{ SU_ADDR | T_UNSN, SU_ADDR | T_LONG, ctreo02 },
	{ SU_ADDR | T_CHAR, SU_CONST | T_INT, ctreo24 },
	{ SU_ADDR | T_CHAR, SU_ADDR | T_INT, ctreo24 },
	{ SU_ADDR | T_CHAR, SU_ADDR | T_LONG, ctreo24 },
	{ SU_ADDR | T_CHAR, SU_CONST | T_INT, ctreo03 },
	{ SU_ADDR | T_INT, SU_ADDR | T_INT, ctreo03 },
	{ SU_ADDR | T_INT, SU_ADDR | T_LONG, ctreo03 },
	{ SU_ADDR | T_LONG, SU_ADDR | T_LONG, ctreo03 },
	{ SU_ADDR | T_UNSN, SU_ANY | T_LONG | T_INDR, ctreo04 },
	{ SU_ADDR | T_CHAR, SU_ANY | T_INT | T_INDR, ctreo26 },
	{ SU_ADDR | T_CHAR, SU_ANY | T_LONG | T_INDR, ctreo26 },
	{ SU_ADDR | T_INT, SU_ANY | T_INT | T_INDR, ctreo05 },
	{ SU_ADDR | T_INT, SU_ANY | T_LONG | T_INDR, ctreo05 },
	{ SU_ADDR | T_LONG, SU_ANY | T_LONG | T_INDR, ctreo05 },
	{ SU_ADDR | T_FLOAT, SU_ANY | T_FLOAT, ctreo06 },
	{ SU_ADDR | T_UNSN, SU_EASY | T_LONG, ctreo07 },
	{ SU_ADDR | T_CHAR, SU_EASY | T_ANY, ctreo27 },
	{ SU_ADDR | T_CHAR, SU_EASY | T_LONG, ctreo27 },
	{ SU_ADDR | T_INT, SU_EASY | T_ANY, ctreo08 },
	{ SU_ADDR | T_INT, SU_EASY | T_LONG, ctreo08 },
	{ SU_ADDR | T_LONG, SU_EASY | T_ANY, ctreo08 },
	{ SU_ADDR | T_LONG, SU_EASY | T_LONG, ctreo08 },
	{ SU_ADDR | T_UNSN, SU_ANY | T_LONG, ctreo09 },
	{ SU_ADDR | T_CHAR, SU_ANY | T_INT, ctreo28 },
	{ SU_ADDR | T_CHAR, SU_ANY | T_LONG, ctreo28 },
	{ SU_ADDR | T_INT, SU_ANY | T_INT, ctreo10 },
	{ SU_ADDR | T_INT, SU_ANY | T_LONG, ctreo10 },
	{ SU_ADDR | T_LONG, SU_ANY | T_LONG, ctreo10 },
	{ SU_ADDR | T_INT, SU_ANY | T_CHAR, ctreo11 },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, ctreo11 },
	{ SU_ADDR | T_CHAR, SU_ANY | T_CHAR, ctreo12 },
	{ SU_ANY | T_CHAR | T_INDR, SU_ADDR | T_INT, ctreo13 },
	{ SU_ANY | T_CHAR | T_INDR, SU_ADDR | T_LONG, ctreo13 },
	{ SU_ANY | T_INT | T_INDR, SU_ZERO | T_ANY, ctreo14 },
	{ SU_ANY | T_LONG | T_INDR, SU_ZERO | T_ANY, ctreo14 },
	{ SU_ANY | T_INT | T_INDR, SU_CONST | T_INT, ctreo14 },
	{ SU_ANY | T_LONG | T_INDR, SU_CONST | T_INT, ctreo14 },
	{ SU_ANY | T_INT | T_INDR, SU_ADDR | T_INT, ctreo15 },
	{ SU_ANY | T_INT | T_INDR, SU_ADDR | T_LONG, ctreo15 },
	{ SU_ANY | T_LONG | T_INDR, SU_ADDR | T_LONG, ctreo15 },
	{ SU_ANY | T_INT | T_INDR, SU_EASY | T_ANY, ctreo16 },
	{ SU_ANY | T_INT | T_INDR, SU_EASY | T_LONG, ctreo16 },
	{ SU_ANY | T_LONG | T_INDR, SU_EASY | T_ANY, ctreo16 },
	{ SU_ANY | T_LONG | T_INDR, SU_EASY | T_LONG, ctreo16 },
	{ SU_ANY | T_UCHAR | T_INDR, SU_EASY | T_INT, ct35o },
	{ SU_ANY | T_UCHAR | T_INDR, SU_EASY | T_LONG, ct35o },
	{ SU_ANY | T_CHAR | T_INDR, SU_EASY | T_INT, ctreo17 },
	{ SU_ANY | T_CHAR | T_INDR, SU_EASY | T_LONG, ctreo17 },
	{ SU_ANY | T_UCHAR | T_INDR, SU_EASY | T_CHAR, ct37o },
	{ SU_ANY | T_CHAR | T_INDR, SU_EASY | T_CHAR, ctreo18 },
	{ SU_ANY | T_FLOAT | T_INDR, SU_ANY | T_FLOAT, ctreo19 },
	{ SU_ANY | T_INT | T_INDR, SU_ANY | T_INT, ctreo20 },
	{ SU_ANY | T_UCHAR | T_INDR, SU_ANY | T_INT, ct41o },
	{ SU_ANY | T_UCHAR | T_INDR, SU_ANY | T_LONG, ct41o },
	{ SU_ANY | T_CHAR | T_INDR, SU_ANY | T_INT, ctreo21 },
	{ SU_ANY | T_CHAR | T_INDR, SU_ANY | T_LONG, ctreo21 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_ANY, ctreo22 },
	{ SU_ANY | T_CHAR | T_INDR, SU_ANY | T_CHAR, ctreo23 },
	{ 0, 0, NULL }
};

static char const cteop01[] = {
	RIGHT, S_INDR,
	MOV, TRIGHT, ' ', ROFFSET, '(', CAR, ')', ',', CR, '\n',
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

/*
 * -@eqopidx: an op= whose right operand is an indexed array element.
 * cteop01 above renders ROFFSET(CAR) by hand and so has nowhere to put an
 * index register -- the address is added up in an address register instead,
 * which collides with the lea of the base.  RADDR renders the INDEXED node
 * smatch builds, giving the original's `move.w d(An,Dn.w),Dm' followed by
 * the in-place `add.w Dm,d(fp)'.  This is ct_bopidx's rule for the op=
 * family.
 */
static char const cteop01x[] = {
	RIGHT, S_INDR,
	MOV, TRIGHT, ' ', RADDR, ',', CR, '\n',
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0,
	0,
	0						/* distinct body: the linker must not merge these */
};

const char *const ct_eqopidx = cteop01x;

static char const cteop02[] = {
	RIGHT, S_INDR,
	LEFT, S_NEXT | S_INDR,
	MOV, TRIGHT, ' ', ROFFSET, '(', CAR, ')', ',', CR, '\n',
	OP, TLEFT, ' ', CR, ',', LOFFSET, '(', NAR, ')', '\n',
	0
};

static char const cteop03[] = {
	RIGHT, S_INDR,
	MOV, TLEFT, ' ', LADDR, '-', ',', NR, '\n',
	OP, TRIGHT, ' ', ROFFSET, '(', CAR, ')', ',', NR, '\n',
	MOV, TLEFT, ' ', NR, ',', LADDR, '+', '\n',
	0
};

static char const cteop04[] = {
	RIGHT, 0,
	MOV, TLEFT, ' ', LADDR, '-', ',', NR, '\n',
	OP, TLEFT, ' ', CR, ',', NR, '\n',
	MOV, TLEFT, ' ', NR, ',', LADDR, '+', '\n',
	0
};

/*
 * -U: the same compound assignment to an indexed destination, but with the
 * right operand kept in NR instead of spilled to the stack.  OMEGA.PRG has
 * no <op>.w (sp)+,Dn anywhere in its 199568 bytes of text -- or, and, add
 * and sub all scan to zero -- so the stack form below is the kit's, not
 * Origin's.  The char destination is promoted before the op, which is what
 * makes the operation a word.
 */
static char const cteop05r[] = {
	RIGHT, S_NEXT,
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	EXTW, ' ', CR, '\n',
	OP, ' ', NR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};
const char *const ct_eqopreg = cteop05r;

/*
 * The same load/operate/store one width up.  cteop05r above is reached only
 * from the char row, so a word destination fell through to ctasg05 and became
 * an in-place add.w d0,(a0); the original brings the word into a register,
 * operates there and stores it back.  No ext.w, which is the whole difference
 * from the char form.
 */
static char const cteop05w[] = {
	RIGHT, S_NEXT,
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	OP, TLEFT, ' ', NR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};
const char *const ct_eqopwrd = cteop05w;

/*
 * -@eqopadr: cteop05w with an addressable right operand rendered in place.
 * The -U row brings a word destination reached through a pointer into a data
 * register, operates and stores it back, but it spends a second data register
 * on the right operand: move.w 8(a6),d1 / move.w 10(a0),d0 / sub.w d1,d0.
 * The original does not -- move.w 10(a0),d0 / sub.w 8(a6),d0 /
 * move.w d0,10(a0), EdScroll's `edwin->ew_row -= n' at 0x1141a, and the add
 * twin at 0x26a96.  Those two are the only load/operate/store of this shape
 * in the image whose base is not a6; every a6 one reaches ctasg09v, which
 * already renders the right operand in place, and this row gives the pointer
 * case the same rule.
 */
static char const cteop05wa[] = {
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	OP, TLEFT, ' ', RADDR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0,
	0,
	0							/* distinct body: the linker must not merge */
};
const char *const ct_eqopadr = cteop05wa;

/*
 * -@eqopadl: cteop05wa for a long destination.  A long op= through a pointer
 * with an addressable right operand otherwise reaches ctasg05, which loads the
 * right operand and adds it to memory: move.l hunk,d0 / movea.l p,a0 /
 * add.l d0,(a0).  LOADAGO.PRG's relocation loop, *p += hunk at text 0x1fa, is
 * movea.l -20(a6),a0 / move.l (a0),d0 / add.l -8(a6),d0 / move.l d0,(a0): the
 * destination is loaded, operated on in place of the right operand, and stored
 * back through the same address register -- -@eqopadr's shape one width up.
 * A separate flag, so -@eqopadr keeps its word-only meaning.
 */
static char const cteop05la[] = {
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	OP, TLEFT, ' ', RADDR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0,
	0,
	0,
	0,
	0,
	0							/* distinct body: the linker must not merge */
};
const char *const ct_eqopadl = cteop05la;

/*
 * -@eqscrl: a long op= through an indirect destination whose right operand
 * is a word promoted to long.  The destination is loaded into CR, the word
 * goes to the scratch register and is widened there -- ct_bopscrl's rule --
 * and the result is stored back through the same address register:
 * move.l (a0),d0 / move.w -2(a6),d3 / and.l #65535,d3 / add.l d3,d0 /
 * move.l d0,(a0) at 0x16414.  An unsigned word needs -3 to reach the row.
 */
static char const cteop05l[] = {
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	MOV, TRIGHT, ' ', RADDR, ',', SCR, '\n',
	EXRSCR,
	OP, TLEFT, ' ', SCR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0,
	0,
	0,
	0							/* distinct body: the linker must not merge */
};
const char *const ct_eqscrl = cteop05l;

static char const cteop05[] = {
	RIGHT, S_STACK,
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	OP, ' ', POP, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const cteop06[] = {
	CLRL, ' ', CR, '\n',
	MOV, TRIGHT, ' ', RADDR, ',', CR, '\n',
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

static char const cteop07[] = {
	RIGHT, 0,
	EXRL,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

static char const cteop08[] = {
	RIGHT, S_STACK,
	LEFT, S_INDR,
	MOV, TRIGHT, ' ', POP, ',', CR, '\n',
	OP, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const cteop09[] = {
	LEFT, S_INDR,
	MOV, TRIGHT, ' ', RADDR, ',', CR, '\n',
	EXRL,
	OP, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const cteop10[] = {
	RIGHT, S_STACK,
	LEFT, S_INDR,
	MOV, ' ', POP, ',', CR, '\n',
	EXRL,
	OP, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

/*
 * -u with -p: t[i].m += x, a load, an operate and a store rather than a
 * read-modify-write on memory.  The destination address is compiled twice,
 * as the original compiles it, with the scaled index in CR's register for
 * the load and in NR's for the store -- the pairing the two existing -p
 * indexed arms use one each.
 */
static char const cteop10v[] = {
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LADDR, ',', CR, '\n',
	RIGHT, S_NEXT,
	EXRLN,
	OP, TLEFT, ' ', NR, ',', CR, '\n',
	LEFT, S_INDR | S_NEXT,
	MOV, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

const char *const ct_eqidx = cteop10v;

/*
 * -@eqopcr: a compound assignment whose destination is a char and whose right
 * operand has code of its own -- a call -- operates from the call register
 * straight into the destination, or.b d0,-2(a6).  The SU_ADDR|T_CHAR row of
 * ctasg02 above already does that where the right operand is addressable, but
 * it cannot take a call, and the generic cteop04 below loads the destination
 * into a second register and stores it back.
 */
static char const cteqopcr[] = {
	RIGHT, 0,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0,
	0,
	0,
	0,
	0,
	0							/* distinct body: the linker must not merge */
};

const char *const ct_eqopcr = cteqopcr;

/*
 * -@eqbyte: a char op= with an addressable char right operand.  The right
 * operand is loaded at byte width and applied to the destination with no
 * ext.w in between: `currow += step' at 0x298c and 0x2998 is move.b
 * -7(a6),d0 / add.b d0,_currow -- the only two move.b-then-op.b-d0-to-
 * memory pairs in the game code.  ctasg02's body; distinct so smatch can
 * gate it and drop the load's widening.
 */
static char const cteqbyte[] = {
	RIGHT, 0,
	EXRL,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0		/* distinct body: the linker must not merge */
};

const char *const ct_eqbyte = cteqbyte;

static struct skeleton const fe_eqop[] = {
	{ SU_ADDR | T_ANY, SU_ZERO | T_ANY, ctasg09v },
	{ SU_ANY | T_LONG, SU_ZERO | T_ANY, ctasg09v },
	{ SU_ADDR | T_ANY, SU_CONST | T_INT, ctasg09v },
	{ SU_ADDR | T_LONG, SU_CONST | T_INT, ctasg09v },
	{ SU_ADDR | T_ANY, SU_ZERO | T_ANY, ctasg09 },
	{ SU_ANY | T_LONG, SU_ZERO | T_ANY, ctasg09 },
	{ SU_ADDR | T_ANY, SU_CONST | T_INT, ctasg09 },
	{ SU_ADDR | T_LONG, SU_CONST | T_INT, ctasg09 },
	/*
	 * -@idxstore reaches a compound assignment too.  ctasg19 below renders
	 * LOFFSET(CAR) by hand and cannot carry an index register, so an
	 * indexed destination with a constant right operand -- t[i] &= 15 --
	 * had no arm at all here and fell to the generic S_INDR path, which
	 * compiles the whole ADD into an address register and then hands the
	 * subscript one as well.  That is not merely different code: as68
	 * rejects the move.w it produces into an address register.  These
	 * arms are dead unless -@idxstore is passed.
	 */
	{ SU_ANY | T_ANY | T_INDR, SU_ZERO | T_ANY, ctasg19v },
	{ SU_ANY | T_LONG | T_INDR, SU_ZERO | T_ANY, ctasg19v },
	{ SU_ANY | T_ANY | T_INDR, SU_CONST | T_INT, ctasg19v },
	{ SU_ANY | T_LONG | T_INDR, SU_CONST | T_INT, ctasg19v },
	{ SU_ANY | T_ANY | T_INDR, SU_ZERO | T_ANY, ctasg19 },
	{ SU_ANY | T_LONG | T_INDR, SU_ZERO | T_ANY, ctasg19 },
	{ SU_ANY | T_ANY | T_INDR, SU_CONST | T_INT, ctasg19 },
	{ SU_ANY | T_LONG | T_INDR, SU_CONST | T_INT, ctasg19 },
	{ SU_ADDR | T_LONG, SU_AREG | T_LONG, ctasg02 },
	{ SU_ADDR | T_INT, SU_REG | T_INT, ctasg09r },
	{ SU_REG | T_INT, SU_ADDR | T_INT, ctasg09r },
	{ SU_ADDR | T_LONG, SU_REG | T_LONG, ctasg09r },
	{ SU_REG | T_LONG, SU_ADDR | T_LONG, ctasg09r },
	{ SU_AREG | T_LONG, SU_REG | T_INT, ctasg22r },
	{ SU_ADDR | T_INT, SU_ADDR | T_INT, ctasg02 },
	{ SU_ADDR | T_CHAR, SU_ADDR | T_CHAR, cteqbyte },
	{ SU_ADDR | T_CHAR, SU_ADDR | T_CHAR, ctasg02 },
	{ SU_ADDR | T_LONG, SU_ADDR | T_LONG, ctasg02 },
	{ SU_ADDR | T_INT, SU_ANY | T_INT | T_INDR, cteop01x },
	{ SU_ADDR | T_INT, SU_ANY | T_INT | T_INDR, cteop01 },
	{ SU_ADDR | T_INT, SU_ANY | T_ANY, ctasg02 },
	{ SU_EASY | T_INT | T_INDR, SU_ANY | T_INT | T_INDR, cteop02 },
	{ SU_EASY | T_LONG | T_INDR, SU_ANY | T_LONG | T_INDR, cteop02 },
	{ SU_ADDR | T_CHAR, SU_ANY | T_ANY, cteqopcr },
	{ SU_ADDR | T_ANY, SU_ANY | T_INT | T_INDR, cteop03 },
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, cteop04 },
	{ SU_ANY | T_LONG | T_INDR, SU_ADDR | T_LONG, cteop05la },	/* -@eqopadl only */
	{ SU_ANY | T_LONG | T_INDR, SU_ADDR | T_INT, cteop05l },
	{ SU_ANY | T_LONG | T_INDR, SU_ADDR | T_UNSN, cteop05l },
	{ SU_ANY | T_INT | T_INDR, SU_ADDR | T_INT, cteop05wa },
	{ SU_ANY | T_INT | T_INDR, SU_ANY | T_ANY, cteop05w },
	{ SU_EASY | T_INT | T_INDR, SU_EASY | T_ANY, ctasg05 },
	{ SU_ANY | T_INT | T_INDR, SU_ANY | T_ANY, ctasg06 },
	{ SU_ANY | T_CHAR | T_INDR, SU_ANY | T_ANY, cteop05r },
	{ SU_ANY | T_ANY | T_INDR, SU_ANY | T_ANY, cteop05 },
	{ SU_REG | T_LONG, SU_ADDR | T_UNSN, cteop06 },
	{ SU_REG | T_LONG, SU_ADDR | T_ANY, cteop07 },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, ctasg02 },
	{ SU_ADDR | T_LONG, SU_ANY | T_LONG | T_INDR, cteop01 },
	{ SU_ADDR | T_LONG, SU_ANY | T_LONG, ctasg02 },
	{ SU_EASY | T_LONG | T_INDR, SU_EASY | T_LONG, ctasg05 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_LONG, cteop08 },
	{ SU_ANY | T_LONG | T_INDR, SU_ADDR | T_ANY, cteop09 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_ANY, cteop10v },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_ANY, cteop10 },
	{ 0, 0, NULL }
};

static struct skeleton const fr_eqmult[] = {
	{ SU_ADDR | T_CHAR, SU_ADDR | T_INT, ctreo24 },
	{ SU_ADDR | T_INT, SU_ADDR | T_INT, ctreo03 },
	{ SU_ADDR | T_CHAR, SU_ANY | T_INT | T_INDR, ctreo26 },
	{ SU_ADDR | T_INT, SU_ANY | T_INT | T_INDR, ctreo05 },
	{ SU_ADDR | T_FLOAT, SU_ANY | T_FLOAT, ctreo06 },
	{ SU_ADDR | T_CHAR, SU_EASY | T_ANY, ctreo27 },
	{ SU_ADDR | T_INT, SU_EASY | T_ANY, ctreo08 },
	{ SU_ADDR | T_CHAR, SU_ANY | T_INT, ctreo28 },
	{ SU_ADDR | T_INT, SU_ANY | T_INT, ctreo10 },
	{ SU_ADDR | T_INT, SU_ANY | T_CHAR, ctreo11 },
	{ SU_ADDR | T_CHAR, SU_ANY | T_CHAR, ctreo12 },
	{ SU_ANY | T_CHAR | T_INDR, SU_ADDR | T_INT, ctreo13 },
	{ SU_ANY | T_INT | T_INDR, SU_ADDR | T_INT, ctreo15 },
	{ SU_ANY | T_INT | T_INDR, SU_EASY | T_ANY, ctreo16 },
	{ SU_ANY | T_CHAR | T_INDR, SU_EASY | T_INT, ctreo17 },
	{ SU_ANY | T_CHAR | T_INDR, SU_EASY | T_CHAR, ctreo18 },
	{ SU_ANY | T_FLOAT | T_INDR, SU_ANY | T_FLOAT, ctreo19 },
	{ SU_ANY | T_INT | T_INDR, SU_ANY | T_INT, ctreo20 },
	{ SU_ANY | T_CHAR | T_INDR, SU_ANY | T_INT, ctreo21 },
	{ SU_ANY | T_CHAR | T_INDR, SU_ANY | T_CHAR, ctreo23 },
	{ 0, 0, NULL }
};

static char const ct89g[] = {
	AOP, ' ', RADDR, ',', LADDR, '\n',
	0
};

static struct skeleton const fe_eqmult[] = {
	{ SU_REG | T_INT, SU_ADDR | T_INT, ctasg09 },
	{ SU_REG | T_UNSN, SU_ADDR | T_INT, ct89g },
	{ SU_REG | T_UNSN, SU_ADDR | T_UNSN, ct89g },
	{ 0, 0, NULL }
};

static char const ctedv01[] = {
	CLRL, ' ', CR, '\n',
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	OP, ' ', RADDR, ',', CR, '\n',
	MODSWAP, MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctedv07[] = {
	EXTW, ' ', LADDR, '\n',
	EXTL, ' ', LADDR, '\n',
	OP, ' ', RADDR, ',', LADDR, '\n',
	0
};

static char const ctedv08[] = {
	EXTL, ' ', LADDR, '\n',
	OP, ' ', RADDR, ',', LADDR, '\n',
	0
};

static struct skeleton const fe_eqdiv[] = {
	{ SU_ADDR | T_UNSN, SU_ADDR | T_INT, ctedv01 },
	{ SU_REG | T_CHAR, SU_ADDR | T_INT, ctedv07 },
	{ SU_REG | T_INT, SU_ADDR | T_INT, ctedv08 },
	{ 0, 0, NULL }
};

static char const ctedv10[] = {
	EXTW, ' ', LADDR, '\n',
	EXTL, ' ', LADDR, '\n',
	OP, ' ', RADDR, ',', LADDR, '\n',
	's', 'w', 'a', 'p', ' ', LADDR, '\n',
	0
};

static char const ctedv11[] = {
	EXTL, ' ', LADDR, '\n',
	OP, ' ', RADDR, ',', LADDR, '\n',
	's', 'w', 'a', 'p', ' ', LADDR, '\n',
	0
};

static struct skeleton const fe_eqmod[] = {
	{ SU_ADDR | T_UNSN, SU_ADDR | T_INT, ctedv01 },
	{ SU_REG | T_CHAR, SU_ADDR | T_INT, ctedv10 },
	{ SU_REG | T_INT, SU_ADDR | T_INT, ctedv11 },
	{ 0, 0, NULL }
};

static char const ctedv12[] = {
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	EXTW, ' ', CR, '\n',
	EXL,
	OP, ' ', RADDR, ',', CR, '\n',
	MODSWAP, MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctedv02[] = {
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	EXL,
	OP, ' ', RADDR, ',', CR, '\n',
	MODSWAP, MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctedv03[] = {
	CLRL, ' ', CR, '\n',
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	RIGHT, S_NEXT,
	OP, ' ', NR, ',', CR, '\n',
	MODSWAP, MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctedv04[] = {
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	OP, ' ', RADDR, ',', CR, '\n',
	MODSWAP, EXRL,
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ct01v[] = {
	RIGHT, S_STACK,
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	EXTW, ' ', CR, '\n',
	OP, ' ', POP, ',', CR, '\n',
	MODSWAP, MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctedv05[] = {
	RIGHT, S_STACK,
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	EXL,
	OP, ' ', POP, ',', CR, '\n',
	MODSWAP, EXRL,
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctedv06[] = {
	RIGHT, S_STACK,
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	EXL,
	OP, ' ', POP, ',', CR, '\n',
	MODSWAP, EXRL,
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static struct skeleton const fr_eqdiv[] = {
	{ SU_ADDR | T_UNSN, SU_ADDR | T_INT, ctedv01 },
	{ SU_ADDR | T_CHAR, SU_ADDR | T_INT, ctedv12 },
	{ SU_ADDR | T_INT, SU_ADDR | T_INT, ctedv02 },
	{ SU_ADDR | T_UNSN, SU_EASY | T_ANY, ctedv03 },
	{ SU_ADDR | T_LONG, SU_ADDR | T_INT, ctedv04 },
	{ SU_ADDR | T_CHAR, SU_ANY | T_ANY, ct01v },
	{ SU_ADDR | T_INT, SU_ANY | T_ANY, ctedv05 },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, ctedv05 },
	{ SU_ADDR | T_FLOAT, SU_ANY | T_FLOAT, ctreo06 },
	{ SU_ANY | T_ANY | T_INDR, SU_ANY | T_ANY, ctedv06 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_ANY, ctedv06 },
	{ SU_ANY | T_FLOAT | T_INDR, SU_ANY | T_FLOAT, ctreo19 },
	{ 0, 0, NULL }
};

static char const ctexo01[] = {
	RIGHT, 0,
	EXRL,
	OP, TLEFT, ' ', CR, ',', LADDR, '-', '\n',
	MOV, TLEFT, ' ', LADDR, '+', ',', CR, '\n',
	0
};

static char const ctexo02[] = {
	LEFT, S_STACK | S_INDR,
	RIGHT, 0,
	EXRL,
	MOVL, ' ', POP, ',', CAR, '\n',
	OP, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	0
};

static struct skeleton const fr_eqxor[] = {
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, ctexo01 },
	{ SU_ADDR | T_ANY, SU_ANY | T_LONG, ctexo01 },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, ctexo01 },
	{ SU_ADDR | T_LONG, SU_ANY | T_LONG, ctexo01 },
	{ SU_ANY | T_ANY | T_INDR, SU_ANY | T_ANY, ctexo02 },
	{ SU_ANY | T_ANY | T_INDR, SU_ANY | T_LONG, ctexo02 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_ANY, ctexo02 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_LONG, ctexo02 },
	{ 0, 0, NULL }
};

static char const ctexo05[] = {
	MOV, TRIGHT, ' ', RADDR, ',', CR, '\n',
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

/*
 * -@xorop, the compound form: ^= has the same register-only right operand, and
 * the split rcgen makes of `d = a & m ^ x' turns the tail into one.  The word
 * operand goes to the scratch register here too -- 0x294ea and 0x29506.
 */
static char const ctxoreqs[] = {
	MOV, TRIGHT, ' ', RADDR, ',', SCR, '\n',
	OP, TLEFT, ' ', SCR, ',', LADDR, '\n',
	0,
	0,
	0,
	0							/* distinct body: the linker must not merge */
};

const char *const ct_xoreqscr = ctxoreqs;

static struct skeleton const fe_eqxor[] = {
	{ SU_ADDR | T_ANY, SU_CONST | T_INT, ctasg09 },
	{ SU_ADDR | T_LONG, SU_CONST | T_INT, ctasg09 },
	{ SU_ADDR | T_INT, SU_ADDR | T_INT, ctxoreqs },
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, ctasg02 },
	{ SU_ADDR | T_ANY, SU_ANY | T_LONG, ctasg02 },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, ctasg02 },
	{ SU_ADDR | T_LONG, SU_ANY | T_LONG, ctasg02 },
	/*
	 * ^= -1 to an indirect destination, in place.  It has to sit
	 * ahead of the SU_EASY rows below: SU_CONST is the lower
	 * class, so those match a constant first and load it into a
	 * register.  |= &= and += already render in place from their
	 * own tables; ^= had only the long row.
	 */
	{ SU_ANY | T_ANY | T_INDR, SU_CONST | T_INT, ctasg19 },
	{ SU_ANY | T_ANY | T_INDR, SU_EASY | T_ANY, ctasg05 },
	{ SU_ANY | T_ANY | T_INDR, SU_EASY | T_LONG, ctasg05 },
	{ SU_ANY | T_LONG | T_INDR, SU_EASY | T_ANY, ctasg05 },
	{ SU_ANY | T_LONG | T_INDR, SU_EASY | T_LONG, ctasg05 },
	{ SU_ANY | T_ANY | T_INDR, SU_ANY | T_ANY, ctasg06 },
	{ SU_ADDR | T_LONG, SU_CONST | T_INT, ctasg09 },
	{ SU_ADDR | T_LONG, SU_ADDR | T_LONG, ctexo05 },
	{ SU_ADDR | T_LONG, SU_ANY | T_LONG | T_INDR, cteop01 },
	{ SU_ADDR | T_LONG, SU_ANY | T_LONG, ctasg02 },
	{ SU_ANY | T_LONG | T_INDR, SU_CONST | T_INT, ctasg19 },
	{ SU_EASY | T_LONG | T_INDR, SU_ANY | T_LONG, ctasg05 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_LONG, cteop08 },
	{ 0, 0, NULL }
};

static char const ctesh01[] = {
	OP, TLEFT, ' ', LADDR, '-', '\n',
	MOV, TLEFT, ' ', LADDR, '+', ',', CR, '\n',
	0
};

static char const ctesh02[] = {
	LEFT, S_INDR,
	OP, TLEFT, ' ', LOFFSET, '(', CAR, ')', '\n',
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	0
};

static char const ctesh03[] = {
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	EXTW, ' ', CR, '\n',
	OP, ' ', RADDR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctesh04[] = {
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	OP, TLEFT, ' ', RADDR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctesh11[] = {
	RIGHT, S_NEXT,
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	EXTW, ' ', CR, '\n',
	OP, ' ', NR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

/*
 * op= by a call, with the move spelled out.
 *
 * ctesh05 below asks for the right operand with S_NEXT, which adopts whatever
 * register the sub-tree used -- and a call leaves its result in CR, so NR
 * resolves to CR and the LEFT load that follows destroys it.  v <<= f() came
 * out as asl d0,d0, shifting the value by itself and dropping the call result
 * on the floor.  This is the same hole ctbop06c and ctbop06w were bounded for;
 * here the operand cannot simply be excluded, since there is nowhere else for
 * an op= to go, so the move is written out the way those two spell theirs.
 *
 * Not a flag: the shape it replaces is wrong code, not the kit's choice.
 */
static char const ctesh05c[] = {
	RIGHT, 0,
	MOVL, ' ', CR, ',', NR, '\n',
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	OP, TLEFT, ' ', NR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};
const char *const ct_eqshcall = ctesh05c;

static char const ctesh05[] = {
	RIGHT, S_NEXT,
	MOV, TLEFT, ' ', LADDR, '-', ',', CR, '\n',
	OP, TLEFT, ' ', NR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LADDR, '+', '\n',
	0
};

static char const ctesh12[] = {
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	OP, ' ', RADDR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ctesh06[] = {
	LEFT, S_INDR,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	OP, TLEFT, ' ', RADDR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ctesh13[] = {
	LEFT, S_INDR,
	RIGHT, S_NEXT,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	EXTW, ' ', CR, '\n',
	OP, ' ', NR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ctesh07[] = {
	LEFT, S_INDR,
	RIGHT, S_NEXT,
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	OP, TLEFT, ' ', NR, ',', CR, '\n',
	MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static struct skeleton const fr_eqshft[] = {
	{ SU_ADDR | T_INT, SU_ONE | T_ANY, ctesh01 },
	{ SU_ANY | T_INT | T_INDR, SU_ONE | T_ANY, ctesh02 },
	{ SU_ADDR | T_CHAR, SU_SMALL | T_INT, ctesh03 },
	{ SU_ADDR | T_INT, SU_SMALL | T_INT, ctesh04 },
	{ SU_ADDR | T_LONG, SU_SMALL | T_INT, ctesh04 },
	{ SU_ADDR | T_CHAR, SU_ANY | T_ANY, ctesh11 },
	{ SU_ADDR | T_CHAR, SU_ANY | T_LONG, ctesh11 },
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, ctesh05c },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, ctesh05c },
	{ SU_ADDR | T_INT, SU_ANY | T_ANY, ctesh05 },
	{ SU_ADDR | T_INT, SU_ANY | T_LONG, ctesh05 },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, ctesh05 },
	{ SU_ADDR | T_LONG, SU_ANY | T_LONG, ctesh05 },
	{ SU_ANY | T_CHAR | T_INDR, SU_SMALL | T_INT, ctesh12 },
	{ SU_ANY | T_INT | T_INDR, SU_SMALL | T_INT, ctesh06 },
	{ SU_ANY | T_LONG | T_INDR, SU_SMALL | T_INT, ctesh06 },
	{ SU_ANY | T_CHAR | T_INDR, SU_ANY | T_ANY, ctesh13 },
	{ SU_ANY | T_CHAR | T_INDR, SU_ANY | T_LONG, ctesh13 },
	{ SU_ANY | T_INT | T_INDR, SU_ANY | T_ANY, ctesh07 },
	{ SU_ANY | T_INT | T_INDR, SU_ANY | T_LONG, ctesh07 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_ANY, ctesh07 },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_LONG, ctesh07 },
	{ 0, 0, NULL }
};

static char const ctesh08[] = {
	OP, TLEFT, ' ', LADDR, '\n',
	0
};

static char const ctesh09[] = {
	LEFT, S_INDR,
	OP, TLEFT, ' ', LOFFSET, '(', CAR, ')', '\n',
	0
};

static char const ctesh10[] = {
	RIGHT, 0,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

static struct skeleton const fe_eqshft[] = {
	{ SU_ADDR | T_INT, SU_ONE | T_ANY, ctesh08 },
	{ SU_ANY | T_INT | T_INDR, SU_ONE | T_ANY, ctesh09 },
	{ SU_REG | T_ANY, SU_SMALL | T_INT, ctasg09 },
	{ SU_REG | T_LONG, SU_SMALL | T_INT, ctasg09 },
	{ SU_REG | T_ANY, SU_ANY | T_ANY, ctesh10 },
	{ SU_REG | T_LONG, SU_ANY | T_ANY, ctesh10 },
	{ 0, 0, NULL }
};

static char const ctitl01[] = {
	CLRL, ' ', CR, '\n',
	0
};

static char const ctitl02[] = {
	CLRL, ' ', CR, '\n',
	MOV, TLEFT, ' ', LADDR, ',', CR, '\n',
	0
};

/*
 * -y: a UWORD widened to a ULONG.  ctitl02 above clears the long and moves the
 * word into it; Origin's revision loads the word and masks the high half off.
 * The mask is spelt out as literal characters -- the skeleton language has no
 * and, and anything below 128 goes straight to the output.
 */
static char const ctitl02v[] = {
	MOV, TLEFT, ' ', LADDR, ',', CR, '\n',
	'a', 'n', 'd', '.', 'l', ' ', '#', '6', '5', '5', '3', '5', ',', CR, '\n',
	0
};

const char *const ct_itlmask = ctitl02v;

static char const ctitl03[] = {
	MOVL, ' ', LADDR, ',', CR, '\n',
	0
};

static char const ctitl04[] = {
	LEFT, 0,
	EXL,
	0
};

static struct skeleton const fr_itl[] = {
	{ SU_ZERO | T_ANY, SU_ANY | T_ANY, ctitl01 },
	{ SU_ADDR | T_UNSN, SU_ANY | T_ANY, ctitl02v },
	{ SU_ADDR | T_UNSN, SU_ANY | T_ANY, ctitl02 },
	{ SU_CONST | T_INT, SU_ANY | T_ANY, ctitl03 },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctitl04 },
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ctshft00 },
	{ 0, 0, NULL }
};

static char const ctitl05[] = {
	CLRL, ' ', CR, '\n',
	MOV, TLEFT, ' ', LADDR, ',', CR, '\n',
	MOVL, ' ', CR, ',', PSH, '\n',
	0
};

static char const ctitl06[] = {
	LEFT, 0,
	EXL,
	MOVL, ' ', CR, ',', PSH, '\n',
	0
};

static char const ctitl07[] = {
	MOV, ' ', LADDR, ',', CAR, '\n',
	MOVL, ' ', CAR, ',', PSH, '\n',
	0
};

/*
 * -@itlext skips this row, so an addressable word pushed as a long falls to
 * ctitl06: move.w into a data register, ext.l, push.  LOADAGO.PRG's
 * gemdos(0x3f, fh, (LONG)n, buf) at text 0x114 is move.w $e(a6),d0 / ext.l d0
 * / move.l d0,-(sp), where this row gives movea.w $e(a6),a0 / move.l a0,-(sp).
 */
const char *const ct_itlpush = ctitl07;

static char const ct42l[] = {
	LEFT, S_STACK,
	0
};

static struct skeleton const fs_itl[] = {
	{ SU_ADDR | T_UNSN, SU_ANY | T_ANY, ctitl05 },
	{ SU_ANY | T_UNSN, SU_ANY | T_ANY, ctitl06 },
	{ SU_ADDR | T_INT, SU_ANY | T_ANY, ctitl07 },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctitl06 },
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ct42l },
	{ 0, 0, NULL }
};

static struct skeleton const fr_lti[] = {
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, ctitl03 },
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ctshft00 },
	{ 0, 0, NULL }
};

static struct skeleton const fr_ftol[] = {
	{ SU_ANY | T_FLOAT, SU_ANY | T_ANY, ctneg03 },
	{ SU_ANY | T_FLOAT | T_INDR, SU_ANY | T_ANY, ctneg03 },
	{ 0, 0, NULL }
};

static struct skeleton const fr_ftoi[] = {
	{ SU_EASY | T_FLOAT, SU_ANY | T_ANY, ctneg03 },
	{ SU_EASY | T_FLOAT | T_INDR, SU_ANY | T_ANY, ctneg03 },
	{ SU_ANY | T_FLOAT, SU_ANY | T_ANY, ctneg03 },
	{ SU_ANY | T_FLOAT | T_INDR, SU_ANY | T_ANY, ctneg03 },
	{ 0, 0, NULL }
};

static struct skeleton const fr_ltof[] = {
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ctneg03 },
	{ 0, 0, NULL }
};

static char const ct48g[] = {
	LEFT, 0,
	EXL,
	MOVL, ' ', CR, ',', PSH, '\n',
	JSR, ' ', OPCALL, '\n',
	POP4, 0
};

static struct skeleton const fr_itof[] = {
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ct48g },
	{ 0, 0, NULL }
};

static char const cttoc01[] = {
	LEFT, 0,
	'a', 'n', 'd', ' ', '#', '$', 'f', 'f', ',', CR, '\n',
	0
};

static char const cttoc02[] = {
	LEFT, 0,
	EXTW, ' ', CR, '\n',
	0
};

static struct skeleton const fr_tochar[] = {
	{ SU_ANY | T_UNSN, SU_ANY | T_ANY, cttoc01 },
	{ SU_ANY | T_ULONG, SU_ANY | T_ANY, cttoc01 },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, cttoc02 },
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, cttoc02 },
	{ 0, 0, NULL }
};

static char const ctrel01[] = {
	LEFT, S_FORCC,
	0
};

const char *const ct_relzcc = ctrel01;

/*
 * -M against zero.  ctrel01 above compiles the operand for its condition codes
 * and branches on whatever they left -- for --count that is the subq's own
 * flags.  The newer cluster reloads the value and tests it instead, but only
 * for an ordered comparison: of the addq/subq on memory below 0x2f3e0, all 19
 * followed by an ordered branch reload and test, and the only two that trust
 * the flags are followed by beq or bne.  No crossover either way, which fits --
 * subq sets Z correctly, so equality is safe on its flags and ordering is not.
 */
static char const ctrel01v[] = {
	LEFT, 0,
	't', 's', 't', TLEFT, ' ', CR, '\n',
	0
};

const char *const ct_relzero = ctrel01v;

static char const ctrel02[] = {
	RIGHT, S_INDR,
	OP, TRIGHT, ' ', ROFFSET, '(', CAR, ')', ',', LADDR, '\n',
	0
};

/*
 * -J: the same compare in place, but for an ordinary indirect left operand
 * rather than a register variable.  fc_rel offered ctrel02 only with SU_REG
 * on the left, so *dp++ == *sp++ -- which scores SU_EASY -- loaded the right
 * operand into a data register first.  Over the whole image cmp.w against an
 * (An) form stands at 39 sites and the load-then-compare shape at 5, all five
 * in game code, so both are real and the choice is per module.
 */
static char const ctrel02m[] = {
	LEFT, 0,
	RIGHT, S_INDR,
	OP, TRIGHT, ' ', ROFFSET, '(', CAR, ')', ',', CR, '\n',
	0
};
const char *const ct_relmem = ctrel02m;

/*
 * -@mdefer: ctrel02m with -@ymdefer's deferred byte mask.  `(*p & 0xFF) !=
 * *toks' at 0x75ba is move.b (a0),d0 / movea.l toks,a0 / and.w #255,d0 /
 * cmp.w (a0),d0: the char is loaded, the right operand's address is worked
 * out, and only then is the mask applied.
 */
static char const ctrel02md[] = {
	LEFT, 0,
	RIGHT, S_INDR,
	EXTW, ' ', CR, '\n',
	OP, TRIGHT, ' ', ROFFSET, '(', CAR, ')', ',', CR, '\n',
	0,
	0
};
const char *const ct_relmdef = ctrel02md;

/*
 * -9: the same in-place compare, but the indirect right operand is an
 * indexed array element.  RADDR renders the INDEXED node smatch builds, so
 * the scaled subscript folds into the effective address instead of being
 * added up into an address register of its own.
 */
static char const ctrel02x[] = {
	LEFT, 0,
	RIGHT, S_INDR | S_NEXT,
	OP, TRIGHT, ' ', RADDR, ',', CR, '\n',
	0
};

const char *const ct_relidx = ctrel02x;

static char const ctrel03[] = {
	RIGHT, 0,
	EXRL,
	OP, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

static char const ct66p[] = {
	LEFT, 0,
	CLRL, ' ', NR, '\n',
	MOV, TRIGHT, ' ', RADDR, ',', NR, '\n',
	OP, TLEFT, ' ', NR, ',', CR, '\n',
	0
};

static char const ctrel05[] = {
	LEFT, 0,
	MOV, ' ', RADDR, ',', CAR, '\n',
	OP, TLEFT, ' ', CAR, ',', CR, '\n',
	0
};

static char const ct72p[] = {
	RIGHT, S_STACK,
	LEFT, S_STACK,
	JSR, ' ', OPCALL, '\n',
	POP8, 0
};

/*
 * -E: a char compared against zero is promoted and compared as an int, where
 * ctasg07's tst.b would test the byte in memory.  OMEGA.PRG has 65 sites of
 * ext.w Dn followed by cmp.w #0,Dn and not one above 0x2f3e0; the branch after
 * them is an equality 37 times and an ordered one 22, so this is not the
 * ordered-only rule -M carries.
 */
static char const ctrelzc[] = {
	LEFT, 0,
	EXLR,
	OP, TRIGHT, ' ', RADDR, ',', CR, '\n',
	0
};

const char *const ct_relzchar = ctrelzc;

/*
 * -@relzasg: ctrelzc for a char assignment.  `(c = *p++) < 0' is move.b
 * (a0),d0 / move.b d0,c / ext.w d0 / cmp.w #0,d0 at 0xb3e4 -- the value
 * is stored, then promoted and compared like any other char against zero,
 * where ctrel01 would branch on the store's own flags.
 */
static char const ctrelza[] = {
	LEFT, 0,
	EXLR,
	OP, TRIGHT, ' ', RADDR, ',', CR, '\n',
	0,
	0,
	0							/* distinct body: identical ones would merge */
};

const char *const ct_relzasg = ctrelza;

/*
 * -@idxtst: a zero test of an indexed element, tst.w d(An,Dn.w) -- 0x185d8.
 * ctasg08 renders LOFFSET(CAR), which carries no index register.
 */
static char const ctrelzx[] = {
	LEFT, S_INDR,
	AOP, TLEFT, ' ', LADDR, '\n',
	0,
	0,
	0,
	0,
	0,
	0,
	0,
	0							/* distinct body: the linker must not merge */
};

const char *const ct_tstidx = ctrelzx;

/*
 * -I with -@idxtst: a long immediate against an indexed element, in place --
 * cmpi.l #$544c4252,0(a0,d0.w) at 0x162ce.  ctasg09l renders LADDR for an
 * addressable operand only; this is its indexed twin, as ctrelzx is
 * ctasg08's.
 */
static char const ctrelilx[] = {
	LEFT, S_INDR,
	OP, TLEFT, ' ', RADDR, ',', LADDR, '\n',
	0,
	0,
	0,
	0,
	0,
	0,
	0,
	0,
	0							/* distinct body: the linker must not merge */
};

const char *const ct_rellidx = ctrelilx;

static struct skeleton const fc_rel[] = {
	{ SU_ADDR | T_CHAR, SU_ZERO | T_ANY, ctrelzc },
	{ SU_ANY | T_CHAR, SU_ZERO | T_ANY, ctrelzt },
	{ SU_ANY | T_ANY, SU_ZERO | T_ANY, ctrelza },
	{ SU_CONST | T_INT, SU_ZERO | T_ANY, ctshft00 },
	{ SU_CONST | T_INT, SU_CONST | T_INT, ctbop05 },
	{ SU_AREG | T_LONG, SU_ZERO | T_ANY, ctlod03 },
	{ SU_ADDR | T_ANY, SU_ZERO | T_ANY, ctasg07 },
	{ SU_ADDR | T_LONG, SU_ZERO | T_ANY, ctasg07 },
	{ SU_ADDR | T_FLOAT, SU_ZERO | T_ANY, ctasg07 },
	/*
	 * -E: a char reached through a computed address and tested against zero
	 * is loaded and promoted, not tested in place.  The ctrelzc row further
	 * down covers the addressable case; this is the same rule where the
	 * address had to be worked out first, as tab[*s & 0x7f] at 0x2d3b4 is.
	 */
	{ SU_ANY | T_CHAR | T_INDR, SU_ZERO | T_ANY, ctrelzc },
	{ SU_ANY | T_ANY | T_INDR, SU_ZERO | T_ANY, ctrelzx },
	{ SU_ANY | T_LONG | T_INDR, SU_ZERO | T_ANY, ctrelzx },
	{ SU_ANY | T_ANY | T_INDR, SU_ZERO | T_ANY, ctasg08 },
	{ SU_ANY | T_LONG | T_INDR, SU_ZERO | T_ANY, ctasg08 },
	{ SU_ANY | T_FLOAT | T_INDR, SU_ZERO | T_ANY, ctasg08 },
	{ SU_ANY | T_ANY, SU_ZERO | T_ANY, ctrel01v },
	{ SU_ANY | T_LONG, SU_ZERO | T_ANY, ctrel01v },
	{ SU_ANY | T_ANY, SU_ZERO | T_ANY, ctrel01 },
	{ SU_ANY | T_LONG, SU_ZERO | T_ANY, ctrel01 },
	{ SU_ANY | T_FLOAT, SU_ZERO | T_ANY, ctrel01 },
	{ SU_ADDR | T_LONG, SU_ADDR | T_LONG, ctasg09l },
	{ SU_ADDR | T_ANY, SU_ADDR | T_LONG, ctasg09l },
	{ SU_ANY | T_LONG | T_INDR, SU_ADDR | T_LONG, ctrelilx },
	/*
	 * -E: an addressable char against a non-zero constant is loaded and
	 * promoted, the same rule the zero rows above and the T_INDR row below
	 * already carry -- this is the plain memory operand, which had no row.
	 * Over the whole text the promoted form appears 140 times, every one of
	 * them below 0x2f3e0, spread over frame (54), d(An) (45) and absolute
	 * (41) operands, so the kind of operand does not decide it.  The byte
	 * compare in place survives at two sites in game code and both compare
	 * against -1, a char-typed constant that T_INT does not match.
	 */
	{ SU_ADDR | T_CHAR, SU_CONST | T_INT, ctrelcv },
	{ SU_REG | T_INT, SU_CONST | T_INT, ctrel05r },
	{ SU_ADDR | T_ANY, SU_CONST | T_INT, ctasg09 },
	{ SU_ADDR | T_LONG, SU_CONST | T_INT, ctasg09 },
	{ SU_ANY | T_LONG | T_INDR, SU_CONST | T_INT, ctasg19 },
	{ SU_ANY | T_ANY | T_INDR, SU_CONST | T_INT, ctrelcv },
	{ SU_ANY | T_ANY | T_INDR, SU_CONST | T_INT, ctasg19 },
	{ SU_AREG | T_LONG, SU_ADDR | T_INT, ctasg22 },
	{ SU_REG | T_CHAR, SU_ADDR | T_CHAR, ctrelrv },
	{ SU_REG | T_INT, SU_ADDR | T_INT, ctrelrv },
	{ SU_REG | T_LONG, SU_ADDR | T_LONG, ctrelrv },
	{ SU_REG | T_CHAR, SU_ADDR | T_CHAR, ctrelmv },
	{ SU_REG | T_INT, SU_ADDR | T_INT, ctrelmv },
	{ SU_REG | T_LONG, SU_ADDR | T_LONG, ctrelmv },
	{ SU_REG | T_CHAR, SU_ADDR | T_CHAR, ctasg09 },
	{ SU_REG | T_INT, SU_ADDR | T_INT, ctasg09 },
	{ SU_REG | T_LONG, SU_ADDR | T_LONG, ctasg09 },
	{ SU_REG | T_INT, SU_ANY | T_CHAR, ctasg10 },
	{ SU_ANY | T_INT, SU_ANY | T_INT | T_INDR, ctrel02x },
	{ SU_ANY | T_INT, SU_ANY | T_INT | T_INDR, ctrel02md },
	{ SU_ANY | T_INT, SU_ANY | T_INT | T_INDR, ctrel02m },
	{ SU_REG | T_INT, SU_ANY | T_INT | T_INDR, ctrel02 },
	{ SU_REG | T_LONG, SU_ANY | T_LONG | T_INDR, ctrel02 },
	{ SU_AREG | T_LONG, SU_ANY | T_INT | T_INDR, ctrel02 },
	{ SU_REG | T_INT, SU_EASY | T_ANY, ctrel03 },
	{ SU_REG | T_LONG, SU_EASY | T_LONG, ctrel03 },
	{ SU_REG | T_LONG, SU_EASY | T_ANY, ctrel03 },
	{ SU_ANY | T_INT, SU_ADDR | T_INT, ctrel06a },
	{ SU_ANY | T_INT, SU_ADDR | T_INT, ctbop05i },
	{ SU_ANY | T_INT, SU_ADDR | T_INT, ctbop05 },
	{ SU_ANY | T_CHAR, SU_ADDR | T_CHAR, ctbop05 },
	/*
	 * -K at long width.  The int row above has had ct_relimm since the flag
	 * was added; these are its twins, and without them a long immediate
	 * against a computed value fell through to ctbop05 and encoded cmp.l.
	 * The whole image holds exactly two genuine cmpi.l #imm,Dn, both in
	 * chkorig at 0x2c1e4 and 0x2c202 -- a mask for 0c80 also catches four
	 * low words of the absolute address 0x30c80, which are not instructions.
	 * cmp.l #imm,Dn stands at six sites, so both forms are real and the
	 * choice stays per module on -K.
	 */
	{ SU_ANY | T_LONG, SU_ADDR | T_LONG, ctbop05i },
	{ SU_ANY | T_LONG, SU_CONST | T_INT, ctbop05i },
	{ SU_ANY | T_LONG, SU_ADDR | T_LONG, ctbop06y },
	{ SU_ANY | T_LONG, SU_EASY | T_LONG, ctbop06ya },
	{ SU_ANY | T_LONG, SU_ADDR | T_LONG, ctbop05 },
	{ SU_ANY | T_LONG, SU_CONST | T_INT, ctbop05 },
	{ SU_ANY | T_CHAR, SU_ADDR | T_INT, ctbop02k },
	{ SU_ANY | T_CHAR, SU_ADDR | T_INT, ctbop02 },
	{ SU_ANY | T_LONG, SU_ADDR | T_UNSN, ct66p },
	{ SU_ANY | T_LONG, SU_ADDR | T_INT, ctrel05 },
	{ SU_ANY | T_CHAR, SU_ANY | T_CHAR | T_INDR, ctrelcn },
	{ SU_ANY | T_CHAR, SU_ANY | T_CHAR | T_INDR, ctrelcx },
	{ SU_ANY | T_CHAR, SU_ANY | T_CHAR | T_INDR, ctrelc },
	{ SU_ANY | T_ANY, SU_EASY | T_ANY, ctrel06v },
	{ SU_ANY | T_ANY, SU_EASY | T_LONG, ctrel06v },
	{ SU_ANY | T_LONG, SU_EASY | T_ANY, ctrel06v },
	{ SU_ANY | T_LONG, SU_EASY | T_LONG, ctrel06v },
	{ SU_ANY | T_ANY, SU_EASY | T_ANY, ctrel06n },
	{ SU_ANY | T_ANY, SU_EASY | T_LONG, ctrel06n },
	{ SU_ANY | T_LONG, SU_EASY | T_ANY, ctrel06n },
	{ SU_ANY | T_LONG, SU_EASY | T_LONG, ctrel06n },
	{ SU_ANY | T_ANY, SU_EASY | T_ANY, ctrel06x },
	{ SU_ANY | T_ANY, SU_EASY | T_ANY, ctbop06 },
	{ SU_ANY | T_ANY, SU_EASY | T_LONG, ctbop06 },
	{ SU_ANY | T_LONG, SU_EASY | T_ANY, ctbop06 },
	{ SU_ANY | T_LONG, SU_EASY | T_LONG, ctbop06 },
	/*
	 * -q: two hard operands in a relational, the same row the binop table
	 * already carries above its own ctbop07.  ctbop07 stacks the right
	 * operand and compares off the stack; OMEGA.PRG does that once in the
	 * whole image, a word compare in doprnt above 0x2f3e0, and never with a
	 * long.  The register form -- jsr, move.l d0,d1, load, cmp.l d1,d0 --
	 * appears twelve times, 0x2cfd6 among them.
	 */
	{ SU_EASY | T_LONG, SU_ANY | T_LONG, ctbop06c },
	{ SU_EASY | T_LONG, SU_ANY | T_ANY, ctbop06c },
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ctbop07 },
	{ SU_ANY | T_ANY, SU_ANY | T_LONG, ctbop08 },
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ctbop08 },
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, ctbop06w },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctrel06xh },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctrel06vh },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctbop09v },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctbop09 },
	{ SU_ANY | T_FLOAT, SU_ANY | T_FLOAT, ct72p },
	{ 0, 0, NULL }
};

static char const ctbtt01[] = {
	OP, ' ', RADDR, ',', LADDR, '\n',
	0
};

static char const ctbtt02[] = {
	LEFT, S_INDR,
	OP, ' ', RADDR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static struct skeleton const fc_btst[] = {
	{ SU_ADDR | T_ANY, SU_CONST | T_INT, ctbtt01 },
	{ SU_ADDR | T_LONG, SU_CONST | T_INT, ctbtt01 },
	{ SU_ANY | T_ANY | T_INDR, SU_CONST | T_INT, ctbtt02 },
	{ SU_ANY | T_LONG | T_INDR, SU_CONST | T_INT, ctbtt02 },
	{ 0, 0, NULL }
};

static char const ctfix01[] = {
	TREE, 0,
	0
};

static struct skeleton const fc_fix[] = {
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ctfix01 },
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ctfix01 },
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ctfix01 },
	{ SU_ANY | T_ANY, SU_ANY | T_LONG, ctfix01 },
	{ 0, 0, NULL }
};

static char const ct76x[] = {
	OP, TLEFT, ' ', LADDR, '-', '\n',
	MOV, TLEFT, ' ', LADDR, '+', ',', CR, '\n',
	0
};

static char const ct77x[] = {
	LEFT, S_STACK,
	JSR, ' ', OPCALL, '\n',
	POP4, MOV, TLEFT, ' ', CR, ',', LADDR, '\n',
	0
};

static char const ct78x[] = {
	LEFT, S_INDR,
	OP, TLEFT, ' ', LOFFSET, '(', CAR, ')', '\n',
	MOV, TLEFT, ' ', LOFFSET, '(', CAR, ')', ',', CR, '\n',
	0
};

static char const ct79x[] = {
	LEFT, S_INDR,
	MOV, TLEFT, ' ', CR, ',', PSH, '\n',
	JSR, ' ', OPCALL, '\n',
	POP4, MOV, TLEFT, ' ', CR, ',', LOFFSET, '(', CAR, ')', '\n',
	0
};

static struct skeleton const fr_eqnot[] = {
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, ct76x },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, ct76x },
	{ SU_ADDR | T_FLOAT, SU_ANY | T_ANY, ct77x },
	{ SU_ANY | T_ANY | T_INDR, SU_ANY | T_ANY, ct78x },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_ANY, ct78x },
	{ SU_ANY | T_FLOAT | T_INDR, SU_ANY | T_ANY, ct79x },
	{ 0, 0, NULL }
};

static char const ct80x[] = {
	OP, TLEFT, ' ', LADDR, '\n',
	0
};

static char const ct81x[] = {
	LEFT, S_INDR,
	OP, TLEFT, ' ', LOFFSET, '(', CAR, ')', '\n',
	0
};

static struct skeleton const fe_eqnot[] = {
	{ SU_ADDR | T_ANY, SU_ANY | T_ANY, ct80x },
	{ SU_ADDR | T_LONG, SU_ANY | T_ANY, ct80x },
	{ SU_ANY | T_ANY | T_INDR, SU_ANY | T_ANY, ct81x },
	{ SU_ANY | T_LONG | T_INDR, SU_ANY | T_ANY, ct81x },
	{ 0, 0, NULL }
};

static char const ct82x[] = {
	RIGHT, 0,
	'a', 'n', 'd', ' ', '#', '$', 'f', 'f', ',', CR, '\n',
	0
};

static char const ct83x[] = {
	RIGHT, 0,
	EXTW, ' ', CR, '\n',
	0
};

static char const ct84x[] = {
	RIGHT, 0,
	0
};

static struct skeleton const fr_docast[] = {
	{ SU_ANY | T_UCHAR, SU_ANY | T_INT, ct82x },
	{ SU_ANY | T_UCHAR, SU_ANY | T_LONG, ct82x },
	{ SU_ANY | T_CHAR, SU_ANY | T_INT, ct83x },
	{ SU_ANY | T_CHAR, SU_ANY | T_LONG, ct83x },
	{ SU_ANY | T_ANY, SU_ANY | T_ANY, ct84x },
	{ SU_ANY | T_ANY, SU_ANY | T_LONG, ct84x },
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ct84x },
	{ SU_ANY | T_LONG, SU_ANY | T_LONG, ct84x },
	{ 0, 0, NULL }
};

static char const ct85x[] = {
	RIGHT, 0,
	EXRL,
	MOV, TLEFT, ' ', CR, ',', PSH, '\n',
	0
};

static struct skeleton const fs_docast[] = {
	{ SU_ANY | T_LONG, SU_ANY | T_ANY, ct85x },
	{ 0, 0, NULL }
};


const struct skeleton *const codeskels[] = {
	0,									/* NULL */
	fe_eqop,							/* 1=FE_EQOP */
	fe_assign,							/* 2=FE_ASSIGN */
	fe_eqshft,							/* 3=FE_EQSHFT */
	fe_eqxor,							/* 4=FE_EQXOR */
	fe_eqaddr,							/* 5=FE_EQADDR */
	fc_fix,								/* 6=FC_FIX */
	fc_rel,								/* 7=FC_REL */
	fc_btst,							/* 8=FC_BTST */
	fs_op,								/* 9=FS_OP */
	fs_itl,								/* 10=FS_ITL */
	fs_ld,								/* 11=FS_LD */
	fr_add,								/* 12=FR_ADD */
	fr_mult,							/* 13=FR_MULT */
	fr_div,								/* 14=FR_DIV */
	fr_shft,							/* 15=FR_SHFT */
	fr_xor,								/* 16=FR_XOR */
	fr_neg,								/* 17=FR_NEG */
	fr_eqop,							/* 18=FR_EQOP */
	fr_postop,							/* 19=FR_POSTOP */
	fr_assign,							/* 20=FR_ASSIGN */
	fr_eqmult,							/* 21=FR_EQMULT */
	fr_eqdiv,							/* 22=FR_EQDIV */
	fr_eqshft,							/* 23=FR_EQSHFT */
	fr_eqxor,							/* 24=FR_EQXOR */
	fr_call,							/* 25=FR_CALL */
	fr_itl,								/* 26=FR_ITL */
	fr_lti,								/* 27=FR_LTI */
	fr_ld,								/* 28=FR_LD */
	fr_eqaddr,							/* 29=FE_EQADDR */
	fr_eqnot,							/* 30=FE_EQNOT */
	fe_eqnot,							/* 31=FE_EQNOT */
	fr_docast,							/* 32=FE_DOCAST */
	fs_docast,							/* 33=FS_DOCAST */
	fr_ftol,							/* 34=FR_FTOL */
	fr_ltof,							/* 35=FR_LTOF */
	fr_ftoi,							/* 36=FR_FTOI */
	fr_itof,							/* 37=FR_ITOF */
	fe_eqmult,							/* 38=FE_EQMULT */
	fe_eqdiv,							/* 39=FE_EQDIV */
	fe_eqmod,							/* 40=FE_EQMOD */
	fr_tochar,							/* 41=FR_TOCHAR */
	fr_ldiv								/* 42=FR_LDIV */
};
