/*
 * BUTINIT.C - the AI editor's button panel comes up, at 0x1c9f6.
 *
 * 0xfbca is the only reference to ButInit: the editor-open path, right
 * after it has TLoad'ed the panel's two .TLB resources (0x164e2 at 0xfbac
 * and 0xfbc2), and just before it marks the screen dirty and redraws.  So
 * this is the panel's one-time setup, and it does four things: it puts the
 * panel back at the top level (butword and butmode cleared, exactly the
 * two stores the reset at 0x1caa2 makes), it empties the title line the
 * panel draws (titlbuf, from buttitle.c), and it pulls in the panel's two
 * data files.
 *
 * The two loads are the same shape as simstrt.c's `kind == 2' arm:
 * fileproc(1, name, 0, reader), with the destination pointer parked in a
 * global first because the reader is a callback and takes no buffer.
 * NEW_SYN.DAT goes through the same rdnsyn (0x2c996) simstrt.c uses, into
 * nsyndat; BUTTONS.DAT goes through the reader at 0x1c9f6 -- Fread(fd,
 * butdata, 2048) compared against 2048 -- into butdata.  Here nsyndat is
 * pointed at fldmap rather than at the tank pool: outside a simulation the
 * battlefield map is 4K of otherwise idle bss, and the editor borrows it.
 * butdata then sits 1024 bytes further on, which is the size of the
 * NEW_SYN.DAT image butenter.c walks.
 *
 * COINED HERE, all five: ButInit, butclr, butmode, butdata, rdbut.  The
 * But/but prefix is the binary's own (see butsub.c).  butmode (0x36f28) is
 * a WORD holding butword & 3 -- 0x1cad4 computes exactly that and is the
 * only thing ever stored there (0x1cb78, 0x1cc3c, 0x1cdd0, 0x1cfb6), and
 * 0x1ce1a is its getter -- so it is the panel's current field, and it is
 * cleared with butword both here and in butclr.  butdata (0x390aa) is the
 * BUTTONS.DAT image: 0x1cafc onwards indexes it as a BYTE * with a table
 * at +904 and word entries below that.
 *
 * rdbut is here because 0x1ca82 is its only reference in the whole image;
 * it is ButInit's private callback and nothing else can reach it.  Its
 * frame is link a6,#-2 with no local ever addressed, so one WORD local is
 * declared and never used -- an unused BYTE * gives -4 and an Fread result
 * that is stored would add the store the original does not have.  There is
 * no nop before its unlk, so the two returns are written out as a braced
 * if plus a following return, not as a conditional expression.
 *
 * Both clears are written out in ButInit rather than as a call to butclr:
 * the bytes at 0x1ca28 are two clr.w, not a jsr.  `= 0' on a global gives
 * clr.w in place.  The empty second argument to strcpy is a real ""
 * literal -- it is this module's first .data item, at 0x3300a, two bytes
 * of padding ahead of "NEW_SYN.DAT" at 0x3300c.  Writing *titlbuf = 0
 * instead would drop the strcpy call and the literal.  Both pointer sums
 * take the L suffix for the reason simstrt.c gives: a plain 1024 would
 * route through d3.
 *
 * butnum (0x32ffa, butcatwd.c's name) is defined here: 16 bytes holding
 * "0", the image's data from simexec's last literal to this module's ""
 * at 0x3300a.  Its users are the but* modules and edtloop.c (edcopy(butnum,
 * 15), so 15 characters and the NUL); simctl..msinput between simexec and
 * here have nothing to do with it.  The but* file begins here.
 *
 * Flags: the group baseline, unchanged.  Only -p, -k (c168), -s (c068)
 * and -a (optimize) are load-bearing here; every other baseline flag is
 * inert for this module, measured by dropping each one in turn.
 */
#include "portab.h"

EXTERN VOID strcpy();			/* 0x2fd3e */
EXTERN VOID fileproc();			/* 0x2cc86 -- the file walker */
EXTERN BOOLEAN rdnsyn();		/* 0x2c996 -- NEW_SYN.DAT reader */
EXTERN WORD Fread();			/* 0x2f7c6 */

EXTERN BYTE *nsyndat;			/* 0x39146 -- the NEW_SYN.DAT image */
EXTERN BYTE *butdata;			/* 0x390aa -- the BUTTONS.DAT image */
EXTERN BYTE titlbuf[];			/* 0x39282 -- the title the editor draws */
EXTERN BYTE fldmap[];			/* 0x39f0e -- the battlefield, borrowed */

BYTE butnum[16] = "0";			/* 0x32ffa -- the pending operand */

/*
 * This file's own bss (c068 -G), in the image's order: 0x36f22..0x36f2a.
 * The run's other users (the but*.c modules through butnext.c) keep
 * EXTERN declarations.
 */
UWORD butword;			/* 0x36f22 -- the instruction being built */
BYTE *synend;			/* 0x36f24 -- one past the token run */
WORD butmode;			/* 0x36f28 -- butword & 3, the live field */

BOOLEAN rdbut(fh)			/* 0x1c9f6 */
WORD fh;
{
	WORD	n;

	if (Fread(fh, butdata, 2048) == 2048)
		return ((BYTE) -1);
	return (FALSE);
}

VOID ButInit()				/* 0x1ca24 */
{
	butword = 0;
	butmode = 0;
	strcpy(titlbuf, "");
	nsyndat = fldmap;
	fileproc(1, "NEW_SYN.DAT", 0, rdnsyn);
	butdata = nsyndat + 1024L;
	fileproc(1, "BUTTONS.DAT", 0, rdbut);
}

VOID butclr()				/* 0x1caa2 */
{
	butword = 0;
	butmode = 0;
}
