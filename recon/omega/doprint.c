/*
 * DOPRINT.C - the printf formatter and its helpers, at 0x3011c.
 *
 * One module: 0x30156 reaches 0x3011c, 0x30676 and 0x30700 with bsr, and calls
 * itself the same way.  It ends at 0x307a2, where cmd2.c begins.
 *
 * NOT YET EXACT, and so not in OMEGA_OBJS.  All four functions are here and
 * 1664 of the module's 1668 bytes come out right; two things remain, both of
 * them compiler behaviour rather than missing source:
 *
 *   1. putlnum's `base = value % (LONG) base` compiles to a 32/16 divs.w where
 *      the original calls the long-remainder helper.  Four explanations were
 *      tried and each disproved by direct test: it is not `unsigned` handling
 *      (that is correct, and the corpus confirms it), not smatch.c's
 *      `op == ASSIGN` conversion strip (disabling it entirely changes nothing),
 *      not canon.c's LONG2I narrowing of a long divide assigned to an int
 *      (that guard needs LDIV/LMOD and never fires here), and no source
 *      formulation avoids it -- explicit (WORD), (UWORD) and (ULONG) casts,
 *      `v - v / b * b`, `(0L + b)` and `(b * 1L)` all fold the same.
 *
 *      What it comes down to is the skeleton table.  canon turns the MOD into
 *      LMOD, and skelmatch maps an unsigned type to its base type before
 *      comparing, so a UWORD divisor satisfies T_ANY and the row
 *      `{ SU_ANY | T_LONG, SU_EASY | T_ANY, ctdiv07 }` of fr_div matches and
 *      emits the word divide.  Making the original's choice would mean changing
 *      that table, which is a bigger step than a flag and wants the corpus run
 *      either side of it.
 *
 *   2. One `bra` short, somewhere around instruction 390 of 511.
 *
 * Everything else lines up instruction for instruction.
 */
#include "portab.h"

EXTERN WORD isdigit();
EXTERN WORD tolower();

VOID putnum();
VOID putlnum();
VOID doprnt();

/*
 * Returns the 1-based position of ch in s, or 0.  The condition codes are
 * saved across the s++ because the comparison is made before the postfix
 * increment is applied.
 */
WORD fmtchr(s, ch)
BYTE *s;
BYTE ch;
{
	WORD i;

	i = 0;
	while (*s && ++i)
		if (*s++ == ch)
			return (i);
	return (0);
}

/*
 * The formatter.  Not the standard printf: alongside %c %d %u %x %o %s %l it
 * carries an arithmetic set that rewrites the current argument in place and
 * re-parses (%+ %- %* %/ %# %& %| %^ %~ %< %> %\ %b), a repeat block %N(...%),
 * a select %[...%;...%], argument positioning %g, recursion %r, and %z which
 * emits N nuls.  A caller may also pass a parse table: fmtchr finds the format
 * letter in it and the matching entry of the pointer list that follows it is
 * called instead.
 */
VOID doprnt(fmt, argp, addchar, parsetab)
BYTE *fmt;
WORD *argp;
WORD (*addchar)();		/* VOID (*)() is not accepted here */
BYTE *parsetab;
{
	BYTE *s;
	BYTE **sp;
	BYTE *save;
	WORD n;
	WORD *bp;
	WORD width;
	WORD arg;
	WORD rep;
	WORD *save2;
	BYTE zeropad;
	LONG *lp;

	bp = argp;
	rep = 0;
	while (*fmt) {
		if (*fmt == '%') {
			arg = *bp;
			fmt++;
			while (1) {
			width = 1;
			zeropad = 0;
			if (*fmt == '*') {
				width = *bp;
				bp++;
				fmt++;
			} else if (isdigit(*fmt)) {
				zeropad = (BYTE) (*fmt == '0');
				width = *fmt - '0';
				fmt++;
				while (isdigit(*fmt)) {
					width = width * 10 + *fmt - '0';
					fmt++;
				}
			}
			if (parsetab) {
				if ((n = fmtchr(parsetab, tolower(*fmt))) != 0) {
					fmt++;
					(*(WORD (*)()) *(&parsetab + n))(arg, width, addchar, &bp, &fmt);
					break;
				}
			}
			switch (tolower(*fmt++)) {
			case 'c':
				(*addchar)(arg);
				bp++;
				break;
			case 'd':
				if (arg < 0) {
					(*addchar)('-');
					width--;
					arg = -arg;
				}
			case 'u':
				putnum(arg, width, zeropad, 10, addchar);
				bp++;
				break;
			case 'x':
				putnum(arg, width, zeropad, 16, addchar);
				bp++;
				break;
			case 'o':
				putnum(arg, width, zeropad, 8, addchar);
				bp++;
				break;
			case '+':
				arg += width;
				continue;
			case '>':
				arg >>= width;
				continue;
			case '<':
				arg <<= width;
				continue;
			case 'z':
				while (width--)
					(*addchar)(0);
				break;
			case '(':
				rep = arg;
				save = fmt;
				bp++;
				if (rep == 0) {
					while (*fmt && (*fmt++ != '%' || *fmt != ')'))
						;
					if (*fmt)
						fmt++;
				}
				break;
			case ')':
				if (--rep > 0)
					fmt = save;
				break;
			case '[':
				save2 = bp + 1;
				while (*fmt && arg) {
					if (*fmt++ == '%')
						switch (*fmt++) {
						case ';':
							arg--;
							break;
						case ':':
							goto sel;
						case ']':
							bp = save2;
							goto sel;
						}
				}
			sel:
				break;
			case ']':
				bp = save2;
				break;
			case ':':
			case ';':
				while (*fmt && (*fmt++ != '%' || *fmt != ']'))
					;
				if (*fmt)
					fmt++;
				bp = save2;
				break;
			case 'g':
				bp = argp + width;
				break;
			case '&':
				arg &= width;
				continue;
			case '*':
				arg *= width;
				continue;
			case '-':
				arg -= width;
				continue;
			case '^':
				arg ^= width;
				continue;
			case '/':
				arg /= width;
				continue;
			case '#':
				arg %= width;
				continue;
			case '|':
				arg |= width;
				continue;
			case '~':
				arg = ~arg;
				continue;
			case '\\':
				arg = (UWORD) arg / (UWORD) width;
				continue;
			case 'b':
				arg = ((arg / 10) << 4) + arg % 10;
				continue;
			case 'l':
				lp = (LONG *) bp;
				putlnum(*lp, width, zeropad, 10, addchar);
				lp++;
				bp = (WORD *) lp;
				break;
			case 's':
				sp = (BYTE **) bp;
				s = *sp;
				sp++;
				bp = (WORD *) sp;
				while (*s) {
					(*addchar)(*s);
					s++;
					width--;
				}
				while (width-- > 0)
					(*addchar)(' ');
				break;
			case 'r':
				sp = (BYTE **) bp;
				s = *sp;
				sp++;
				doprnt(s, *sp, addchar, parsetab, *(&parsetab + 1));
				sp++;
				bp = (WORD *) sp;
				break;
			default:
				while (width--)
					(*addchar)(fmt[-1]);
				break;
			}
			break;
			}
		} else {
			(*addchar)(*fmt);
			fmt++;
		}
	}
}

/*
 * Emits value in the given base, most significant digit first, recursing once
 * per digit and padding at the deepest level.  putlnum is the same for a long,
 * and leans on the compiler's ldiv and lrem helpers.
 */
VOID putnum(value, width, zeropad, base, addchar)
UWORD value;
WORD width;
BYTE zeropad;
UWORD base;
WORD (*addchar)();
{
	if (value >= base)
		putnum(value / base, width - 1, zeropad, base, addchar);
	else
		while (--width > 0)
			(*addchar)(zeropad ? '0' : ' ');
	value %= base;
	(*addchar)((value > 9 ? '7' : '0') + value);
}

VOID putlnum(value, width, zeropad, base, addchar)
LONG value;
WORD width;
BYTE zeropad;
UWORD base;
WORD (*addchar)();
{
	if ((LONG) base <= value)
		putlnum(value / (LONG) base, width - 1, zeropad, base, addchar);
	else
		while (--width > 0)
			(*addchar)(zeropad ? '0' : ' ');
	base = value % (LONG) base;
	(*addchar)((base > 9 ? '7' : '0') + base);
}
