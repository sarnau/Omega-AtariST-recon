/*
 * SIMSTRT.C - set the battle up and load everything it needs, at 0x1e692.
 *
 * One function, 1444 bytes, one link a6,#-114 frame and no tail gap.  It is
 * the routine optinit.c records as "the battle-screen setup" and clrtnks.c
 * as "the 1444-byte simulation loader": it paints the battle screen, builds
 * the battlefield file name, loads the map through ldfld() and then walks
 * the roster loading one .TNK per tank.  It returns (BYTE) -1 when every
 * tank is in place and FALSE on any failure, and every failure arm has
 * already told the player why.
 *
 * THE ARGUMENT selects which of the two entry paths is running, and both
 * callers are in this round:
 *   0x1ecac  passes its own flag as `? 2 : 1' -- the battle simulation.
 *   0x1efd2  zeroes strty[0], strty[1], strtx[0] and strtx[1] and passes 0
 *            -- the clearance evaluation.  Zeroing the start squares is
 *            what the two `if (strty[n])' guards below are for.
 * So 0 is CLEARANCE EVALUATION, 1 is a plain BATTLE SIMULATION and 2 is a
 * simulation that must also load NEW_SYN.DAT and the tested tank's symbol
 * table before the tanks themselves.
 *
 * THE TWO PATHS differ in three places.  The banner and the file name: the
 * evaluation takes the battlefield straight out of fldname with the "FL"
 * extension and prints "Battlefield  : %s", while the simulation puts the
 * field beside the .SIM it came from -- getdir()/fs_replace_filename() --
 * with "FLD", and prints the O.S.I. identifier simid() builds.  ldfld() is
 * then given disk 1 (the operations disk) for the evaluation and 2 (the
 * user's ID disc) for the simulation.  And inside the roster loop the
 * evaluation labels tank 0 "Employee Tank" and the rest "O.S.I. Tank  ",
 * takes the O.S.I. tanks off the operations disk under a "TN" extension
 * rather than the player's "TNK", and insists that the employee's own tank
 * carry a .SYM file beside it -- a tank with no symbol table was not
 * designed by a user, so the evaluation refuses it.
 *
 * THE SPARE COMPARE at the end.  The loop can only leave with tnkfnd equal
 * to numtank, so the `if (tnkfnd >= numtank) return;' in front of the
 * complaint is dead as written.  It is in the original all the same -- an
 * inverted blt to the complaint with the success return falling out in
 * front of it -- and the complaint is clrtnks.c's recorded caller, so the
 * arm has to stay.
 *
 * NAMES.  Eleven are coined here; the rest are committed.
 *   simstrt  0x1e692  this function.
 *   txtopen  0x3750   opens the scrolling text pane: five words into the
 *                     block at 0x364cc, and the two "already at the bottom"
 *                     counters cleared.  0x37bc in the same module opens or
 *                     closes a log file with Fcreate/Fclose, so the pane is
 *                     a console, not a dialog.
 *   txtprt   0x3a9c   its printf: sprintf through "%r" (0x30f1c, doprint's
 *                     recursion directive, exactly as prnt.c uses it) into a
 *                     320-byte buffer, with Error("String too long %d/%d")
 *                     at 0x30f20 behind it.
 *   txtnopg  0x3c48   clears the pane's line counter at 0x364da, the word
 *                     txtopen also clears -- the "do not stop for a page
 *                     break" reset.  The twenty blank lines at the top of
 *                     this function are printed with it after every one.
 *   rdsym    0x1e158  the .SYM reader: two header bytes into numlbl and
 *                     numvar, then (numvar + 1) * 2 bytes at 0x3914a and
 *                     (numlbl + numvar) * 14 bytes into symtab.
 *   ldtnk    0x1e1fc  the .TNK loader -- the sibling of rdtnk at 0x1e4b2,
 *                    which reads into a block the arena already laid out,
 *                    where this one appends.  It indexes tnkptr as an array of
 *                     pointers with tnkfnd and complains "Out of memory"
 *                     "for loading tanks." when the next tank would run
 *                     past mempool + 15360 + 16.
 *   tnkfnd   0x36f2a  the roster index this loop walks; clrtnks.c already
 *                     describes it as "the tanks it found".
 *   mempool   0x390b2  the base of the big work buffer.
 *   tnkptr   0x39230  where the next tank's code goes.  ldtnk reads it as
 *                     an array of longs, but nothing here touches more than
 *                     the first element, so it is declared as one pointer.
 *   symtab   0x390a4  the symbol table rdsym fills, fourteen bytes an entry.
 *   numlbl   0x392da / numvar 0x39276 -- the two counts in the .SYM header.
 *
 * TWO CORRECTIONS to what was recorded from the outside.  optinit.c says
 * this function does "fillrec, drawbox" between the second Tdraw and
 * scrflip; the call there is 0x237a8, which teamsel.c and simset.c both
 * declare as mnubar, and it is mnubar(4, 0, 1, 2, 3) -- the battle screen's
 * five-item menu bar.  There is no fillrec and no drawbox in the function.
 * And 0x2eee0 is getdir, path.c's first function, not a routine called
 * "path"; 0x2e5c4 is fs_replace_filename, whose Alcyon symbol is _fs_repl.
 *
 * Flags: the region's base set plus c068 -c (fixed is a byte at the odd
 * frame offset -113), -W (the (BYTE) -1 arguments keep their ext.w), -1
 * (the (BYTE) -1 return is a bare move.b), -Q (the `? 2 : 1' handed to
 * ldfld is worked out in d0 and pushed once), -M (the Fopen result is
 * stored and then tested in the register: move.w d0,-2(a6) / tst.w d0) and
 * -P (numvar is promoted in the scratch register d3, not in a temporary --
 * rdsym at 0x1e158 renders the same sum the same way).  -P also reaches the
 * word-to-long row, which is why both pointer bumps are written 1024L: with
 * a plain int 1024 the constant would go through d3 too and the original's
 * add.l #1024,d0 would become move.w #1024,d3 / ext.l d3 / add.l d3,d0.
 */
#include "portab.h"

EXTERN VOID setshow();			/* 0x29eca -- pick the drawn page */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID mnubar();			/* 0x237a8 -- build the menu bar (varargs) */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID txtopen();			/* 0x3750 -- open the scrolling text pane */
EXTERN VOID txtprt();			/* 0x3a9c -- its printf, through "%r" */
EXTERN VOID txtnopg();			/* 0x3c48 -- reset its page-break counter */
EXTERN VOID simid();			/* 0x1e5b0 -- the OSI-nn-....-nnnn title */
EXTERN VOID getdir();			/* 0x2eee0 -- the directory part of a path */
EXTERN VOID fs_replace_filename();	/* 0x2e5c4 */
EXTERN VOID addext();			/* 0x2fb44 */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID optinit();			/* 0x2026a -- reset the display options */
EXTERN BYTE ldfld();			/* 0x21d66 -- load the battlefield */
EXTERN VOID optset();			/* 0x202f4 -- set or clear option bits */
EXTERN VOID fldset();			/* 0x208b6 -- set one square's terrain */
EXTERN VOID fileproc();			/* 0x2cc86 -- the file walker */
EXTERN BOOLEAN rdnsyn();		/* 0x2c996 -- NEW_SYN.DAT reader */
EXTERN BOOLEAN fileact();		/* 0x2caec */
EXTERN BOOLEAN rdsym();			/* 0x1e158 -- .SYM reader */
EXTERN BOOLEAN ldtnk();			/* 0x1e1fc -- .TNK reader */
EXTERN VOID beep();			/* 0x2cfac */
EXTERN VOID kbwait();			/* 0x15792 -- drain, wait for a stroke, drain */
EXTERN WORD Fopen();			/* 0x2f744, GEMDOS Fopen */
EXTERN VOID Fclose();			/* 0x2f80a, GEMDOS Fclose */
EXTERN VOID msgwait();			/* 0x23b68 -- msgbox plus kbwait */
EXTERN VOID clrtnks();			/* 0x2029e -- take every tank off the map */

EXTERN BYTE fldname[];			/* 0x3902a -- the battlefield's name */
EXTERN BYTE simname[];			/* 0x38eb2, the loaded design's file name */
EXTERN BYTE tanknam[][9];		/* 0x38f94, the roster */
EXTERN BYTE numtank;			/* 0x38f90, entries in the roster */
EXTERN BYTE strty[];			/* 0x39033 -- the two teams' start rows */
EXTERN BYTE strtx[];			/* 0x39035 -- and their start columns */
EXTERN WORD prtkind;			/* 0x38f8e, which report is being printed */
EXTERN WORD tnkfnd;			/* 0x36f2a, tanks located so far */
EXTERN LONG mempool;			/* 0x390b2, the big work buffer */
EXTERN struct tnkrec *tnkptr[];		/* 0x39230, where the next tank's code goes */
EXTERN BYTE *nsyndat;			/* 0x39146, the NEW_SYN.DAT image */
EXTERN BYTE *symtab;			/* 0x390a4, the tested tank's symbol table */
EXTERN BYTE numlbl;			/* 0x392da, labels in it */
EXTERN BYTE numvar;			/* 0x39276, variables in it */

BYTE simstrt(kind)
BYTE kind;
{
	WORD	i;
	BYTE	fname[80];
	BYTE	id[30];
	BYTE	fixed;

	setshow(0);
	Tdraw(8000, 8000, 0, 41);
	Tdraw(8000, 8000, 2, 0);
	mnubar(4, 0, 1, 2, 3);
	scrflip();
	txtopen(8014, 8008, 20, 36, 1);
	for (i = 0; i < 20; i++) {
		txtprt("\n");
		txtnopg();
	}
	if (kind) {
		simid(id);
		txtprt("         BATTLE SIMULATION\n");
		txtprt("   %s\n\n", id);
		txtprt("Loading %s..", fldname);
		getdir(simname, fname);
		fs_replace_filename(fname, fldname);
		addext(fname, "FLD", (BYTE) -1);
	} else {
		txtprt("       CLEARANCE EVALUATION\n\n");
		txtprt("Battlefield  : %s", fldname);
		strcpy(fname, fldname);
		addext(fname, "FL", (BYTE) -1);
	}
	optinit();
	if (!ldfld(kind ? 2 : 1, fname))
		return (FALSE);
	optset(1, (BYTE) -1);
	if (strty[0])
		fldset(strty[0], strtx[0], 83);
	if (strty[1])
		fldset(strty[1], strtx[1], 83);
	optset(1, 0);
	txtprt("\n");
	tnkptr[0] = (struct tnkrec *) (mempool + 1024L);
	if (kind == 2) {
		nsyndat = (BYTE *) tnkptr[0];
		fileproc(1, "NEW_SYN.DAT", 0, rdnsyn);
		symtab = nsyndat + 1024L;
		getdir(simname, fname);
		fs_replace_filename(fname, tanknam[0]);
		addext(fname, "SYM", (BYTE) -1);
		if (!fileact(2, fname, 0, rdsym, 0)) {
			txtprt("\nThe cybertank to be tested is not one authorized by the current employee.  ");
			txtprt("Please authorize the cybertank to be tested.");
			beep();
			kbwait();
			return (FALSE);
		}
		tnkptr[0] = (struct tnkrec *) ((numlbl + numvar) * 14L + symtab);
	}
	for (tnkfnd = 0; tnkfnd < numtank; tnkfnd++) {
		getdir(simname, fname);
		fs_replace_filename(fname, tanknam[tnkfnd]);
		addext(fname, "TNK", (BYTE) -1);
		fixed = 0;
		if (kind) {
			txtprt("Loading %s..", tanknam[tnkfnd]);
		} else {
			txtprt("%s: %s", tnkfnd ? "O.S.I. Tank  " : "Employee Tank",
			       tanknam[tnkfnd]);
			if (tnkfnd) {
				strcpy(fname, tanknam[tnkfnd]);
				addext(fname, "TN", (BYTE) -1);
				fixed = (BYTE) -1;
			}
		}
		if (fixed) {
			fileproc(1, fname, 0, ldtnk);
		} else if (!fileact(2, fname, 0, ldtnk, (BYTE) -1))
			return (FALSE);
		if (!kind && !tnkfnd) {
			addext(fname, "SYM", (BYTE) -1);
			if ((i = Fopen(fname, 0)) < 0) {
				msgwait("Not a user", "designed tank.", 0L,
					"Any stroke to cancel.");
				return (FALSE);
			}
			Fclose(i);
		}
		txtprt("\n");
	}
	if (tnkfnd >= numtank)
		return ((BYTE) -1);
	txtprt("\nOne or more tanks were not located on the ID Disc.  ");
	txtprt("The battlefield map and all tanks must be on the same disc ");
	txtprt("in order to run a simulation.\n");
	beep();
	kbwait();
	prtkind = 0;
	clrtnks();
	return (FALSE);
}
