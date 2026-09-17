/*
 * PRNOPEN.C - start a printer report, at 0x23ea8.
 */
#include "portab.h"
#include "prnopen.h"
#include "strlib.h"

/*
 * The printer report's bss, 0x36fa8..0x36fb4, laid out here in the image's
 * order by c068 -G; prnclos.c through prtline.c read it through prnopen.h.
 */
BYTE *prttitl;			/* 0x36fa8 -- the report's title */
BYTE prthdr;			/* 0x36fac -- print a running head */
BYTE prnquit;			/* 0x36fae */
WORD prtpage;			/* 0x36fb0 -- page number, 0 on the first */
WORD prnline;			/* 0x36fb2 -- line within the page */

VOID prnopen(hdr, titl)
BYTE hdr;
BYTE *titl;
{
	prninit();
	prnline = prtpage = 0;
	prthdr = hdr;
	prttitl = titl;
	prnquit = FALSE;
}
