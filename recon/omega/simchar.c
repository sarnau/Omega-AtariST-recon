/*
 * SIMCHAR.C - the battle screens' key handler and idle step, at
 * 0x056f0..0x05a5a (874 bytes), and 66 bytes of .data at 0x31152.
 * Two link a6 frames, no tail gap.
 *
 *   0x056f0  simchar  582  the dialog key procedure (dlgadd type 7, 0x4fda)
 *   0x05936  simidle  292  the dialog idle step (dlgrun(0L, simidle), 0x50ae)
 *
 * simchar: the fifteen keys "1234567890!@#$%" pick tank 0..14; a letter
 * goes to the tank programs through setkey(toupper(key)); - _ and key 262
 * select the previous tank (wrapping), = + and 258 the next; < , 259 and
 * > . 257 page the variable pane through pgstep(4)/pgstep(3); space
 * single-steps in simmode 3 and toggles run/step in simmode 1.
 *
 * simidle: while simrun, one simexec() pass (tracing in simmode 3); when
 * simover() says the battle ended, endbatl(), the 0..99 battle counter,
 * simval(3), a panel redraw, the .SIM saved through wrtsim when prtkind is
 * 4 outside the test run, and then either the next battle (rstbatl,
 * drwdisp) or the end: nxtscr 17 in the evaluation, otherwise "Simulation
 * Completed" and simrun/simstep cleared.  It always redraws the panel and
 * blinks the map when option 2 is on; returns TRUE until nxtscr is set.
 *
 * NAMES.  simchar and simidle are runsim.c's coinages, adopted (simkey is
 * simctl.c's 0x392b8).  Ghidra leads: SIM_keyboard_handler,
 * SIM_dialog_idle.
 *
 * FLAGS: the base plus c168 -W (ext.w on each (BYTE) -1 return), -K
 * (cmpi #15 after the memchr store), -@bconst (move.b #0 for
 * `simrun = simstep = 0') and -@reldefer (curtank < numtank - 1).
 * Drop-one: -W 265 mismatches, -K 1, -@bconst 1, -@reldefer 4; -Q inert.
 * Conflicts: with -1 simchar loses its ext.w (265), which pgstep.c needs;
 * rdscan.c breaks under -K (1) and under -W without -1 (57).  simidle
 * alone builds under either neighbour's line (it needs only -@bconst).
 */
#include "portab.h"

EXTERN VOID txtwipe();			/* 0x38e4 */
EXTERN BYTE pgstep();			/* 0x5636 */
EXTERN VOID statdrw();			/* 0x6024 */
EXTERN VOID rstbatl();			/* 0x6632 */
EXTERN VOID simexec();			/* 0x1c496 */
EXTERN VOID setkey();			/* 0x1c700 */
EXTERN VOID picktnk();			/* 0x1c712 */
EXTERN BOOLEAN simover();		/* 0x1c754 */
EXTERN VOID endbatl();			/* 0x1c7a4 */
EXTERN WORD simval();			/* 0x1c8e6 */
EXTERN WORD optchk();			/* 0x202ac */
EXTERN VOID drwdisp();			/* 0x2167c */
EXTERN VOID mapblnk();			/* 0x22066 */
EXTERN VOID msgwait();			/* 0x23b68 */
EXTERN BOOLEAN wrtsim();		/* 0x2c9c8 */
EXTERN BOOLEAN fileact();		/* 0x2caec */
EXTERN WORD isalpha();			/* 0x2f3e0 */
EXTERN WORD toupper();			/* 0x2f494 */
EXTERN WORD memchr();			/* 0x308fe */

EXTERN BYTE simname[];			/* 0x38eb2 */
EXTERN BYTE simrun;			/* 0x38f18 */
EXTERN BYTE simstep;			/* 0x38f1c */
EXTERN WORD prtkind;			/* 0x38f8e */
EXTERN BYTE numtank;			/* 0x38f90 */
EXTERN WORD nxtscr;			/* 0x390bc */
EXTERN BYTE curtank;			/* 0x390da */
EXTERN WORD batlcur;			/* 0x39134 */
EXTERN WORD batltot;			/* 0x39140 */
EXTERN WORD simmode;			/* 0x3927a */
EXTERN WORD varpage;			/* 0x39f0c */

WORD simchar(dlg, key)
WORD dlg;
WORD key;
{
	WORD	n;

	if ((n = memchr("1234567890!@#$%", 15, key)) < 15) {
		picktnk(n);
		statdrw();
		if (!varpage)
			txtwipe();
		return ((BYTE) -1);
	} else if (isalpha(key)) {
		setkey(toupper(key));
		return ((BYTE) -1);
	} else if (key == '-' || key == '_' || key == 262) {
		if (curtank > 0)
			n = curtank - 1;
		else
			n = numtank - 1;
		picktnk(n);
		statdrw();
		if (!varpage)
			txtwipe();
		return ((BYTE) -1);
	} else if (key == '=' || key == '+' || key == 258) {
		if (curtank < numtank - 1)
			n = curtank + 1;
		else
			n = 0;
		picktnk(n);
		statdrw();
		if (!varpage)
			txtwipe();
		return ((BYTE) -1);
	} else if (key == '<' || key == ',' || key == 259) {
		if (pgstep(4))
			return ((BYTE) -1);
	} else if (key == '>' || key == '.' || key == 257) {
		if (pgstep(3))
			return ((BYTE) -1);
	} else if (key == ' ') {
		if (simmode == 3) {
			if (simstep) {
				simrun = (BYTE) -1;
				return ((BYTE) -1);
			}
		} else if (simmode == 1) {
			if (simrun) {
				simrun = 0;
				simstep = (BYTE) -1;
				return ((BYTE) -1);
			} else if (simstep) {
				simrun = (BYTE) -1;
				simstep = 0;
				return ((BYTE) -1);
			}
		}
	}
	return (0);
}

WORD simidle()
{
	if (simrun) {
		simexec(simmode == 3);
		if (simover()) {
			endbatl();
			if (batlcur < 99)
				batlcur++;
			else
				batlcur = 0;
			simval(3);
			statdrw();
			if (prtkind == 4 && simmode != 3)
				fileact(2, simname, 4, wrtsim, 0);
			if (batlcur >= batltot) {
				if (simmode == 2)
					nxtscr = 17;
				else {
					msgwait("Simulation Completed", 0L,
						"Press any key to", "continue.");
					simrun = simstep = 0;
				}
			} else {
				rstbatl();
				drwdisp();
			}
		}
	}
	statdrw();
	if (optchk(2))
		mapblnk();
	return (nxtscr ? 0 : -1);
}

