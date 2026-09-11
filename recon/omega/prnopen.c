/*
 * PRNOPEN.C - start a printer report, at 0x23ea8.
 */
#include "portab.h"

EXTERN VOID prninit();

EXTERN BYTE *prttitl;
EXTERN BYTE prthdr;
EXTERN BYTE prnquit;
EXTERN WORD prtpage;
EXTERN WORD prnline;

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
