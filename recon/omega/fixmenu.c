#include "portab.h"

EXTERN VOID mnuitms();			/* 0x22778 -- the range form */
EXTERN VOID mnuitem();			/* 0x2271a, as teamsel.c names it */
EXTERN VOID DLItem();
EXTERN WORD tnkfree();

EXTERN BYTE tnknam[16][9];
EXTERN BYTE btlname[];
EXTERN WORD edscrn;
EXTERN WORD edmode;

VOID fixmenu()
{
	mnuitms(2, 1, 3, 16);
	mnuitem(2, 5, 16);
	if (tnknam[0][0] != 0 && tnknam[1][0] != 0) {
		mnuitem(2, 2, 24);
		if (btlname[0] != 0L) {
			mnuitem(2, 3, 24);
			mnuitem(2, 5, 24);
		}
	}
	if (edscrn == 6 && edmode == 10 && tnkfree() == 14)
		DLItem(7, 16);
	else
		DLItem(7, 24);
}
