/*
 * SHWCODE.C - the simulator's p-code listing line and the register page's
 * labels, at 0x0af0e..0x0b342 (1076 bytes).
 *
 *   0x0af0e  shwcode  706  print the editor statement at a p-code address
 *   0x0b1d0  varlbls  370  draw the register page's label column
 *
 * SHWCODE (simexec.c's name) clears simrun in single-step mode, and prints
 * nothing on a register page (varpage != 0) or when a tank other than 0 is
 * followed.  Otherwise it walks the statement's token run in NEW_SYN.DAT,
 * syn->txt[syn->ofs[op]] up to syn->ofs[op + 1], one token per word:
 * 171 (?ab) is a noise marker skipped with its argument, 172/173/176-178
 * print the next operand byte through shwvar, 179 a system variable's
 * keyword, 180 a character, 152 "THEN DO"/"THEN BRANCH TO" by bit 7 of the
 * next byte and falls into 175, a 14-bit code offset shown as the name of
 * the variable/label it lies in (symtab entry pcvar(off) + numlbl) or as
 * LABL-%d when another tank is followed; any other token is cmdtab[token].
 * VARLBLS clears the panel, prints lbllist[varpage] (inverted on page 3),
 * adds the label names on pages 6 and 7 (7 skips the first 16), resets
 * lastval[0..5] and [7..17] to 127 so varshow redraws every row, wipes the
 * text pane on page 0 and calls varshow((BYTE) -1).  Callers: 0x4cd4,
 * 0x54e8, 0x56e4.
 *
 * FLAGS: c068 -s -c -j; c168 the base -p -v -i -b -k -y -z -h -C -q -B -E
 * -F -G -H -S -O -R -I plus -Y -@scridx -@ptrbase -W -Q -P
 * -@globptr -@lmulidx -@idxnest; as68 -j -k -q -r -m -g -x; optimize
 * -r -x -a.  -@idxnest is NEW (cmdtab[sysvar[..]] is added up while
 * cmdtab[*p] indexes).  -@lmulidx is varshow.c's (symtab[(LONG) i * 14 +
 * 13] = 0).  -x: the case-175 break is a word bra that spans the default
 * label the c068 -j jmp names.
 * BOUNDARY with varshow.c at 0x0b342: this file takes every one of
 * varshow.c's extra flags except -K, which costs one byte here -- a likely
 * flag conflict, so probably a file boundary.  The reverse test was not run.
 *
 * COINED: varlbls (0xb1d0), shwvar (0xae52), txtwipe (0x38e4), lbllist
 * (0x31a70), sysvar (0x31adc).  pcvar, lastval, varshow are varshow.c's;
 * varpage is varproc.c's; struct syndat is butnext.c's.
 */
#include "portab.h"

EXTERN VOID txtprt();			/* 0x3a9c -- its printf, through "%r" */
EXTERN VOID txtnopg();			/* 0x3c48 -- reset its page-break counter */
EXTERN VOID txtwipe();			/* 0x38e4 -- clear the scrolling text pane */
EXTERN WORD pcvar();			/* 0xade6 -- the variable a code offset lies in */
EXTERN VOID shwvar();			/* 0xae52 -- print one operand of a statement */
EXTERN VOID varshow();			/* 0xb342 -- draw the register page's changed values */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN VOID memset();			/* 0x308d4 -- memset(p, n, c) */
EXTERN BYTE **lbllist[];		/* 0x31a70 -- label strings per register page */
EXTERN BYTE sysvar[];			/* 0x31adc -- system variable -> cmdtab index */
EXTERN BYTE *cmdtab[];			/* 0x35a3c, the 172 command words */
EXTERN BYTE lastval[];			/* 0x38f04 -- the value last drawn per item */
EXTERN BYTE simrun;			/* 0x38f18 -- advance the battle one pass */
EXTERN BYTE simstep;			/* 0x38f1c -- single-step mode is on */
EXTERN BYTE *symtab;			/* 0x390a4 -- the symbol table */
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */

struct syndat {
	WORD	ofs[109];		/* where each rule starts */
	BYTE	txt[1];			/* 218, the token text itself */
};

EXTERN BYTE *nsyndat;			/* 0x39146 -- the NEW_SYN.DAT image */

#define syn	((struct syndat *) nsyndat)
EXTERN BYTE numlbl;			/* 0x392da -- labels in it */
EXTERN WORD varpage;			/* 0x39f0c */

VOID
shwcode(pc)
BYTE *pc;
{
	WORD val;
	BYTE *p;
	BYTE *end;
	BYTE first;

	if (simstep)
		simrun = 0;
	if (varpage || curtank) {
		return;
	}
	txtprt("\n");
	p = syn->txt + syn->ofs[*pc & 255];
	end = syn->txt + *(syn->ofs + (*pc & 255) + 1);
	pc++;
	for (first = -1; p < end; p++) {
		if (!first && (*p & 255) != 0xAB)
			txtprt(" ");
		else
			first = 0;
		switch (*p & 255) {
		case 171:
			p++;
			break;
		case 172:
		case 173:
		case 176:
		case 177:
		case 178:
			shwvar(*pc++ & 255);
			break;
		case 179:
			txtprt("%s", cmdtab[sysvar[*pc++ & 255] & 255]);
			break;
		case 180:
			txtprt("%c", *pc++ & 255 & 127);
			break;
		case 152:
			txtprt("THEN %s ", (*pc & 255 & 128) ? "DO" : "BRANCH TO");
		case 175:
			val = (*pc++ & 255 & 255) << 8;
			val += *pc++ & 255 & 255;
			val &= 0x3FFF;
			if (!curtank)
				txtprt("%s", (LONG) (pcvar(val) + numlbl) * 14 + symtab);
			else
				txtprt("LABL-%d", val);
			break;
		default:
			txtprt("%s", cmdtab[*p & 255]);
			break;
		}
	}
	txtprt("\n");
	txtnopg();
}

VOID
varlbls()
{
	WORD y;
	WORD i;
	BYTE **lp;

	fillrec(8014, 12008, 8090, 9992, 1);
	lp = lbllist[varpage];
	for (y = 8014; *lp; lp++, y += 4)
		prntat(y, 12008, -2, *lp, varpage == 3);
	if (varpage >= 6) {
		for (i = varpage == 7 ? 16 : 0; i < numlbl && y < 8090; i++, y += 4) {
			symtab[(LONG) i * 14 + 13] = 0;
			prntat(y, 12008, -2, "%s", (LONG) i * 14 + symtab);
		}
	}
	memset(lastval, 6, 127);
	memset(lastval + 7L, 11, 127);
	if (!varpage)
		txtwipe();
	varshow((BYTE) -1);
}
