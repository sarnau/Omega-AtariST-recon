/*
 * PROMO.C - the employee evaluation screen, at 0x1f682.
 *
 * One function, 1402 bytes, one link a6 frame and no tail gap: the rts at
 * 0x1f680 ends the function above and the frame of the printed-results
 * screen follows at 0x1fbfc.  Its .data is the 652 bytes at 0x33478 through
 * 0x33703, which is exactly what this module emits, table included.
 *
 * The screen shown after a battle.  It reads the player's victory count out
 * of the primary tank's register 40, draws the "ORGANIZATION OF STRATEGIC
 * INTELLIGENCE" letterhead over resource "promo", fills in the name, the
 * title, the clearance level and "%d out of 10 victories", picks a one-word
 * performance rating out of a switch on the count, and at seven wins or more
 * bumps usrrec.ur_clr by one, prints the new clearance, draws the second resource
 * frame -- the stamp -- plays a sixteen-entry fanfare and writes the .UID
 * file back.  Then, if prnask() said yes on the way in, the whole thing goes
 * out to the printer as FORM 112634-A, with the P R O M O T I O N / A P P R
 * O V E D block in place of eleven blank lines when the promotion happened.
 * It ends on a key, frees the resource and returns 2 -- the screen code its
 * only caller, the dispatcher at 0x2c794, stores as the next screen.
 *
 * The name: the resource it loads is "promo" (0x33484), the same relation
 * credits() has to "credits".  "Evaluation" is the caption it hands prnask,
 * and skip.c already calls this "the EMPLOYEE EVALUATION form".
 *
 * Three names coined here, none of which appears in a committed source:
 *   prncovr  0x24272  the report's cover page: skip() then ctrline() of
 *                     "O R G A N I Z A T I O N" and "S T R A T E G I C
 *                     I N T E L L I G E N C E", then a switch on 0x38f8e
 *                     for "[ ... PROTOTYPE DESIGN ]" and its two siblings.
 *                     Takes no argument -- this call site pushes nothing
 *                     and cleans nothing up, and the frame at 0x24272
 *                     reads no 8(a6).  prhead (0x2466e) is the *section*
 *                     heading and is already taken, so this is the title.
 *   wrtuid   0x1356a  the fileact() callback: one Fwrite of the 20 bytes at
 *                     usrrec.ur_clr, true on a full-length write -- wrtsim's twin
 *                     for the user-identity record.  Also used at 0x1360c
 *                     and 0x1376c.
 *   uidfile  0x3af84  the path it writes: 0x135da builds it with strcpy()
 *                     from simname and the extension "UID" at 0x326c2.  An
 *                     empty first byte means there is no file yet, which is
 *                     the test at 0x1f996.
 * fileact() 0x2caec is the name ldfld.c and loadsim.c declare; the argument
 * order is rdfld.c's.  play_sound_effect() 0x2f15e is sndplay.c's own name
 * for it -- "sndplay" is the module, not the function -- and the tail of its
 * variadic run is sixteen four-word entries and a negative group index.
 *
 * The empty default is not decoration.  The -T table's last slot -- the
 * one an out-of-range value is clamped to -- holds 0x15e, the two-byte
 * `bra' at 0x1f7e0, not 0x1f800 where the switch breaks to.  c068 labels
 * that "just in case" goto only when the source names a default, so a
 * default of its own must be there; `default: break;' would put a third
 * bra in front of it and costs two bytes.  The neighbouring -T switch at
 * 0x2c7a6 shows the other case: its last slot repeats case 1's body, i.e.
 * a default sharing a case, and there the fall-through goto is unlabelled
 * and short.
 *
 * BYTE-IDENTICAL: 1402 bytes of text and 652 bytes of data, and identical
 * in every byte after all 105 relocations are resolved from the object's
 * own symbol table and relocation stream and the real addresses patched in
 * -- not merely consistent with the mask.
 *
 * Flags: the region's base set, plus c068 -c (doprn is a byte at the odd
 * frame offset -7), -T (the clamp-and-word jump table) and -L, and as68 -D.
 * The last two are new; see the report.
 */
#include "portab.h"

typedef struct {
	BYTE	ur_clr;			/* the clearance level, 1..10 */
	BYTE	ur_name[9];		/* the employee name, "Fred" */
	BYTE	ur_pass[10];		/* the password */
} USRREC;			/* the 20 bytes on the user ID disk */

EXTERN WORD prnask();			/* 0x23ce4 -- "OK to Print Evaluation?" */
EXTERN VOID abtwait();			/* 0x1575a -- swallow a pending stroke */
EXTERN WORD INVGet();			/* 0x2cdde -- read a tank's register */
EXTERN VOID TLoad();			/* 0x164e2 */
EXTERN VOID Tfree();			/* 0x167f4 */
EXTERN VOID Tdraw();			/* 0x17208 */
EXTERN VOID setshow();			/* 0x29eca -- pick the drawn page */
EXTERN VOID scrflip();			/* 0x29d6c */
EXTERN VOID prntat();			/* 0x15ba8 -- printf at a logical position */
EXTERN BYTE *gtclear();			/* 0x2cad0 -- clrtab[usrrec.ur_clr] */
EXTERN VOID play_sound_effect();	/* 0x2f15e -- sndplay.c */
EXTERN BOOLEAN fileact();		/* 0x2caec */
EXTERN BOOLEAN wrtuid();		/* 0x1356a -- Fwrite the 20-byte record */
EXTERN VOID prnopen();			/* 0x23ea8 -- start a printer report */
EXTERN VOID prnclos();			/* 0x23edc */
EXTERN VOID prncovr();			/* 0x24272 -- the report's cover page */
EXTERN VOID prnt();			/* 0x23fda -- printf one line to the printer */
EXTERN VOID prtline();			/* 0x246be -- one indented body line */
EXTERN VOID ctrline();			/* 0x241c2 -- printf one centred line */
EXTERN VOID skip();			/* 0x24252 -- n + 1 blank lines */
EXTERN WORD kbchk();			/* 0x15732 -- key or button waiting */

EXTERN USRREC usrrec;			/* 0x357ce -- omega.c */
EXTERN BYTE uidfile[];			/* 0x3af84, the .UID path */

WORD promo()
{
	WORD	wins;
	BYTE	*rating;
	BYTE	doprn;

	doprn = prnask("Evaluation");
	abtwait();
	wins = INVGet(0, 40);
	TLoad(1, "promo", 1);
	setshow(0);
	Tdraw(8000, 8000, 1, 0);
	prntat(8026, 11970, -2, "ORGANIZATION OF");
	prntat(8030, 11956, -2, "STRATEGIC INTELLIGENCE");
	prntat(11999, 8012, -2, "Employee Name  : %s", usrrec.ur_name);
	prntat(12004, 8012, -2, "Employee Title : Cybertank Engineer");
	prntat(12009, 8012, -2, "Clearance Level: %s", gtclear());
	prntat(12015, 8012, -2, "Evaluation : %d out of 10 victories", wins);
	switch (wins) {
	case 0:
	case 1:
	case 2:
		rating = "POOR";
		break;
	case 3:
	case 4:
	case 5:
		rating = "FAIR";
		break;
	case 6:
	case 7:
	case 8:
		rating = "GOOD";
		break;
	case 9:
	case 10:
		rating = "EXCELLENT";
		break;
	default:
		;
	}
	prntat(12020, 8012, -2, "Performance: %s", rating);
	prntat(8085, 8100, -2, "-DIRECTOR-");
	if (wins >= 7) {
		usrrec.ur_clr++;
		prntat(12026, 8012, -2, "New Clearance Level: %s", gtclear());
		Tdraw(8000, 8000, 1, 1);
	}
	scrflip();
	if (wins >= 7) {
		play_sound_effect(1,
			15, 395, 14, 4,
			15, 395, 42, 1,
			15, 395, 42, 1,
			15, 395, 42, 1,
			15, 0, 0, 1,
			15, 0, 0, 1,
			15, 0, 184, 1,
			15, 0, 28, 1,
			15, 395, 14, 1,
			15, 0, 184, 1,
			15, 0, 28, 1,
			15, 395, 14, 1,
			15, 0, 367, 1,
			15, 395, 42, 1,
			15, 395, 14, 1,
			15, 339, 28, 1,
			-1);
		if (uidfile[0])
			fileact(2, uidfile, 1, wrtuid, 0);
	}
	if (doprn) {
		prnopen(0);
		prncovr();
		prtline("%(_%)", 70);
		skip(1);
		ctrline("E M P L O Y E E    E V A L U A T I O N");
		skip(1);
		ctrline("FORM: 112634-A");
		skip(1);
		prtline("%(_%)", 70);
		skip(4);
		prnt("%28 Employee Name:%6 %s", usrrec.ur_name);
		skip(1);
		prnt("%27 Employee Title:%6 Cybertank Engineer");
		skip(1);
		if (wins >= 7)
			usrrec.ur_clr--;
		prnt("%26 Clearance Level:%6 %s", gtclear());
		if (wins >= 7)
			usrrec.ur_clr++;
		skip(3);
		prnt("%27 Evaluation : %d out of 10 victories", wins);
		skip(1);
		prnt("%27 Performance: %s", rating);
		skip(3);
		if (wins >= 7) {
			prnt("%28 New Clearance Level:%6 %s", gtclear());
			skip(3);
			ctrline(">%(-%)<", 23);
			ctrline(">%23 <");
			ctrline(">   P R O M O T I O N   <");
			ctrline(">%23 <");
			ctrline(">    A P P R O V E D    <");
			ctrline(">%23 <");
			ctrline(">%(-%)<", 23);
		} else
			skip(11);
		skip(3);
		prnt("%60 -DIRECTOR-");
		skip(1);
		prnt("%58 STUART B. MARKS");
		prnclos();
	}
	while (!kbchk())
		;
	abtwait();
	Tfree(1);
	return (2);
}
