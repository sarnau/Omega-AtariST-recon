/*
 * PRNSIM.C - print a saved simulation's results, at 0x1fbfc.
 *
 * One function, 1024 bytes, one link a6,#-176 frame, no tail gap: 0x1fbfa is
 * the rts of the operations menu handler at 0x1f424 -- this round's other
 * target, and this module's only caller -- and 0x1fffc is the next link.
 *
 * It is the Print item of the simulation menu, not battle code.  The user
 * picks a .SIM file with the Open selector (0x15428), the 272-byte image is
 * read straight into simcpu through fileact()'s read callback at 0x1e130,
 * prnask() puts up "OK to Print Simulation?", and the report goes out:
 *
 *   S T A T U S            number of tanks, number of battles
 *   [ CUMULATIVE RANKINGS ] one line per tank, eight characters of name at
 *                          column 10 and seven three-digit counts from
 *                          column 31 -- how often that tank came first,
 *                          second, ... seventh.  min(7, numtank) columns.
 *   [ TEAMS ]              the two teams side by side, one line per slot.
 *
 * The ranking line is not built with a format: memset lays down 77 spaces,
 * sprintf writes the name at line+10 and each count at line+31+n*7, and the
 * NUL each sprintf leaves behind is turned back into a space by
 * line[strlen(line)] = ' ' before the next one is written.  The last NUL
 * stays and terminates the line.
 *
 * The team loop reads the nibbles savesim() packed into tkteams[]: the low
 * nibble is the team, 1 or 2, and the high nibble is the tank's place within
 * it.  n counts the places from 1 up and the loop ends when neither team has
 * a tank in place n -- so it always runs at least once, which is why the
 * empty column prints "<NONE>" on the first pass and "" on any later one.
 * Alcyon pools no literals and the image has "<NONE>", "", "<NONE>", "" at
 * 0x337c6, 0x337ce, 0x337d0 and 0x337d8, in that order: four separate
 * literals, exactly the four this source writes.
 *
 * prtkind (0x38f8e) is the report writer's subject selector.  prncovr()
 * at 0x24272 prints the O.S.I. cover page and then switches on it -- 1 is a
 * chassis, 2 an AI capsule, 4 a simulation -- so it has to be set before the
 * call and cleared after, which is what the 4 and the closing 0 are.
 *
 * Names coined here, with the evidence:
 *   prnsim  0x1fbfc  this function.  The report family is prnt, prnask,
 *                    prnopen, prnclos, prhead, prtline, all committed.
 *   selopen 0x15428  the two-argument (extension, name) wrapper that runs
 *                    the file selector at 0x15132 with its mode byte TRUE.
 *                    The mode picks the action button's label: 0x32ab6
 *                    "Save" for 0, 0x32aa8 "Delete" for 2 and 0x32ab0
 *                    "Open" for anything else, which is this one.  Eleven
 *                    callers; 0x17ba pairs it with "FLD" and rdfld exactly
 *                    as this module pairs it with "SIM".
 *   simid   0x1e5b0  builds the simulation's identifier into the caller's
 *                    buffer with "OSI-%02d-%s-%04d" at 0x331be -- numtank,
 *                    the sixteen uppercased tank initials with a '-' pushed
 *                    in at the halfway point, and numbatl.  Here it becomes
 *                    the running title prnopen() hands to prnt().
 *   rdsim2  0x1e130  Fread(fh, simcpu, 272) == 272, byte for byte rdsim's
 *                    body at 0x24f8c but a separate function -- rdsim.c
 *                    already records that the two exist.  Only two uses,
 *                    both as fileact()'s callback: 0x1ec78 and here.
 *   prncovr 0x24272  the cover page: skip/ctrline for "O R G A N I Z A T I
 *                    O N", "O F" and "S T R A T E G I C  I N T E L L I G E
 *                    N C E", then the switch on prtkind.
 *   prtkind 0x38f8e  the word that switch reads.  Written with 1, 2, 4, 5,
 *                    6 and 7 from twenty-odd sites and read only at
 *                    0x242d0, 0x242dc, 0x243b0, 0x2c926 and 0x2c954.
 * numbatl (0x38f92), tkranks (0x39037), numtank, tkteams, tanknam and
 * simname are all committed already -- savesim.c names the first two.
 *
 * Flags.  The region's base set plus -W ((BYTE) -1 keeps its ext.w), -V (a
 * frame address is not folded with a constant: line+10 and line+31 are a
 * lea, a move.l and an add.l), -K, -Y (the char load feeding & 255 is not
 * widened), -X (the word compare against min()'s result), -@relvh, -@bopvh,
 * -@idx2d (tkranks[i][n]) and two this module is the first to need,
 * -@bopnrv and -@adrnr; the report records both.
 */
#include "portab.h"

EXTERN BOOLEAN selopen();		/* 0x15428 -- the Open file selector */
EXTERN BOOLEAN fileact();		/* 0x2caec */
EXTERN BOOLEAN rdsim2();		/* 0x1e130 -- fileact's read callback */
EXTERN BOOLEAN prnask();		/* 0x23ce4 -- "OK to Print <what>?" */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID simid();			/* 0x1e5b0 -- the OSI-nn-....-nnnn title */
EXTERN VOID prnopen();			/* 0x23ea8 */
EXTERN VOID prncovr();			/* 0x24272 -- the report's cover page */
EXTERN VOID prhead();			/* 0x2466e */
EXTERN VOID prnt();			/* 0x23fda */
EXTERN VOID skip();			/* 0x24252 */
EXTERN VOID ctrline();			/* 0x241c2 */
EXTERN VOID sprintf();			/* 0x300e4 */
EXTERN VOID memset();			/* 0x308d4 -- memset(p, n, c) */
EXTERN VOID prnclos();			/* 0x23edc */
EXTERN WORD strlen();			/* 0x2fd64 */
EXTERN WORD min();			/* 0x30840 */

EXTERN WORD prtkind;			/* 0x38f8e, which report is being printed */
EXTERN BYTE numtank;			/* 0x38f90, entries in the roster */
EXTERN BYTE numbatl;			/* 0x38f92, battles fought so far */
EXTERN BYTE tanknam[][9];		/* 0x38f94, the roster */
EXTERN BYTE tkteams[];			/* 0x3901b, team and place, a nibble each */
EXTERN BYTE tkranks[][7];		/* 0x39037, times finished in each place */
EXTERN BYTE simname[];			/* 0x38eb2, the name the selector filled in */

VOID prnsim()
{
	WORD	i;
	WORD	n;
	WORD	t1;
	WORD	t2;
	BYTE	fname[80];
	BYTE	line[80];
	BYTE	*p1;
	BYTE	*p2;

	if (!selopen("SIM", fname))
		return;
	if (!fileact(2, fname, 0, rdsim2, (BYTE) -1))
		return;
	if (!prnask("Simulation"))
		return;
	strcpy(simname, fname);
	simid(fname);
	prtkind = 4;
	prnopen((BYTE) -1, fname);
	prncovr();
	prhead("S T A T U S");
	prnt("%26 NUMBER OF TANKS:%6 %2d", numtank);
	skip(1);
	prnt("%24 NUMBER OF BATTLES:%4 %4d", numbatl & 255);
	skip(4);
	ctrline("[ CUMULATIVE RANKINGS ]");
	skip(2);
	prnt("%10 TANK NAME%14 1%6 2%6 3%6 4%6 5%6 6%6 7");
	skip(1);
	for (i = 0; i < numtank; i++) {
		memset(line, 77, ' ');
		sprintf(line + 10, "%s", tanknam[i]);
		for (n = 0; n < min(7, numtank); n++) {
			line[strlen(line)] = ' ';
			sprintf(line + 31 + n * 7, "%3d", tkranks[i][n] & 255);
		}
		prnt(line);
	}
	skip(6);
	ctrline("[ TEAMS ]");
	skip(2);
	prnt("%27 TEAM 1%26 TEAM 2");
	n = 0;
	do {
		t1 = t2 = -1;
		n++;
		for (i = 0; i < numtank; i++) {
			if ((tkteams[i] & 15) == 1 && (tkteams[i] >> 4) == n)
				t1 = i;
			if ((tkteams[i] & 15) == 2 && (tkteams[i] >> 4) == n)
				t2 = i;
		}
		if (t1 < 0)
			p1 = n == 1 ? "<NONE>" : "";
		else
			p1 = tanknam[t1];
		if (t2 < 0)
			p2 = n == 1 ? "<NONE>" : "";
		else
			p2 = tanknam[t2];
		prnt("%( %)%s%( %)%s", 30 - (strlen(p1) >> 1), p1,
		     32 - (strlen(p2) >> 1) + (strlen(p1) >> 1) - strlen(p1),
		     p2);
	} while (t1 >= 0 || t2 >= 0);
	prnclos();
	prtkind = 0;
}
