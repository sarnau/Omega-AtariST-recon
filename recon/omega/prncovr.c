/*
 * PRTHEAD.C - the cover page of a printed report, at 0x24272.
 *
 * One function, 1020 bytes, one link a6 frame and no tail gap.  It is not the
 * head of a module: its string pool starts at 0x344ee, and the two words
 * directly below it, "%r" at 0x344e6 and "%s" at 0x344ea, belong to ctrline at
 * 0x241c2 -- so the printer's own module begins at or below there.
 *
 * ctrline(fmt, ...) sprintf's "%r" (doprnt's recursion) into an 80-column
 * buffer, shifts the text right by (90 - strlen)/2, blanks the gap and prints
 * it; skip(n) emits n blank lines; endpage() pads to the bottom of the sheet.
 * The report is cut by prtkind: 1 cybertank, 2 AI capsule, 3 battlefield,
 * 4 battle simulation.  Type 3 has no bracketed subtitle, which is why the
 * first switch has cases 1, 2 and 4 only.
 *
 * The pairs of literals are not shared: "> DEPARTMENT%15 CYBERTANK
 * ENGINEERING <" and "> PROJECT CODE%( %)%s <" each appear twice in the pool
 * (0x346b6/0x3472e and 0x346de/0x34756), so the two arms really do spell them
 * out separately.
 *
 * Flags: teamsel.c's set, less -W, plus -X.
 */
#include "portab.h"
#include "commons.h"
#include "ctrline.h"
#include "endpage.h"
#include "gtclear.h"
#include "omega.h"
#include "path.h"
#include "prncovr.h"
#include "prnopen.h"
#include "skip.h"
#include "string.h"
#include "user.h"

VOID prncovr()
{
	BYTE name[80];

	skip(2);
	ctrline("O R G A N I Z A T I O N");
	skip(2);
	ctrline("O F");
	skip(2);
	ctrline("S T R A T E G I C    I N T E L L I G E N C E");
	skip(8);
	if (!prtkind) {
		return;
	}
	switch (prtkind) {
	case PK_DESIGN:
		ctrline("[ CYBERTANK PROTOTYPE DESIGN ]");
		break;
	case PK_CAPSULE:
		ctrline("[ AI CAPSULE DESIGN ]");
		break;
	case PK_SIM:
		ctrline("[ CYBERTANK BATTLE SIMULATION RESULTS ]");
		break;
	}
	skip(8);
	ctrline("*****  *%6 *****  *****  *****  *****  *****  *****  *****  **** ");
	ctrline("*%6 *%6 *   *  *%6 *%8 *%4 *%8 *%4 *%6 *   *");
	ctrline("*%6 *%6 *****  *****  *****%4 *%4 ***%6 *%4 ***%4 *   *");
	ctrline("*%6 *%6 *   *%6 *%6 *%4 *%4 *%8 *%4 *%6 *   *");
	ctrline("*****  *****  *   *  *****  *****  *****  *%6 *****  *****  **** ");
	skip(16);
	ctrline(">%(-%)<", 48);
	getname(simname, name);
	switch (prtkind) {
	case PK_DESIGN:
		ctrline("> DEPARTMENT%15 CYBERTANK ENGINEERING <");
		ctrline("> PROJECT CODE%( %)%s <", 34 - strlen(prttitl), prttitl);
		ctrline("> CYBERTANK NAME%( %)%s <", 32 - strlen(name), name);
		ctrline("> CYBERTANK DESIGNER%( %)%s <", 28 - strlen(usrrec.ur_name), usrrec.ur_name);
		break;
	case PK_CAPSULE:
		ctrline("> DEPARTMENT%15 CYBERTANK ENGINEERING <");
		ctrline("> PROJECT CODE%( %)%s <", 34 - strlen(prttitl), prttitl);
		ctrline("> CAPSULE NAME%( %)%s <", 34 - strlen(name), name);
		ctrline("> CAPSULE DESIGNER%( %)%s <", 30 - strlen(usrrec.ur_name), usrrec.ur_name);
		break;
	case PK_FIELD:
		ctrline("> DEPARTMENT%12 CARTOGRAPHIC ENGINEERING <");
		ctrline("> BATTLEFIELD NAME%( %)%s <", 30 - strlen(name), name);
		ctrline("> CARTOGRAPHER%( %)%s <", 34 - strlen(usrrec.ur_name), usrrec.ur_name);
		break;
	case PK_SIM:
		ctrline("> DEPARTMENT%19 CYBERTANK WARFARE <");
		ctrline("> BATTLE CODE%6 %s <", prttitl);
		ctrline("> SIMULATION NAME%( %)%s <", 31 - strlen(name), name);
		ctrline("> SIMULATION DESIGNER%( %)%s <", 27 - strlen(usrrec.ur_name), usrrec.ur_name);
		ctrline("> SIMULATION BATTLEFIELD%( %)%s <", 24 - strlen(simcpu.fldname), simcpu.fldname);
		break;
	}
	ctrline("> SECURITY CLEARANCE%( %)%s <", 28 - strlen(gtclear()), gtclear());
	ctrline(">%(-%)<", 48);
	endpage();
}
