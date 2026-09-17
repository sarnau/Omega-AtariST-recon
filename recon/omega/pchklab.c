/*
 * PCHKLAB.C - find a label or make one, at 0x2d14c.
 *
 * Ghidra calls this parser_check_create_label, and the two it calls
 * parser_is_valid_label and parser_create_label.  All three truncate to the
 * same _parser_, which is all Alcyon keeps, so the identifiers here are
 * shorter.
 *
 * Flags: as txtres.c plus -M, which is what makes the assignment used as a
 * test store and then tst.w rather than branch on the store's own flags.
 */
#include "portab.h"
#include "pchklab.h"
#include "pisvlab.h"
#include "plabela.h"
#include "string.h"
#include "txtres.h"

WORD pchklab(index)
WORD index;
{
	WORD rc;
	BYTE *p;

	p = cmdtab[index];
	if ((rc = pisvlab(p)) < 0)
		return (plabeladd(p, strlen(p)));
	return (rc);
}
