/*
 * TXTPANE.C - the simulator's scrolling text pane, at 0x3704..0x3c56.
 *
 * Thirteen link a6 frames, 1362 bytes, no tail gap, and .data at
 * 0x30ef4..0x30f55: txtfast and txttime, then the 92 bytes of literals at
 * 0x30efa ("Read zero len...", "%r", "String too long" twice,
 * "--more--") -- exactly what this file emits, in this order.
 *
 *   0x3704  undocpy   76  editor undo: cpyswap fldmap/undomap and
 *                         blkbuf/undoblk.  Called only from the terrain
 *                         editor below (0x3500, 0x35e8, 0x36b6), so it is
 *                         probably the tail of that file; flag-neutral.
 *   0x3750  txtopen  100  open the pane (top, left, rows, cols, paper)
 *   0x37b4  txtclos    8  empty; called once, from the editor at 0x5ca
 *   0x37bc  txtlog    58  divert output to a file, or close it (no callers)
 *   0x37f6  txtink    16  set the ink colour (no callers)
 *   0x3806  txtwrap   16  column a wrapped line resumes at (0x4cfa)
 *   0x3816  txtrows  206  change the pane height (no callers)
 *   0x38e4  txtwipe  136  clear the pane
 *   0x396c  txtputs  304  write a string: to the log, or wrapped on screen
 *   0x3a9c  txtprt   102  printf into the pane through "%r"
 *   0x3b02  txtmsg    94  print BTX text (group, id) into the pane
 *   0x3b60  txtmore  232  the "--more--" prompt, called from 0x3d6a
 *   0x3c48  txtnopg   14  reset the page-break line count
 *
 * The pane continues past this range: txtrule 0x3c56 and the helpers
 * declared PROVISIONAL below are the same subsystem.
 *
 * Flags: base set plus c068 -c and c168 -M -W -K.
 *   -M  txtrows' `--cnt >= 0' loads the counter and tests it (move/tst.w)
 *   -W  the (BYTE) -1 argument to setshow is widened
 *   -c  the lone BYTE local sits at -1 in a 2-byte frame
 *   -K  cmpi.w #320,d0 after strlen
 */
#include "portab.h"

EXTERN VOID cpyswap();			/* 0x2cee4 -- copy or exchange two blocks */
EXTERN BYTE scrback();			/* 0x29f0c */
EXTERN VOID setshow();			/* 0x29eca -- pick the drawn page */
EXTERN VOID fillrec();			/* 0x29626 -- fill a rectangle */
EXTERN WORD Fcreate();			/* 0x2f786 */
EXTERN WORD Fwrite();			/* 0x2f7e8 */
EXTERN WORD Fclose();			/* 0x2f80a */
EXTERN WORD strlen();			/* 0x2fd64 */
EXTERN VOID sprintf();			/* 0x300e4 */
EXTERN WORD min();			/* 0x30840 */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN VOID kbwait();			/* 0x15792 -- drain, wait for a stroke, drain */
EXTERN VOID btx_text();			/* 0x2dd10 -- copy BTX text (group, id) out */
EXTERN VOID txtseg();			/* 0x3cf8 -- PROVISIONAL, draw n chars at the pen */
EXTERN VOID txtpchk();			/* 0x3d6a -- PROVISIONAL, page-break check */
EXTERN VOID txtnl();			/* 0x3da4 -- PROVISIONAL, newline/scroll */
EXTERN WORD txtclip();			/* 0x3f1c -- PROVISIONAL, fit a run to the line */

EXTERN BYTE fldmap[][64];		/* 0x39f0e -- bit 7 tank, bits 0..6 terrain */
EXTERN BYTE *undomap;			/* 0x36492 -- the map editor's undo copy of fldmap */
EXTERN BYTE *blkbuf;			/* 0x364ac -- forty 25-byte terrain blocks */
EXTERN BYTE *undoblk;			/* 0x364ba -- the undo copy of blkbuf */

EXTERN WORD pntop;			/* 0x364cc -- pane top, logical */
EXTERN WORD pncols;			/* 0x364ce -- pane width in characters */
EXTERN WORD pnrows;			/* 0x364d0 -- pane height in lines */
EXTERN WORD pncol;			/* 0x364d2 -- pen column */
EXTERN WORD pnrow;			/* 0x364d4 -- pen line */
EXTERN WORD pnwrap;			/* 0x364d6 -- column a wrapped line resumes at */
EXTERN WORD pnorows;			/* 0x364d8 -- height as opened (write-only) */
EXTERN WORD pnlines;			/* 0x364da -- lines since the last --more-- */
EXTERN WORD pnleft;			/* 0x364dc -- pane left, logical */
EXTERN WORD pnbg;			/* 0x364de -- paper colour */
EXTERN WORD pnink;			/* 0x364e0 -- ink colour, prntat's */
EXTERN WORD pnlog;			/* 0x364e2 -- log file handle, -1 none */

/*
 * 0x30ef4..0x30ef9, in front of this file's literals: txtrule.c's text
 * delay (txtnl 0x3da4 is the only user).  Initialised data comes first in
 * a file's .data, so they are defined here, not in txtrule.c, whose own
 * literal follows this file's at 0x30f56.
 */
BYTE txtfast = 0;			/* 0x30ef4 -- COINED (txtrule.c): pace the output */
LONG txttime = 0;			/* 0x30ef6 -- COINED (txtrule.c): time of the last line */

VOID undocpy(swap)
BYTE swap;
{
	cpyswap(fldmap, undomap, 4096, swap);
	cpyswap(blkbuf, undoblk, 1000, swap);
}

VOID txtopen(top, left, rows, cols, bg)
WORD top;
WORD left;
WORD rows;
WORD cols;
WORD bg;
{
	pnlines = pncol = pnrow = 0;
	pnink = -2;
	pntop = top;
	pnleft = left;
	pnorows = pnrows = rows;
	pncols = cols;
	pnlog = -1;
	pnbg = bg;
	pnwrap = 0;
}

VOID txtclos()
{
}

VOID txtlog(name)
BYTE *name;
{
	if (name)
		pnlog = Fcreate(name, 0);
	else {
		Fclose(pnlog);
		pnlog = -1;
	}
}

VOID txtink(c)
WORD c;
{
	pnink = c;
}

VOID txtwrap(c)
WORD c;
{
	pnwrap = c;
}

VOID txtrows(n)
WORD n;
{
	WORD cnt;
	WORD row;

	if (n > pnrows)
		fillrec(pntop + pnrows * 4, pnleft, pntop + n * 4,
			pnleft + pncols * 4, pnbg);
	else {
		if (pncol)
			txtnl();
		row = pnrow;
		cnt = pnrow - n + 1;
		while (pnrow < pnrows - 1)
			txtnl();
		while (--cnt >= 0) {
			txtpchk();
			txtnl();
			row--;
		}
		pnrow = row;
	}
	pnrows = n;
}

VOID txtwipe()
{
	BYTE save;

	save = scrback();
	setshow((BYTE) -1);
	fillrec(pntop, pnleft, pntop + pnrows * 4, pnleft + pncols * 4, pnbg);
	pnlines = 0;
	pnrow = pncol = 0;
	setshow(save);
}

VOID txtputs(s)
BYTE *s;
{
	WORD len;
	WORD n;
	WORD brk;
	BYTE save;

	len = strlen(s);
	if (pnlog >= 0)
		Fwrite(pnlog, s, len);
	else {
		save = scrback();
		setshow((BYTE) -1);
		while (len > 0) {
			txtpchk();
			brk = (BYTE) txtclip(s, &n);
			if (!n && !brk && len) {
				Error("Read zero len %d col %d str '%s'", len, pncol, s);
				len = 0;
			}
			txtseg(s, n);
			if (brk) {
				txtnl();
				n++;
				if (brk == 2)
					pncol = pnwrap;
			} else
				pncol += n;
			s += n;
			len -= n;
			while (brk == 2 && *s == ' ') {
				s++;
				len--;
			}
		}
		setshow(save);
	}
}

VOID txtprt(fmt, args)
BYTE *fmt;
WORD args;
{
	BYTE buf[330];

	sprintf(buf, "%r", fmt, &args);
	if (strlen(buf) >= 320)
		Error("String too long %d/%d", strlen(buf), 320);
	buf[319] = 0;
	txtputs(buf);
}

VOID txtmsg(grp, id)
WORD grp;
WORD id;
{
	BYTE buf[330];

	btx_text(grp, id, buf);
	if (strlen(buf) >= 320)
		Error("String too long %d/%d", strlen(buf), 320);
	buf[319] = 0;
	txtputs(buf);
}

VOID txtmore()
{
	BYTE save;

	save = scrback();
	setshow((BYTE) -1);
	pnlines = 0;
	if (pncol >= pncols - 8) {
		pncol = 0;
		pnrow = min(pnrow + 1, pnrows - 1);
	}
	txtputs("--more--");
	kbwait();
	pncol -= 8;
	fillrec(pntop + pnrow * 4, pnleft + pncol * 4, pntop + (pnrow + 1) * 4,
		pnleft + (pncol + 8) * 4, pnbg);
	setshow(save);
}

VOID txtnopg()
{
	pnlines = 0;
}
