/*
 * DOPRINT.C - the printf formatter and its helpers, at 0x3011c.
 *
 * One module: 0x30156 reaches 0x3011c, 0x30676 and 0x30700 with bsr, and calls
 * itself the same way.  It ends at 0x307a2, where cmd2.c begins.
 *
 * Byte-identical: all 1670 bytes.  Two things had to be settled to get here,
 * and both are recorded in OMEGA.md:
 *
 *   1. putlnum's `base = value % (LONG) base` came out as a 32/16 divs.w
 *      where the original calls the long-remainder helper.  The cause is
 *      canon.c's ASSIGN/LONG2I rule, which narrows a long divide assigned to
 *      an int back to a word divide because `divs` does exactly that.  It is
 *      the assignment that triggers it, not the divide: the same expression
 *      returned as a LONG already gives lrem.  It now sits behind c168's -w,
 *      off by default, which is what this module needs.
 *
 *   2. The parsetab escape below jumps to the end of the switch, not out of
 *      the enclosing while (1).  `break` there lands on the loop exit and
 *      `continue` on the loop's continue label -- each two or six bytes wide
 *      of the mark.  Only a goto to a label placed after the switch, which
 *      then falls into the loop's own break, gives the original's target.
 *      The duplicate `bra` that precedes the switch dispatch is kept by
 *      gating optimize's samebra pass on -x.
 */
#include "portab.h"

EXTERN WORD isdigit();			/* 0x2f408 */
EXTERN WORD tolower();			/* 0x2f46e */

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
					goto done;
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
			done:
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
