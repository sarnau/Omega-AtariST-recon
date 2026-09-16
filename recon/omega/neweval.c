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
	prtkind = 5;
	numtank = 2;
	getname(simname, name);
	strcpy(tanknam[0], name);
	switch (usrrec.ur_clr) {
	case 1:
	case 2:
		strcpy(tanknam[1], "DINKY");
		break;
	case 3:
		strcpy(tanknam[1], "BUSTER");
		break;
	case 4:
		strcpy(tanknam[1], "DUCKY");
		break;
	case 5:
		strcpy(tanknam[1], "INTREPID");
		break;
	case 6:
		strcpy(tanknam[1], "EIDOLON");
		break;
	case 7:
		strcpy(tanknam[1], "PANDA");
		break;
	case 8:
		strcpy(tanknam[1], "MIRAGE");
		break;
	case 9:
		strcpy(tanknam[1], "OGRE");
		break;
	}
	tkteams[0] = tkteams[1] = 0;
	switch (usrrec.ur_clr) {
	case 1:
		strcpy(fldname, "SMALL");
		break;
	case 2:
	case 3:
	case 4:
	case 5:
	case 7:
		strcpy(fldname, "HOUSTON");
		break;
	case 6:
	case 8:
	case 9:
		strcpy(fldname, "AUSTIN");
		break;
	}
	strty[0] = strty[1] = strtx[0] = strtx[1] = 0;
	if (!simstrt(0))
		return (FALSE);
	if (!crdok()) {
		msgwait("Not a user", "designed tank.", 0L,
			"Any stroke to cancel.");
		return (FALSE);
	}
	return ((BYTE) -1);
}
