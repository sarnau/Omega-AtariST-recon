#include "portab.h"
#include "commons.h"
#include "crdok.h"
#include "filesel.h"
#include "msgwait.h"
#include "neweval.h"
#include "omega.h"
#include "path.h"
#include "simstrt.h"
#include "string.h"
#include "user.h"

BYTE neweval()
{
	BYTE	name[80];

	if (usrrec.ur_clr >= 10)
		return (FALSE);
	if (!selopen("TNK", name))
		return (FALSE);
	strcpy(simname, name);
	prtkind = PK_EVAL;
	simcpu.numtank = 2;
	getname(simname, name);
	strcpy(simcpu.tanknam[0], name);
	switch (usrrec.ur_clr) {
	case 1:
	case 2:
		strcpy(simcpu.tanknam[1], "DINKY");
		break;
	case 3:
		strcpy(simcpu.tanknam[1], "BUSTER");
		break;
	case 4:
		strcpy(simcpu.tanknam[1], "DUCKY");
		break;
	case 5:
		strcpy(simcpu.tanknam[1], "INTREPID");
		break;
	case 6:
		strcpy(simcpu.tanknam[1], "EIDOLON");
		break;
	case 7:
		strcpy(simcpu.tanknam[1], "PANDA");
		break;
	case 8:
		strcpy(simcpu.tanknam[1], "MIRAGE");
		break;
	case 9:
		strcpy(simcpu.tanknam[1], "OGRE");
		break;
	}
	simcpu.tkteams[0] = simcpu.tkteams[1] = TEAM_NONE;
	switch (usrrec.ur_clr) {
	case 1:
		strcpy(simcpu.fldname, "SMALL");
		break;
	case 2:
	case 3:
	case 4:
	case 5:
	case 7:
		strcpy(simcpu.fldname, "HOUSTON");
		break;
	case 6:
	case 8:
	case 9:
		strcpy(simcpu.fldname, "AUSTIN");
		break;
	}
	simcpu.strty[0] = simcpu.strty[1] = simcpu.strtx[0] = simcpu.strtx[1] = 0;
	if (!simstrt(0))
		return (FALSE);
	if (!crdok()) {
		msgwait("Not a user", "designed tank.", 0L,
			"Any stroke to cancel.");
		return (FALSE);
	}
	return ((BYTE) -1);
}
