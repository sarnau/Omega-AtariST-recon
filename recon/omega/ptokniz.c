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
#include "btxres.h"
#include "ctype.h"
#include "pascnum.h"
#include "pcmdsrc.h"
#include "pcmdval.h"
#include "pisvlab.h"
#include "plabela.h"
#include "plabelb.h"
#include "prserr.h"
#include "ptokniz.h"
#include "string.h"
#include "tnkrec.h"
#include "tokens.h"
#include "txtres.h"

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
			if (pcmdval(idx, gcmdlst, NCMDWORD) >= 0)
				*tokid = TC_WORD;
			else if (pcmdval(idx, varword, NSYSVAR) >= 0)
				*tokid = TC_SYSVAR;
			else if (plabelb(buf, len, &idx))
				*tokid = TC_VALUE;
			else
				goto dolabel;
		} else {
			if (parsnum(buf, &idx) || plabelb(buf, len, &idx))
				*tokid = TC_VALUE;
			else {
dolabel:
				if ((idx = pisvlab(buf)) < 0)
					idx = plabeladd(buf, len);
				*tokid = TC_NAME;
				if (ovfl)
					preserr(ER_NOCOMPUTE, 0, buf, 0);
			}
		}
	} else {
		if ((idx = pisvlab(buf)) < 0)
			idx = plabeladd(buf, len);
		*tokid = TC_LABDEF;
		if (ovfl)
			preserr(ER_LONGLABEL, 0, buf, 0);
	}
	*tokoff = idx;
}
