#include "portab.h"
#include "commons.h"
#include "kclick.h"
#include "scrsave.h"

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
