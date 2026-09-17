/*
 * TNKREC.H - a cybertank's record in the battle's work buffer.
 *
 * rdbatl.c and ldtnk.c lay one of these out per tank in the 15376-byte
 * mempool; tnkptr[t] (0x39230) points at tank t's and tnkptr[t + 1]
 * past the program that follows it.  The record is 170 bytes -- rdbatl.c
 * and rstbatl.c read and write it whole with sizeof -- and the tank's
 * program is loaded straight behind it, so tr_mem, its last member, is the
 * start of the program's code and data area and runs on past the record.
 *
 * tr_pc and the eight tr_seg entries point into tr_mem while a battle runs,
 * but a saved battle holds them as offsets from tr_mem; rdbatl.c adds tr_mem
 * back after reading and rstbatl.c subtracts it before writing.  They are
 * LONGs so both forms fit; simexec.c casts tr_pc to fetch through it.
 *
 * Offsets are the ones the image uses.  No code refers to the two pad runs;
 * they only travel with the record when rdbatl.c and rstbatl.c read and write
 * it whole.
 */
#ifndef TNKREC_H
#define TNKREC_H

/*
 * The register file, tr_reg[].  Registers 0..58 are the OCPL system
 * variables: the name each one has in a program is txtres.c's varword[n], and
 * an unnamed slot (0, 2, 3, 12, 20, 21, 27, 40) is one only the simulator
 * writes.  59..65 are the simulator's own state, 66..97 the program's 32 user
 * variables.  A p-code operand with bit 7 set names a variable: below
 * VAR_SYS it is user variable n, tr_reg[R_USER + n]; from VAR_SYS on it is
 * system register n - VAR_SYS.  The parser (ptokstr.c) numbers a program's
 * user variables on first use and refuses a 33rd.
 */
#define R_UNUSED0	0		/* never read or written by name */
#define R_SCANDIR	1		/* SCANDIR */
#define R_SCANRANGE	2		/* the scanner's range: 20, 35 or 50 */
#define R_SCANANGLE	3		/* its angle code: 1..3 by part, 4 the widest */
#define R_SCANDAMAGE	4		/* SCANDAMAGE */
#define R_OBJX		5		/* OBJX */
#define R_OBJY		6		/* OBJY */
#define R_OBJDIST	7		/* OBJDIST */
#define R_OBJTYPE	8		/* OBJTYPE */
#define R_ENEMYX	9		/* ENEMYX */
#define R_ENEMYY	10		/* ENEMYY */
#define R_ENEMYDIST	11		/* ENEMYDIST */
#define R_ENEMYTYPE	12		/* the enemy found: tank + 128, 0 for none */
#define R_OBSTACLEX	13		/* OBSTACLEX */
#define R_OBSTACLEY	14		/* OBSTACLEY */
#define R_OBSTACLEDIST	15		/* OBSTACLEDIST */
#define R_OBSTACLETYPE	16		/* OBSTACLETYPE */
#define R_INTDAMAGE	17		/* INTDAMAGE */
#define R_FUELLEVEL	18		/* FUELLEVEL */
#define R_TANKDIR	19		/* TANKDIR, the hull's direction 0..7 */
#define R_TANKDESTX	20		/* the column a move is heading for */
#define R_TANKDESTY	21		/* and its row */
#define R_TANKX		22		/* TANKX, the tank's column */
#define R_TANKY		23		/* TANKY, its row */
#define R_TREADDAMAGE	24		/* TREADDAMAGE */
#define R_ARMORDAMAGE	25		/* ARMORDAMAGE */
#define R_TANKNUM	26		/* TANKNUM */
#define R_TANKWEAPON	27		/* the weapon part, tr_part[3] */
#define R_WEAPDAMAGE	28		/* WEAPDAMAGE */
#define R_ALLYX		29		/* ALLYX: the ally's report, 29..39 */
#define R_ALLYY		30		/* ALLYY */
#define R_ALLYDIST	31		/* ALLYDIST */
#define R_ALLYDIR	32		/* ALLYDIR */
#define R_ALLYENEMYX	33		/* ALLYENEMYX */
#define R_ALLYENEMYY	34		/* ALLYENEMYY */
#define R_ALLYENEMYDIST	35		/* ALLYENEMYDIST */
#define R_ALLYENEMYDIR	36		/* ALLYENEMYDIR */
#define R_KITSLEFT	37		/* KITSLEFT */
#define R_REMOTESLEFT	38		/* REMOTESLEFT */
#define R_ALLYCODE	39		/* ALLYCODE */
#define R_WINS		40		/* battles survived; kept across battles */
#define R_XYDIST	41		/* XYDIST */
#define R_ENEMYHQX	42		/* ENEMYHQX */
#define R_ENEMYHQY	43		/* ENEMYHQY */
#define R_ENEMYHQDIST	44		/* ENEMYHQDIST */
#define R_RANDOMNUM	45		/* RANDOMNUM */
#define R_COPYNUM	46		/* COPYNUM */
#define R_ALLYNUM	47		/* ALLYNUM */
#define R_COPYX		48		/* COPYX: COPY DATA's copy of 29..39, 48..58 */
#define R_COPYY		49		/* COPYY */
#define R_COPYDIST	50		/* COPYDIST */
#define R_COPYDIR	51		/* COPYDIR */
#define R_COPYENEMYX	52		/* COPYENEMYX */
#define R_COPYENEMYY	53		/* COPYENEMYY */
#define R_COPYENEMYDIST	54		/* COPYENEMYDIST */
#define R_COPYENEMYDIR	55		/* COPYENEMYDIR */
#define R_COPYCODE	56		/* COPYCODE */
#define R_ALLYHQX	57		/* ALLYHQX */
#define R_ALLYHQY	58		/* ALLYHQY */
#define R_SCANLOCK	59		/* the tank the scanner is locked on, low nibble */
#define R_SHIELDUP	60		/* the shield is raised */
#define R_ISDEAD	61		/* DEAD_NO, DEAD_HIT, DEAD_GONE */
#define R_DRAWDIR	62		/* the direction the tank is drawn facing */
#define R_SCANMODE	63		/* what the last scan looked for */
#define R_COMMLINK	64		/* the CommLink is switched on */
#define R_UNUSED65	65		/* never read or written by name */
#define R_USER		66		/* user variable 0; 66..97 */

#define NSYSVAR		59		/* system registers a program can name */
#define NUSERVAR	32		/* user variables a program may have */
#define NREG		98		/* tr_reg[]: 66 registers and the user variables */
#define VAR_SYS		48		/* operand variable numbers from here are system */

/*
 * The chassis choices, in parts[] (dsgscr.c) and a design's cybpart[] and
 * a tank's tr_part[] order; PART_SPECIAL is parts[]'s row of special items.
 */
#define PART_CLASS	0
#define PART_FUEL	1
#define PART_DRIVE	2
#define PART_WEAPON	3
#define PART_SCANNER	4
#define PART_SPECIAL	5

/*
 * The weapons, tr_part[PART_WEAPON], and the shot each fires (dofire).
 */
#define WP_NONE		0
#define WP_PIERCING	1
#define WP_EXPLOSIVE	2
#define WP_HEAT		3
#define WP_LASER	4
#define WP_TURBOLASER	5
#define WP_GAUSS	6
#define WP_PLASMA	7
#define WP_NUKE		8
#define SH_SHELL	0	/* the three shells and the nuke */
#define SH_GAUSS	1
#define SH_PLASMA	2
#define SH_BEAM		3	/* the lasers, drawn as a line */

/*
 * A damage register (R_ARMORDAMAGE, R_TREADDAMAGE, ...) runs up to
 * DMG_MAX, where tnkhurt() caps it: the part is destroyed, and for the
 * armour or the internals the tank with it.
 */
#define DMG_MAX		100

/*
 * R_ISDEAD: a tank whose armour or internals are destroyed, or that
 * self-destructs, is marked DEAD_HIT; simkill() blows it up at the end of
 * the cycle and leaves DEAD_GONE.
 * Most tests only ask whether it is nonzero.
 */
#define DEAD_NO		0
#define DEAD_HIT	1
#define DEAD_GONE	(-1)

/*
 * The special items, parts[]'s PART_SPECIAL row, each a flag in tr_spcl[].
 */
#define SI_MISER	0	/* Energy Miser: burns fuel half as often */
#define SI_COMMLINK	1	/* Comm-Link */
#define SI_REPAIR	2	/* Repair Kit */
#define SI_LOCK		3	/* Scanner Lock */
#define SI_LISTENER	4	/* Listener: hears scanner locks */
#define SI_JAMMER	5	/* Jammer */
#define SI_LAUNCHER	6	/* Launcher: remote scanners */
#define SI_SHIELD	7	/* Shield */
#define SI_ACCEL	8	/* Accelerator: also runs on the fast pass */

/*
 * What the opcodes cost, in battle cycles loaded into tr_wait.  A move
 * costs CY_MOVE plus the chassis's and the drive's shares (tnkmove.c); an
 * accelerated tank runs on the fast pass only while it owes no more than
 * CY_FASTPASS.
 */
#define CY_DETECT	4	/* DETECT OBSTRUCTION */
#define CY_SCAN		8	/* SCAN FOR */
#define CY_LOCK		5	/* LOCK and UNLOCK SCANNER */
#define CY_JAM		8	/* JAM SCANNERS */
#define CY_REMOTE	15	/* LAUNCH REMOTE SCANNER */
#define CY_ROTATE	16	/* ROTATE SCANNER, TURN TANK */
#define CY_MOVE		40	/* MOVE */
#define CY_SHELL	50	/* FIRE: a shell or the nuke */
#define CY_BEAM		30	/* FIRE: a laser */
#define CY_GAUSS	40	/* FIRE: gauss or plasma */
#define CY_RAISE	10	/* RAISE SHIELD */
#define CY_LOWER	5	/* LOWER SHIELD */
#define CY_REPAIR	60	/* REPAIR */
#define CY_FASTPASS	10

/*
 * doscan()'s kinds, also kept in R_SCANMODE: the three SCAN FORs and the
 * three DETECT OBSTRUCTIONs, looking along a heading given in the
 * statement, the hull's or the scanner's.
 */
#define SK_OBJECT	1	/* the closest object */
#define SK_ENEMY	2	/* an enemy tank */
#define SK_HQ		3	/* the enemy HQ */
#define SK_OBSDIR	4	/* obstruction at <dir> */
#define SK_OBSTANK	5	/* at the tank's heading */
#define SK_OBSSCAN	6	/* at the scanner's heading */

/*
 * A scan's type register (R_OBJTYPE, R_ENEMYTYPE) holds a terrain class
 * (TT_*) or, for a tank, FT_TANK plus the tank's number (FT_WHO); an
 * obstruction scan reports a tank as OB_TANK.  The lock (R_SCANLOCK) keeps
 * the tank in FT_WHO and the scan it came from in the high nibble, or
 * FT_TANK when what it locked was not a tank.
 */
#define FT_TANK		0x80
#define FT_WHO		15
#define OB_TANK		7
#define LK_OBJECT	0x10	/* locked from a SCAN FOR OBJECT */
#define LK_ENEMY	0x20	/* from a SCAN FOR ENEMY */
#define LK_SHIFT	4

struct tnkrec {
	BYTE	tr_pad0[9];		/* 0 -- not referenced */
	BYTE	tr_part[5];		/* 9 -- one index into parts[i] per chassis
					   choice: the .TN header's bytes 2..6 */
	BYTE	tr_spcl[9];		/* 14 -- one flag per special item: the
					   .TN header's bytes 7..15 */
	BYTE	tr_pad23[9];		/* 23 -- not referenced */
	LONG	tr_pc;			/* 32 -- the program counter */
	LONG	tr_seg[8];		/* 36 -- the DO/GOSUB return stack */
	BYTE	tr_wait;		/* 68 -- cycles still owed for the last opcode:
					   the opcodes load it (move.b #n,68(a0)) and
					   the battle loop counts it down (0x1c51e) */
	BYTE	tr_depth;		/* 69 -- how deep the return stack is: bumped
					   at 0x19b28, dropped at 0x1b192 */
	BYTE	tr_reg[NREG];		/* 70 -- the register file, the OCPL variables:
					   INVGet (0x2cdde) reads register n as
					   tr_reg[n] */
	BYTE	tr_mem[2];		/* 168 -- the code and data area */
};

#endif
