#include "portab.h"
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
	fillrec(8013, 8084, 8017, 8144, 1);
	ctrtext(8013, 8084, 60, 16, name);
}
