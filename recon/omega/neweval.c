#include "portab.h"

typedef struct {
	BYTE	ur_clr;			/* the clearance level, 1..10 */
	BYTE	ur_name[9];		/* the employee name, "Fred" */
	BYTE	ur_pass[10];		/* the password */
} USRREC;			/* the 20 bytes on the user ID disk */

EXTERN BOOLEAN selopen();		/* 0x15428 -- the Open file selector */
EXTERN VOID msgwait();			/* 0x23b68 */
EXTERN VOID getname();			/* 0x2ef2e, base name of a path */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN BOOLEAN simstrt();		/* 0x1e692 */
EXTERN BOOLEAN crdok();		/* 0x1ecb8 */

EXTERN USRREC usrrec;			/* 0x357ce -- omega.c */
EXTERN BYTE simname[];			/* 0x38eb2, the name the selector filled in */
EXTERN WORD prtkind;			/* 0x38f8e, which report is being printed */
EXTERN BYTE numtank;			/* 0x38f90, entries in the roster */
EXTERN BYTE tanknam[][9];		/* 0x38f94, the roster, [0] the primary */
EXTERN BYTE othname[][9];		/* 0x38f9d, the same rows from [1] on */
EXTERN BYTE tkteams[];			/* 0x3901b, the team owning each tank */
EXTERN BYTE fldname;			/* 0x3902a -- the battlefield's name */
EXTERN BYTE strty[];			/* 0x39033 */
EXTERN BYTE strtx[];			/* 0x39035 */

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
		strcpy(othname[0], "DINKY");
		break;
	case 3:
		strcpy(othname[0], "BUSTER");
		break;
	case 4:
		strcpy(othname[0], "DUCKY");
		break;
	case 5:
		strcpy(othname[0], "INTREPID");
		break;
	case 6:
		strcpy(othname[0], "EIDOLON");
		break;
	case 7:
		strcpy(othname[0], "PANDA");
		break;
	case 8:
		strcpy(othname[0], "MIRAGE");
		break;
	case 9:
		strcpy(othname[0], "OGRE");
		break;
	}
	tkteams[0] = tkteams[1] = 0;
	switch (usrrec.ur_clr) {
	case 1:
		strcpy(&fldname, "SMALL");
		break;
	case 2:
	case 3:
	case 4:
	case 5:
	case 7:
		strcpy(&fldname, "HOUSTON");
		break;
	case 6:
	case 8:
	case 9:
		strcpy(&fldname, "AUSTIN");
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
