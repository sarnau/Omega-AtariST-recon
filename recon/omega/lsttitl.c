#include "portab.h"

EXTERN VOID fsext();			/* 0x14f0c -- set the list pane's filter */
EXTERN VOID strcpy();
EXTERN VOID fillrec();
EXTERN VOID ctrtext();

VOID lsttitl(kind)
WORD kind;
{
	BYTE	name[14];

	if (kind == 11) {
		fsext("FLD");
		strcpy(name, "Battlefields");
	} else {
		fsext("TNK");
		strcpy(name, "Tank Files");
	}
	fillrec(8013, 8084, 8017, 8144, 1);
	ctrtext(8013, 8084, 60, 16, name);
}
