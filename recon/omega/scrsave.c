#include "portab.h"

EXTERN WORD cliptop;
EXTERN WORD cliplft;
EXTERN WORD clipbot;
EXTERN WORD cliprgt;

EXTERN WORD svtop;
EXTERN WORD svlft;
EXTERN WORD svbot;
EXTERN WORD svrgt;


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
