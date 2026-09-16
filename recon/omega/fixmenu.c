#include "portab.h"
#include "commons.h"
#include "dialog.h"
#include "dlgpoll.h"
#include "fixmenu.h"
#include "menu.h"
#include "mnuitem.h"
#include "mnuitms.h"
#include "numtnk.h"
#include "simset.h"

VOID fixmenu()
{
	mnuitms(2, 1, 3, MA_DISABLE);
	mnuitem(2, 5, MA_DISABLE);
	if (simcpu.tanknam[0][0] != 0 && simcpu.tanknam[1][0] != 0) {
		mnuitem(2, 2, MA_ENABLE);
		if (simcpu.fldname[0] != 0L) {
			mnuitem(2, 3, MA_ENABLE);
			mnuitem(2, 5, MA_ENABLE);
		}
	}
	if (curlist == SS_FILES && curfld == SS_OTHERS
	    && numtnk() == NTANK - 1)
		DLItem(SS_SELECT, DS_DISABLED);
	else
		DLItem(SS_SELECT, DC_DISABLED);
}
