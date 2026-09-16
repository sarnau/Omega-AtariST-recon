/*
 * RSTBATL.C - restart the battle, and write it to disc, at 0x6632.
 *
 * Two functions, 1078 bytes, two link a6 frames, no tail gap.
 *
 * rstbatl() 0x6632 (386 bytes) puts the battle back to its start: it
 * rebuilds the battlefield's file name the way simstrt.c does -- "FL"
 * beside fldname for the clearance evaluation (simmode 2), "FLD" beside
 * the .SIM for a simulation -- reloads the map through ldfld() from disk
 * 1 or 2, marks the two teams' start squares with the display option
 * saved and restored around them, sets the battle up again with
 * batlset(), sets simrun, rereads simstep from the menu and calls
 * simval(3).  The text pane is wiped unless a variable page is showing.
 * Four direct callers, all below this module and none committed:
 * 0x4bc4, 0x51c6, 0x5a1c and 0x5d44.
 *
 * wrtbatl() 0x67b4 (692 bytes) is the write twin of committed rdbatl.c
 * (0x1f016), which already names it by address: simcpu (272), fldmap
 * (4096), wrtstat()'s status record, then for every tank its block length
 * as a word and the 170-byte record with tr_pc and the eight tr_seg
 * pointers turned into offsets from tr_mem for the write and back into
 * pointers after it, and last the four tail bytes rdbatl reads back.  Its
 * one reference is pea 0x67b4 at 0x55c4, fileact(2, simname, 4, wrtbatl,
 * (BYTE) -1), as rdbatl is handed to fileact on the read side.  BYTE, as
 * rdbatl is; WORD gives the same bytes.
 *
 * NAMES, both coined: rstbatl (restart battle -- Ghidra's lead is
 * SIM_restart_battle) and wrtbatl (rdbatl's write twin).
 *
 * Flags: rdbatl.c's set without -P (inert here), plus -W and -Q as
 * simstrt.c has them for the same (BYTE) -1 arguments and `? 1 : 2', and
 * -@submem, plus three new c168 flags: -@asgltoi (the ext.l after sub.l
 * a0,d0 in the two offset conversions), -@memvadd (tnkptr[t]->tr_seg[i]
 * as a subtract's left operand, otherwise wrong code as68 rejects) and
 * -@bopidxl (sub.l 0(a0,d1.w),d0 for tnkend[t] - tnkptr[t]).
 */
#include "portab.h"

typedef struct {
	BYTE	ur_clr;			/* the clearance level, 1..10 */
	BYTE	ur_name[9];		/* the employee name, "Fred" */
	BYTE	ur_pass[10];		/* the password */
} USRREC;			/* the 20 bytes on the user ID disk */

EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID addext();			/* 0x2fb44 */
EXTERN VOID getdir();			/* 0x2eee0 -- the directory part of a path */
EXTERN VOID fs_replace_filename();	/* 0x2e5c4 */
EXTERN BYTE ldfld();			/* 0x21d66 -- load the battlefield */
EXTERN WORD optchk();			/* 0x202ac -- are these option bits set */
EXTERN VOID optset();			/* 0x202f4 -- set or clear option bits */
EXTERN VOID fldset();			/* 0x208b6 -- set one square's terrain */
EXTERN VOID batlset();			/* 0x1c120 */
EXTERN WORD mnuqry();			/* 0x227ae -- read one menu item's property */
EXTERN VOID simval();			/* 0x1c8e6 */
EXTERN VOID txtwipe();			/* 0x38e4 -- clear the scrolling text pane */
EXTERN WORD Fwrite();			/* 0x2f7e8 */
EXTERN BOOLEAN wrtstat();		/* 0x1c944 -- write the 48-byte status record */

struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 */
	BYTE	tr_part[5];		/* 9 -- one index into parts[i] per choice */
	BYTE	tr_spcl[9];		/* 14 -- one flag per special item */
	BYTE	tr_pad23[9];		/* 23 */
	LONG	tr_pc;			/* 32 */
	LONG	tr_seg[8];		/* 36 */
	BYTE	tr_pad[2];		/* 68 */
	BYTE	tr_reg[98];		/* 70 -- INVGet's register file */
	BYTE	tr_mem[2];		/* 168 -- the code and data area */
};

EXTERN WORD simmode;			/* 0x3927a */
EXTERN BYTE fldname[];			/* 0x3902a -- the battlefield's name */
EXTERN BYTE simname[];			/* 0x38eb2 */
EXTERN BYTE strty[];			/* 0x39033 -- the two teams' start rows */
EXTERN BYTE strtx[];			/* 0x39035 -- and their start columns */
EXTERN BYTE simrun;			/* 0x38f18 -- advance the battle one pass */
EXTERN BYTE simstep;			/* 0x38f1c -- single-step mode is on */
EXTERN WORD varpage;			/* 0x39f0c */
EXTERN struct tnkrec *tnkptr[];		/* 0x39230 -- each tank's block */
EXTERN struct tnkrec *tnkend[];		/* 0x39234 -- and the byte past it */
EXTERN BYTE numtank;			/* 0x38f90 -- entries in the roster */
EXTERN BYTE simcpu[272];		/* 0x38f90 -- the simulation image */
EXTERN BYTE fldmap[][64];		/* 0x39f0e -- the 64x64 battlefield */
EXTERN WORD batltot;			/* 0x39140 -- battles in the run */
EXTERN WORD batlcur;			/* 0x39134 -- the battle now under way */
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */
EXTERN USRREC usrrec;			/* 0x357ce -- omega.c */

VOID rstbatl()
{
	BYTE	fname[80];
	BYTE	opt;

	if (simmode == 2) {
		strcpy(fname, fldname);
		addext(fname, "FL", (BYTE) -1);
	} else {
		strcpy(fname, simname);
		getdir(fname, fname);
		fs_replace_filename(fname, fldname);
		addext(fname, "FLD", (BYTE) -1);
	}
	if (ldfld(simmode == 2 ? 1 : 2, fname)) {
		opt = optchk(1);
		optset(1, (BYTE) -1);
		if (strty[0])
			fldset(strty[0], strtx[0], 83);
		if (strty[1])
			fldset(strty[1], strtx[1], 83);
		optset(1, opt);
		batlset();
		simrun = (BYTE) -1;
		simstep = mnuqry(2, 6, 18);
		simval(3);
	}
	if (!varpage)
		txtwipe();
}

BYTE wrtbatl(fh)
WORD fh;
{
	WORD size;
	WORD i;
	BYTE t;
	BYTE tail[4];

	if (Fwrite(fh, simcpu, sizeof(simcpu)) != sizeof(simcpu))
		return (FALSE);
	if (Fwrite(fh, fldmap, 4096) != 4096)
		return (FALSE);
	if (!wrtstat(fh))
		return (FALSE);
	t = 0;
	while (t < numtank) {
		size = (LONG) tnkend[t] - (LONG) tnkptr[t];
		if (Fwrite(fh, &size, 2) != 2)
			return (FALSE);
		tnkptr[t]->tr_pc = (WORD) ((BYTE *) tnkptr[t]->tr_pc - tnkptr[t]->tr_mem);
		i = 0;
		while (i < 8) {
			tnkptr[t]->tr_seg[i] = (WORD) (tnkptr[t]->tr_seg[i] - (LONG) tnkptr[t]->tr_mem);
			i++;
		}
		if (Fwrite(fh, tnkptr[t], sizeof(struct tnkrec))
			!= sizeof(struct tnkrec))
			return (FALSE);
		tnkptr[t]->tr_pc = tnkptr[t]->tr_mem + tnkptr[t]->tr_pc;
		i = 0;
		while (i < 8) {
			tnkptr[t]->tr_seg[i] = tnkptr[t]->tr_mem + tnkptr[t]->tr_seg[i];
			i++;
		}
		t++;
	}
	tail[0] = curtank;
	tail[1] = batltot;
	tail[2] = batlcur;
	tail[3] = usrrec.ur_clr;
	return (Fwrite(fh, tail, 4) == 4);
}
