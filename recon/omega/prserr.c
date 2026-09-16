/*
 * PRSERR.C - the AI parser's error reporter and driver, and the .TNK
 * writer, at 0x00722..0x00ba6 (1156 bytes), with its 32 bytes of .data at
 * 0x30bfc..0x30c1b ("\n", "Continue", "Cancel", "ECM", "Design").
 *
 *   0x00722  preserr  340  print BTX group 8 message `code' with the token
 *                          text (or the whole line) into the pane; unless
 *                          quiet, relabel the panel buttons Continue/Cancel
 *                          and wait (polling authmnu); Cancel stops the
 *                          parse, Continue marks it as having warnings
 *   0x00876  pcontin   14  the keep-going flag
 *   0x00884  parsprg  370  compile the edit buffer line by line into
 *                          pcbase..pcend (2048 bytes max, BTX 8/5), back out
 *                          of INCLUDE buffers when saving, check labels;
 *                          TRUE only if clean and no error was continued
 *   0x009f6  rdsyntx  128  read SYNTAX.DAT: 952 syntax bytes and 412 bytes
 *                          of offsets into the fldmap area; pcbase follows
 *   0x00a76  wrttnk   304  write the .TNK: ldtnk.c's 128-byte header (part
 *                          choices at 2, special items at 7, length at
 *                          16/17, checksum at 18, version 1 at 19), code
 *
 * NAMES.  preserr (ptokinp.c), pcontin (plabfix.c); authmnu, parsprg,
 * rdsyntx, wrttnk and pcontfl are authscr.c's names for them.  COINED:
 * prsok 0x36488 (the parse is still good), prswarn 0x3648c (an error was
 * continued past), prsline 0x3648e (the line being compiled).
 *
 * FILE.  Ends at 0xba6: its literals end at 0x30c1b, and the terrain
 * editor's tables at 0x30c1c..0x30ce1 (read from 0xf00, 0x10ec, 0x19a0,
 * 0x282e ...) come before terscr's own literals at 0x30ce2.
 *
 * SPELLING.  `!= (UWORD) 412' at 0xa62: cmp.w where -K makes the 952 one
 * cmpi.w; -@usizeof exempts an unsigned immediate.  Probably a sizeof in
 * the original; this is the only spelling found.
 *
 * FLAGS: c068 -s; c168 base plus -K -1 -@notcc -@usizeof -V -@bconst;
 * as68 -j -k -q -r -m -g (-q and -r needed).
 */
#include "portab.h"

EXTERN VOID authmnu();			/* 0x00074 -- authscr.c */
EXTERN VOID txtprt();			/* 0x03a9c */
EXTERN VOID txtmsg();			/* 0x03b02 */
EXTERN VOID txtnopg();			/* 0x03c48 */
EXTERN WORD pstmt();			/* 0x07d22 -- pline.c */
EXTERN VOID dlgdraw();			/* 0x0d4b4 */
EXTERN WORD dlgrun();			/* 0x0d530 */
EXTERN VOID DLItem();			/* 0x0d890 */
EXTERN VOID edcopy();			/* 0x10852 */
EXTERN WORD edbufno();			/* 0x10a98 */
EXTERN VOID edsel();			/* 0x10ac2 */
EXTERN WORD ednextp();			/* 0x10d72 */
EXTERN VOID edmark();			/* 0x10fc6 */
EXTERN WORD chklbls();			/* 0x2d87c -- parsinit.c */
EXTERN WORD ptokinp();			/* 0x2db40 -- ptokinp.c */
EXTERN VOID btx_text();			/* 0x2dd10 */
EXTERN WORD Fread();			/* 0x2f7c6 */
EXTERN WORD Fwrite();			/* 0x2f7e8 */
EXTERN WORD strlen();			/* 0x2fd64 */
EXTERN VOID memmove_src2dest();		/* 0x30894 */
EXTERN VOID memset();			/* 0x308d4 -- memset(p, n, c) */

EXTERN BYTE prsok;			/* 0x36488 -- COINED */
EXTERN BYTE pcontfl;			/* 0x3648a -- authscr.c's name */
EXTERN BYTE prswarn;			/* 0x3648c -- COINED */
EXTERN BYTE *prsline;			/* 0x3648e -- COINED */
EXTERN BYTE cybpart[];			/* 0x38f6f */
EXTERN BYTE cybspcl[];			/* 0x38f74 */
EXTERN BYTE *pcend;			/* 0x390ae */
EXTERN UBYTE *synbuf;			/* 0x39138 */
EXTERN WORD *synidx;			/* 0x3913c */
EXTERN BYTE fldmap[][64];		/* 0x39f0e */
EXTERN BYTE *pcbase;			/* 0x3afec */

VOID preserr(code, quiet, str)
WORD code;
BYTE quiet;
BYTE *str;
{
	WORD k;
	BYTE buf[160];
	BYTE *s;

	if (str)
		s = str;
	else
		s = prsline;
	if (prswarn)
		txtprt("\n");
	btx_text(8, code, buf);
	txtprt(buf, s, prsline);
	if (quiet) {
		prsok = 0;
		return;
	}
	DLItem(3, 24);
	DLItem(4, 24);
	DLItem(3, 39, "Continue");
	DLItem(4, 39, "Cancel");
	while (!(k = dlgrun(0L, 0L)))
		authmnu();
	txtnopg();
	if (k == 4)
		pcontfl = prsok = 0;
	else
		prswarn = -1;
	DLItem(3, 16);
	DLItem(4, 16);
	DLItem(3, 39, "ECM");
	DLItem(4, 39, "Design");
	dlgdraw(0);
}

BYTE pcontin()
{
	return (pcontfl);
}

BYTE parsprg(save)
BYTE save;
{
	WORD n;
	WORD len;
	WORD toks[80];
	BYTE line[160];

	prsline = line;
	edsel(0);
	edmark(0);
	pcend = pcbase;
	prsok = pcontfl = (BYTE) -1;
	prswarn = 0;
	while (prsok) {
		edcopy(line, 159);
		n = ptokinp(line, strlen(line), toks);
		if (n > 0) {
			toks[n] = 0;
			len = pstmt(toks, pcend);
			if (len < 0) {
				prsok = 0;
				break;
			}
			pcend += len;
			if (pcend > pcbase + 2048) {
				txtmsg(8, 5);
				return (0);
			}
		}
		if (!ednextp()) {
			if (save && edbufno()) {
				edsel(0);
				if (!ednextp()) {
					break;
				}
			} else
				break;
		}
	}
	if (prsok)
		chklbls();
	edsel(0);
	if (prsok && !prswarn)
		edmark(0);
	return (prsok && prswarn == 0);
}

BYTE rdsyntx(fd)
WORD fd;
{
	synbuf = fldmap;
	synidx = synbuf + 952;
	pcbase = (BYTE *) synidx + 412;
	if (Fread(fd, synbuf, 952) != 952)
		return (0);
	if (Fread(fd, synidx, 412) != (UWORD) 412)
		return (0);
	return ((BYTE) -1);
}

BYTE wrttnk(fh)
WORD fh;
{
	WORD len;
	WORD cksum;
	WORD i;
	BYTE hdr[128];
	BYTE *p;

	memset(hdr, 128, 0);
	memmove_src2dest(cybpart, hdr + 2L, 5);
	memmove_src2dest(cybspcl, hdr + 7L, 9);
	len = (WORD) (pcend - pcbase) + 128;
	hdr[16] = len;
	hdr[17] = len >> 8;
	hdr[19] = 1;
	for (i = cksum = 0, p = hdr; i < 128; i++)
		cksum += *p++;
	len -= 128;
	for (i = 0, p = pcbase; i < len; i++)
		cksum += *p++;
	hdr[18] = -cksum;
	if (Fwrite(fh, hdr, 128) != 128 || Fwrite(fh, pcbase, len) != len)
		return (0);
	return ((BYTE) -1);
}
