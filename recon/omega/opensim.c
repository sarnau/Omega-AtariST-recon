/*
 * OPENSIM.C - open a saved simulation and run it, at 0x1ec36.
 *
 * 130 bytes, one link a6,#-80 frame, no tail gap: 0x1ec34 is the rts of the
 * 1444-byte battle/simulation loader at 0x1e692 and 0x1ecb8 is the next link.
 *
 * Five statements, and the first three are prnsim()'s first three verbatim:
 * the Open selector on the "SIM" extension (0x333ce), the chosen name copied
 * into simname, prtkind set to 4 (a simulation), and the 272-byte image read
 * straight into simcpu through fileact()'s read callback rdsim2 at 0x1e130 --
 * the same (2, name, 0, rdsim2, (BYTE) -1) argument list loadsim.c, ldfld.c
 * and prnsim.c all use.  Note fileact() is handed simname, not the local
 * buffer: the strcpy comes first and the copy is what gets opened.  Either
 * failure returns FALSE without touching the screen.
 *
 * THE PARAMETER decides how the loader is entered.  simstrt() reads its own
 * argument as a BYTE at fp+9 and takes three values: 0 prints "       CLEAR
 * ANCE EVALUATION\n\n" (0x33208), non-zero prints "         BATTLE SIMULATIO
 * N\n" (0x331d2), and 2 additionally reads NEW_SYN.DAT (0x3323e) and the tank's
 * ".SYM" file (0x3324a) through fileproc/fileact, failing with "\nThe cybertank
 * to be tested is not one authorized by the current employee.  " (0x3324e).
 * A .SYM is the symbol table the cybertank compiler writes, so 2 is the run
 * that can be single-stepped and 1 the plain one -- hence the parameter's name.
 *
 * TWO CALLERS, both in the operations-menu handler at 0x1f424, which turns
 * mnubar()'s title/item word into a value for nxtscr (0x390bc):
 *   0x1f4fc  menu 3 (the Simulation menu: its other items run 0x1f268 on
 *            "SIP" and prnsim, and its alerts name "SIM" and "SIP") calls
 *            opensim(0) and sets nxtscr to 13, or -1 if it returns FALSE.
 *   0x1f5e0  menu 4 (the cybertank menu: its alert names "TNK") calls
 *            opensim((BYTE) -1) and sets nxtscr to 11, or -1 on FALSE.
 * So the plain Simulation menu runs simstrt(1) and the cybertank menu runs
 * simstrt(2), the debug run.  Both callers push the argument with the same
 * `move.b #-1,d0 / ext.w d0' the (BYTE) -1 here produces.
 *
 * Names coined here, with the evidence:
 *   opensim 0x1ec36  this function.  It is the Open half of the .SIM family
 *                    already committed -- loadsim 0x24fb4, savesim 0x2c9f0,
 *                    newsim, prnsim, rdsim, rdsim2, wrtsim, simid -- and the
 *                    one that runs the selector rather than being handed a
 *                    name.  Round L's reconstruction of 0x1f424 proposed the
 *                    same name from the call site; the bytes confirm it.
 *   debug            the parameter, from the .SYM load simstrt(2) performs.
 *   simstrt  0x1e692  PROVISIONAL, and declared here only as an EXTERN: that
 *                    function is another agent's target this round and has no
 *                    committed name (optinit.c and clrtnks.c both refer to it
 *                    by address only).  Whatever it is finally called, this
 *                    module's EXTERN should be renamed to match -- the name
 *                    is not attested by anything in the image.
 * selopen (0x15428), rdsim2 (0x1e130), fileact (0x2caec), strcpy, prtkind and
 * simname are all committed; prnsim.c names every one of them.
 *
 * Flags: the round baseline plus two.
 *   -W  the (BYTE) -1 keeps its `move.b #-1,d0 / ext.w d0'; -b alone drops the
 *       ext.w.  teamsel.c, savesim.c and prnsim.c need it for the same cast.
 *   -Q  the ?: argument is worked out in d0 and pushed once after the join,
 *       instead of pushing from inside each arm.  Without it the two arms
 *       become `move.w #2,-(sp)' / `move.w #1,-(sp)' and the function is 128
 *       bytes instead of 130.
 */
#include "portab.h"

EXTERN BOOLEAN selopen();		/* 0x15428 -- the Open file selector */
EXTERN BOOLEAN fileact();		/* 0x2caec */
EXTERN BOOLEAN rdsim2();		/* 0x1e130 -- fileact's read callback */
EXTERN BOOLEAN simstrt();		/* 0x1e692 -- provisional name, see above */
EXTERN VOID strcpy();			/* 0x2fd3e */

EXTERN WORD prtkind;			/* 0x38f8e, which report is being printed */
EXTERN BYTE simname[];			/* 0x38eb2, the name the selector filled in */

BOOLEAN opensim(debug)
BYTE debug;
{
	BYTE fname[80];

	if (!selopen("SIM", fname))
		return (FALSE);
	strcpy(simname, fname);
	prtkind = 4;
	if (!fileact(2, simname, 0, rdsim2, (BYTE) -1))
		return (FALSE);
	return (simstrt(debug ? 2 : 1));
}
