#include "portab.h"
#include "coords.h"
#include "ctrtext.h"
#include "fillrec.h"
#include "lsttitl.h"
#include "simset.h"
#include "string.h"
#include "tnkpane.h"

VOID lsttitl(kind)
WORD kind;
{
	BYTE	name[14];

	if (kind == SS_FIELD) {
		fsext("FLD");
		strcpy(name, "Battlefields");
	} else {
		fsext("TNK");
		strcpy(name, "Tank Files");
	}
	fillrec(AT(13), AT(84), AT(17), AT(144), 1);
	ctrtext(AT(13), AT(84), 60, 16, name);
}
