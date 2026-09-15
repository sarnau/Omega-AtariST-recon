#include "portab.h"

EXTERN VOID Tmouse();			/* 0x17970 */
EXTERN VOID edsel();			/* 0x10ac2 */
EXTERN BOOLEAN fileact();		/* 0x2caec */
EXTERN BOOLEAN wrtdsn();		/* 0x2c822 */

EXTERN BYTE simname[];			/* 0x38eb2 */
EXTERN BYTE edchg;			/* 0x390ba -- the design is modified */

VOID newsim()
{
	Tmouse(0, 3);
	edsel(0);
	if (fileact(2, simname, 4, wrtdsn, (BYTE)-1))
		edchg = FALSE;
}
