#include "portab.h"
#include "menu.h"

EXTERN VOID mnuitms();			/* 0x22778 -- the range form */
EXTERN VOID mnuitem();			/* 0x2271a, as teamsel.c names it */
EXTERN VOID DLItem();			/* 0x0d890 */
EXTERN WORD numtnk();			/* 0x252e6 */

EXTERN BYTE tanknam[16][9];			/* 0x38f94 */
EXTERN BYTE fldname[];			/* 0x3902a */
EXTERN WORD curlist;			/* 0x390c6 */
EXTERN WORD curfld;			/* 0x36fb6 */

VOID fixmenu()
{
	mnuitms(2, 1, 3, MA_DISABLE);
	mnuitem(2, 5, MA_DISABLE);
	if (tanknam[0][0] != 0 && tanknam[1][0] != 0) {
		mnuitem(2, 2, MA_ENABLE);
		if (fldname[0] != 0L) {
			mnuitem(2, 3, MA_ENABLE);
			mnuitem(2, 5, MA_ENABLE);
		}
	}
	if (curlist == 6 && curfld == 10 && numtnk() == 14)
		DLItem(7, 16);
	else
		DLItem(7, 24);
}
