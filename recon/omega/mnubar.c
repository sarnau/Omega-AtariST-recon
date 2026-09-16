/*
 * MNUBAR.C - build the menu bar, at 0x237a8.
 *
 * One function, 138 bytes, the whole span between the rts at 0x237a6 and the
 * frame at 0x23832 (dokey).  Varargs, and called that way: teamsel.c and
 * simset.c both write mnubar(2, 0, 5) -- a count and then that many menu
 * numbers.  The list is walked with a pointer at &n + 1 rather than named
 * parameters, which is this compiler's whole varargs mechanism (parse.c and
 * ctrline.c use the same &x + 1 on their format string).
 *
 * Each number indexes mnutab, the table of menu descriptors at 0x33b5c --
 * fifteen longs, one per menu, pointing into the descriptor block at
 * 0x339fc..0x33e94.  mnuadd (0x222b2) installs the descriptor in the live
 * menu array at 0x36f46, eight bytes a slot, and complains "Too many menus"
 * past twelve.
 *
 * Menu 0 is the one whose items are left as the descriptor set them; every
 * other menu has all of its items enabled as it goes up, which is what the
 * two library calls in the body do together: mnuqry(i + 1, 0, 36) reads the
 * descriptor's item count (the byte at +12, message 36 of the getter at
 * 0x23348) and mnuitms then sends message 24 -- fixmenu.c's "enable", against
 * the 16 it uses to grey an item -- to items 1 through that count.  The menus
 * are one-based to both calls, hence the i + 1 in each.
 *
 * The module's data is the whole menu set, 0x339fc..0x343c8: the item arrays
 * (MITEM, eight bytes an entry), the descriptors (MENU, twenty bytes), mnutab
 * and then the texts.  The texts run in mnutab order -- each menu's items and
 * then its title -- but the tables before them do not: they come in an order
 * of their own (Block's descriptor, for one, is the second definition, its
 * items the 27th).  c068 pools literals in parse order and emits definitions
 * where they stand, so no arrangement of literal initialisers gives both
 * orders at once; the texts are therefore named arrays defined after the
 * tables, and every table and text is declared EXTERN first so the tables
 * can name what follows them.  Most likely the original was written by a
 * menu generator.  The pointer relocations all check against the image.
 *
 * COINED: all the table and text names.  Each menu has a three-letter
 * prefix -- dsk desk, emp Employee, smt Simulate, dgn Design, evl
 * Evaluation, stp setup ("Design" again), cyb Cybertank, ced the capsule
 * editor's Edit, cap Capsule, dbg Debugger, bfd Battlefield, blk Block, bed
 * the battlefield editor's Edit, sln Simulation, dpl Duplication -- then i
 * for its item array, m for its descriptor, t for its title and 0, 1, ...
 * for its item texts.
 *
 * -V, and that one flag is the whole difference from the baseline: without it
 * `p = &n + 1' folds the 2 into the lea and the module comes out 134 bytes.
 * The frame address has to stay unfolded here -- lea 8(a6),a0, move.l a0,d0,
 * addq.l #2,d0 -- which is the shape -V exists for.
 */
#include "portab.h"

EXTERN VOID mnunew();			/* 0x2229e -- start an empty menu bar */
EXTERN VOID mnuadd();			/* 0x222b2 -- "Too many menus" */
EXTERN VOID mnuitms();			/* 0x22778 -- one message to a run of items */
EXTERN WORD mnuqry();			/* 0x227ae -- "Invalid menu num (%d)", reads back */
EXTERN VOID mnubdrw();			/* 0x22682 -- paint the assembled bar */


typedef struct {
	BYTE	*mi_text;			/* the line, printf format */
	WORD	mi_val;				/* its one argument */
	BYTE	mi_key;				/* keyboard equivalent, 0 for none */
	BYTE	mi_flag;			/* 0x80 on the (- rules; 0x04 the tick */
} MITEM;

typedef struct {
	BYTE	*md_titl;			/* the menu bar caption */
	MITEM	*md_item;			/* the entry array */
	WORD	md_y;
	WORD	md_x;
	BYTE	md_nitem;			/* how many entries */
	BYTE	md_flags;			/* 0x10 raised */
	WORD	md_mark;
	WORD	md_top;
	WORD	md_wid;
} MENU;

EXTERN BYTE	dsk0[];			/* 0x33e94 */
EXTERN BYTE	dsk1[];			/* 0x33ea0 */
EXTERN BYTE	dsk2[];			/* 0x33ea4 */
EXTERN BYTE	dsk3[];			/* 0x33eae */
EXTERN BYTE	dsk4[];			/* 0x33eb4 */
EXTERN BYTE	dskt[];			/* 0x33ebe */
EXTERN BYTE	emp0[];			/* 0x33ec2 */
EXTERN BYTE	emp1[];			/* 0x33ed0 */
EXTERN BYTE	emp2[];			/* 0x33ee6 */
EXTERN BYTE	emp3[];			/* 0x33efe */
EXTERN BYTE	emp4[];			/* 0x33f18 */
EXTERN BYTE	empt[];			/* 0x33f28 */
EXTERN BYTE	smt0[];			/* 0x33f32 */
EXTERN BYTE	smt1[];			/* 0x33f46 */
EXTERN BYTE	smt2[];			/* 0x33f5c */
EXTERN BYTE	smt3[];			/* 0x33f70 */
EXTERN BYTE	smt4[];			/* 0x33f88 */
EXTERN BYTE	smt5[];			/* 0x33fa2 */
EXTERN BYTE	smtt[];			/* 0x33fba */
EXTERN BYTE	dgn0[];			/* 0x33fc4 */
EXTERN BYTE	dgn1[];			/* 0x33fd6 */
EXTERN BYTE	dgn2[];			/* 0x33fe6 */
EXTERN BYTE	dgn3[];			/* 0x33ffa */
EXTERN BYTE	dgn4[];			/* 0x3400e */
EXTERN BYTE	dgnt[];			/* 0x34020 */
EXTERN BYTE	evl0[];			/* 0x34028 */
EXTERN BYTE	evl1[];			/* 0x34038 */
EXTERN BYTE	evl2[];			/* 0x3404a */
EXTERN BYTE	evl3[];			/* 0x34054 */
EXTERN BYTE	evl4[];			/* 0x34064 */
EXTERN BYTE	evlt[];			/* 0x34074 */
EXTERN BYTE	stp0[];			/* 0x34080 */
EXTERN BYTE	stp1[];			/* 0x34092 */
EXTERN BYTE	stp2[];			/* 0x340a0 */
EXTERN BYTE	stp3[];			/* 0x340b6 */
EXTERN BYTE	stp4[];			/* 0x340ce */
EXTERN BYTE	stp5[];			/* 0x340e6 */
EXTERN BYTE	stpt[];			/* 0x340f2 */
EXTERN BYTE	cyb0[];			/* 0x340fa */
EXTERN BYTE	cyb1[];			/* 0x340fe */
EXTERN BYTE	cyb2[];			/* 0x34104 */
EXTERN BYTE	cyb3[];			/* 0x3410a */
EXTERN BYTE	cyb4[];			/* 0x34116 */
EXTERN BYTE	cyb5[];			/* 0x3411e */
EXTERN BYTE	cyb6[];			/* 0x34122 */
EXTERN BYTE	cyb7[];			/* 0x3412c */
EXTERN BYTE	cyb8[];			/* 0x34132 */
EXTERN BYTE	cyb9[];			/* 0x3413a */
EXTERN BYTE	cybt[];			/* 0x34140 */
EXTERN BYTE	ced0[];			/* 0x3414a */
EXTERN BYTE	ced1[];			/* 0x34150 */
EXTERN BYTE	ced2[];			/* 0x34154 */
EXTERN BYTE	ced3[];			/* 0x34158 */
EXTERN BYTE	ced4[];			/* 0x3415e */
EXTERN BYTE	ced5[];			/* 0x34164 */
EXTERN BYTE	ced6[];			/* 0x3416a */
EXTERN BYTE	ced7[];			/* 0x3416e */
EXTERN BYTE	ced8[];			/* 0x3417a */
EXTERN BYTE	ced9[];			/* 0x3417e */
EXTERN BYTE	cedt[];			/* 0x3418c */
EXTERN BYTE	cap0[];			/* 0x34192 */
EXTERN BYTE	cap1[];			/* 0x34196 */
EXTERN BYTE	cap2[];			/* 0x3419c */
EXTERN BYTE	cap3[];			/* 0x341a4 */
EXTERN BYTE	cap4[];			/* 0x341aa */
EXTERN BYTE	cap5[];			/* 0x341b2 */
EXTERN BYTE	cap6[];			/* 0x341ba */
EXTERN BYTE	capt[];			/* 0x341c0 */
EXTERN BYTE	dbg0[];			/* 0x341c8 */
EXTERN BYTE	dbg1[];			/* 0x341d0 */
EXTERN BYTE	dbg2[];			/* 0x341e0 */
EXTERN BYTE	dbg3[];			/* 0x341ea */
EXTERN BYTE	dbg4[];			/* 0x341ee */
EXTERN BYTE	dbg5[];			/* 0x341fc */
EXTERN BYTE	dbg6[];			/* 0x3420c */
EXTERN BYTE	dbg7[];			/* 0x34210 */
EXTERN BYTE	dbgt[];			/* 0x34216 */
EXTERN BYTE	bfd0[];			/* 0x34220 */
EXTERN BYTE	bfd1[];			/* 0x34226 */
EXTERN BYTE	bfd2[];			/* 0x3422c */
EXTERN BYTE	bfd3[];			/* 0x34234 */
EXTERN BYTE	bfd4[];			/* 0x3423a */
EXTERN BYTE	bfd5[];			/* 0x3423e */
EXTERN BYTE	bfd6[];			/* 0x3424e */
EXTERN BYTE	bfd7[];			/* 0x34252 */
EXTERN BYTE	bfd8[];			/* 0x3425c */
EXTERN BYTE	bfd9[];			/* 0x34268 */
EXTERN BYTE	bfd10[];			/* 0x34272 */
EXTERN BYTE	bfdt[];			/* 0x34278 */
EXTERN BYTE	blk0[];			/* 0x34284 */
EXTERN BYTE	blk1[];			/* 0x3428a */
EXTERN BYTE	blk2[];			/* 0x34290 */
EXTERN BYTE	blk3[];			/* 0x34298 */
EXTERN BYTE	blk4[];			/* 0x3429c */
EXTERN BYTE	blk5[];			/* 0x342a8 */
EXTERN BYTE	blkt[];			/* 0x342b4 */
EXTERN BYTE	bed0[];			/* 0x342ba */
EXTERN BYTE	bed1[];			/* 0x342c0 */
EXTERN BYTE	bed2[];			/* 0x342c4 */
EXTERN BYTE	bed3[];			/* 0x342d2 */
EXTERN BYTE	bed4[];			/* 0x342e2 */
EXTERN BYTE	bed5[];			/* 0x342e6 */
EXTERN BYTE	bed6[];			/* 0x342f0 */
EXTERN BYTE	bed7[];			/* 0x342fe */
EXTERN BYTE	bedt[];			/* 0x3430c */
EXTERN BYTE	sln0[];			/* 0x34312 */
EXTERN BYTE	sln1[];			/* 0x3431a */
EXTERN BYTE	sln2[];			/* 0x34330 */
EXTERN BYTE	sln3[];			/* 0x34344 */
EXTERN BYTE	sln4[];			/* 0x34354 */
EXTERN BYTE	sln5[];			/* 0x34364 */
EXTERN BYTE	sln6[];			/* 0x34376 */
EXTERN BYTE	sln7[];			/* 0x34380 */
EXTERN BYTE	sln8[];			/* 0x34390 */
EXTERN BYTE	slnt[];			/* 0x343a0 */
EXTERN BYTE	dpl0[];			/* 0x343ac */
EXTERN BYTE	dplt[];			/* 0x343bc */
EXTERN MITEM	blki[];			/* 0x33dc4 */
EXTERN MITEM	dski[];			/* 0x33e08 */
EXTERN MITEM	cybi[];			/* 0x33e30 */
EXTERN MENU	empm;			/* 0x33db0 */
EXTERN MENU	smtm;			/* 0x33cd0 */
EXTERN MENU	dgnm;			/* 0x33ba0 */
EXTERN MENU	evlm;			/* 0x33c58 */
EXTERN MENU	stpm;			/* 0x33bb4 */
EXTERN MENU	cybm;			/* 0x33ca8 */
EXTERN MENU	cedm;			/* 0x33d88 */
EXTERN MENU	capm;			/* 0x33df4 */
EXTERN MENU	dbgm;			/* 0x33cbc */
EXTERN MENU	bfdm;			/* 0x33e80 */
EXTERN MENU	bedm;			/* 0x33d9c */
EXTERN MENU	slnm;			/* 0x33c6c */
EXTERN MENU	dplm;			/* 0x33ce4 */

MITEM dgni[] = {			/* 0x339fc -- Design */
	dgn0, 0, 0, 0x00,	/* "Design Cybertank" */
	dgn1, 0, 0, 0x00,	/* "Test Cybertank" */
	dgn2, 0, 0, 0x00,	/* "Design Battlefield" */
	dgn3, 0, 0, 0x00,	/* "Duplication Module" */
	dgn4, 0, 0, 0x00,	/* "Delete Cybertank" */
};
MENU blkm = {blkt, blki, 0, 0, 6, 0x10, 0x24, 0, 0};	/* 0x33a24 "Block" */
MITEM stpi[] = {			/* 0x33a38 -- Design (setup) */
	stp0, 0, 0, 0x00,	/* "Select Cybertank" */
	stp1, 0, 0, 0x00,	/* "Select Teams" */
	stp2, 0, 0, 0x00,	/* "Position Headquarters" */
	stp3, 0, 0, 0x00,	/* "Load Simulation Design" */
	stp4, 0, 0, 0x00,	/* "Save Simulation Design" */
	stp5, 0, 'Q', 0x00,	/* "Exit Setup" */
};
MENU dskm = {dskt, dski, 0, 0, 1, 0x10, 0x24, 0, 0};	/* 0x33a68 "\034\035" */
MITEM evli[] = {			/* 0x33a7c -- Evaluation */
	evl0, 0, 'V', 0x00,	/* "Satellite View" */
	evl1, 0, 0, 0x00,	/* "Display Graphics" */
	evl2, 0, 'S', 0x00,	/* "Sound On" */
	evl3, 0, 0, 0x00,	/* "Save Evaluation" */
	evl4, 0, 'Q', 0x00,	/* "Exit Evaluation" */
};
MITEM slni[] = {			/* 0x33aa4 -- Simulation */
	sln0, 0, 0, 0x00,	/* "Restart" */
	sln1, 0, 0, 0x00,	/* "Set Number of Battles" */
	sln2, 0, 0, 0x00,	/* "Position CyberTanks" */
	sln3, 0, 'V', 0x00,	/* "Satellite View" */
	sln4, 0, 0, 0x00,	/* "Display Numbers" */
	sln5, 0, 0, 0x00,	/* "Display Graphics" */
	sln6, 0, 'S', 0x00,	/* "Sound On" */
	sln7, 0, 0, 0x00,	/* "Save Simulation" */
	sln8, 0, 'Q', 0x00,	/* "Exit Simulation" */
};
MITEM dbgi[] = {			/* 0x33aec -- Debugger */
	dbg0, 0, 0, 0x00,	/* "Restart" */
	dbg1, 0, 'V', 0x00,	/* "Satellite View" */
	dbg2, 0, 'S', 0x00,	/* "Sound On" */
	dbg3, 0, 0, 0x80,	/* "(-" */
	dbg4, 0, 'T', 0x00,	/* "Trace Mode On" */
	dbg5, 0, 'P', 0x00,	/* "Single Step On" */
	dbg6, 0, 0, 0x80,	/* "(-" */
	dbg7, 0, 'Q', 0x00,	/* "Exit" */
};
MITEM smti[] = {			/* 0x33b2c -- Simulate */
	smt0, 0, 0, 0x00,	/* "Start a Simulation" */
	smt1, 0, 0, 0x00,	/* "Continue a Simulation" */
	smt2, 0, 0, 0x00,	/* "Design a Simulation" */
	smt3, 0, 0, 0x00,	/* "Print Simulation Stats." */
	smt4, 0, 0, 0x00,	/* "Delete Simulation Design" */
	smt5, 0, 0, 0x00,	/* "Delete Saved Simulation" */
};
MENU *mnutab[] = {			/* 0x33b5c -- menu number to descriptor */
	&dskm,
	&empm,
	&smtm,
	&dgnm,
	&evlm,
	&stpm,
	&cybm,
	&cedm,
	&capm,
	&dbgm,
	&bfdm,
	&blkm,
	&bedm,
	&slnm,
	&dplm
};
MITEM dpli[] = {			/* 0x33b98 -- Duplication */
	dpl0, 0, 'Q', 0x00,	/* "Exit Duplicator" */
};
MENU dgnm = {dgnt, dgni, 0, 0, 5, 0x10, 0x24, 0, 0};	/* 0x33ba0 "Design" */
MENU stpm = {stpt, stpi, 0, 0, 6, 0x10, 0x24, 0, 0};	/* 0x33bb4 "Design" */
MITEM cedi[] = {			/* 0x33bc8 -- Edit (capsule) */
	ced0, 0, 'Z', 0x00,	/* "Undo" */
	ced1, 0, 0, 0x80,	/* "(-" */
	ced2, 0, 'X', 0x00,	/* "Cut" */
	ced3, 0, 'C', 0x00,	/* "Copy" */
	ced4, 0, 'V', 0x00,	/* "Paste" */
	ced5, 0, 0, 0x00,	/* "Clear" */
	ced6, 0, 0, 0x80,	/* "(-" */
	ced7, 0, 0, 0x00,	/* "Select All" */
	ced8, 0, 0, 0x80,	/* "(-" */
	ced9, 0, 0, 0x04,	/* "Expanded text" */
};
MITEM bedi[] = {			/* 0x33c18 -- Edit (battlefield) */
	bed0, 0, 'Z', 0x00,	/* "Undo" */
	bed1, 0, 0, 0x80,	/* "(-" */
	bed2, 0, 0, 0x00,	/* "Display Tiles" */
	bed3, 0, 0, 0x00,	/* "Display Blocks" */
	bed4, 0, 0, 0x80,	/* "(-" */
	bed5, 0, 0, 0x00,	/* "Pen Down" */
	bed6, 0, 0, 0x00,	/* "Plop mode on" */
	bed7, 0, 0, 0x00,	/* "Copy mode on" */
};
MENU evlm = {evlt, evli, 0, 0, 5, 0x10, 0x24, 0, 0};	/* 0x33c58 "Evaluation" */
MENU slnm = {slnt, slni, 0, 0, 9, 0x10, 0x24, 0, 0};	/* 0x33c6c "Simulation" */
MITEM empi[] = {			/* 0x33c80 -- Employee */
	emp0, 0, 0, 0x00,	/* "New Employee" */
	emp1, 0, 0, 0x00,	/* "Clearance Evaluation" */
	emp2, 0, 0, 0x00,	/* "Continue an Evaluation" */
	emp3, 0, 0, 0x00,	/* "Delete a Saved Evaluation" */
	emp4, 0, 'Q', 0x00,	/* "Call it a day." */
};
MENU cybm = {cybt, cybi, 0, 0, 10, 0x10, 0x24, 0, 0};	/* 0x33ca8 "Cybertank" */
MENU dbgm = {dbgt, dbgi, 0, 0, 8, 0x10, 0x24, 0, 0};	/* 0x33cbc "Debugger" */
MENU smtm = {smtt, smti, 0, 0, 6, 0x10, 0x24, 0, 0};	/* 0x33cd0 "Simulate" */
MENU dplm = {dplt, dpli, 0, 0, 1, 0x10, 0x24, 0, 0};	/* 0x33ce4 "Duplication" */
MITEM capi[] = {			/* 0x33cf8 -- Capsule */
	cap0, 0, 0, 0x00,	/* "New" */
	cap1, 0, 0, 0x00,	/* "Load" */
	cap2, 0, 0, 0x00,	/* "Include" */
	cap3, 0, 0, 0x00,	/* "Save" */
	cap4, 0, 0, 0x00,	/* "Verify" */
	cap5, 0, 0, 0x00,	/* "Delete" */
	cap6, 0, 0, 0x00,	/* "Print" */
};
MITEM bfdi[] = {			/* 0x33d30 -- Battlefield */
	bfd0, 0, 0, 0x00,	/* "Load" */
	bfd1, 0, 0, 0x00,	/* "Save" */
	bfd2, 0, 0, 0x00,	/* "Delete" */
	bfd3, 0, 0, 0x00,	/* "Print" */
	bfd4, 0, 0, 0x80,	/* "(-" */
	bfd5, 0, 'V', 0x00,	/* "Satellite View" */
	bfd6, 0, 0, 0x80,	/* "(-" */
	bfd7, 0, 0, 0x00,	/* "Fill Map" */
	bfd8, 0, 0, 0x00,	/* "Fill Screen" */
	bfd9, 0, 0, 0x00,	/* "Clear Map" */
	bfd10, 0, 'Q', 0x00,	/* "Exit" */
};
MENU cedm = {cedt, cedi, 0, 0, 10, 0x10, 0x24, 0, 0};	/* 0x33d88 "Edit" */
MENU bedm = {bedt, bedi, 0, 0, 8, 0x10, 0x24, 0, 0};	/* 0x33d9c "Edit" */
MENU empm = {empt, empi, 0, 0, 5, 0x10, 0x24, 0, 0};	/* 0x33db0 "Employee" */
MITEM blki[] = {			/* 0x33dc4 -- Block */
	blk0, 0, 0, 0x00,	/* "Load" */
	blk1, 0, 0, 0x00,	/* "Save" */
	blk2, 0, 0, 0x00,	/* "Delete" */
	blk3, 0, 0, 0x80,	/* "(-" */
	blk4, 0, 0, 0x00,	/* "Clear Block" */
	blk5, 0, 0, 0x00,	/* "Clear Copy" */
};
MENU capm = {capt, capi, 0, 0, 7, 0x10, 0x24, 0, 0};	/* 0x33df4 "Capsule" */
MITEM dski[] = {			/* 0x33e08 -- desk */
	dsk0, 0, 0, 0x00,	/* "About OMEGA" */
	dsk1, 0, 0, 0x80,	/* "(-" */
	dsk2, 0, 'K', 0x00,	/* "Keyboard" */
	dsk3, 0, 0, 0x00,	/* "Mouse" */
	dsk4, 0, 0, 0x00,	/* "Joystick" */
};
MITEM cybi[] = {			/* 0x33e30 -- Cybertank */
	cyb0, 0, 0, 0x00,	/* "New" */
	cyb1, 0, 0, 0x00,	/* "Load" */
	cyb2, 0, 0, 0x00,	/* "Save" */
	cyb3, 0, 0, 0x00,	/* "Save as..." */
	cyb4, 0, 0, 0x00,	/* "Chassis" */
	cyb5, 0, 0, 0x00,	/* "AI" */
	cyb6, 0, 0, 0x00,	/* "Authorize" */
	cyb7, 0, 0, 0x00,	/* "Print" */
	cyb8, 0, 0, 0x00,	/* "Delete" */
	cyb9, 0, 'Q', 0x00,	/* "Exit" */
};
MENU bfdm = {bfdt, bfdi, 0, 0, 11, 0x10, 0x24, 0, 0};	/* 0x33e80 "Battlefield" */

BYTE dsk0[] = "About OMEGA";	/* 0x33e94 */
BYTE dsk1[] = "(-";	/* 0x33ea0 */
BYTE dsk2[] = "Keyboard";	/* 0x33ea4 */
BYTE dsk3[] = "Mouse";	/* 0x33eae */
BYTE dsk4[] = "Joystick";	/* 0x33eb4 */
BYTE dskt[] = "\034\035";	/* 0x33ebe */
BYTE emp0[] = "New Employee";	/* 0x33ec2 */
BYTE emp1[] = "Clearance Evaluation";	/* 0x33ed0 */
BYTE emp2[] = "Continue an Evaluation";	/* 0x33ee6 */
BYTE emp3[] = "Delete a Saved Evaluation";	/* 0x33efe */
BYTE emp4[] = "Call it a day.";	/* 0x33f18 */
BYTE empt[] = "Employee";	/* 0x33f28 */
BYTE smt0[] = "Start a Simulation";	/* 0x33f32 */
BYTE smt1[] = "Continue a Simulation";	/* 0x33f46 */
BYTE smt2[] = "Design a Simulation";	/* 0x33f5c */
BYTE smt3[] = "Print Simulation Stats.";	/* 0x33f70 */
BYTE smt4[] = "Delete Simulation Design";	/* 0x33f88 */
BYTE smt5[] = "Delete Saved Simulation";	/* 0x33fa2 */
BYTE smtt[] = "Simulate";	/* 0x33fba */
BYTE dgn0[] = "Design Cybertank";	/* 0x33fc4 */
BYTE dgn1[] = "Test Cybertank";	/* 0x33fd6 */
BYTE dgn2[] = "Design Battlefield";	/* 0x33fe6 */
BYTE dgn3[] = "Duplication Module";	/* 0x33ffa */
BYTE dgn4[] = "Delete Cybertank";	/* 0x3400e */
BYTE dgnt[] = "Design";	/* 0x34020 */
BYTE evl0[] = "Satellite View";	/* 0x34028 */
BYTE evl1[] = "Display Graphics";	/* 0x34038 */
BYTE evl2[] = "Sound On";	/* 0x3404a */
BYTE evl3[] = "Save Evaluation";	/* 0x34054 */
BYTE evl4[] = "Exit Evaluation";	/* 0x34064 */
BYTE evlt[] = "Evaluation";	/* 0x34074 */
BYTE stp0[] = "Select Cybertank";	/* 0x34080 */
BYTE stp1[] = "Select Teams";	/* 0x34092 */
BYTE stp2[] = "Position Headquarters";	/* 0x340a0 */
BYTE stp3[] = "Load Simulation Design";	/* 0x340b6 */
BYTE stp4[] = "Save Simulation Design";	/* 0x340ce */
BYTE stp5[] = "Exit Setup";	/* 0x340e6 */
BYTE stpt[] = "Design";	/* 0x340f2 */
BYTE cyb0[] = "New";	/* 0x340fa */
BYTE cyb1[] = "Load";	/* 0x340fe */
BYTE cyb2[] = "Save";	/* 0x34104 */
BYTE cyb3[] = "Save as...";	/* 0x3410a */
BYTE cyb4[] = "Chassis";	/* 0x34116 */
BYTE cyb5[] = "AI";	/* 0x3411e */
BYTE cyb6[] = "Authorize";	/* 0x34122 */
BYTE cyb7[] = "Print";	/* 0x3412c */
BYTE cyb8[] = "Delete";	/* 0x34132 */
BYTE cyb9[] = "Exit";	/* 0x3413a */
BYTE cybt[] = "Cybertank";	/* 0x34140 */
BYTE ced0[] = "Undo";	/* 0x3414a */
BYTE ced1[] = "(-";	/* 0x34150 */
BYTE ced2[] = "Cut";	/* 0x34154 */
BYTE ced3[] = "Copy";	/* 0x34158 */
BYTE ced4[] = "Paste";	/* 0x3415e */
BYTE ced5[] = "Clear";	/* 0x34164 */
BYTE ced6[] = "(-";	/* 0x3416a */
BYTE ced7[] = "Select All";	/* 0x3416e */
BYTE ced8[] = "(-";	/* 0x3417a */
BYTE ced9[] = "Expanded text";	/* 0x3417e */
BYTE cedt[] = "Edit";	/* 0x3418c */
BYTE cap0[] = "New";	/* 0x34192 */
BYTE cap1[] = "Load";	/* 0x34196 */
BYTE cap2[] = "Include";	/* 0x3419c */
BYTE cap3[] = "Save";	/* 0x341a4 */
BYTE cap4[] = "Verify";	/* 0x341aa */
BYTE cap5[] = "Delete";	/* 0x341b2 */
BYTE cap6[] = "Print";	/* 0x341ba */
BYTE capt[] = "Capsule";	/* 0x341c0 */
BYTE dbg0[] = "Restart";	/* 0x341c8 */
BYTE dbg1[] = "Satellite View";	/* 0x341d0 */
BYTE dbg2[] = "Sound On";	/* 0x341e0 */
BYTE dbg3[] = "(-";	/* 0x341ea */
BYTE dbg4[] = "Trace Mode On";	/* 0x341ee */
BYTE dbg5[] = "Single Step On";	/* 0x341fc */
BYTE dbg6[] = "(-";	/* 0x3420c */
BYTE dbg7[] = "Exit";	/* 0x34210 */
BYTE dbgt[] = "Debugger";	/* 0x34216 */
BYTE bfd0[] = "Load";	/* 0x34220 */
BYTE bfd1[] = "Save";	/* 0x34226 */
BYTE bfd2[] = "Delete";	/* 0x3422c */
BYTE bfd3[] = "Print";	/* 0x34234 */
BYTE bfd4[] = "(-";	/* 0x3423a */
BYTE bfd5[] = "Satellite View";	/* 0x3423e */
BYTE bfd6[] = "(-";	/* 0x3424e */
BYTE bfd7[] = "Fill Map";	/* 0x34252 */
BYTE bfd8[] = "Fill Screen";	/* 0x3425c */
BYTE bfd9[] = "Clear Map";	/* 0x34268 */
BYTE bfd10[] = "Exit";	/* 0x34272 */
BYTE bfdt[] = "Battlefield";	/* 0x34278 */
BYTE blk0[] = "Load";	/* 0x34284 */
BYTE blk1[] = "Save";	/* 0x3428a */
BYTE blk2[] = "Delete";	/* 0x34290 */
BYTE blk3[] = "(-";	/* 0x34298 */
BYTE blk4[] = "Clear Block";	/* 0x3429c */
BYTE blk5[] = "Clear Copy";	/* 0x342a8 */
BYTE blkt[] = "Block";	/* 0x342b4 */
BYTE bed0[] = "Undo";	/* 0x342ba */
BYTE bed1[] = "(-";	/* 0x342c0 */
BYTE bed2[] = "Display Tiles";	/* 0x342c4 */
BYTE bed3[] = "Display Blocks";	/* 0x342d2 */
BYTE bed4[] = "(-";	/* 0x342e2 */
BYTE bed5[] = "Pen Down";	/* 0x342e6 */
BYTE bed6[] = "Plop mode on";	/* 0x342f0 */
BYTE bed7[] = "Copy mode on";	/* 0x342fe */
BYTE bedt[] = "Edit";	/* 0x3430c */
BYTE sln0[] = "Restart";	/* 0x34312 */
BYTE sln1[] = "Set Number of Battles";	/* 0x3431a */
BYTE sln2[] = "Position CyberTanks";	/* 0x34330 */
BYTE sln3[] = "Satellite View";	/* 0x34344 */
BYTE sln4[] = "Display Numbers";	/* 0x34354 */
BYTE sln5[] = "Display Graphics";	/* 0x34364 */
BYTE sln6[] = "Sound On";	/* 0x34376 */
BYTE sln7[] = "Save Simulation";	/* 0x34380 */
BYTE sln8[] = "Exit Simulation";	/* 0x34390 */
BYTE slnt[] = "Simulation";	/* 0x343a0 */
BYTE dpl0[] = "Exit Duplicator";	/* 0x343ac */
BYTE dplt[] = "Duplication";	/* 0x343bc */

VOID mnubar(n)
WORD n;
{
	WORD	i;
	WORD	*p;

	p = &n + 1;
	mnunew();
	for (i = 0; i < n; i++) {
		mnuadd(mnutab[*p]);
		if (*p != 0)
			mnuitms(i + 1, 1, mnuqry(i + 1, 0, 36), 24);
		p++;
	}
	mnubdrw();
}
