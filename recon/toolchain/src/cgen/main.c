/*
	Copyright 1983
	Alcyon Corporation
	8716 Production Ave.
	San Diego, Ca.  92121
*/

/*
 *	ALCYON C Compiler for the Motorola 68000 - Code Generator
 *
 *	Called from c68:
 *
 *		c168 icode link asm
 *
 *	icode:		parsed intermediate code with some assembly code
 *              preceded by left parens.
 *
 *	link:		contains the procedure link and movem instructions.
 *
 *	asm:	    output assembler code for as68.
 *
 *	The basic structure of the code generator is as follows:
 *
 *	main				- main routine
 *		readicode		- code generation driven by intermediate code
 *
 */

#include "cgen.h"
#include <stdlib.h>


char *opap;
short stacksize;
char exprarea[EXPSIZE];
short onepass;
short bol;
short lineno;
short errcnt;

short dflag; /* bool: include line numbers in assembly output */
short cflag; /* bool: debug code reader */
short eflag; /* bool: debug skeleton expansion */
short mflag; /* bool: debug skeleton match */
short oflag; /* bool: debug operators */
short gflag; /* bool: generate line labels for cdb */
short sflag; /* bool: only a word fits the (sp) argument slot */
short pflag; /* bool: form &frameobj in a scratch address register */
short bflag; /* bool: (char)const is a byte immediate, not int + ext.w */
short hasslot; /* bool: this frame reserves the (sp) argument slot */
short rflag; /* bool: compute a stack-bound binary op in a register first */
short kflag; /* bool: clean the stack with lea past 8 bytes, not adda */
short wflag; /* bool: narrow a long divide assigned to an int to divs */
short vflag; /* bool: a relational used as a value goes through Scc */
short iflag; /* bool: a subtraction by a constant stays a sub */
short vnoextw; /* bool: -v, drop the char->int widening in a condition */
short yflag; /* bool: widen a UWORD to a ULONG by masking, not clearing */
short zflag; /* bool: the long helpers return through the argument slot */
short hflag; /* bool: apply a postfix where the operand is used */
short Cflag; /* bool: do not commute a commutable tree */
short qflag; /* bool: evaluate a binop's right operand first */
short uflag; /* bool: a compound assignment is not in place */
short Bflag; /* bool: the scratch address register is always a0 */
short Eflag; /* bool: promote a char before comparing it */
short Fflag; /* bool: compare a pointer as a signed long */
short Gflag; /* bool: no negative d(An) displacement */
short Hflag; /* bool: re-establish the flags at a logical join */
short Mflag; /* bool: compare memory through CR */
short Nflag; /* bool: widen a char arm of ?: to match its sibling */
short Sflag; /* bool: a loaded shift count goes in d3 */
short Oflag; /* bool: a constant condition is not folded */
short Rflag; /* bool: no memory-to-memory assignment */
short Wflag; /* bool: a byte immediate in a register is promoted */
short Iflag; /* bool: a long immediate compares against memory */
short Yflag; /* bool: a char load feeding a byte mask is not widened */
short Kflag; /* bool: an immediate against a computed value is cmpi */
short Uflag; /* bool: an indexed op= keeps its right operand in a register */
short Pflag; /* bool: a promoted memory operand goes in the scratch register */
short Qflag; /* bool: a ?: argument is pushed once from a register */
short Vflag; /* bool: a frame address is not folded with a constant */
short Xflag; /* bool: a word compare against a call keeps it in a register */
short Jflag; /* bool: an indirect compare renders in place */
short Zflag; /* bool: an assignment to a register variable is not split */
short nflag; /* bool: a widened product keeps its ext.l */
short jflag; /* bool: a char register variable promotes in place */
short xflag; /* bool: op= has no register-operand short form */
short oneflag; /* bool: -1, a char return keeps its byte width */
short cfortype; /* the CFORREG node's own type: int for a switch value */
short twoflag; /* bool: -2, ~ on a char complements the byte */
short threeflag; /* bool: -3, an unsigned operand under a conversion is offered too */
short fourflag; /* bool: -4, the left promotion waits for the right sub-tree */
short sixflag; /* bool: -6, an indirect member folds into the operator */
short sevenflag; /* bool: -7, a pointer-difference quotient is not widened */
short eightflag; /* bool: -8, an assignment evaluates into its destination */
short adoptreg = -1; /* the register variable CR may name while -8 is active */
short a0live; /* a lea has left a base in a0 for this skeleton */
short nineflag; /* bool: -9, a static's address folds when it is an index base */
short fiveflag; /* bool: -5, a long compare keeps a call's result in a register */
short zeroflag; /* bool: -0, the long helper takes a word right operand */
short eflag; /* -@pea: pea d(An) off a static base */
short cmpidxflag; /* -@cmpidx: an indexed compare operand folds in */
short bopnrflag; /* -@bopnr */
short callcrflag; /* -@callcr */
short rightflag; /* -@right: a hard right operand is evaluated first */
short rightmaflag; /* -@rightma: -@right where the left operand is a member-array lea */
short rightvhflag; /* -@rightvh: ct_bopright with a hard left operand too */
short rightscflag; /* -@rightsc: but not for a pointer's scaled word index */
short bopidxflag; /* -@bopidx: an indexed element folds into a binop */
short scridxflag; /* -@scridx: a promoted indexed word goes to the scratch */
short scrindflag; /* -@scrind: a promoted member byte goes to the scratch */
short bfzeroflag; /* -@bfzero: a whole-word bit field keeps its zero shift */
short scrmaskflag; /* -@scrmask: a -Y byte mask added under -P goes to the scratch */
short eqopidxflag; /* -@eqopidx: an op= off an indexed element */
short bopvhlflag; /* -@bopvhl: ct_bopreg's long twin */
short rightnrflag; /* -@rightnr: CR is the reordered operand's scratch */
short eqopnrflag; /* -@eqopnr: -@rightnr's rule for the -U char op= row */
short crfreereg = -1; /* the free CR while -@rightnr compiles that operand */
short peaptrflag; /* -@peaptr: pea d(An) off a pointer variable */
short leaidxflag; /* -@leaidx: a member array keeps its own base lea */
short leaaddflag; /* -@leaadd: the same, where the address itself is the value */
short bopvhflag; /* -@bopvh: two hard operands stay in registers */
short shfvhflag; /* -@shfvh: a shift count computed off a call spills the value */
short mulvhflag; /* -@mulvh: a multiply's hard right operand stays in a register */
short relvhflag; /* -@relvh: a hard right operand stays in a register */
short relregmflag; /* -@relregm: -M's register-left relational loads the left
							   operand, a memory right operand included */
short adoptldflag; /* -@adoptld: -8's adopt covers an indexed load */
short ldzmovflag; /* -@ldzmov: a zero load is move #0, not clr */
short asgccflag; /* -@asgcc: an assignment as a condition keeps FORCC */
short xoropflag; /* -@xorop: eor's right operand takes no compiler temporary */
short asgnarflag; /* -@asgnar: a register stored narrower is loaded first */
short callsplflag; /* -@callspl: an assignment off a call is not split */
short idxlongflag; /* -@idxlong: a long value stored into an indexed word */
short retcastflag; /* -@retcast: -1 spares a (BYTE) cast of a computed value */
short relcasgflag; /* -@relcasg: -K's cmpi spares a char assignment's value */
short relpchrflag; /* -@relpchr: -E's promoted compare is for a char only */
short asgvidxflag; /* -@asgvidx: a valued store into an indexed char */
short idxcharflag; /* -@idxchar: a hard value stored into an indexed char */
short asguextflag; /* -@asguext: an unsigned word stored into an indexed long widens last */
short divadrflag; /* -@divadr: long divide, addressable right, left pushed first */
short helpvhflag; /* -@helpvh: the helper's hard word right operand first */
short usizeofflag; /* -@usizeof */
short relextflag; /* -@relext: a promoted computed char compared with cmpi under -K */
short relzextflag; /* -@relzext: a computed char against zero is widened, then tst.w */
short idx2dmflag; /* -@idx2dm: t[i].m[j] with a plain column: the member array's address first */
short idx2drflag; /* -@idx2dr: a hard column subscript is computed before the row address */
short relcidxflag; /* -@relcidx */
short idx2dldflag; /* -@idx2dld */
short idx2dldflag; /* -@idx2dld */
short idxregflag; /* -@idxreg: an indexed base costs no data register */
short eqscrlflag; /* -@eqscrl: a long op= of a promoted word through the scratch register */
short idxstoreflag; /* -@idxstore: a folded indexed destination */
short memarraflag; /* -@memarra */
short memarrflag; /* -@memarr: a pointer's array member is a base */
short asgextflag; /* -@asgext: a char assignment's value widens after the store */
short fold1flag; /* -@fold1: a static folds one constant, not an index base and a member */
short ymdeferflag; /* -@ymdefer: -Y's byte mask is the deferred left promotion */
short bconstflag; /* -@bconst: a constant assigned to a char loads at byte width */
short ptridxflag; /* -@ptridx: p[i] indexes off the pointer's own register */
short ccbconstflag; /* -@ccbconst: a (BYTE) constant condition is not promoted */
short asgpnrflag; /* -@asgpnr: ct_asgptr adds a destination address up in NR, above the value in CR */
short notccflag; /* -@notcc: ! re-tests its operand; a && join promises a byte only when both arms left one */
short ptrscaleflag; /* -@ptrscale: a scaled subscript still names the pointer as base */
short idxaddflag; /* -@idxadd: a hard base or index is added up, not indexed */
short idx2dflag; /* -@idx2d: the second subscript of a 2-D array is the accumulator */
short relnrflag; /* -@relnr: a relational with two hard operands reorders */
short relldflag; /* -@relld: a relational loads its addressable right operand */
short addkflag; /* -@addk: an add of a constant is emitted as written */
short rightcrflag; /* -@rightcr: -@right leaves the reordered operand in CR */
short eqopcrflag; /* -@eqopcr: a char op= with a hard right operand stays in place */
short relzbopflag; /* -@relzbop: a computed expression compared with zero reloads and tests */
short relzcallflag; /* -@relzcall: -M reloads and tests a call result for equality too */
short prevhflag; /* -@prevh: the value of a pre-++/-- is pushed from a register */
short bopnrvflag; /* -@bopnrv: -@bopnr's addressable-left half alone */
short adrnrflag; /* -@adrnr: ct_bopaddr with a hard right operand */
short asgaddflag; /* -@asgadd: an indexed store with a hard subscript adds the address up */
short memnegflag; /* -@memneg: -@memarra takes neither a negative subscript nor a frame address */
short subautoflag; /* -@subauto: -@subsym for a frame object's address */
short asgltoiflag; /* -@asgltoi: an assignment keeps a word cast of a long, then widens it */
short bopidxlflag; /* -@bopidxl: a long indexed element folds into a binop */
short memvaddflag; /* -@memvadd: p->m[i] read for its value is added up in a data register */
short memvidxflag; /* -@memvidx: -@memvadd for a plain word subscript */
short keepltoiflag; /* -@keepltoi: a long->int stays on a relational's left and a subtract's right */
short rightsaflag; /* -@rightsa: -@rightsu for a static array's element under a word-computed left */
short rightsuflag; /* -@rightsu: -@rightvh only for a hard right operand that is an indirect load */
short relltoiflag; /* -@relltoi: a relational keeps a long->int on its right */
short adrmemflag; /* -@adrmem: ct_bopaddr declines a pointer's member array as a base */
short idxfreeflag; /* -@idxfree: an address sub-tree indexes from the caller's free data register */
short memvalflag; /* -@memval: p->member as a value is a lea off an address register */
short bopindlflag; /* -@bopindl: ct_bopindr's long twin */
short idxl3flag; /* -@idxl3: c + (r * k + hard) keeps the inner sum in NR, no spill */
short pstextflag; /* -@pstext: a char x++ used as a word is widened after the increment */
short vextopflag; /* -@vextop: a dropped char widening is the sub-tree's last, not its first */
short scrbidxflag; /* -@scrbidx: a promoted indexed byte goes to the scratch */
short cvtcharflag; /* -@cvtchar: a char right operand widens after the left operand, not at its load */
short idx2dmrflag; /* -@idx2dmr: t[i].m[j] with an element-read column: the column first */
short vzcharflag; /* -@vzchar: a computed char == 0 inside && or || widens and compares */
short addzvhflag; /* -@addzvh: k + (k + hard) keeps the inner sum in NR, no spill */
short relklflag; /* -@relkl: a relational's constant left operand is moved right at code time */
short bopvhkflag; /* -@bopvhk: k - f() * n finishes the right operand in NR */
short cvtbopflag; /* -@cvtbop: -@cvtchar for an arithmetic binop only, not a relational */
short cvtccflag; /* -@cvtcc: -@cvtchar also where the left operand is a char */
short addcharflag; /* -@addchar: a char added to an address is widened after the address is loaded */
short scrwordflag; /* -@scrword: -P's word-to-long row not for a[i][j]'s outer add */
short relmaskflag; /* -@relmask: a -Y byte mask as a relational's left operand compares with cmp */
short idxthruflag; /* -@idxthru: the memory-to-memory assign declines an indexed destination */
short idxtstflag; /* -@idxtst: a zero test of an indexed element folds the subscript */
short shfcharflag; /* -@shfchar: a char shift count is not widened */
short idxaddbflag; /* -@idxaddb: a byte array's computed unscaled subscript is added up */
short idxnestflag; /* -@idxnest: an array subscripted by another array element is added up */
short idxsimpflag; /* -@idxsimp: -@idxstore and -@idxtst fold only a plain subscript */
short eqbyteflag; /* -@eqbyte: a char op= loads an addressable char right operand at byte width */
short suhardflag; /* -@suhard: a binop whose two operands each need a register is hard */
short asgvindflag; /* -@asgvind: a valued load through a pointer into a data register stays whole */
short leaaregflag; /* -@leaareg: a static's address stored into an address register goes through a0 */
short leaofsflag; /* -@leaofs: a static's address plus a constant, stored whole, is one lea */
short argofsflag; /* -@argofs: and passed as an argument, it is one pea */
short memofsflag; /* -@memofs: -p still folds a static struct's member offset into its address */
short memchrflag; /* -@memchr: -@memofs for a char array member only */
short leaindflag; /* -@leaind: a static's address stored through a pointer is built in d0 first */
short asgxadrflag; /* -@asgxadr: -@asgext builds a computed address before the byte load */
short asgbyteflag; /* -@asgbyte: a char stored into a char element is not widened at its load */
short idxcallflag; /* -@idxcall: an indexed source whose subscript makes a call is added up, not folded */
short globptrflag; /* -@globptr: a global pointer variable stands where a frame one does */
short globidxflag; /* -@globidx: a constant element of an array member through one */
short mulglobflag; /* -@mulglob: a word multiply added to a global pointer's array element */
short ptrbaseflag; /* -@ptrbase: a pointer variable is as good an indexed base as an array's address */
short bopautoflag; /* -@bopauto: ct_bopsym for a frame object's address too */
short bopaddcflag; /* -@bopaddc: ctbop06w's body for a left operand that is addressable plus a constant */
short adrleftflag; /* -@adrleft: a static array's base as the left operand of an address add takes the accumulator */
short scrcnstflag; /* -@scrcnst: the word-to-long scratch row declines a constant right operand */
short andnegflag; /* -@andneg: &= on a char keeps a constant below -128 unmasked (andi.b #-129 is ff7f) */
short submemflag; /* -@submem: ct_bopsub for a pointer's member-array address */
short reldeferflag; /* -@reldefer: a char left operand of a relational widens after the right */
short reldefhflag; /* -@reldefh: -@reldefer against a call assigned to a word */
short mulhardflag; /* -@mulhard: hard left times x / f(), left first, spilled over the call */
short relzaextflag; /* -@relzaext: ct_relzasg widens from the char destination */
short idxownflag; /* -@idxown: -@idxfree indexes a load into CR from CR */
short muldivrflag; /* -@muldivr: k * (x / f()) keeps the call in CR and divides in NR */
short vextccflag; /* -@vextcc: -@vextop inside a -v char condition only */
short lmulidxflag; /* -@lmulidx: p[(LONG) i * k + d] clears d(An,Dn.l) */
short relzasgflag; /* -@relzasg: a char assignment against zero is widened and compared */
short subsymflag; /* -@subsym: ct_bopsym for a long subtract too */
short globsclflag; /* -@globscl: -@globadd for a pointer-arithmetic scaled subscript, with or without a member offset */
short mdefbflag; /* -@mdefb: -@mdefer's store row for a byte destination too */
short mdeferflag; /* -@mdefer: -@ymdefer's deferred mask in an in-place compare and a store through a pointer */
short globzflag; /* -@globz: -@globadd with no constant -- *(p + i), p a char pointer in memory of its own */
short asgindflag; /* -@asgind: a value read through a computed address is loaded before it is stored */
short globaddflag; /* -@globadd: a pointer variable that lives in memory of its own is not an indexed base */
short leftshflag; /* -@leftsh: -@leftmd for a call-free shift or and */
short leftmdflag; /* -@leftmd: -q leaves a constant left operand first against a call-free multiply or divide */
short divexlflag; /* -@divexl: a word divide by a computed operand widens the left operand after the right */
short eqopadrflag; /* -@eqopadr: an op= through a pointer keeps an addressable right operand in place */
/* The five below are Starflight's AUTO/LOADAGO.PRG, built with the same compiler (../AtariST-Starflight/recon/loader) */
short itlextflag; /* -@itlext: a pushed word widened to long is loaded into a data register and ext.l'd, not movea.w */
short longsubflag; /* -@longsub: a subscript that is itself a long indexes with Dn.l */
short eqopadlflag; /* -@eqopadl: -@eqopadr's long twin, *p += x loads, operates and stores back through the same a0 */
short extlastflag; /* -@extlast: a word stored through a pointer into a long is widened after the pointer is loaded */
short leapincflag; /* -@leapinc: -@leaind for a *p++ destination too */
short idxfreereg = -1; /* that register, while -B redirects the base to a0 */

/*
 * Named flags.  The single-letter space is full: every one of the 62
 * alphanumerics is a flag already, and the reconstruction still turns up
 * behaviours that need one.  Rather than overload a letter -- which would
 * make the flag strings in omega/*.c unreadable and easy to get wrong --
 * anything new is spelled out, as -@name.  Letters keep their meanings, so
 * no module that already builds changes.
 */
static struct namedflag {
	const char *nf_name;
	short *nf_flag;
} const namedflags[] = {
	{ "pea", &eflag },
	{ "cmpidx", &cmpidxflag },
	{ "right", &rightflag },
	{ "rightma", &rightmaflag },
	{ "rightvh", &rightvhflag },
	{ "rightsc", &rightscflag },
	{ "bopnr", &bopnrflag },
	{ "callcr", &callcrflag },
	{ "bopidx", &bopidxflag },
	{ "scridx", &scridxflag },
	{ "scrind", &scrindflag },
	{ "bfzero", &bfzeroflag },
	{ "scrmask", &scrmaskflag },
	{ "eqopidx", &eqopidxflag },
	{ "bopvhl", &bopvhlflag },
	{ "rightnr", &rightnrflag },
	{ "eqopnr", &eqopnrflag },
	{ "peaptr", &peaptrflag },
	{ "leaidx", &leaidxflag },
	{ "leaadd", &leaaddflag },
	{ "bopvh", &bopvhflag },
	{ "shfvh", &shfvhflag },
	{ "mulvh", &mulvhflag },
	{ "relvh", &relvhflag },
	{ "relregm", &relregmflag },
	{ "helpvh", &helpvhflag },
	{ "divadr", &divadrflag },
	{ "idxlong", &idxlongflag },
	{ "idxchar", &idxcharflag },
	{ "asgvidx", &asgvidxflag },
	{ "relpchr", &relpchrflag },
	{ "relcasg", &relcasgflag },
	{ "retcast", &retcastflag },
	{ "asguext", &asguextflag },
	{ "adoptld", &adoptldflag },
	{ "ldzmov", &ldzmovflag },
	{ "asgcc", &asgccflag },
	{ "xorop", &xoropflag },
	{ "asgnar", &asgnarflag },
	{ "callspl", &callsplflag },
	{ "idxreg", &idxregflag },
	{ "idx2dld", &idx2dldflag },
	{ "relcidx", &relcidxflag },
	{ "usizeof", &usizeofflag },
	{ "relext", &relextflag },
	{ "relzext", &relzextflag },
	{ "idx2dm", &idx2dmflag },
	{ "idx2dr", &idx2drflag },
	{ "idx2dld", &idx2dldflag },
	{ "idxstore", &idxstoreflag },
	{ "eqscrl", &eqscrlflag },
	{ "memarr", &memarrflag },
	{ "memarra", &memarraflag },
	{ "asgext", &asgextflag },
	{ "fold1", &fold1flag },
	{ "ymdefer", &ymdeferflag },
	{ "bconst", &bconstflag },
	{ "ptridx", &ptridxflag },
	{ "ccbconst", &ccbconstflag },
	{ "notcc", &notccflag },
	{ "asgpnr", &asgpnrflag },
	{ "ptrscale", &ptrscaleflag },
	{ "idxadd", &idxaddflag },
	{ "idx2d", &idx2dflag },
	{ "relnr", &relnrflag },
	{ "relld", &relldflag },
	{ "addk", &addkflag },
	{ "rightcr", &rightcrflag },
	{ "eqopcr", &eqopcrflag },
	{ "relzbop", &relzbopflag },
	{ "relzcall", &relzcallflag },
	{ "prevh", &prevhflag },
	{ "bopnrv", &bopnrvflag },
	{ "adrnr", &adrnrflag },
	{ "adrmem", &adrmemflag },
	{ "andneg", &andnegflag },
	{ "asgadd", &asgaddflag },
	{ "relltoi", &relltoiflag },
	{ "memneg", &memnegflag },
	{ "subauto", &subautoflag },
	{ "keepltoi", &keepltoiflag },
	{ "asgltoi", &asgltoiflag },
	{ "memvadd", &memvaddflag },
	{ "memvidx", &memvidxflag },
	{ "bopidxl", &bopidxlflag },
	{ "rightsu", &rightsuflag },
	{ "rightsa", &rightsaflag },
	{ "idxfree", &idxfreeflag },
	{ "memval", &memvalflag },
	{ "bopindl", &bopindlflag },
	{ "relmask", &relmaskflag },
	{ "ptrbase", &ptrbaseflag },
	{ "vextop", &vextopflag },
	{ "pstext", &pstextflag },
	{ "idxl3", &idxl3flag },
	{ "cvtchar", &cvtcharflag },
	{ "cvtbop", &cvtbopflag },
	{ "idx2dmr", &idx2dmrflag },
	{ "vzchar", &vzcharflag },
	{ "relkl", &relklflag },
	{ "addzvh", &addzvhflag },
	{ "bopvhk", &bopvhkflag },
	{ "cvtcc", &cvtccflag },
	{ "addchar", &addcharflag },
	{ "scrword", &scrwordflag },
	{ "scrbidx", &scrbidxflag },
	{ "idxthru", &idxthruflag },
	{ "idxtst", &idxtstflag },
	{ "idxsimp", &idxsimpflag },
	{ "idxaddb", &idxaddbflag },
	{ "idxnest", &idxnestflag },
	{ "shfchar", &shfcharflag },
	{ "asgbyte", &asgbyteflag },
	{ "eqbyte", &eqbyteflag },
	{ "asgxadr", &asgxadrflag },
	{ "suhard", &suhardflag },
	{ "asgvind", &asgvindflag },
	{ "leaareg", &leaaregflag },
	{ "leaofs", &leaofsflag },
	{ "argofs", &argofsflag },
	{ "memofs", &memofsflag },
	{ "memchr", &memchrflag },
	{ "leaind", &leaindflag },
	{ "idxcall", &idxcallflag },
	{ "globptr", &globptrflag },
	{ "globidx", &globidxflag },
	{ "mulglob", &mulglobflag },
	{ "bopauto", &bopautoflag },
	{ "bopaddc", &bopaddcflag },
	{ "leftmd", &leftmdflag },
	{ "leftsh", &leftshflag },
	{ "scrcnst", &scrcnstflag },
	{ "globadd", &globaddflag },
	{ "globz", &globzflag },
	{ "mdefer", &mdeferflag },
	{ "mdefb", &mdefbflag },
	{ "asgind", &asgindflag },
	{ "globscl", &globsclflag },
	{ "subsym", &subsymflag },
	{ "adrleft", &adrleftflag },
	{ "eqopadr", &eqopadrflag },
	{ "divexl", &divexlflag },
	{ "submem", &submemflag },
	{ "vextcc", &vextccflag },
	{ "reldefer", &reldeferflag },
	{ "reldefh", &reldefhflag },
	{ "muldivr", &muldivrflag },
	{ "mulhard", &mulhardflag },
	{ "relzaext", &relzaextflag },
	{ "idxown", &idxownflag },
	{ "relzasg", &relzasgflag },
	{ "lmulidx", &lmulidxflag },
	{ "itlext", &itlextflag },
	{ "longsub", &longsubflag },
	{ "eqopadl", &eqopadlflag },
	{ "extlast", &extlastflag },
	{ "leapinc", &leapincflag },
	{ NULL, NULL }
};
short relswap; /* bool: the last compare put the right operand in CR */
short m68010; /* bool: generate code for m68010 */
short lflag = 1; /* bool: assume long address variables */
short aesflag; /* bool: hack for TOS 1.x AES */


short nextlabel = 10000;

struct tnode null;


char source[PATHSIZE] = "";

/* io buffer declaration */
static FILE *ifil, *lfil, *ofil;

static char const program_name[] = "c168";





/* readshort - reads an integer value from intermediate code */
static short readshort(NOTHING)
{
	register short c;
	register short i;

	i = 0;
	for (;;)
	{
		switch (c = getc(ifil))
		{
		case '\r':
			break;
		case '.':
		case '\n':
			return i;

		case '0':
		case '1':
		case '2':
		case '3':
		case '4':
		case '5':
		case '6':
		case '7':
		case '8':
		case '9':
			i <<= 4;
			i += (c - '0');
			break;

		case 'a':
		case 'b':
		case 'c':
		case 'd':
		case 'e':
		case 'f':
			i <<= 4;
			i += (c - ('a' - 10));
			break;

		case 'A':
		case 'B':
		case 'C':
		case 'D':
		case 'E':
		case 'F':
			i <<= 4;
			i += (c - ('A' - 10));
			break;

		default:
			error(_("intermediate code error reading short - %d ($%x)"), c, c);
			break;
		}
	}
}


/* readlong - reads a long value from intermediate code */
static int32_t readlong(NOTHING)
{
	union {
		struct words w;
		int32_t l;
	} l;
	register unsigned short w1, w2;
	register short c, onedot;

	w1 = 0;
	w2 = 0;
	onedot = 0;
	for (;;)
	{
		switch (c = getc(ifil))
		{
		case '0':
		case '1':
		case '2':
		case '3':
		case '4':
		case '5':
		case '6':
		case '7':
		case '8':
		case '9':
			w2 <<= 4;
			w2 += (c - '0');
			break;

		case 'a':
		case 'b':
		case 'c':
		case 'd':
		case 'e':
		case 'f':
			w2 <<= 4;
			w2 += (c - ('a' - 10));
			break;

		case 'A':						/* sw Hex in upper case as well... */
		case 'B':
		case 'C':
		case 'D':
		case 'E':
		case 'F':
			w2 <<= 4;
			w2 += (c - ('A' - 10));
			break;

		case '\r':
			break;

		case '.':
			if (!onedot++)
			{
				w1 = w2;
				w2 = 0;
				continue;
			}
			/* fall through */
		case '\n':
			if (onedot)
			{
				l.w.hiword = w1;
				l.w.loword = w2;
				return l.l;
			}
			/* fall through */
		default:
			error(_("intermediate code error reading long - %d ($%x)"), c, c);
			break;
		}
	}
}


/* readsym - read a symbol from intermediate code */
static char *readsym(P(char *) sym)
PP(char *sym;)
{
	register short i, c;
	register char *s;

	for (i = SSIZE, s = sym; (c = getc(ifil)) != '\n';)
	{
		if (c < 0)
			break;
		if (c != '\r' && --i >= 0)
			*s++ = c;
	}
	if (i > 0)
		*s = '\0';
	return sym;
}


/* readtree - recursive intermediate code tree read */
static struct tnode *readtree(NOTHING)						/* returns ptr to expression tree */
{
	register short op, type, sc;
	register struct tnode *tp, *rtp;
	char sym[SSIZE];

	if ((op = readshort()) <= 0)
		return NULL;
	type = readshort();
	switch (op)
	{
	case SYMBOL:
		if ((sc = readshort()) == EXTERNAL)
			tp = cenalloc(type, sc, readsym(sym));
		else
			tp = snalloc(type, sc, (int32_t) readshort(), 0, 0);
		break;

	case CINT:
		/*
		 * c068 writes a struct member's offset with the type TYPELESS
		 * (parser.h, MEMOFS).  It is an INT like any other; the mark is
		 * kept for -@memofs.
		 */
		if (type == TYPELESS)
		{
			tp = cnalloc(INT, readshort());
			tp->t_ssp = MEMOFS;
		} else if (type == (ARRAY | TYPELESS))
		{								/* a char array member's offset */
			tp = cnalloc(INT, readshort());
			tp->t_ssp = MEMCHR;
		} else
			tp = cnalloc(type, readshort());
		break;

	case CLONG:
		tp = lcnalloc(type, readlong());
		break;

	case CFLOAT:
		tp = fpcnalloc(type, readlong());
		break;

	case IFGOTO:
	case BFIELD:
		sc = readshort();
		if ((tp = readtree()) != NULL)
			tp = tnalloc(op, type, sc, 0, tp, &null);
		break;

	default:
		if (BINOP(op))
		{
			if (!(tp = readtree()))
				return 0;
			if (!(rtp = readtree()))
				return 0;
			tp = tnalloc(op, type, 0, 0, tp, rtp);
		} else if ((tp = readtree()) != NULL)
		{
			tp = tnalloc(op, type, 0, 0, tp, &null);
		}
		break;
	}
	return tp;
}


/* readfid - read source filename out of intermediate file */
static VOID readfid(NOTHING)
{
	register char *p;
	register int c;
	
	p = &source[0];
	while ((c = getc(ifil)) > 0 && c != '\n')
		if (c != '\r')
			*p++ = c;
	*p = 0;
}


/*
 * readicode - read intermediate code and dispatch output
 * This copies assembler lines beginning with '(' to assembler
 * output and builds trees starting with '.' line.
 */
static VOID readicode(NOTHING)
{
	register short c;
	register struct tnode *tp;

	while ((c = getc(ifil)) > 0)
	{
		switch (c)
		{
		case '.':
			lineno = readshort();
			readfid();
			opap = exprarea;
			if ((tp = readtree()) != NULL)
			{
				PUTEXPR(cflag, "readicode", tp);
				switch (tp->t_op)
				{
				case INIT:
					outinit(tp->t_left);
					break;

				case CFORREG:
					cfortype = tp->t_type;	/* a switch's is int: see -1 */
					outcforreg(tp->t_left);
					break;

				case IFGOTO:
					outifgoto(tp->t_left, tp->t_type, tp->t_su);
					break;

				default:
					outexpr(tp);
					break;
				}
			} else
			{
				outline();
			}
			break;

		case '(':
			while ((c = getc(ifil)) > 0 && c != '\n')
				oputchar(c);
			if (c > 0)
				oputchar(c);
			break;

		case '%':
			while ((c = getc(ifil)) > 0 && c != '\n')
				;						/* skip over carriage return */
			{
				/* The prologue comes from the link file.  c068 marks a frame
				   that reserves the (sp) argument slot with a "*slot" line;
				   note it and drop it, so dofarg() knows whether (sp) is ours
				   to write to.  Anything else is copied through. */
				char lbuf[8];
				int n = 0;

				hasslot = 0;
				while ((c = getc(lfil)) > 0 && c != '%')
				{
					if (n >= 0 && n < (int)sizeof(lbuf) - 1 && c != '\n')
					{
						lbuf[n++] = c;
						continue;
					}
					if (c == '\n' && n >= 0)
					{
						lbuf[n] = '\0';
						if (strcmp(lbuf, "*slot") == 0)
						{
							hasslot = 1;
						} else
						{
							int k;

							for (k = 0; k < n; k++)
								oputchar(lbuf[k]);
							oputchar('\n');
						}
						n = 0;
						continue;
					}
					/* a line longer than the marker: flush and stream it */
					if (n > 0)
					{
						int k;

						for (k = 0; k < n; k++)
							oputchar(lbuf[k]);
					}
					n = -1;
					oputchar(c);
				}
				if (n > 0)
				{
					int k;

					for (k = 0; k < n; k++)
						oputchar(lbuf[k]);
				}
			}
			if (c < 0)
				fatal(_("early termination of link file"));
			break;

		default:
			error(_("intermediate code error reading tree %d ($%x)"), c, c);
			break;
		}
	}
}


static VOID endit(P(int) stat)
PP(int stat;)
{
	if (ifil)
		fclose(ifil);
	if (ofil)
		fclose(ofil);
	if (lfil)
		fclose(lfil);
	exit(stat);
}


/* error - output an error message */
VOID error(P(const char *) s _va_alist)
PP(const char *s;)
_va_dcl
{
	va_list args;
	
	errcnt++;
	if (lineno != 0)
		fprintf(stderr, "\"%s\", ** %d: ", source, lineno);
	va_start(args, s);
	vfprintf(stderr, s, args);
	fprintf(stderr, "\n");
	va_end(args);
}


/* warning - output a warning message */
VOID warning(P(const char *) s _va_alist)
PP(const char *s;)
_va_dcl
{
	va_list args;
	
	if (lineno != 0)
		fprintf(stderr, "\"%s\", ** %d: (warning) ", source, lineno);
	else
		fprintf(stderr, "(warning) ");
	va_start(args, s);
	vfprintf(stderr, s, args);
	fprintf(stderr, "\n");
	va_end(args);
}


/* fatal - output error message and die */
VOID fatal(P(const char *) s _va_alist)
PP(const char *s;)
_va_dcl
{
	va_list args;
	
	errcnt++;
	if (lineno != 0)
		fprintf(stderr, "\"%s\", ** %d: ", source, lineno);
	va_start(args, s);
	vfprintf(stderr, s, args);
	fprintf(stderr, "\n");
	endit(EXIT_FAILURE);
}


/*
 * -@vextop: vnoextw says "the promotion to int of this value is not
 * wanted", and the skeleton reader consumes it at the FIRST ext.w it
 * meets.  In a nested expression that is the wrong one: an indexed char
 * load widens its subscript before it widens the byte it fetches, and the
 * index needs its ext.w -- `if (!tab[p->part[0]])' is move.b / ext.w /
 * lea / move.b / branch, one ext.w short of what the flag removes today.
 * The one to drop is the sub-tree's LAST, which is not known until the
 * sub-tree is finished, so it is held back instead: the ext.w goes into
 * this buffer, anything else printed lets it out, and the end of the
 * window -- where vnoextw goes back to zero -- throws it away.
 */
static char vexthold[64];
static short vextlen;
short vextcap;						/* the ext.w line is being held */
short vextdefer;					/* -@cvtchar: hold it over the other operand */

VOID vextflush(NOTHING)
{
	register short i;

	for (i = 0; i < vextlen; i++)
	{
		if (dflag > 1)
			fputc(vexthold[i], stdout);
		fputc(vexthold[i], ofil);
	}
	vextlen = 0;
}


VOID vextdrop(NOTHING)
{
	vextlen = 0;
	vextcap = 0;
	vextdefer = 0;
}


static VOID vextadd(P(const char *) t)
PP(const char *t;)
{
	while (*t)
	{
		if (vextlen < (short) sizeof(vexthold))
			vexthold[vextlen++] = *t;
		if (*t == '\n')
			vextcap = 0;
		t++;
	}
}


/*
 * oputchar - special version
 *		This allows the use of printf for error messages, debugging
 *		output and normal output.
 */
VOID oputchar(P(char) c)
PP(char c;)
{
	char b[2];

	if (vextcap)
	{
		b[0] = c;
		b[1] = 0;
		vextadd(b);
		return;
	}
	if (vextlen && !vextdefer)
		vextflush();
	if (dflag > 1)
		fputc(c, stdout);
	if (c != '\r')
		fputc(c, ofil);						/* put to assembler file */
}


VOID oprintf(P(const char *) string _va_alist)
PP(const char *string;)
_va_dcl
{
	va_list args;
	char b[256];

	if (vextcap)
	{
		va_start(args, string);
		vsprintf(b, string, args);
		va_end(args);
		vextadd(b);
		return;
	}
	if (vextlen && !vextdefer)
		vextflush();
	va_start(args, string);
	if (dflag > 1)
		vfprintf(stdout, string, args);
	vfprintf(ofil, string, args);
	va_end(args);
}



/* usage - output usage message */
static VOID usage(NOTHING)
{
	error(_("usage: %s icode link asm [-DTacemov]"), program_name);
	error(_("options:"));
	error(_("    -L    assume long (32bit) address variables (default)"));
	error(_("    -a    assume short (16bit) address variables"));
	error(_("    -g    generate line labels for cdb"));
	error(_("    -d    include line numbers in assembly output"));
	error(_("    -t    generate code for 68010"));
#ifdef DEBUG
	error(_("    -c    debug code generator"));
	error(_("    -e    debug skeleton expansion"));
	error(_("    -m    debug skeleton match"));
	error(_("    -o    debug operators"));
#endif
	endit(EXIT_FAILURE);
}


/* main - main routine, handles arguments and files */
int main(P(int) argc, P(char **) argv)
PP(int argc;)
PP(char **argv;)
{
	register char *q;

#ifdef __ALCYON__
	/* symbols etoa and ftoa are unresolved */
	asm("xdef _etoa");
	asm("_etoa equ 0");
	asm("xdef _ftoa");
	asm("_ftoa equ 0");
#endif

	if (argc < 4)
		usage();
	if ((ifil = fopen(argv[1], "r")) == NULL)
		fatal(_("can't open %s"), argv[1]);
	if ((lfil = fopen(argv[2], "r")) == NULL)
		fatal(_("can't open %s"), argv[2]);
	if ((ofil = fopen(argv[3], "w")) == NULL)
		fatal(_("can't create %s"), argv[3]);

	for (argc -= 4, argv += 4; argc--;)
	{
		q = *argv++;
		if (*q++ != '-')
			usage();
		for (;;)
		{
			switch (*q++)
			{
			case '@':					/* -@name: a spelled-out flag */
				{
					register const struct namedflag *nf;

					for (nf = namedflags; nf->nf_name; nf++)
						if (strcmp(q, nf->nf_name) == 0)
							break;
					if (nf->nf_name == NULL)
						usage();
					(*nf->nf_flag)++;
					while (*q)
						q++;			/* the name is the whole argument */
				}
				continue;

			case '0':					/* the long helper takes a word */
				zeroflag++;				/* right operand: left pushed */
				continue;				/* first, and the slot return */

			case '5':					/* a long compare whose right */
				fiveflag++;				/* operand is a call keeps the */
				continue;				/* call's result in a register */

			case '9':					/* a static's address folds with */
				nineflag++;				/* a constant when the result is */
				continue;				/* an index base, not a value */

			case 'a':					/* alter ego of the '-L' flag */
				lflag = 0;
				continue;

			case 'f':
				/* fflag++; */
				continue;

			case 'g':					/* generate line labels for cdb */
				gflag++;
				continue;

			case 's':					/* only a word fits the (sp) arg slot */
				sflag++;
				continue;

			case 'p':					/* &frameobj via a scratch address reg */
				pflag++;
				continue;

			case 'b':					/* (char)const as a byte immediate */
				bflag++;
				continue;

			case 'r':					/* evaluate into a register, then push, */
				rflag++;				/* rather than operating on (sp) */
				continue;

			case 'k':					/* lea for stack cleanup past 8 bytes */
				kflag++;
				continue;

			case 'w':					/* narrow a long divide assigned to an */
				wflag++;				/* int into a word divs */
				continue;

			case 'v':					/* a relational used as a value goes */
				vflag++;				/* through Scc, not a branch and a load */
				continue;

			case 'i':					/* a subtraction by a constant stays a */
				iflag++;				/* sub, not an add of the negation */
				continue;

			case 'y':					/* widen a UWORD to a ULONG by masking */
				yflag++;				/* the high half off, not by clearing */
				continue;

			case 'z':					/* the long helpers return through the */
				zflag++;				/* caller's argument slot, not in d0 */
				continue;

			case 'h':					/* apply a postfix ++ where the operand */
				hflag++;				/* is used, not at the end of the tree */
				continue;

			case 'C':					/* do not commute a commutable tree */
				Cflag++;
				continue;

			case 'q':					/* evaluate a register binop's right */
				qflag++;				/* operand before its left */
				continue;

			case 'u':					/* a compound assignment loads, */
				uflag++;				/* operates and stores back */
				continue;

			case 'B':					/* the scratch address register is */
				Bflag++;				/* a0, not the data register's twin */
				continue;

			case 'E':					/* promote a char to an int before */
				Eflag++;				/* comparing it with a constant */
				continue;

			case 'F':					/* compare a pointer as a signed */
				Fflag++;				/* long, not an unsigned one */
				continue;

			case 'G':					/* do not fold a negative constant */
				Gflag++;				/* into a d(An) displacement */
				continue;

			case 'H':					/* re-establish the flags where the */
				Hflag++;				/* arms of a && or || join */
				continue;

			case 'M':					/* bring a memory operand into CR */
				Mflag++;				/* before comparing it */
				continue;

			case 'N':					/* widen a char arm of ?: so it agrees */
				Nflag++;				/* with a wider sibling arm */
				continue;

			case 'S':					/* a shift count loaded from memory */
				Sflag++;				/* goes in d3, not the next register */
				continue;

			case 'O':					/* load a constant condition and */
				Oflag++;				/* branch on it, do not fold it */
				continue;

			case 'R':					/* an assignment's source goes through */
				Rflag++;				/* a data register, never memory to memory */
				continue;

			case 'W':					/* a (BYTE) constant is promoted once */
				Wflag++;				/* it is in a data register */
				continue;

			case 'I':					/* compare a long immediate against */
				Iflag++;				/* memory rather than loading it first */
				continue;

			case 'Y':					/* a char load feeding & 0xFF keeps */
				Yflag++;				/* no ext.w: the mask discards it */
				continue;

			case 'K':					/* an immediate against a value in a */
				Kflag++;				/* register is cmpi, not cmp */
				continue;

			case 'U':					/* an indexed op= keeps its right */
				Uflag++;				/* operand in a register, not on */
				continue;				/* the stack */

			case 'P':					/* a memory operand promoted for an */
				Pflag++;				/* arithmetic op is loaded into the */
				continue;				/* scratch register, not a temporary */

			case 'Q':					/* a ?: used as an argument goes to a */
				Qflag++;				/* register and is pushed once, not */
				continue;				/* pushed from inside each arm */

			case 'V':					/* a frame address plus a constant is */
				Vflag++;				/* worked out, not folded into the */
				continue;				/* d(a6) displacement */

			case 'X':					/* a word compare whose right operand */
				Xflag++;				/* is a call keeps the result in a */
				continue;				/* register, not on the stack */

			case 'J':					/* an indirect left operand compares */
				Jflag++;				/* in place, not through a scratch */
				continue;				/* data register */

			case '8':					/* an assignment to a register */
				eightflag++;			/* variable evaluates its right */
				continue;				/* side in the destination itself */

			case '7':					/* a pointer difference divided */
				sevenflag++;			/* down and taken as a word keeps */
				continue;				/* no ext.l on the quotient */

			case '6':					/* an indirect member as the */
				sixflag++;				/* right operand folds into the */
				continue;				/* instruction, not a temporary */

			case '4':					/* the left operand's promotion */
				fourflag++;				/* waits until the right sub-tree */
				continue;				/* has been computed */

			case '3':					/* the operand under a conversion */
				threeflag++;			/* is offered to the skeleton even */
				continue;				/* when it is unsigned */

			case '2':					/* ~ on a char complements the */
				twoflag++;				/* byte rather than widening it */
				continue;

			case '1':					/* a char return value is not */
				oneflag++;				/* widened: the letters are gone, */
				continue;				/* so this one is a digit */

			case 'x':					/* a compound assignment with a */
				xflag++;				/* register variable on the other */
				continue;				/* side goes through a temporary */

			case 'j':					/* a char register variable is */
				jflag++;				/* promoted where it sits, not */
				continue;				/* copied to a temporary first */

			case 'n':					/* a word product widened to long */
				nflag++;				/* keeps the ext.l: the multiply is */
				continue;				/* still word-wide underneath */

			case 'Z':					/* an assignment to a register */
				Zflag++;				/* variable evaluates its whole */
				continue;				/* right side, then stores once */

			case 'D':
			case 'd':
				dflag++;
				continue;

#ifdef DEBUG
			case 'c':
				cflag++;
				continue;

			case 'e':
				eflag++;
				continue;

			case 'm':
				mflag++;
				continue;

			case 'o':
				oflag++;
				continue;
#endif

			case 'L':					/* OBSOLETE */
			case 'l':
				lflag++;
				continue;

			case 'T':					/* generates code for the 68010 */
			case 't':
				m68010++;
				continue;

			case 'A':
				aesflag++;
				continue;

			case '\0':
				break;

			default:
				usage();
				break;
			}
			break;
		}
	}

	readicode();
	endit(errcnt != 0);
	return EXIT_SUCCESS;
}
