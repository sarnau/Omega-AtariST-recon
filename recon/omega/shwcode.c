/*
 * SHWCODE.C - the simulator's p-code listing line and the register page's
 * labels, at 0x0ade6..0x0b342 (1372 bytes), and 1082 bytes of .data at
 * 0x31a5e..0x31e98: the register page's label and item tables, then the
 * literals.
 *
 *   0x0ade6  pcvar    108  the variable a code offset lies in
 *   0x0ae52  shwvar   188  print one operand of a statement
 *   0x0af0e  shwcode  706  print the editor statement at a p-code address
 *   0x0b1d0  varlbls  370  draw the register page's label column
 *
 * PCVAR returns the i - 1 of the first varofs[i] above off, scanning
 * varofs[0..numvar]; past the end it reports "Offset %d/%d not found" and
 * returns 0.  SHWVAR prints a plain operand as "%d"; with bit 7 set, the low
 * seven bits below 48 name a user variable (its symtab entry for tank 0,
 * "UserVar%d" for any other) and 48 and up a system register, through
 * varword[v - 48] into cmdtab.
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
 * ONE FILE, NOT TWO.  pcvar and shwvar were a module of their own (pcvar.c)
 * that concatenated byte-identically with this text under this command line.
 * The data settles it: the tables at 0x31a5e..0x31cb4 point at label
 * strings at 0x31d18..0x31e94, which lie after pcvar's literals (0x31cb4)
 * and shwcode's (0x31ce2).  One pool in source order -- pcvar's, shwcode's,
 * the tables' labels, varlbls' "%s" -- with the tables' own data in front of
 * it is the only layout that gives the image, so the tables stand between
 * shwcode and varlbls and pcvar/shwvar head the file.
 *
 * THE TABLES.  lbllist[varpage] is the label column, a 0L-terminated list;
 * pages 3/4 and 6/7 share one.  varlist[varpage] is the item list varshow
 * and varproc walk (-1 ends it, -2 is a blank row, -3..-7 special rows).
 * Pages 6 and 7 are two -2 bytes and then lblreg1/lblreg2, which varshow
 * refills with the label registers: the list runs on from its two-byte
 * head into the next array.  The label strings that more than one list
 * shares (the dashes, Distance, X/Y Location, Direction) are named arrays;
 * the rest are literals.
 *
 * FLAGS: c068 -s -c -j; c168 the base -p -v -i -b -k -y -z -h -C -q -B -E
 * -F -G -H -S -O -R -I plus -Y -@scridx -@ptrbase -W -Q -P
 * -@globptr -@lmulidx -@idxnest; as68 -j -k -q -r -m -g -x; optimize
 * -r -x -a.  -@idxnest is NEW (cmdtab[sysvar[..]] is added up while
 * cmdtab[*p] indexes).  -@lmulidx is varshow.c's (symtab[(LONG) i * 14 +
 * 13] = 0).  -x: the case-175 break is a word bra that spans the default
 * label the c068 -j jmp names.  Standalone, pcvar/shwvar need only -Y and
 * -@idxnest of these.
 * BOUNDARY with varshow.c at 0x0b342: this file takes every one of
 * varshow.c's extra flags except -K, which costs one byte here -- a likely
 * flag conflict, so probably a file boundary.  The reverse test was not run.
 *
 * COINED: pcvar (0xade6), shwvar (0xae52), varlbls (0xb1d0), txtwipe
 * (0x38e4), lbllist (0x31a70), sysvar (0x31adc), lbldash (0x31a5e),
 * lbldist (0x31a90), lblxloc (0x31aba), lblyloc (0x31ac6), lbldir
 * (0x31ad2), lblpg0..lblpg5 (0x31ae2..0x31c1e), varpg0..varpg7
 * (0x31c2a..0x31ca0).  lastval, varshow, lblreg1 and lblreg2 are
 * varshow.c's; varlist and varpage are varproc.c's; struct syndat is
 * butnext.c's.
 */
#include "portab.h"

EXTERN VOID txtprt();			/* 0x3a9c -- its printf, through "%r" */
EXTERN VOID txtnopg();			/* 0x3c48 -- reset its page-break counter */
EXTERN VOID txtwipe();			/* 0x38e4 -- clear the scrolling text pane */
EXTERN VOID varshow();			/* 0xb342 -- draw the register page's changed values */
EXTERN VOID prntat();			/* 0x15ba8 */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN VOID memset();			/* 0x308d4 -- memset(p, n, c) */
EXTERN BYTE sysvar[];			/* 0x31adc, defined below -- system variable -> cmdtab index */
EXTERN BYTE *cmdtab[];			/* 0x35a3c, the 172 command words */
EXTERN BYTE varword[];			/* 0x35d54 -- system register -> cmdtab index */
EXTERN BYTE lastval[];			/* 0x38f04 -- the value last drawn per item */
EXTERN BYTE simrun;			/* 0x38f18 -- advance the battle one pass */
EXTERN BYTE simstep;			/* 0x38f1c -- single-step mode is on */
EXTERN BYTE *symtab;			/* 0x390a4 -- the symbol table */
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */
EXTERN WORD varofs[];			/* 0x3914a -- one offset per variable */

struct syndat {
	WORD	ofs[109];		/* where each rule starts */
	BYTE	txt[1];			/* 218, the token text itself */
};

EXTERN BYTE *nsyndat;			/* 0x39146 -- the NEW_SYN.DAT image */

#define syn	((struct syndat *) nsyndat)
EXTERN BYTE numvar;			/* 0x39276, variables in it */
EXTERN BYTE numlbl;			/* 0x392da -- labels in it */
EXTERN WORD varpage;			/* 0x39f0c */

EXTERN BYTE *lblpg0[];			/* 0x31ae2, defined below */
EXTERN BYTE *lblpg1[];			/* 0x31af2 */
EXTERN BYTE *lblpg2[];			/* 0x31b42 */
EXTERN BYTE *lblpg3[];			/* 0x31b92 */
EXTERN BYTE *lblpg4[];			/* 0x31bda */
EXTERN BYTE *lblpg5[];			/* 0x31c1e */
EXTERN BYTE varpg0[];			/* 0x31c2a, defined below */
EXTERN BYTE varpg1[];			/* 0x31c2e */
EXTERN BYTE varpg2[];			/* 0x31c42 */
EXTERN BYTE varpg3[];			/* 0x31c56 */
EXTERN BYTE varpg4[];			/* 0x31c68 */
EXTERN BYTE varpg5[];			/* 0x31c7a */
EXTERN BYTE varpg6[];			/* 0x31c8c */
EXTERN BYTE varpg7[];			/* 0x31ca0 */

WORD
pcvar(off)
WORD off;
{
	WORD i;

	for (i = 0; i < numvar + 1; i++)
		if (varofs[i] > off)
			return (i - 1);
	Error("Offset %d/%d not found", off, varofs[numvar]);
	return (0);
}

VOID
shwvar(v)
WORD v;
{
	if (v & 128) {
		v = v & 127;
		if (v < 48) {
			if (!curtank)
				txtprt("%s", (LONG) v * 14 + symtab);
			else
				txtprt("UserVar%d", v);
		} else
			txtprt("%s", cmdtab[varword[v - 48] & 255]);
	} else
		txtprt("%d", v);
}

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

/*
 * The register page's tables, 0x31a5e..0x31cb4.
 */
BYTE lbldash[] = "----------------";	/* 0x31a5e */

BYTE **lbllist[] = {			/* 0x31a70 -- label column per register page */
	lblpg0, lblpg1, lblpg2, lblpg3, lblpg3, lblpg4, lblpg5, lblpg5
};

BYTE lbldist[] = "Distance";		/* 0x31a90 */

BYTE *varlist[] = {			/* 0x31a9a -- item list per register page */
	varpg0, varpg1, varpg2, varpg3, varpg4, varpg5, varpg6, varpg7
};

BYTE lblxloc[] = "X Location";		/* 0x31aba */
BYTE lblyloc[] = "Y Location";		/* 0x31ac6 */
BYTE lbldir[] = "Direction";		/* 0x31ad2 */

BYTE sysvar[] = { 6, 5, 3, 7, 8, 4 };	/* 0x31adc -- system variable -> cmdtab index */

BYTE *lblpg0[] = {			/* 0x31ae2 */
	"Tank:", "Lbl :", lbldash, 0L
};

BYTE *lblpg1[] = {			/* 0x31af2 */
	"      TANK", "Fuel Left", lbldir, lblxloc, lblyloc, "Shield",
	lbldash, "  OBSTRUCTION", "Type", lblxloc, lblyloc, lbldist,
	lbldash, "     DAMAGE", "Internal", "Armor", "Treads", "Scanner",
	"Weapon", 0L
};

BYTE *lblpg2[] = {			/* 0x31b42 */
	"    SCANNER", "Locked", lbldir,
	lbldash, "   Enemy Tank", lblxloc, lblyloc, lbldist,
	lbldash, "     Object", "Type", lblxloc, lblyloc, lbldist,
	lbldash, "    Enemy HQ", lblxloc, lblyloc, lbldist, 0L
};

BYTE *lblpg3[] = {			/* 0x31b92 -- pages 3 and 4 */
	" COMMLINK %[COPY%;DATA%]", "", "Ally Number", "Code Received", "",
	lbldash, "", "   ALLY TANK", lblxloc, lblyloc, lbldist,
	"", "   ENEMY TANK", lblxloc, lblyloc, lbldist, lbldir, 0L
};

BYTE *lblpg4[] = {			/* 0x31bda */
	" MISCELLANEOUS", "", "Scanned?", "", "Repair Kits", "Launchers", "",
	"XY Distance", "", "Random #", "",
	lbldash, "", "    ALLY HQ", lblxloc, lblyloc, 0L
};

BYTE *lblpg5[] = {			/* 0x31c1e -- pages 6 and 7 */
	" USER VARIABLES", "", 0L
};

BYTE varpg0[] = { -6, -7, -1 };		/* 0x31c2a */
BYTE varpg1[] = {			/* 0x31c2e */
	-2, 18, 19, 22, 23, -3, -2, -2, 16, 13, 14, 15, -2, -2, 17, 25, 24, 4, 28,
	-1
};
BYTE varpg2[] = {			/* 0x31c42 */
	-2, -4, 1, -2, -2, 9, 10, 11, -2, -2, 8, 5, 6, 7, -2, -2, 42, 43, 44, -1
};
BYTE varpg3[] = {			/* 0x31c56 */
	-2, -2, 47, 39, -2, -2, -2, -2, 29, 30, 31, -2, -2, 33, 34, 35, 36, -1
};
BYTE varpg4[] = {			/* 0x31c68 */
	-2, -2, 46, 56, -2, -2, -2, -2, 48, 49, 50, -2, -2, 52, 53, 54, 55, -1
};
BYTE varpg5[] = {			/* 0x31c7a */
	-2, -2, -5, -2, 37, 38, -2, 41, -2, 45, -2, -2, -2, -2, 57, 58, -1
};
BYTE varpg6[] = { -2, -2 };		/* 0x31c8c -- runs on into lblreg1 */
BYTE lblreg1[] = {			/* 0x31c8e -- varshow fills 66.. */
	66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, -1
};
BYTE varpg7[] = { -2, -2 };		/* 0x31ca0 -- runs on into lblreg2 */
BYTE lblreg2[] = {			/* 0x31ca2 -- varshow fills 82.. */
	82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, -1
};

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
