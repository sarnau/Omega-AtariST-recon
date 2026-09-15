/*
 * PLABFIX.C - the AI parser's INCLUDE, label definition and undefined-label
 * check, at 0x07a6e..0x07d22 (692 bytes), and its literal "CAP" at 0x31232.
 *
 *   0x07a6e  pinclud  296  INCLUDE (token 89): read <name>.CAP from the design's
 *                          directory into edit buffer 1 and put a newline in
 *                          front; error 14 unless edit buffer 0 is current,
 *                          13 when the argument is missing or the file fails
 *   0x07b96  pdeflab  276  a label definition: walk the chain of forward
 *                          references (varofs[lab] - 4000, two big-endian
 *                          bytes each, bit 14 carried as 0x80) patching in
 *                          the p-code offset pcend - pcbase; error 0 for a
 *                          label already defined
 *   0x07caa  pundef   120  after the last line: error 10 for every label
 *                          still >= 4000 (undefined), while pcontin() holds
 *
 * Callers: pinclud and pdeflab only from pstmt (0x7d3a, 0x7d72, pline.c);
 * pundef only from 0x2d880 (inside 0x2d87c).
 *
 * NAMES.  Adopted: preserr 0x722, ptokstr 0x6a68, ptoktxt 0x6ba4, pcend
 * 0x390ae, pcbase 0x3afec (plabref.c, ptokstr.c), ptokfn 0x799c (pstep.c),
 * numlab 0x2d0a4 (cyberr.c), varofs, simname, edbufno/edsel/edmark/EdInsChr,
 * fileact, getdir, addext, rdsrc.  COINED, provisional: pinclud, pdeflab,
 * pundef; pcontin 0x876 (returns the parser's keep-going flag; Ghidra's
 * parser_continue_authorization_flag).
 *
 * FILE.  A flag conflict on each side.  (1) pdeflab's (*(pcbase + val + 1)
 * & 0xff) is move.b 1(a0),d1 / ext.w d1 / and.w #255,d1 at 0x7c02 -- one of
 * only three ext.w-then-mask sites in the text (0x7c08, 0x1845c, 0x18476;
 * the other two are operand.c, built without -Y).  -Y drops that ext.w, and
 * pstep.c below needs -Y (and -@globadd, which puts the same read in a1).
 * (2) pinclud's (BYTE) -1 arguments need -W; pstmt above cannot take -W
 * (its while ((BYTE) -1) gains an ext.w) and needs -Y.
 *
 * FLAGS: c068 -s; c168 the base without -E (-E inert), plus -K -W -P -U
 * -@globz -@idxstore -@scrcnst; as68 -j -k -q -r -m -g (all six inert).
 */
#include "portab.h"

EXTERN VOID preserr();			/* 0x00722 -- ptokinp.c's */
EXTERN BYTE pcontin();			/* 0x00876 -- COINED */
EXTERN BYTE *ptokstr();			/* 0x06a68 -- ptokstr.c */
EXTERN BYTE *ptoktxt();			/* 0x06ba4 -- ptokstr.c */
EXTERN VOID ptokfn();			/* 0x0799c -- pstep.c */
EXTERN BOOLEAN rdsrc();			/* 0xff9e */
EXTERN WORD EdInsChr();			/* 0x101a4 -- insert one character */
EXTERN WORD edbufno();			/* 0x10a98 */
EXTERN VOID edsel();			/* 0x10ac2 */
EXTERN VOID edmark();			/* 0x10fc6 */
EXTERN BOOLEAN fileact();		/* 0x2caec */
EXTERN WORD numlab();			/* 0x2d0a4 -- cyberr.c */
EXTERN VOID getdir();			/* 0x2eee0 */
EXTERN VOID addext();			/* 0x2fb44 */

EXTERN BYTE simname[];			/* 0x38eb2 */
EXTERN BYTE *pcend;			/* 0x390ae */
EXTERN WORD varofs[];			/* 0x3914a */
EXTERN BYTE *pcbase;			/* 0x3afec */

VOID pinclud(tok)
WORD *tok;
{
	BYTE path[80];

	if (edbufno())
		preserr(14, (BYTE) -1, ptoktxt(tok));
	else if (!tok[1] || tok[2])
		preserr(13, 0, ptoktxt(tok));
	else {
		edsel(1);
		getdir(simname, path);
		ptokfn(path, tok[1]);
		addext(path, "CAP", (BYTE) -1);
		if (fileact(2, path, 0, rdsrc, (BYTE) -1)) {
			edmark(0);
			EdInsChr(10);
			edmark(0);
		} else {
			edsel(0);
			preserr(13, 0, ptoktxt(&tok[1]));
		}
	}
}

VOID pdeflab(tok)
WORD *tok;
{
	WORD val, pos, next, hi, lab;

	lab = *tok & 0xff;
	pos = pcend - pcbase;
	if ((val = varofs[lab]) >= 4000) {
		for (val -= 4000; val > 0; val = next) {
			next = (*(pcbase + val) << 8) + (*(pcbase + val + 1) & 0xff);
			if (next & 0x4000) {
				hi = 0x80;
				next &= 0x8fff;
			} else
				hi = 0;
			*(pcbase + val) = (pos >> 8) | hi;
			*(pcbase + val + 1) = pos;
		}
	} else if (val >= 0)
		preserr(0, 0, ptoktxt(tok));
	varofs[lab] = pos;
}

WORD pundef()
{
	WORD i, val, ok, n;

	ok = -1;
	n = numlab();
	for (i = 0; i < n && pcontin(); i++) {
		val = varofs[i];
		if (val >= 4000) {
			preserr(10, 0, ptokstr(0x8000 + i));
			ok = 0;
		}
	}
	return (ok);
}

