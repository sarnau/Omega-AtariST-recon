/*
 * RSTBATL.C - restart the battle, and write it to disc, at 0x6632.
 *
 * The write's record sizes stay literal, as in rdbatl.c: sizeof() changes
 * the code there.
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
 * -@bopidxl (sub.l 0(a0,d1.w),d0 for (&tnkptr[1])[t] - tnkptr[t]), and -9,
 * which folds that +4 into the lea.
 */
#include "portab.h"
#include "batlset.h"
#include "commons.h"
#include "fileio.h"
#include "fldset.h"
#include "fsrepl.h"
#include "ldfld.h"
#include "menu.h"
#include "mnuqry.h"
#include "omega.h"
#include "optchk.h"
#include "optset.h"
#include "osbind.h"
#include "path.h"
#include "rstbatl.h"
#include "runsim.h"
#include "simval.h"
#include "string.h"
#include "tnkrec.h"
#include "txtpane.h"
#include "user.h"
#include "wrtstat.h"

VOID rstbatl()
{
	BYTE	fname[80];
	BYTE	opt;

	if (simmode == SM_EVAL) {
		strcpy(fname, simcpu.fldname);
		addext(fname, "FL", (BYTE) -1);
	} else {
		strcpy(fname, simname);
		getdir(fname, fname);
		fs_replace_filename(fname, simcpu.fldname);
		addext(fname, "FLD", (BYTE) -1);
	}
	if (ldfld(simmode == SM_EVAL ? 1 : 2, fname)) {
		opt = optchk(OPT_NOGRAPH);
		optset(OPT_NOGRAPH, (BYTE) -1);
		if (simcpu.strty[0])
			fldset(simcpu.strty[0], simcpu.strtx[0], TR_HQ);
		if (simcpu.strty[1])
			fldset(simcpu.strty[1], simcpu.strtx[1], TR_HQ);
		optset(OPT_NOGRAPH, opt);
		batlset();
		simrun = (BYTE) -1;
		simstep = mnuqry(RS_MENU, DB_STEP, MA_CHECK);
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

	if (Fwrite(fh, &simcpu, sizeof(simcpu)) != sizeof(simcpu))
		return (FALSE);
	if (Fwrite(fh, fldmap, 4096) != 4096)
		return (FALSE);
	if (!wrtstat(fh))
		return (FALSE);
	t = 0;
	while (t < simcpu.numtank) {
		size = (LONG) (&tnkptr[1])[t] - (LONG) tnkptr[t];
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
