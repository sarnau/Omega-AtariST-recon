#include "portab.h"

EXTERN WORD *drwaddr();

EXTERN UWORD nplanes;			/* words between plane-mates */
EXTERN UWORD linewds;			/* words per scan line */

VOID drwfill(rows, nbytes, value)
register WORD rows;
register WORD nbytes;
register WORD value;
{
	register WORD *p;
	register WORD *q;
	register WORD n;

	p = drwaddr();
	nbytes = nbytes >> 1;
	while (--rows >= 0)
	{
		q = p;
		n = nbytes;
		while (--n >= 0)
		{
			*p = value;
			p += nplanes;
		}
		p = q + linewds;
	}
}
