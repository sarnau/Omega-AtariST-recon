#include "portab.h"

EXTERN VOID Tsetmap();			/* 0x15fe6 */
EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID setshow();			/* 0x29eca */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID TPallette();			/* 0x17a80 */
EXTERN VOID Tfree();			/* 0x167f4 */

EXTERN BYTE credmap[];			/* 0x35812 */

VOID credits()
{
	Tsetmap(credmap);
	TLoad(0, "credits", 0);
	setshow(0);
	Tdraw(8000, 8000, 0, 1);
	TPallette(0, 0, (BYTE)-1, 0);
	Tfree(0);
}
