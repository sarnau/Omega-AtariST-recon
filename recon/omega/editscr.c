/*
 * EDITSCR.C - the AI program editor's screen driver, the four edit buffers
 * and the text window record, at 0x0fb94..0x100a8 (1300 bytes).
 *
 * Six link a6 frames and no tail gap.  Its .data is the 36 bytes at
 * 0x32354..0x32377 -- "mainscr", "edit", "%s" and "Invalid window %d", in
 * that order, each padded even -- which fills exactly the gap between the
 * module below (its last literal "OK" ends at 0x32353) and the next file's
 * "Invalid mark %d to delrgn" at 0x32378.  Four literals, four uses, no
 * spares: that is the whole file's pool.
 *
 *   0x0fb94  editscr  452  the program editor screen, repainted per round
 *   0x0fd58  edbinit  230  carve mempool into the four edit buffers
 *   0x0fe3e  176  DEAD  lend an edit buffer a caller's own text
 *   0x0feee  edbdone    8  the editor's shutdown hook -- empty
 *   0x0fef6  winset   168  set up text window n
 *   0x0ff9e  rdsrc    266  fileact() procedure: read a source file in
 *
 * EDITSCR is the screen dispatcher's arm at 0x2c6dc -- its only caller,
 * which passes the screen the player came from and takes nxtscr back, the
 * same contract mainscr() has at 0x1ddba.  The parameter is never read; it
 * is declared because the dispatcher pushes one, and an unused parameter
 * costs no bytes.  It loads the "mainscr" and "edit" tile libraries into
 * slots 2 and 1, builds the syntax buttons, and then repaints and runs the
 * editor until nxtscr stops being negative: backdrop tile 41 out of slot 0
 * and frame 0 out of both other slots, the design's name in a captioned
 * panel ("%s" -- the prototype's name out of cybname, otherwise simname
 * with its extension stripped), mnubar(4, 0, 6, 7, 8), and edfmt's line
 * limit 4096 for a capsule design against 5120 for the others.
 *
 * EDBINIT(a, b, c, d) is called once, from 0x2c624, as
 * edbinit(5120, 5120, 5120, 15): three 5120-byte texts and a 15-byte one,
 * 15375 bytes laid end to end in the 15376-byte mempool.  Buffer 0's text
 * is the pool itself and each later one starts where the previous buffer's
 * capacity ends; every buffer's 24 bytes of marks are cleared.  Then no
 * buffer is current, neither window shows one, and there is no window.
 * EDBDONE at 0x2c7da is the matching teardown and does nothing.
 *
 * THE DEAD FUNCTION at 0x0fe3e is the only reader or writer of the two
 * globals at 0x36bb2 and 0x36be0, and nothing in text or data points at it:
 * no absolute long, and no pc-relative bsr in range.  It swaps a caller's
 * own buffer into edbufs[n], saving the old text and capacity in those two
 * slots, and puts them back when handed a null pointer.  Name coined only
 * so it can be named at all.
 *
 * WINSET(n, buf, top, left, rows, cols) reports "Invalid window %d" and
 * carries on regardless -- filesel.c's `winset(1, -1)' relies on that: it
 * passes two arguments, so the window keeps whatever the stack held above
 * the -1, and only ew_0 = -1, "no buffer", matters.
 *
 * RDSRC is handed to fileact() at 0x7b2a, 0x99da and 0x9f0a, and called
 * directly with an open handle at 0x9486; its answer is the file's.  It
 * reads 512 bytes at a time, squeezes out every byte that is not printable
 * ASCII, newline or tab with memmove_src2dest, terminates the chunk and
 * hands it to EdInsStr.  buf is 514 bytes, not 512: the frame is -522 with
 * the pointer below it, which leaves 514 between the two words and the
 * terminator needs the 513th byte.
 *
 * NAMES.  winset is committed (filesel.c, fsstep.c, idinfo.c, retscan.c,
 * tnkpane.c); butpanl 0xe704 is committed edarea.c's; struct edbuf with
 * eb_text/eb_size/eb_mk and struct edwin are committed edbswap.c's,
 * edwin.c's and edcursor.c's; edbufp, edbufs, edwin, edwins, simname,
 * prtkind, mempool and nxtscr are committed.  COINED HERE: editscr,
 * edbinit, edbdone, rdsrc and the dead 0x0fe3e (called edbhold below),
 * plus edtloop (0x0fa16, the editor's own dialog loop, in the file below
 * this one), edspcl (0x36aec), edshpnt (0x36afe), edsvsiz (0x36bb2),
 * edsvtxt (0x36be0) and cybname (0x38f66, the prototype design's name --
 * prnask.c's comment already calls 0x38f66 "the current tank's name", and
 * tanknam is taken at 0x38f94).
 *
 * BYTE-IDENTICAL: 1300 bytes of text, 0 masked and 0 strong mismatches, and
 * 36 bytes of data identical to the image.  The module matches at exactly
 * one address in the text, and so does each function except edbdone, which
 * is one of the nineteen identical `link a6,#0 / unlk / rts' stubs
 * simexec.c lists and would need pinning on its own.
 *
 * FLAGS: c068 -s; c168 the region's base plus -1 -9 -M -Q -W -@fold1
 * -@idxstore -@memarra -@scridx -@adrleft; as68 -j -k -q -r -m -g;
 * optimize -r -x -a.  Every one of -1 -9 -M -Q -W -@fold1 -@idxstore
 * -@memarra -@scridx -@adrleft is load-bearing, as are -p -b -k -C -E -v,
 * c068's -s, as68's -q and all three optimize flags.
 *
 * THREE c168 CHANGES, all measured: every one of the 335 committed modules
 * builds a byte-identical object with them, and the library corpus is
 * unchanged at 62 byte-identical / 10 right size / 40 differing.
 *   - ISMEMARR let -@memarra fire on a frame POINTER variable as well,
 *     which is -@memarr's job and is what its own comment says it is not.
 *     That turned rdsrc's `p + 1' into moveal/lea where the original has
 *     movel/addq.  The REGOFF arm is now gated on -@memarr.
 *   - -@fold1 tested "the symbol already carries a displacement", so a ZERO
 *     subscript -- dropped before it leaves a mark -- did not count as the
 *     one constant folded, and edbufs[0].eb_size folded to 4+_edbufs where
 *     edbufs[1].eb_size is lea _edbufs+30 / move 4(a0).  The fold is now
 *     recorded on the symbol node instead.
 *   - NEW FLAG -@adrleft: &staticarr[i] where the address itself is the
 *     value.  ct_bopaddr makes the subscript the accumulator and adds the
 *     lea's address register in; this revision loads the base first and
 *     gives the subscript NR.  Three sites in the image take that shape --
 *     0x0ff1a here, and edsel's `edbufp = &edbufs[n]' at 0x10ada and
 *     0x10b72 in the next module up -- against 47 of the ct_bopaddr shape.
 *
 * BOUNDARIES.  Nothing committed abuts this range yet, so there is no flag
 * conflict to run: the file below 0x0fb94 and the file above 0x100a8 are
 * both still unreconstructed.  The .data pool is the evidence that the
 * whole file is here -- its four literals fill 0x32354..0x32377 exactly,
 * and the literal above and the literal below both belong to other files.
 */
#include "portab.h"

struct edmark {
	WORD mk_pos;
	WORD mk_line;
};

struct edbuf {
	BYTE *eb_text;			/* +0 */
	WORD eb_size;			/* +4 capacity */
	struct edmark eb_mk[6];		/* +6 mark 1 is the length, 2 the point */
};

struct edwin {
	WORD ew_0;		/* +0 the edit buffer shown */
	WORD ew_top;		/* +2 */
	WORD ew_left;		/* +4 */
	WORD ew_rows;		/* +6 */
	WORD ew_cols;		/* +8 */
	WORD ew_row;		/* +10 cursor row */
	WORD ew_col;		/* +12 cursor column */
	WORD ew_14;		/* +14 the line flagged by ew_18 */
	BYTE ew_sel;		/* +16 selection shown */
	BYTE ew_17;		/* +17 redraw the whole window */
	BYTE ew_18;		/* +18 redraw line ew_14 */
	BYTE ew_curon;		/* +19 cursor block drawn */
	BYTE ew_blink;		/* +20 cursor blinking */
};

EXTERN VOID butpanl();			/* 0xe704 -- the syntax button panel */
EXTERN VOID edtloop();			/* 0xfa16 -- the editor's dialog loop */
EXTERN WORD EdInsStr();			/* 0x1025e */
EXTERN VOID delrgn();			/* 0x104fe */
EXTERN VOID edsel();			/* 0x10ac2 -- make buffer n current */
EXTERN VOID edsetmk();			/* 0x10f62 -- save the point in marker n */
EXTERN VOID edmark();			/* 0x10fc6 -- restore the point from marker n */
EXTERN VOID edfmt();			/* 0x11aba */
EXTERN VOID abtwait();			/* 0x1575a -- swallow a pending stroke */
EXTERN VOID Error();			/* 0x15be4 */
EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID ButInit();			/* 0x1ca24 */
EXTERN VOID butnext();			/* 0x1d7f2 */
EXTERN VOID mnuitem();			/* 0x2271a */
EXTERN VOID mnuitms();			/* 0x22778 -- the range form */
EXTERN VOID mnubar();			/* 0x237a8 -- build the menu bar (varargs) */
EXTERN VOID pnltitl();			/* 0x2389e -- framed panel with a caption */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID setshow();			/* 0x29eca -- pick the drawn page */
EXTERN VOID getname();			/* 0x2ef2e, base name of a path */
EXTERN WORD Fread();			/* 0x2f7c6 */
EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID memmove_src2dest();		/* 0x30894 */
EXTERN VOID memset();			/* 0x308d4 -- memset(p, n, c) */

EXTERN BYTE edspcl;			/* 0x36aec -- a special command is running */
EXTERN BYTE edshpnt;			/* 0x36afe -- scroll the point into view on entry */
EXTERN struct edbuf *edbufp;		/* 0x36b24 -- the current edit buffer */
EXTERN struct edbuf edbufs[];		/* 0x36b28 -- the four edit buffers */
EXTERN struct edwin *edwin;		/* 0x36baa */
EXTERN WORD edsvsiz;			/* 0x36bb2 -- 0x0fe3e's saved capacity */
EXTERN struct edwin edwins[];		/* 0x36bb4 -- the two text windows */
EXTERN BYTE *edsvtxt;			/* 0x36be0 -- 0x0fe3e's saved text */
EXTERN BYTE simname[];			/* 0x38eb2, the loaded design's file name */
EXTERN BYTE cybname[];			/* 0x38f66, the prototype design's name */
EXTERN WORD prtkind;			/* 0x38f8e */
EXTERN LONG mempool;			/* 0x390b2 -- the 15376-byte Malloc pool */
EXTERN WORD nxtscr;			/* 0x390bc -- why the loop ended */

WORD editscr(prev)
WORD prev;
{
	BYTE	name[80];

	edspcl = 0;
	TLoad(1, "mainscr", 2);
	TLoad(1, "edit", 1);
	ButInit();
	edshpnt = (BYTE) -1;
	abtwait();
	do {
		setshow(0);
		Tdraw(8000, 8000, 0, 41);
		Tdraw(8000, 8000, 2, 0);
		Tdraw(8000, 8000, 1, 0);
		if (prtkind == 1)
			strcpy(name, cybname);
		else
			getname(simname, name);
		pnltitl(8006, 11968, 64, "%s", name);
		mnubar(4, 0, 6, 7, 8);
		mnuitem(2, 6, 16);
		if (prtkind != 1)
			mnuitms(2, 3, 8, 16);
		butnext((BYTE) -1);
		butpanl(0);
		scrflip();
		setshow((BYTE) -1);
		edsel(0);
		edfmt(0, prtkind == 2 ? 4096 : 5120);
		edtloop();
	} while (nxtscr < 0);
	Tfree(1);
	Tfree(2);
	return nxtscr;
}

VOID edbinit(n0, n1, n2, n3)
WORD n0, n1, n2, n3;
{
	WORD	i;

	edbufs[0].eb_size = n0;
	edbufs[1].eb_size = n1;
	edbufs[2].eb_size = n2;
	edbufs[3].eb_size = n3;
	for (i = 0; i < 4; i++) {
		if (i)
			edbufs[i].eb_text = edbufs[i - 1].eb_text +
				edbufs[i - 1].eb_size;
		else
			edbufs[i].eb_text = mempool;
		memset(edbufs[i].eb_mk, 24, 0);
	}
	edbufp = 0L;
	edwins[0].ew_0 = -1;
	edwins[1].ew_0 = -1;
	edwin = 0L;
}

VOID edbhold(n, text, size)		/* 0x0fe3e -- dead */
WORD n;
BYTE *text;
WORD size;
{
	if (text) {
		edsvsiz = edbufs[n].eb_size;
		edsvtxt = edbufs[n].eb_text;
		edbufs[n].eb_size = size;
		edbufs[n].eb_text = text;
	} else {
		edbufs[n].eb_size = edsvsiz;
		edbufs[n].eb_text = edsvtxt;
	}
	memset(edbufs[n].eb_mk, 24, 0);
}

VOID edbdone()
{
}

VOID winset(n, buf, top, left, rows, cols)
WORD n, buf, top, left, rows, cols;
{
	if (n < 0 || n >= 2)
		Error("Invalid window %d", n);
	edwin = &edwins[n];
	edwin->ew_0 = buf;
	edwin->ew_top = top;
	edwin->ew_left = left;
	edwin->ew_rows = rows;
	edwin->ew_cols = cols;
	edwin->ew_sel = 0;
	edwin->ew_curon = 0;
	edwin->ew_17 = (BYTE) -1;
	edwin->ew_blink = (BYTE) -1;
}

BOOLEAN rdsrc(fh)
WORD fh;
{
	WORD	cnt;
	WORD	i;
	BYTE	buf[514];
	BYTE	*p;

	edmark(0);
	delrgn(1);
	while ((cnt = Fread(fh, buf, 512)) > 0) {
		for (i = 0, p = buf; i < cnt; i++, p++)
			if (*p > 126 || (*p < 32 && *p != 10 && *p != 9)) {
				memmove_src2dest(p + 1, p, cnt - i - 1);
				i--;
				cnt--;
				p--;
			}
		*p = 0;
		EdInsStr(buf);
	}
	edmark(0);
	edsetmk(3);
	if (cnt < 0) {
		delrgn(1);
		return 0;
	}
	return (BYTE) -1;
}
