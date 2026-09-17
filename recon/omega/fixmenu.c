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
	mnuitms(MB_SETUP, STP_TANK, STP_POSITION, MA_DISABLE);
	mnuitem(MB_SETUP, STP_SAVE, MA_DISABLE);
	if (simcpu.tanknam[0][0] != 0 && simcpu.tanknam[1][0] != 0) {
		mnuitem(MB_SETUP, STP_TEAMS, MA_ENABLE);
		if (simcpu.fldname[0] != 0L) {
			mnuitem(MB_SETUP, STP_POSITION, MA_ENABLE);
			mnuitem(MB_SETUP, STP_SAVE, MA_ENABLE);
		}
	}
	if (curlist == SS_FILES && curfld == SS_OTHERS
	    && numtnk() == NTANK - 1)
		DLItem(SS_SELECT, DS_DISABLED);
	else
		DLItem(SS_SELECT, DC_DISABLED);
}
