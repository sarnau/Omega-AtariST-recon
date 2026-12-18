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
 * the LABEL it lies in (symtab entry pcvar(off) + numlbl, the labels coming
 * after the numlbl user variables -- the two globals are named the other
 * way round, see rdsym.c) or as LABL-%d when another tank is followed; any
 * other token is cmdtab[token].
 * VARLBLS clears the panel, prints lbllist[varpage] (inverted on page 3),
 * adds the USER VARIABLES' names on pages 6 and 7 (7 skips the first 16;
 * they are symtab's first numlbl entries, not the labels), resets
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
 * -r -x -a.  -@idxnest is NEW (cmdtab[relword[..]] is added up while
 * cmdtab[*p] indexes).  -@lmulidx is varshow.c's (symtab[(LONG) i * 14 +
 * 13] = 0).  -x: the case-175 break is a word bra that spans the default
 * label the c068 -j jmp names.  Standalone, pcvar/shwvar need only -Y and
 * -@idxnest of these.
 * BOUNDARY with varshow.c at 0x0b342: this file takes every one of
 * varshow.c's extra flags except -K, which costs one byte here -- a likely
 * flag conflict, so probably a file boundary.  The reverse test was not run.
 *
 * COINED: pcvar (0xade6), shwvar (0xae52), varlbls (0xb1d0), txtwipe
 * (0x38e4), lbllist (0x31a70), relword (0x31adc), lbldash (0x31a5e),
 * lbldist (0x31a90), lblxloc (0x31aba), lblyloc (0x31ac6), lbldir
 * (0x31ad2), lblpg0..lblpg5 (0x31ae2..0x31c1e), varpg0..varpg7
 * (0x31c2a..0x31ca0).  lastval, varshow, lblreg1 and lblreg2 are
 * varshow.c's; varlist and varpage are varproc.c's; struct syndat is
 * butnext.c's.
 */
#include "portab.h"
#include "commons.h"
#include "colours.h"
#include "coords.h"
#include "cprot.h"
#include "dialog.h"
#include "fillrec.h"
#include "prntat.h"
#include "shwcode.h"
#include "string.h"
#include "syntax.h"
#include "tnkrec.h"
#include "tokens.h"
#include "txtpane.h"
#include "txtprnt.h"
#include "txtres.h"
#include "varshow.h"

#define syn	((struct syndat *) nsyndat)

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
		if (v < VAR_SYS) {
			if (!curtank)
				txtprt("%s", (LONG) v * 14 + symtab);
			else
				txtprt("UserVar%d", v);
		} else
			txtprt("%s", cmdtab[varword[v - VAR_SYS] & 255]);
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
		if (!first && (*p & 255) != SY_OPTIONAL)
			txtprt(" ");
		else
			first = 0;
		switch (*p & 255) {
		case SY_OPTIONAL:
			p++;
			break;
		case SY_CONST8:
		case SY_CONST64:
		case SY_VARNUM:
		case SY_ASSIGN:
		case SY_VAR:
			shwvar(*pc++ & 255);
			break;
		case SY_COND:
			txtprt("%s", cmdtab[relword[*pc++ & 255] & 255]);
			break;
		case SY_KEY:
			txtprt("%c", *pc++ & 255 & 127);
			break;
		case W_THEN:
			txtprt("THEN %s ", (*pc & 255 & 128) ? "DO" : "BRANCH TO");
		case SY_LABEL:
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

BYTE relword[] = {			/* 0x31adc -- comparison code 0..5 -> its word */
	W_EQ, W_NE, W_LT, W_GT, W_GE, W_LE
};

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

BYTE varpg0[] = { VL_NAME, VL_PROC, VL_END };	/* 0x31c2a */
BYTE varpg1[] = {			/* 0x31c2e */
	VL_GAP, R_FUELLEVEL, R_TANKDIR, R_TANKX, R_TANKY, VL_SHLD, VL_GAP,
	VL_GAP, R_OBSTACLETYPE, R_OBSTACLEX, R_OBSTACLEY, R_OBSTACLEDIST,
	VL_GAP, VL_GAP, R_INTDAMAGE, R_ARMORDAMAGE, R_TREADDAMAGE,
	R_SCANDAMAGE, R_WEAPDAMAGE, VL_END
};
BYTE varpg2[] = {			/* 0x31c42 */
	VL_GAP, VL_LOCK, R_SCANDIR, VL_GAP, VL_GAP, R_ENEMYX, R_ENEMYY,
	R_ENEMYDIST, VL_GAP, VL_GAP, R_OBJTYPE, R_OBJX, R_OBJY, R_OBJDIST,
	VL_GAP, VL_GAP, R_ENEMYHQX, R_ENEMYHQY, R_ENEMYHQDIST, VL_END
};
BYTE varpg3[] = {			/* 0x31c56 */
	VL_GAP, VL_GAP, R_ALLYNUM, R_ALLYCODE, VL_GAP, VL_GAP, VL_GAP, VL_GAP,
	R_ALLYX, R_ALLYY, R_ALLYDIST, VL_GAP, VL_GAP, R_ALLYENEMYX,
	R_ALLYENEMYY, R_ALLYENEMYDIST, R_ALLYENEMYDIR, VL_END
};
BYTE varpg4[] = {			/* 0x31c68 */
	VL_GAP, VL_GAP, R_COPYNUM, R_COPYCODE, VL_GAP, VL_GAP, VL_GAP, VL_GAP,
	R_COPYX, R_COPYY, R_COPYDIST, VL_GAP, VL_GAP, R_COPYENEMYX,
	R_COPYENEMYY, R_COPYENEMYDIST, R_COPYENEMYDIR, VL_END
};
BYTE varpg5[] = {			/* 0x31c7a */
	VL_GAP, VL_GAP, VL_LSTN, VL_GAP, R_KITSLEFT, R_REMOTESLEFT, VL_GAP,
	R_XYDIST, VL_GAP, R_RANDOMNUM, VL_GAP, VL_GAP, VL_GAP, VL_GAP,
	R_ALLYHQX, R_ALLYHQY, VL_END
};
BYTE varpg6[] = { VL_GAP, VL_GAP };	/* 0x31c8c -- runs on into lblreg1 */
BYTE lblreg1[] = {			/* 0x31c8e -- varshow fills 66.. */
	R_USER + 0, R_USER + 1, R_USER + 2, R_USER + 3, R_USER + 4,
	R_USER + 5, R_USER + 6, R_USER + 7, R_USER + 8, R_USER + 9,
	R_USER + 10, R_USER + 11, R_USER + 12, R_USER + 13, R_USER + 14,
	R_USER + 15, VL_END
};
BYTE varpg7[] = { VL_GAP, VL_GAP };	/* 0x31ca0 -- runs on into lblreg2 */
BYTE lblreg2[] = {			/* 0x31ca2 -- varshow fills 82.. */
	R_USER + 16, R_USER + 17, R_USER + 18, R_USER + 19, R_USER + 20,
	R_USER + 21, R_USER + 22, R_USER + 23, R_USER + 24, R_USER + 25,
	R_USER + 26, R_USER + 27, R_USER + 28, R_USER + 29, R_USER + 30,
	R_USER + 31, VL_END
};

VOID
varlbls()
{
	WORD y;
	WORD i;
	BYTE **lp;

	fillrec(AT(14), AT_MID(8), AT(90), AT_FAR(-8), CLR_WHITE);
	lp = lbllist[varpage];
	for (y = AT(14); *lp; lp++, y += CHR)
		prntat(y, AT_MID(8), TX_INVERSE, *lp, varpage == 3);
	if (varpage >= 6) {
		for (i = varpage == 7 ? 16 : 0; i < numlbl && y < AT(90); i++,
		    y += CHR) {
			symtab[(LONG) i * 14 + 13] = 0;
			prntat(y, AT_MID(8), TX_INVERSE, "%s",
			    (LONG) i * 14 + symtab);
		}
	}
	memset(lastval, LV_TANK, LV_UNSET);
	memset(lastval + (LV_TANK + 1L), NLASTVAL - LV_TANK - 1, LV_UNSET);
	if (!varpage)
		txtwipe();
	varshow((BYTE) -1);
}
