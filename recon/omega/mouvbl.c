#include "portab.h"

EXTERN VOID mourest();			/* 0x2b16c */
EXTERN VOID moudraw();			/* 0x2b886 */
EXTERN LONG shz200();			/* 0x2b02e */
EXTERN VOID idletim();			/* 0x15de8 */

EXTERN WORD gmhide;			/* 0x37016 */
EXTERN WORD gmdrawn;			/* 0x3733a */
EXTERN BYTE vblidle;			/* 0x3574c */
EXTERN BYTE iscolor;			/* 0x392a6 */
EXTERN BYTE ismono;			/* 0x38f8a */

VOID mouvbl()
{
	WORD n;

	if (!gmhide && gmdrawn > 0)
	{
		n = gmdrawn;
		gmdrawn = 1;
		mourest();
		moudraw();
		gmdrawn = n;
	}
	vblidle = -1;
	idletim(shz200());
	vblidle = 0;
}

WORD mouscrx(x)
WORD x;
{
	if (iscolor)
		return (x >> 1);
	else
		return (x);
}

WORD mouscry(y)
WORD y;
{
	if (ismono)
		return (y);
	else
		return (y >> 1);
}
