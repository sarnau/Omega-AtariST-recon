/*
 * COMMONS.H - what commons.c defines for the other modules.
 *
 * Three of the commons are records: cybdsgn, the prototype design, simcpu,
 * the simulation image, and simstat, the simulation status (status.h).
 */
#ifndef COMMONS_H
#define COMMONS_H

#include "dialog.h"
#include "sound.h"
#include "status.h"
#include "tile.h"
#include "tnkrec.h"

/*
 * The prototype design, 32 bytes at 0x38f66.  edcmds.c reads and writes its
 * four fields one after the other.
 */
struct cybdsgn {
	BYTE	cybname[9];		/* +0  the design's name */
	BYTE	cybpart[5];		/* +9  its five choices */
	BYTE	cybspcl[9];		/* +14 its nine special-item flags */
	BYTE	cybpass[9];		/* +23 */
};

/*
 * The simulation image, 272 bytes at 0x38f90: rdsim.c reads it and wrtsim.c
 * writes it whole, and a battle file carries it.  The roster, the teams and
 * the battle field are its fields.  The roster holds NTANK tanks: the primary
 * and up to fourteen others.
 */
#define NTANK		15

/*
 * tkteams[i], a nibble each: the team (TM_TEAM) in the low one, the
 * tank's place in its team in the high one (>> TM_PLACE).  The teams are
 * TEAM_NONE, TEAM_1 and TEAM_2, which also index simstat.tmlive[].
 */
#define TM_TEAM		15
#define TM_PLACE	4
#define TEAM_NONE	0
#define TEAM_1		1
#define TEAM_2		2
#define TEAMOF(i)	(simcpu.tkteams[i] & TM_TEAM)
#define PLACEOF(i)	(simcpu.tkteams[i] >> TM_PLACE)

/*
 * The eight compass headings (R_TANKDIR, R_SCANDIR, the DIR operands),
 * clockwise from north; the odd ones are the diagonals.  dirto() answers
 * 1..DIR_COUNT, north as DIR_COUNT, which DIR_MASK folds to DIR_N.
 */
#define DIR_N		0
#define DIR_NE		1
#define DIR_E		2
#define DIR_SE		3
#define DIR_S		4
#define DIR_SW		5
#define DIR_W		6
#define DIR_NW		7
#define DIR_COUNT	8
#define DIR_MASK	7
#define DIR_DIAG	1	/* set on a diagonal */
#define DIR_BACK	4	/* added for the opposite heading */

/*
 * The map view shows MAPVIEW squares each way, centred on currow, curcol:
 * vwtop() and vwleft() are the centre less MAPVIEW / 2.
 */
#define MAPVIEW		9

/*
 * The battlefield: MAPSIZE squares each way, the outer ring (row or
 * column 0 or MAPLAST) its wall.  A square's byte is its terrain code
 * (FM_CODE) with FM_TANK set while a tank stands on it -- or, in the
 * battlefield editor, while the square is marked.  A team's start row
 * (simstat.posrow) of POS_NONE has not been chosen; anything MAPSIZE or
 * above counts as that.
 */
#define MAPSIZE		64
#define MAPLAST		(MAPSIZE - 1)
#define FM_TANK		0x80
#define FM_CODE		0x7f
#define POS_NONE	127

/*
 * lastval[] caches the value last drawn in each of the status panel's
 * NLASTVAL fields (statdrw.c), or of the register page's rows in a test
 * run (varshow.c), and holds LV_UNSET until its field has been drawn
 * once.  The first NGAUGE slots are the gauges and slot LV_TANK the
 * tank's name, which the register page skips.
 */
#define LV_UNSET	127
#define NLASTVAL	18
#define NGAUGE		6
#define LV_TANK		6

/*
 * The screens main() dispatches.  Each screen function takes the number of
 * the screen before it and returns the next; SCR_QUIT ends the game.  While
 * a screen runs, nxtscr is NX_STAY; a menu or button sets it to the next
 * screen, or to NX_REPAINT to paint this one again, or NX_REDIALOG to set
 * up only its dialog again (a screen without that inner loop repaints).
 */
#define NX_REDIALOG	-2
#define NX_REPAINT	-1
#define NX_STAY		0
#define SCR_LOGIN	1	/* login */
#define SCR_MAIN	2	/* mainscr, the operations screen (default) */
#define SCR_EVAL	3	/* evlscr: runsim's evaluation */
#define SCR_SIMSET	4	/* simset, the simulation setup */
#define SCR_POSITION	5	/* posset, the start positions */
#define SCR_TEAMS	6	/* teamsel */
#define SCR_DESIGN	7	/* dsgscr, the design module */
#define SCR_CHASSIS	8	/* chasscr */
#define SCR_EDITOR	9	/* editscr, the program editor */
#define SCR_AUTH	10	/* authscr: authorize a design */
#define SCR_TEST	11	/* tstscr: runsim's test run */
#define SCR_TERRAIN	12	/* terscr, the battlefield editor */
#define SCR_SIM		13	/* simscr: runsim's simulation */
#define SCR_BATTLE	14	/* btlscr */
#define SCR_DUP		15	/* dupscr, the duplicator */
#define SCR_VERIFY	16	/* vrfyscr: verify a design */
#define SCR_PROMO	17	/* promo, the promotion board */
#define SCR_QUIT	20

/*
 * simmode, runsim()'s mode: which of the three screens runs the machine.
 */
#define SM_SIM		1	/* SCR_SIM, the simulation */
#define SM_EVAL		2	/* SCR_EVAL, the evaluation */
#define SM_TEST		3	/* SCR_TEST, the test run */

/*
 * prtkind: the kind of document open, which chksave() saves and prncovr()
 * titles.
 */
#define PK_NONE		0
#define PK_DESIGN	1	/* a cybertank design, .DSN */
#define PK_CAPSULE	2	/* an AI capsule, .CAP */
#define PK_FIELD	3	/* a battlefield, .FLD */
#define PK_SIM		4	/* a battle simulation, .SIM */
#define PK_EVAL		5	/* a clearance evaluation */
#define PK_SAVEDSIM	6	/* a simulation in progress, .SIP */
#define PK_SAVEDEVAL	7	/* an evaluation in progress, .EIP */

struct simcpu {
	BYTE	numtank;		/* +0   entries in tkteams */
	BYTE	sc_pad1;
	BYTE	numbatl;		/* +2   battles fought so far */
	BYTE	sc_pad3;
	BYTE	tanknam[NTANK][9];	/* +4   the roster; [0] the primary */
	BYTE	tkteams[NTANK];		/* +139 each one's team and place */
	BYTE	fldname[9];		/* +154 "SMALL"/"HOUSTON"/"AUSTIN" */
	BYTE	strty[2];		/* +163 the two teams' start rows */
	BYTE	strtx[2];		/* +165 their start columns */
	BYTE	tkranks[NTANK][7];	/* +167 times finished in each place */
};

EXTERN BYTE simname[];			/* 0x38eb2 -- the name the selector filled in */
EXTERN BYTE lastval[];			/* 0x38f04 -- the value last drawn per item */
EXTERN WORD omapx;			/* 0x38f16 -- write-only shadow of mapx */
EXTERN BYTE simrun;			/* 0x38f18 -- advance the battle one pass */
EXTERN WORD mapx;			/* 0x38f1a -- viewport column, 0-based */
EXTERN BYTE simstep;			/* 0x38f1c -- single-step mode is on */
EXTERN WORD clipbot;			/* 0x38f1e */
EXTERN SNDSLOT sndslot[];		/* 0x38f20 */
EXTERN struct cybdsgn cybdsgn;		/* 0x38f66 -- the prototype design */
EXTERN WORD cliplft;			/* 0x38f86 */
EXTERN BYTE butthen;			/* 0x38f88 -- a THEN operand is waiting */
EXTERN BYTE ismono;			/* 0x38f8a -- high-resolution monochrome screen */
EXTERN BYTE edcmd;			/* 0x38f8c -- the edit command code */
EXTERN WORD prtkind;			/* 0x38f8e -- the document open */
EXTERN struct simcpu simcpu;		/* 0x38f90 -- the simulation image */
EXTERN LONG idleptr;			/* 0x390a0 */
EXTERN BYTE *symtab;			/* 0x390a4 -- the tested tank's symbol table */
EXTERN BYTE *butdata;			/* 0x390aa -- the BUTTONS.DAT image */
EXTERN BYTE *pcend;			/* 0x390ae */
EXTERN LONG mempool;			/* 0x390b2 -- the 15376-byte Malloc pool */
EXTERN BYTE butbrch;			/* 0x390b8 -- the panel is in branch mode */
EXTERN BYTE edchg;			/* 0x390ba -- the program text is modified */
EXTERN WORD nxtscr;			/* 0x390bc -- why the loop ended */
EXTERN LONG rseed;			/* 0x390c2 */
EXTERN WORD curlist;			/* 0x390c6 -- the list shown; 0 = pool */
EXTERN WORD cursel;			/* 0x390c8 -- the highlighted line in it */
EXTERN BYTE *scantbl;			/* 0x390ca -- scantbl.dat, read into the pool */
EXTERN UWORD linewds;			/* 0x390ce -- words per scan line */
EXTERN BYTE hdmode;			/* 0x390d0 -- hard-drive mode: no ID disk to insert */
EXTERN WORD mapy;			/* 0x390d4 -- viewport row, 0-based */
EXTERN struct dlgitem *dlgbase;		/* 0x390d6 -- the dialog item array */
EXTERN BYTE curtank;			/* 0x390da -- the tank the display follows */
EXTERN WORD nbattle;			/* 0x390dc */
EXTERN WORD savpage;			/* 0x390e0 */
EXTERN BYTE currow;			/* 0x390e2 -- viewport centre row */
EXTERN TLBHDR tlbhdr[];			/* 0x390e4 */
EXTERN WORD batlcur;			/* 0x39134 -- the battle now under way */
EXTERN BYTE clickon;			/* 0x39136 */
EXTERN UBYTE *synbuf;			/* 0x39138 -- COINED */
EXTERN WORD *synidx;			/* 0x3913c -- COINED */
EXTERN WORD batltot;			/* 0x39140 -- battles in the run */
EXTERN BYTE curcol;			/* 0x39142 -- viewport centre column */
EXTERN WORD cliptop;			/* 0x39144 */
EXTERN BYTE *nsyndat;			/* 0x39146 -- the NEW_SYN.DAT image */
EXTERN WORD varofs[];			/* 0x3914a -- one offset per variable, and where the one before ends */
EXTERN WORD planecnt;			/* 0x3922a */
EXTERN UWORD nplanes;			/* 0x3922c -- words between plane-mates */
EXTERN struct tnkrec *tnkptr[];		/* 0x39230 -- each tank's block; [t + 1] ends block t */
EXTERN LONG scrdraw;			/* 0x39270 -- the page being drawn into */
EXTERN BYTE numvar;			/* 0x39276 -- variables in the table */
EXTERN WORD optword;			/* 0x39278 -- the simulation option bits */
EXTERN WORD simmode;			/* 0x3927a -- which screen owns the machine */
EXTERN WORD butwid;			/* 0x3927c -- widest label, in characters */
EXTERN WORD syntype;			/* 0x3927e -- the menu record's type byte */
EXTERN WORD synarg;			/* 0x39280 -- and its argument byte */
EXTERN BYTE titlbuf[];			/* 0x39282 -- the title the editor draws */
EXTERN BYTE *synptr;			/* 0x392a2 -- current run of syntax bytes */
EXTERN BYTE iscolor;			/* 0x392a6 -- low-resolution 4-plane colour screen */
EXTERN WORD cliprgt;			/* 0x392a8 */
EXTERN struct sstat simstat;		/* 0x392aa -- the simulation status */
EXTERN BYTE numlbl;			/* 0x392da -- labels in the table */
EXTERN LONG toffset[][97];		/* 0x392dc -- tlib.c's */
EXTERN WORD omapy;			/* 0x39efc -- write-only shadow of mapy */
EXTERN BYTE gCurLbl[];			/* 0x39efe -- ptokinp.c's */
EXTERN WORD varpage;			/* 0x39f0c */
EXTERN BYTE fldmap[MAPSIZE][MAPSIZE];	/* 0x39f0e -- the battlefield */
EXTERN BYTE varmap[];			/* 0x3af0e -- label -> user variable, < 0 unused */
EXTERN LONG drawadr;			/* 0x3af80 -- where drwmove() left the draw address */
EXTERN BYTE uidfile[];			/* 0x3af84 -- the .UID path */
EXTERN LONG scralt;			/* 0x3afd4 -- the other page */
EXTERN BYTE butbuf[];			/* 0x3afd8 -- the label ButGetWd returns */
EXTERN BYTE *pcbase;			/* 0x3afec */

#endif
