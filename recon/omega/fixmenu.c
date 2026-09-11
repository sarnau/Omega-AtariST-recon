#include "portab.h"

EXTERN VOID MNItems();
EXTERN VOID MNItem();
EXTERN VOID DLItem();
EXTERN WORD tnkfree();

EXTERN BYTE tnknam[16][9];
EXTERN BYTE btlname[];
EXTERN WORD edscrn;
EXTERN WORD edmode;

VOID fixmenu()
{
	MNItems(2, 1, 3, 16);
	MNItem(2, 5, 16);
	if (tnknam[0][0] != 0 && tnknam[1][0] != 0) {
		MNItem(2, 2, 24);
		if (btlname[0] != 0L) {
			MNItem(2, 3, 24);
			MNItem(2, 5, 24);
		}
	}
	if (edscrn == 6 && edmode == 10 && tnkfree() == 14)
		DLItem(7, 16);
	else
		DLItem(7, 24);
}
