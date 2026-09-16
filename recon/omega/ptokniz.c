/*
 * PTOKNIZ.C - classify one token, at 0x2d5ba.
 *
 * Ghidra calls this parser_tokenize.  The token is copied into a local buffer
 * of fourteen, truncated if it is longer and remembered as such, folded to
 * upper case, and then looked up: a command, a system variable, a one
 * character label, a number, or a name.  The id is the top nibble of the
 * token word and the index goes back through the second pointer.
 *
 * The label arm is reached two ways -- a name that is not a command, and a
 * command name used where a label belongs -- so the compiler's own goto into
 * the middle of the else is what the source has, not a rewrite of it.
 *
 * Every parser_* name truncates to the same _parser_, which is all Alcyon
 * keeps, so this and everything it calls are shortened here.
 *
 * Flags: as txtres.c plus -M, and c068 -c for the one-byte overflow flag.
 */
#include "portab.h"

EXTERN VOID memmove_src2dest();			/* 0x30894 */
EXTERN WORD toupper();			/* 0x2f494 */
EXTERN WORD bsrchcm();			/* 0x2d518 */
EXTERN WORD pcmdval();			/* 0x2d27c */
EXTERN WORD plabelb();			/* 0x2d330 */
EXTERN WORD parsnum();			/* 0x2d2b2 */
EXTERN WORD pisvlab();			/* 0x2d21a */
EXTERN WORD plabeladd();			/* 0x2d0b2 */
EXTERN VOID preserr();			/* 0x00722 */

EXTERN BYTE gcmdlst[];			/* 0x35cec */
EXTERN BYTE varword[];			/* 0x35d54 */

VOID ptokniz(str, len, tokid, tokoff, islstrt)
BYTE *str;
WORD len;
WORD *tokid;
WORD *tokoff;
BYTE islstrt;
{
	WORD idx;
	BYTE buf[14];
	BYTE ovfl;
	BYTE *p;

	*tokoff = *tokid = 0;
	ovfl = FALSE;
	if (len > 13) {
		len = 13;
		ovfl = -1;
	}
	memmove_src2dest(str, buf, len);
	buf[len] = '\0';
	for (p = buf; *p; p++)
		*p = toupper(*p);
	if (!islstrt) {
		if ((idx = bsrchcm(buf)) >= 0) {
			if (pcmdval(idx, gcmdlst, 104) >= 0)
				*tokid = 0x0000;
			else if (pcmdval(idx, varword, 59) >= 0)
				*tokid = 0x2000;
			else if (plabelb(buf, len, &idx))
				*tokid = 0xB000;
			else
				goto dolabel;
		} else {
			if (parsnum(buf, &idx) || plabelb(buf, len, &idx))
				*tokid = 0xB000;
			else {
dolabel:
				if ((idx = pisvlab(buf)) < 0)
					idx = plabeladd(buf, len);
				*tokid = 0x8000;
				if (ovfl)
					preserr(4, 0, buf, 0);
			}
		}
	} else {
		if ((idx = pisvlab(buf)) < 0)
			idx = plabeladd(buf, len);
		*tokid = 0x4000;
		if (ovfl)
			preserr(12, 0, buf, 0);
	}
	*tokoff = idx;
}
