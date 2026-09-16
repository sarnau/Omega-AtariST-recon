#include "portab.h"

EXTERN WORD cliptop;			/* 0x39144 */
EXTERN WORD cliplft;			/* 0x38f86 */
EXTERN WORD clipbot;			/* 0x38f1e */
EXTERN WORD cliprgt;			/* 0x392a8 */

EXTERN WORD svtop;			/* 0x3735a */
EXTERN WORD svlft;			/* 0x37346 */
EXTERN WORD svbot;			/* 0x37132 */
EXTERN WORD svrgt;			/* 0x3733c */


VOID savrect()
{
	svtop = cliptop;
	svlft = cliplft;
	svbot = clipbot;
	svrgt = cliprgt;
}


VOID resrect()
{
	cliptop = svtop;
	cliplft = svlft;
	clipbot = svbot;
	cliprgt = svrgt;
}


WORD stuba()
{
	return (0);
}


VOID stubn()
{
}


WORD stubb()
{
	return (0);
}


WORD stubc()
{
	return (0);
}


WORD stubcl(p, q)
WORD *p;
WORD *q;
{
	*p = 0;
	*q = 0;
	return (0);
}
