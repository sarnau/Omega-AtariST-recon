/*
 * PRNOPEN.C - start a printer report, at 0x23ea8.
 */
#include "portab.h"

EXTERN VOID prninit();			/* 0x2fc82 */

EXTERN BYTE *prttitl;			/* 0x36fa8 */
EXTERN BYTE prthdr;			/* 0x36fac */
EXTERN BYTE prnquit;			/* 0x36fae */
EXTERN WORD prtpage;			/* 0x36fb0 */
EXTERN WORD prnline;			/* 0x36fb2 */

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
