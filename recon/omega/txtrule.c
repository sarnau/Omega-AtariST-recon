/*
 * TXTRULE.C - the text pane's tail and the head of the FAR-memory group
 * allocator, at 0x3c56..0x4170.  Nine link a6 frames, 1306 bytes, no tail
 * gap, and 26 bytes of .data ("Insufficient FAR Memory!") at 0x30f56.
 *
 *   0x3c56  txtrule  162  a one-line bar under the pen line, paper ^ 1
 *   0x3cf8  txtseg   114  draw n chars of a string at the pen
 *   0x3d6a  txtpchk   58  at the bottom of a full page, prompt --more--
 *   0x3da4  txtnl    376  new line; scroll the pane when it is full
 *   0x3f1c  txtclip  224  measure the next run: -1 at a newline, 0 at the
 *                         end, 2 when it had to wrap at a blank
 *   0x3ffc  lmin      40  smaller of two longs
 *   0x4024  lmax      40  larger of two longs
 *   0x404c  lalloc    98  allocate a long size in chunks of 32766
 *   0x40ae  grpsetup 194  set up group memory: pages K, clamped
 *
 * TWO FILES.  0x3c56..0x3ffc builds byte-identical appended to txtpane.c,
 * and 0x3ffc..0x4170 prepended to grpmem.c, text and .data both.
 *
 * NAMES.  txtrule, lalloc, grpsetup, txtmore and the pn and grp data are
 * the committed files'; txtseg, txtpchk, txtnl, txtclip are txtpane.c's
 * provisional names, kept.  COINED: txtfast 0x30ef4, txttime 0x30ef6,
 * lmin, lmax.
 *
 * FLAGS: base plus c068 -c -Z, c168 -W -M -@ptrbase -U -1 -@ccbconst
 * -@bopvhl -@xorop, as68 -c.  Needs the -G, -1 and -@xorop extensions
 * and the refined as68 -c.
 */
#include "portab.h"

EXTERN VOID prntat();			/* 0x15ba8 -- printf at a position, in a colour */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN VOID idle_tick();		/* 0x15dd0 */
EXTERN VOID fillrec();			/* 0x29626 */
EXTERN VOID scrlrec();			/* 0x29a5a */
EXTERN VOID setshow();			/* 0x29eca -- pick the drawn page */
EXTERN BYTE scrback();			/* 0x29f0c */
EXTERN LONG timrd();			/* 0x2b094 */
EXTERN BYTE *alloc();			/* 0x2f940 */
EXTERN WORD min();			/* 0x30840 */
EXTERN VOID memset();			/* 0x308d4 -- memset(p, n, c) */
EXTERN VOID txtmore();			/* 0x03b60 */

EXTERN BYTE txtfast;			/* 0x30ef4 -- txtpane.c */
EXTERN LONG txttime;			/* 0x30ef6 -- txtpane.c */
EXTERN WORD pntop;			/* 0x364cc */
EXTERN WORD pncols;			/* 0x364ce */
EXTERN WORD pnrows;			/* 0x364d0 */
EXTERN WORD pncol;			/* 0x364d2 */
EXTERN WORD pnrow;			/* 0x364d4 */
EXTERN WORD pnlines;			/* 0x364da */
EXTERN WORD pnleft;			/* 0x364dc */
EXTERN WORD pnbg;			/* 0x364de */
EXTERN WORD pnink;			/* 0x364e0 */

EXTERN BYTE grpname[][14];		/* 0x364e4 */
EXTERN BYTE *grpend;			/* 0x366a6 */
EXTERN BYTE *grpaddr[];			/* 0x366aa */
EXTERN BYTE grpslot[];			/* 0x36728 */
EXTERN WORD grpnum;			/* 0x36746 */

VOID txtpchk();
VOID txtnl();
LONG lmin();
LONG lmax();
BYTE *lalloc();

VOID txtrule()
{
	WORD y;
	BYTE page;

	page = scrback();
	setshow((BYTE) -1);
	if (pncol)
		txtnl();
	txtpchk();
	y = pntop + 4 * pnrow + 1;
	fillrec(y, pnleft, y + 1, pnleft + 4 * pncols, pnbg ^ 1);
	txtnl();
	setshow(page);
}

VOID txtseg(str, n)
BYTE *str;
WORD n;
{
	if (n < 0) {
		return;
	}
	n = min(n, pncols - pncol);
	str[n] = 0;
	prntat(pntop + (pnrow << 2), pnleft + (pncol << 2), pnink, str);
}

VOID txtpchk()
{
	if (!pncol && pnrow >= pnrows - 1 && pnlines >= pnrows - 1)
		txtmore();
}

VOID txtnl()
{
	WORD i;
	BYTE page;

	pncol = 0;
	pnlines++;
	pnrow++;
	if (pnrow < pnrows) {
		return;
	}
	page = scrback();
	setshow((BYTE) -1);
	if (txtfast) {
		while (timrd() < txttime + 16)
			idle_tick();
		txttime = timrd();
		scrlrec(pntop, pnleft, pntop + 4 * pnrows, pnleft + 4 * pncols,
			4004, 0, pnbg);
	} else {
		for (i = 0; i < 4; i++) {
			while (timrd() < txttime + 4)
				idle_tick();
			txttime = timrd();
			scrlrec(pntop, pnleft, pntop + 4 * pnrows,
				pnleft + 4 * pncols, 4001, 0, pnbg);
		}
		if (timrd() > txttime + 8)
			txtfast = -1;
	}
	pnrow--;
	setshow(page);
}

WORD txtclip(str, lenp)
BYTE *str;
WORD *lenp;
{
	WORD col;
	WORD brk;

	col = pncol;
	brk = pncol - 1;
	while ((BYTE) -1) {
		switch (*str++) {
		case '\n':
		case '\r':
		case '\\':
			str[-1] = 0;
			*lenp = col - pncol;
			return ((BYTE) -1);
		case 0:
			*lenp = col - pncol;
			return (0);
		case ' ':
			brk = col;
			break;
		}
		col++;
		if (col > pncols) {
			if (pncol == 0 && brk == -1) {
				*lenp = pncols;
				return (0);
			}
			*lenp = brk - pncol;
			return (2);
		}
	}
}

/* ---- probable file boundary: the FAR-memory group allocator ---- */

LONG lmin(a, b)
register LONG a;
register LONG b;
{
	if (a <= b)
		return (a);
	else
		return (b);
}

LONG lmax(a, b)
register LONG a;
register LONG b;
{
	if (a >= b)
		return (a);
	else
		return (b);
}

BYTE *lalloc(size)
LONG size;
{
	WORD chunk;
	BYTE *base;
	BYTE *p;

	base = 0L;
	while (size > 0) {
		if (size > 32766)
			chunk = 32766;
		else
			chunk = size;
		if ((p = alloc(chunk)) == 0)
			return (0L);
		if (!base)
			base = p;
		size -= chunk;
	}
	return (base);
}

VOID grpsetup(pages)
WORD pages;
{
	BYTE *base;
	LONG size;

	grpnum = 0;
	memset(grpslot, 30, -1);
	memset(grpname, 420, 0);
	size = lmin(lmax((LONG) pages << 2 << 8,
			 (LONG) &size - (LONG) alloc(0) - 6144), 600000L);
	base = lalloc(size);
	grpend = base + size;
	grpaddr[0] = base;
	if (size < (LONG) pages << 2 << 8)
		Error("Insufficient FAR Memory!");
}
