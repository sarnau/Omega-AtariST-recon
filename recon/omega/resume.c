/*
 * RESUME.C - reopen a game that was saved in mid-battle, at 0x1f268.
 *
 * One function, 444 bytes, one link a6,#-80 frame and no tail gap: 0x1f266
 * is the rts of the saved-game reader at 0x1f016 and 0x1f424 is the link of
 * the operations menu, this module's only caller.
 *
 * It is the "Continue a Simulation" (0x33f46) and "Continue an Evaluation"
 * (0x33ee6) menu items, one function serving both.  The BYTE argument picks
 * which: TRUE runs the Open selector on "SIP" (0x33458), FALSE on "EIP"
 * (0x3345c), and the operations menu calls it exactly twice -- clr.w at
 * 0x1f484 and move.b #-1/ext.w at 0x1f51e.
 *
 * SIP AND EIP ARE THE IN-PROGRESS SAVES.  The banner drawn at 0x216e4 walks
 * the four-entry char * table at 0x3387c one word at a time -- "SIMULATION"
 * (0x338fe), "IN" (0x3390a), "PROGRESS" (0x3390e) -- and substitutes entry
 * 3, "EVALUATION" (0x33918), for entry 0 when the mode word 0x3927a is 2.
 * So the screen reads SIMULATION IN PROGRESS or EVALUATION IN PROGRESS, and
 * the two extensions are those two phrases' initials.  (An earlier round
 * read EIP as "Employee In Progress"; the table says otherwise.)
 *
 * WHAT IT DOES.  Pick the file, remember its name in simname, set prtkind to
 * 6 for a simulation and 7 for an evaluation -- neither is one of prncovr's
 * cases at 0x2431c, they only keep the report writer out of the chassis/AI/
 * simulation arms -- and read the saved state through the callback at
 * 0x1f016.  Then reload every tank of the roster.
 *
 * THE CLEARANCE CHECK.  An evaluation is the employee's own graded test, so
 * the clearance byte the reader stowed at 0x36f34 (0x1f258, the fourth byte
 * of the file's trailer record) has to match the clearance the player is
 * sitting at, usrrec.ur_clr.  If it does not, the copy protection's box at 0x2d05c
 * comes up -- "Security Breach" / "Illegal Cybertank" / "Access Code" -- and
 * the load is abandoned.  A simulation is not graded and skips the test.
 *
 * THE TANK LOOP.  tnkfnd (0x36f2a) is a global, not a local, because the
 * tank-read callback at 0x1e4b2 reads it too (0x1e480, 0x1e4b8, 0x1e51e) to
 * know which roster slot it is filling; 0x1e692 uses the same word and
 * compares it against numtank when its own load is done.  A simulation, and
 * the first tank of an evaluation, come from the saved game's own directory
 * as "<name>.TNK": getdir() splits the directory off simname,
 * fs_replace_filename() puts the tank's name on the end, and a failure
 * aborts the whole load.  The remaining tanks of an evaluation are the
 * opponents, which live on the ID disc as bare "<name>.TN" in the current
 * directory, and they go through fileproc() with mode 1, whose result is
 * discarded -- ldfld.c has the same disk==1 split.
 *
 * NAMES COINED HERE, with the evidence:
 *   resume  0x1f268  this function.  Both menu items say "Continue", which
 *                    is a C keyword; "resume" is the same word and is what
 *                    an earlier round already proposed from the call sites.
 *   rdbatl  0x1f016  fileact()'s read callback for the .SIP/.EIP file, and
 *                    the only use of that address in the image.  optinit.c
 *                    and rdstat.c already describe it as the saved-game
 *                    reader.
 *   rdtnk   0x1e4b2  the tank-read callback.  Its address appears in the
 *                    text exactly twice, 0x1f388 and 0x1f3ea, both of them
 *                    here -- so it is a registered callback, not dead code.
 *   savclr  0x36f34  the clearance byte out of the saved file.  Two uses in
 *                    the whole image: written at 0x1f258, read at 0x1f2fa.
 *   tnkfnd  0x36f2a  the roster slot being loaded; clrtnks.c already calls
 *                    it "the tanks it found".  25 uses.
 *
 * THREE NAMES THE ROUND BRIEF HAD WRONG, corrected against the committed
 * sources: 0x2d05c is error_illegal_cybertank (cyberr.c is only the file
 * name), 0x2eee0 is getdir (path.c's first function) and 0x2e5c4 is
 * fs_replace_filename (fsrepl.c's first function).  Alcyon keeps seven
 * source characters, so "cyberr", "path" and "fsrepl" would each have been
 * a different symbol.
 *
 * Flags: the region's base set plus -W, -1 and -Q.  -W is the ext.w on the
 * four (BYTE) -1 arguments; -1 is the bare move.b of the (BYTE) -1 return,
 * the exact pairing ldfont.c documents; -Q works a ?: used as an argument
 * out in a register and pushes it once, which is what turns the two pea's
 * of the extension into lea/move.l/move.l.
 *
 * RESIDUAL: one forward branch width, the project's known open problem.
 * The bne at 0x1f32a is word-encoded in the original (66 00 00 7e) and as68
 * shortens ours to 66 7c.  Everything else is proved identical: resolving
 * all seventeen externals and the four literal offsets out of the object's
 * own symbol table and relocation stream, widening that one branch and
 * re-relaxing the five branches that span it gives 444 bytes with zero
 * differing bytes against the image.
 */
#include "portab.h"

typedef struct {
	BYTE	ur_clr;			/* the clearance level, 1..10 */
	BYTE	ur_name[9];		/* the employee name, "Fred" */
	BYTE	ur_pass[10];		/* the password */
} USRREC;			/* the 20 bytes on the user ID disk */

EXTERN BOOLEAN selopen();		/* 0x15428 -- the Open file selector */
EXTERN BOOLEAN fileact();		/* 0x2caec -- open, run, close, report */
EXTERN BOOLEAN rdbatl();		/* 0x1f016 -- the saved-game reader */
EXTERN BYTE rdtnk();			/* 0x1e4b2 -- the tank reader */
EXTERN VOID fileproc();			/* 0x2cc86 -- the file walker */
EXTERN VOID error_illegal_cybertank();	/* 0x2d05c */
EXTERN VOID fs_replace_filename();	/* 0x2e5c4 */
EXTERN VOID getdir();			/* 0x2eee0 -- the directory part */
EXTERN VOID addext();			/* 0x2fb44 */
EXTERN VOID strcpy();			/* 0x2fd3e */

EXTERN WORD prtkind;			/* 0x38f8e, which report is being printed */
EXTERN BYTE numtank;			/* 0x38f90, entries in the roster */
EXTERN BYTE tanknam[][9];		/* 0x38f94, the roster */
EXTERN BYTE simname[];			/* 0x38eb2, the name the selector filled in */
EXTERN USRREC usrrec;			/* 0x357ce -- omega.c */
EXTERN BYTE savclr;			/* 0x36f34, the clearance the file was saved at */
EXTERN WORD tnkfnd;			/* 0x36f2a, the roster slot being loaded */

BYTE resume(sim)
BYTE sim;
{
	BYTE	fname[80];

	if (!selopen(sim ? "SIP" : "EIP", fname))
		return (FALSE);
	strcpy(simname, fname);
	prtkind = sim ? 6 : 7;
	if (!fileact(2, simname, 0, rdbatl, (BYTE) -1))
		return (FALSE);
	if (!sim && savclr != usrrec.ur_clr) {
		error_illegal_cybertank();
		return (FALSE);
	}
	for (tnkfnd = 0; tnkfnd < numtank; tnkfnd++) {
		if (sim || !tnkfnd) {
			getdir(simname, fname);
			fs_replace_filename(fname, tanknam[tnkfnd]);
			addext(fname, "TNK", (BYTE) -1);
			if (!fileact(2, fname, 0, rdtnk, (BYTE) -1))
				return (FALSE);
		} else {
			strcpy(fname, tanknam[tnkfnd]);
			addext(fname, "TN", (BYTE) -1);
			fileproc(1, fname, 0, rdtnk);
		}
	}
	return ((BYTE) -1);
}
