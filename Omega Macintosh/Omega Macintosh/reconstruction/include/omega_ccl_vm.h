#ifndef OMEGA_CCL_VM_H
#define OMEGA_CCL_VM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * These two are the sizes of the operand encoding space, not counts of
 * variables: a tank has 32 user variables (an assignment masks its
 * destination to five bits) and 59 nameable system registers inside a
 * 98-byte register file.  The original does not bounds-check the read, so
 * operand bytes 0xA0-0xAF run past the register file into the program
 * image; the arrays below make that safe on the host.
 */
enum {
    OMEGA_CCL_USER_VARIABLES = 48,
    OMEGA_CCL_SYSTEM_VARIABLES = 80,
    OMEGA_CCL_RETURN_DEPTH = 8
};

/* Cycle costs the opcodes charge, at tank + 68 (tnkrec.h's CY_*). */
enum {
    OMEGA_CCL_CY_LOWER = 5,
    OMEGA_CCL_CY_RAISE = 10,
    OMEGA_CCL_CY_ROTATE = 16,
    OMEGA_CCL_CY_MOVE = 40,
    OMEGA_CCL_CY_FASTPASS = 10,
    /*
     * CY_LOCK, what LOCK and UNLOCK SCANNER cost, and they really do cost the
     * same: `moveq #5 / moveb %d0,%a0@(68)' closes lokscan at 0x2C27C and
     * unlscn at 0x2C9A8.  unlscn() is both optab slot 25's whole body and the
     * helper scnlock() drops a broken lock through.
     */
    OMEGA_CCL_CY_LOCK = 5,
    /*
     * CY_JAM, what JAM SCANNER SIGNAL costs: `moveq #8 / moveb %d0,%a0@(68)'
     * at 0x2BF3E, the last thing jamscan does and only with the Jammer
     * fitted.  The same 8 a SCAN FOR costs, and twice a LOCK.
     */
    OMEGA_CCL_CY_JAM = 8,
    /*
     * CY_REMOTE, what LAUNCH REMOTE SCANNER costs: `moveq #15 / moveb
     * %d0,%a0@(68)' at 0x2C0A4.  The dearest statement in the lock group, and
     * it also spends one of the tank's remotes.
     */
    OMEGA_CCL_CY_REMOTE = 15,
    /*
     * What a FIRE costs, by weapon class.  dofire() (0x2B04C) charges one of
     * the three out of its switch on tr_part[PART_WEAPON]: `moveq #50' at
     * 0x2B0B6, `moveq #30' at 0x2B0C6 and `moveq #40' at 0x2B0D8, each
     * followed by `moveb %d0,%a0@(68)'.
     */
    OMEGA_CCL_CY_SHELL = 50,
    OMEGA_CCL_CY_BEAM = 30,
    OMEGA_CCL_CY_GAUSS = 40,
    /*
     * CY_DETECT and CY_SCAN, which doscan() (0x2AB06) picks between on its
     * FIRST argument and nothing else: `cmpiw #4,%fp@(8) / blts' at 0x2AB14,
     * then `moveq #4 / moveb %d0,%a0@(68)' at 0x2AB20 for a DETECT and
     * `moveq #8' at 0x2AB34 for a SCAN.  A scan costs twice a detect, and
     * the scan arm also clears the scanner lock on the way past.
     */
    OMEGA_CCL_CY_DETECT = 4,
    OMEGA_CCL_CY_SCAN = 8,
    /*
     * CY_REPAIR, the dearest cooldown in the table and the LAST of
     * tnkrec.h's fourteen CY_* to get a reconstructed charger: `moveq #60 /
     * moveb %d0,%a0@(68)' at 0x2C4A0 inside repair() (0x2C41C), the private
     * helper all five REPAIR statements forward to.  It is charged only when
     * the part was actually damaged -- see the handler -- so a REPAIR on an
     * intact part spends a kit and costs no cycles at all.
     */
    OMEGA_CCL_CY_REPAIR = 60
};

/*
 * What one repair kit is worth.  repair() (0x2C41C) takes
 * `rand(KIT_ROLL) + rand(KIT_ROLL) + KIT_BASE' off the damage register and
 * floors the result with max(): `movew #16,%sp@-' twice at 0x2C460 and
 * 0x2C474 into rand() (jump-table entry 186, 0x2EAAC) and `subqw #5,%d1' at
 * 0x2C488.  rand(n) answers 0..n-1, so a kit takes 5..35 off the damage,
 * averaging 20 -- and a tank's four kits cannot be relied on to clear a part
 * that is fully wrecked, since four of the worst rolls come to 20.
 */
enum { OMEGA_CCL_KIT_ROLL = 16, OMEGA_CCL_KIT_BASE = 5 };

/*
 * tr_part[PART_WEAPON]'s eight choices (tnkrec.h's WP_*), and the four shot
 * kinds tnkfire() draws (SH_*).  dofire()'s switch pairs them: 1, 2, 3 and 8
 * are shells, 4 and 5 beams, 6 and 7 the two heavy rounds, whose kind is the
 * part number less (WP_GAUSS - SH_GAUSS).
 *
 * The pairing is read off the Macintosh switch table at 0x2B09C, which is the
 * dense form -- bounds 1 and 8, a default displacement, then eight case
 * displacements, each relative to its own word.  Cases 1, 2, 3 and 8 all
 * resolve to 0x2B0B2, cases 4 and 5 to 0x2B0C2 and cases 6 and 7 to 0x2B0D4.
 */
enum {
    OMEGA_CCL_WP_NONE = 0,
    OMEGA_CCL_WP_PIERCING = 1,
    OMEGA_CCL_WP_EXPLOSIVE = 2,
    OMEGA_CCL_WP_HEAT = 3,
    OMEGA_CCL_WP_LASER = 4,
    OMEGA_CCL_WP_TURBOLASER = 5,
    OMEGA_CCL_WP_GAUSS = 6,
    OMEGA_CCL_WP_PLASMA = 7,
    OMEGA_CCL_WP_NUKE = 8,
    OMEGA_CCL_WEAPON_COUNT = 8
};

enum {
    OMEGA_CCL_SH_SHELL = 0,
    OMEGA_CCL_SH_GAUSS = 1,
    OMEGA_CCL_SH_PLASMA = 2,
    OMEGA_CCL_SH_BEAM = 3
};

/*
 * HOW FAR A ROUND GOES, and it is not a refusal.  dofire()'s walk runs at
 * most four steps and then fires at wherever it has got to: `clrw %fp@(-10)'
 * at 0x2B120 and `cmpiw #4,%fp@(-10) / blts' at 0x2B182.  A FIRE at a square
 * ten away therefore lands FOUR squares along the line, with no refusal and
 * the full cost paid.  This is the number every WITHIN / BEYOND WEAPON RANGE
 * opcode tests against, enforced here by the walk.
 */
enum { OMEGA_CCL_FIRE_RANGE = 4 };

/* hitdmg[] is five rows -- one per register in hitreg[] -- of eight weapons. */
enum { OMEGA_CCL_HIT_ROWS = 5 };

enum {
    /* Offsets from the native system-variable base at tank + 0x46. */
    OMEGA_CCL_SYS_SCANNER_DIRECTION = 0x01,
    OMEGA_CCL_SYS_FUEL_LEVEL = 0x12,
    OMEGA_CCL_SYS_MOVE_DIRECTION = 0x13,
    OMEGA_CCL_SYS_DESTINATION_X = 0x14,
    OMEGA_CCL_SYS_DESTINATION_Y = 0x15,
    OMEGA_CCL_SYS_TANK_X = 0x16,
    OMEGA_CCL_SYS_TANK_Y = 0x17,
    OMEGA_CCL_SYS_TREAD_DAMAGE = 0x18,
    OMEGA_CCL_SYS_WEAPON_DAMAGE = 0x1c,
    OMEGA_CCL_SYS_XY_DISTANCE = 0x29,
    OMEGA_CCL_SYS_RANDOM_NUMBER = 0x2d,
    OMEGA_CCL_SYS_SHIELD_UP = 0x3c,
    /*
     * The other three damage registers tnkhurt() drives, and R_ISDEAD.
     * tnkrec.h: R_SCANDAMAGE 4, R_INTDAMAGE 17, R_ARMORDAMAGE 25,
     * R_ISDEAD 61.  The Macintosh tnkmove (0x2CBE8) pushes exactly 4, 17,
     * 24, 25 and 28 into tnkhurt (0x2A4B8), and tnkhurt itself tests
     * `reg == 17 || reg == 25' at 0x2A532 and reads register 61 at
     * 0x2A542.
     */
    OMEGA_CCL_SYS_SCANNER_DAMAGE = 0x04,
    OMEGA_CCL_SYS_INTERNAL_DAMAGE = 0x11,
    OMEGA_CCL_SYS_ARMOR_DAMAGE = 0x19,
    OMEGA_CCL_SYS_IS_DEAD = 0x3d,
    /*
     * The scanner's own four, which the pass's scanning half needs.
     * tnkrec.h: R_SCANANGLE 3, R_OBJTYPE 8, R_ENEMYTYPE 12, R_SCANLOCK 59.
     *
     * The scheduler reads 3 and 4 as its gate on the whole of scanning
     * (Macintosh 0x2D484 `cmpib #100,%a0@(74)' and 0x2D490
     * `tstb %a0@(73)' -- tr_reg[] starts at tank + 70, so 74 is register 4
     * and 73 register 3), scnlock() reads 59 at 0x2CA4A (`moveb
     * %a0@(129),%d0') and writes registers 5/6 or 9/10 as `slot - 3' and
     * `slot - 2' at 0x2CB0A and 0x2CB18 (offsets 67 and 68).
     *
     * scnlock() and tnkdist() reach registers 5/6, 9/10, 7 and 11 as the
     * (X, Y, DIST) triple below each type register; the seven FIRE
     * statements name four of those pairs outright, which is where the eight
     * numbers below it come from.
     */
    OMEGA_CCL_SYS_SCAN_ANGLE = 0x03,
    OMEGA_CCL_SYS_OBJECT_TYPE = 0x08,
    OMEGA_CCL_SYS_ENEMY_TYPE = 0x0c,
    OMEGA_CCL_SYS_SCAN_LOCK = 0x3b,
    /*
     * The rest of what the sweep engine touches (tnkrec.h: R_SCANRANGE 2,
     * R_OBSTACLETYPE 16, R_DRAWDIR 62, R_SCANMODE 63).
     *
     * WHICH OF 2 AND 3 IS WHICH, settled from the Macintosh and not from the
     * ST source's local names, which read backwards.  batlset derives both
     * from the SCANNER part (tr_part[4], tank + 13) at 0x2D1B2: register 3,
     * at tank + 73, gets 4 for part 10 and `(n - 1) % 3 + 1' otherwise
     * (0x2D1CA, 0x2D1E4) -- so 1..4, an ANGLE CODE; register 2, at tank + 72,
     * gets 20, 35 or 50 in three bands of the same part (0x2D1F8..0x2D206) --
     * a RANGE.  doscan then reads tank + 73 into the variable it scales by
     * `asll #4' to index scantbl[]'s 40-word header (0x2AC0C, 0x2AC5C) and
     * tank + 72 into the loop counter (0x2AC1A, 0x2AFAC).  So the ANGLE picks
     * the fan -- one of five rows of eight headings -- and the RANGE is the
     * number of rays walked along it.  The ST's doscan.c calls the first
     * `range' and the second `n', which is what reads oddly; the registers
     * themselves are named for what the player sees.
     *
     * R_DRAWDIR is not doscan's own: tnkrot() (jump-table entry 102,
     * 0x5B42) ends `INVSet(tank, 62, dir)' at 0x5BE2, OUTSIDE its drawing
     * guard, and doscan calls it on every sweep.  So a DETECT at an operand
     * heading swings the drawn turret to that heading while leaving
     * R_SCANDIR alone.
     */
    OMEGA_CCL_SYS_SCAN_RANGE = 0x02,
    OMEGA_CCL_SYS_OBSTACLE_TYPE = 0x10,
    OMEGA_CCL_SYS_DRAW_DIR = 0x3e,
    OMEGA_CCL_SYS_SCAN_MODE = 0x3f,
    /*
     * The four stored squares the FIRE statements hand to dofire(), each a
     * (column, row) pair in that register order (tnkrec.h: R_OBJX 5, R_OBJY
     * 6, R_ENEMYX 9, R_ENEMYY 10, R_OBSTACLEX 13, R_OBSTACLEY 14,
     * R_ENEMYHQX 42, R_ENEMYHQY 43).
     *
     * All eight are pinned by the Macintosh handler that reads them, at
     * tank + 70 + r: firobj (0x2B30C) reads offsets 75 and 76, firetnk
     * (0x2B3A0) 79 and 80, firobs (0x2B32C) 83 and 84, firehq (0x2B2EC) 112
     * and 113.  In each one the X register is loaded and pushed FIRST, which
     * makes it dofire()'s SECOND parameter -- the column.
     */
    OMEGA_CCL_SYS_OBJECT_X = 0x05,
    OMEGA_CCL_SYS_OBJECT_Y = 0x06,
    OMEGA_CCL_SYS_ENEMY_X = 0x09,
    OMEGA_CCL_SYS_ENEMY_Y = 0x0a,
    /*
     * R_ENEMYDIST 11, the third member of the ENEMY triple.  LAUNCH REMOTE
     * SCANNER is what puts a range there without a sweep: `moveb
     * %fp@(-13),%a0@(81)' at 0x2C0F6 -- tank + 70 + 11 -- writes the winning
     * distance DIRECTLY, no INVSet and so no 0..100 clamp.
     */
    OMEGA_CCL_SYS_ENEMY_DIST = 0x0b,
    OMEGA_CCL_SYS_OBSTACLE_X = 0x0d,
    OMEGA_CCL_SYS_OBSTACLE_Y = 0x0e,
    OMEGA_CCL_SYS_ENEMY_HQ_X = 0x2a,
    OMEGA_CCL_SYS_ENEMY_HQ_Y = 0x2b,
    /*
     * THE OTHER THREE MEMBERS OF tnkdist()'s (X, Y, DIST) TRIPLES -- R_OBJDIST
     * 7, R_OBSTACLEDIST 15 and R_ENEMYHQDIST 44 -- which the predicate IF
     * statements read and nothing else does.  All three are pinned by the
     * Macintosh handler that reads them, at tank + 70 + r: objnear (0x2BAFE)
     * and objbeyd (0x2BB3C) read offset 77, obstrct (0x2BC38) and notobst
     * (0x2B90A) offset 85, ehqnear (0x2B786) and ehqbeyd (0x2B7C4) offset 114.
     *
     * tnkdist() writes all four DIST registers through INVSet, so they are
     * clamped to 0..100; LAUNCH writes register 11 directly but with a
     * Chebyshev distance on a 64x64 board, so at most 63.  That is why the
     * signed byte compares below ("<= 4", "> 4", "== 1") can be written
     * against the plain value: nothing reachable puts a byte over 127 in one
     * of them.  R_XYDIST 41, which GET DISTANCE TO writes with a bare `moveb'
     * and no clamp, is NOT one of these -- no IF statement reads it.
     */
    OMEGA_CCL_SYS_OBJECT_DIST = 0x07,
    OMEGA_CCL_SYS_OBSTACLE_DIST = 0x0f,
    OMEGA_CCL_SYS_ENEMY_HQ_DIST = 0x2c,
    /*
     * R_WINS 40 (tnkrec.h), the victory count, and the only register in this
     * list that is not touched during a battle at all: endbatl() (0x2D56A)
     * is its one writer and promo.c -- `INVGet(0, R_WINS)', printed as
     * "%d out of 10 victories" -- its one reader.  It is kept across battles,
     * which is what makes it a SCORE rather than a state.
     *
     * Pinned by the Macintosh: endbatl pushes the literal 40 twice, at
     * 0x2D5C6 (`movew #40,%sp@-' into INVGet, jump-table entry 131 = 0x83AC)
     * and 0x2D5D8 (the same literal into INVSet, entry 128 = 0x8410).  The
     * write therefore goes THROUGH INVSet, so the 0..100 clamp applies to a
     * victory count as it does to a damage register; nothing here lifts it.
     */
    OMEGA_CCL_SYS_WINS = 0x28,
    /*
     * THE COMM-LINK MAILBOX, which the two Comm-Link statements move about.
     * tnkrec.h: R_ALLYX 29 is the head of the ally's report (29..39),
     * R_ALLYCODE 39 and R_ALLYNUM 47 close it, and COPY DATA snapshots the
     * whole of it into R_COPYX 48 (48..55), R_COPYCODE 56 and R_COPYNUM 46,
     * where the tank's own program reads it.
     *
     * All six are pinned by the Macintosh handlers, at tank + 70 + r.
     * comclr (0x2B236) clears `curtnk + i' at offset 99 -- register 29 --
     * and comcpy (0x2B266) does `moveb %a1@(99),%a0@(118)' with both
     * pointers already stepped by i, so register 48 + i takes register
     * 29 + i; then `moveb %a0@(109),%a1@(126)' is 39 into 56 and
     * `moveb %a0@(117),%a1@(116)' is 47 into 46.
     *
     * R_KITSLEFT 37 and R_REMOTESLEFT 38 are NOT part of the mailbox.  They
     * are listed here because CLEAR COMMLINK DATA's run of ten reaches them
     * -- see the comment on the handler, and the test that names it.
     */
    OMEGA_CCL_SYS_ALLY_X = 0x1d,
    /*
     * THE REST OF THE MAILBOX, which only TRANSMIT CODE <n> TO TEAM writes
     * (tnkrec.h: R_ALLYY 30, R_ALLYDIR 32, R_ALLYENEMYX 33, R_ALLYENEMYY 34,
     * R_ALLYENEMYDIR 36).  All five are pinned by the Macintosh transmit
     * (0x2C662), which pushes the literal register number into INVSet
     * (jump-table entry 128): `movew #30' at 0x2C742, `#32' at 0x2C796,
     * `#33' at 0x2C7B0, `#34' at 0x2C7CA and `#36' at 0x2C81E.
     *
     * The two DIST members of the pair -- R_ALLYDIST 31 and R_ALLYENEMYDIST
     * 35 -- are deliberately NOT here: transmit never writes them, it ends
     * each recipient with tnkdist(i), and distreg[] carries 31 and 35.
     */
    OMEGA_CCL_SYS_ALLY_Y = 0x1e,
    OMEGA_CCL_SYS_ALLY_DIR = 0x20,
    OMEGA_CCL_SYS_ALLY_ENEMY_X = 0x21,
    OMEGA_CCL_SYS_ALLY_ENEMY_Y = 0x22,
    OMEGA_CCL_SYS_ALLY_ENEMY_DIR = 0x24,
    OMEGA_CCL_SYS_KITS_LEFT = 0x25,
    OMEGA_CCL_SYS_REMOTES_LEFT = 0x26,
    OMEGA_CCL_SYS_ALLY_CODE = 0x27,
    OMEGA_CCL_SYS_COPY_NUM = 0x2e,
    OMEGA_CCL_SYS_ALLY_NUM = 0x2f,
    OMEGA_CCL_SYS_COPY_X = 0x30,
    OMEGA_CCL_SYS_COPY_CODE = 0x38,
    /*
     * THE FIVE REGISTERS ONLY batlset() EVER WRITES (tnkrec.h: R_TANKNUM 26,
     * R_TANKWEAPON 27, R_ALLYHQX 57, R_ALLYHQY 58, R_COMMLINK 64).  A tank's
     * program can read all five and nothing in a battle moves any of them,
     * which is why they arrive here with the per-tank setup loop and not
     * before it.
     *
     * All five are pinned by the Macintosh batlset (0x2D0BA), at tank + 70 + r
     * and every one a DIRECT `moveb' rather than an INVSet:
     *
     *   0x2D25E  moveb %d0,%a0@(96)   register 26 = PLACEOF(i) & TM_TEAM,
     *            the tank's place in its team -- `asrw #4 / andiw #15' on the
     *            raw simcpu.tkteams[i] byte at 0x2D254
     *   0x2D26A  moveb %a0@(12),%a1@(97)  register 27 = tr_part[PART_WEAPON]
     *   0x2D2D6  moveb %a0@,%a1@(127) register 57 = simcpu.strtx[TEAMOF - 1]
     *   0x2D2C6  moveb %a0@,%a1@(128) register 58 = simcpu.strty[TEAMOF - 1]
     *   0x2D2F2  moveb %d0,%a0@(134)  register 64 = 1, for a teamed tank only
     *
     * Registers 57 and 58 are the ALLY's headquarters -- the tank's OWN
     * side's start square, which is the one the Comm-Link reports against --
     * where R_ENEMYHQX/Y (42, 43) are the other side's and come from a sweep.
     * recon/omega/tnkrec.h's comment on R_COPYX, which claims COPY DATA
     * copies "48..58", is wrong about these two: see RECONSTRUCTION_STATUS.md.
     */
    OMEGA_CCL_SYS_TANK_NUM = 0x1a,
    OMEGA_CCL_SYS_TANK_WEAPON = 0x1b,
    OMEGA_CCL_SYS_ALLY_HQ_X = 0x39,
    OMEGA_CCL_SYS_ALLY_HQ_Y = 0x3a,
    OMEGA_CCL_SYS_COMMLINK = 0x40
};

/*
 * batlset()'s two per-tank allowances: four repair kits for a tank carrying
 * the Repair Kit special item and four remote scanners for one carrying the
 * Launcher (`moveq #4' at 0x2D27E and 0x2D292, into registers 37 and 38).
 * Neither is given to a tank without the item, and nothing else in the game
 * ever raises either register -- the repair statements and LAUNCH spend them.
 */
enum { OMEGA_CCL_KITS_START = 4, OMEGA_CCL_REMOTES_START = 4 };

/*
 * How many registers each Comm-Link statement touches, and they do NOT
 * agree.  `cmpiw #10,%fp@(-2)' closes comclr's loop at 0x2B25A and
 * `cmpiw #8,%fp@(-2)' closes comcpy's at 0x2B294 -- the same two literals
 * recon/omega/fireops.c reads off the ST at 0x19760 and 0x197B6.  The
 * difference is the original's BUG; see the handler.
 */
enum {
    OMEGA_CCL_COMMLINK_CLEAR = 10,
    OMEGA_CCL_COMMLINK_COPY = 8
};

/*
 * What a scan's type register and the lock word carry (tnkrec.h).  A type
 * register holds a terrain class, or FT_TANK plus the tank's number in
 * FT_WHO.  R_SCANLOCK keeps the tank in FT_WHO and the scan it came from in
 * the high nibble -- LK_OBJECT for a SCAN FOR OBJECT, LK_ENEMY for a SCAN
 * FOR ENEMY -- or FT_TANK on its own when what was locked was NOT a tank,
 * which is the case scnlock() drops.
 *
 * The Macintosh pins all of it: 0x2CA5C is `btst #7,%fp@(-3)' on the lock,
 * 0x2CA66 `moveq #15 / andw', and 0x2CA74 `asrw #4' feeding a switch whose
 * inline table (0x2CA7A) has bounds 2..2 -- so only LK_ENEMY >> LK_SHIFT is
 * a case and LK_OBJECT arrives at the default.
 */
enum {
    OMEGA_FT_TANK = 0x80,
    OMEGA_FT_WHO = 15,
    OMEGA_LK_OBJECT = 0x10,
    OMEGA_LK_ENEMY = 0x20,
    OMEGA_LK_SHIFT = 4,
    /*
     * OB_TANK (tnkrec.h): what an OBSTRUCTION scan puts in R_OBSTACLETYPE
     * when the thing in the way is a cybertank.  The obstruction forms do NOT
     * report a tank as FT_TANK plus its number -- doscan picks between the
     * two on `what' at 0x2AE0A: `moveq #7' for a detect, `addiw #128' on the
     * tank's number for a scan.  7 is one past TT_WALL, so an obstruction
     * type register reads as a terrain class 2..6 or as 7 for a tank.
     */
    OMEGA_OB_TANK = 7
};

/*
 * doscan()'s kinds, tnkrec.h's SK_* -- the first argument of the sweep
 * engine, which is also what it files in R_SCANMODE.  The six values are read
 * off the six handlers rather than assumed: each is two `movew #<imm>,%sp@-'
 * and a `jsr %pc@(0x2AB06)', and the immediates are 4, 6, 5, 3, 1 and 2 at
 * 0x2B2BC, 0x2B2CC, 0x2B2DC, 0x2C5F2, 0x2C602 and 0x2C612.
 *
 * The ordering is load-bearing in four places, all of them `what >= 4' or
 * `what < 4': a DETECT charges CY_DETECT and keeps the scanner lock, skips
 * every refusal, sweeps a fixed three rays at range 0, reports a tank as
 * OB_TANK, and never touches simstat.delrow/delcol.
 */
enum {
    OMEGA_SK_OBJECT = 1,
    OMEGA_SK_ENEMY = 2,
    OMEGA_SK_HQ = 3,
    OMEGA_SK_OBSDIR = 4,
    OMEGA_SK_OBSTANK = 5,
    OMEGA_SK_OBSSCAN = 6
};

/*
 * tnkrec.h's R_ISDEAD values.  tr_reg[] is a signed BYTE and INVGet
 * sign-extends it (Macintosh 0x8406: moveb %a1@(70),%d0 / extw), which is
 * what makes DEAD_GONE readable as -1.  tnkat()/tnkhere() skip a tank only
 * when the register is NEGATIVE, so a DEAD_HIT tank still blocks its
 * square, while the scheduler (0x2D36C) skips any NON-ZERO value.  Both
 * tests are reproduced as they are.
 *
 * DEAD_HIT is written by tnkhurt() and by the SELF DESTRUCT opcode
 * (recon/omega/scnfor.c `selfdst', opcode 4, in since the lock revision);
 * DEAD_GONE only by simkill(), as a DIRECT register store, because INVSet's
 * 0..100 clamp would turn -1 into 0.
 */
enum {
    OMEGA_CCL_DEAD_NO = 0,
    OMEGA_CCL_DEAD_HIT = 1,
    OMEGA_CCL_DEAD_GONE = -1
};

/* tr_reg[]: NREG registers, of which R_USER and up are the user variables. */
enum {
    OMEGA_CCL_REGISTER_COUNT = 98,
    OMEGA_CCL_REGISTER_USER = 66
};

/* tnkrec.h's DMG_MAX: where a damage register caps and the part is gone. */
enum { OMEGA_CCL_DAMAGE_MAX = 100 };

/*
 * tr_part[], the five chassis choices at tank + 9, in the order the .TNK
 * header carries them (bytes 0x02..0x06).  PART_SPECIAL is a row of the
 * designer's parts table, not a slot here, so it has no entry.
 */
enum {
    OMEGA_CCL_PART_CLASS = 0,
    OMEGA_CCL_PART_FUEL = 1,
    OMEGA_CCL_PART_DRIVE = 2,
    OMEGA_CCL_PART_WEAPON = 3,
    OMEGA_CCL_PART_SCANNER = 4,
    OMEGA_CCL_PART_COUNT = 5
};

/* tr_spcl[], the nine special-item flags at tank + 14 (.TNK bytes 0x07..0x0F). */
enum {
    OMEGA_CCL_SPECIAL_MISER = 0,
    OMEGA_CCL_SPECIAL_COMMLINK = 1,
    OMEGA_CCL_SPECIAL_REPAIR = 2,
    OMEGA_CCL_SPECIAL_LOCK = 3,
    OMEGA_CCL_SPECIAL_LISTENER = 4,
    OMEGA_CCL_SPECIAL_JAMMER = 5,
    OMEGA_CCL_SPECIAL_LAUNCHER = 6,
    OMEGA_CCL_SPECIAL_SHIELD = 7,
    OMEGA_CCL_SPECIAL_ACCELERATOR = 8,
    OMEGA_CCL_SPECIAL_COUNT = 9
};

/*
 * The fuel clock.  usefuel() takes OMEGA_CCL_CLK_STEP off it per call and
 * burns a unit of FUELLEVEL only when it reaches zero or less; the refill is
 * cpuspd[] by the DRIVE part, doubled by the Energy Miser.
 */
enum {
    OMEGA_CCL_CLK_STEP = 3,
    OMEGA_CCL_DRIVE_PART_COUNT = 11
};

/*
 * operand.c's other per-part tables: mvcost[] and amphib[] have one entry
 * per chassis choice and cpuadj[] one per CPU choice -- eleven each, plus a
 * pad byte -- while clsred[] has one per chassis CLASS, ten.  On the
 * Macintosh tnkmove (0x2CBE8) reads mvcost at A5 -92 by tr_part[0] and
 * cpuadj at A5 -81 by tr_part[2], amphib at A5 -70 by tr_part[0], and
 * tnkhurt (0x2A4B8) reads clsred at A5 -584 by tr_part[0] MINUS ONE.
 */
enum {
    OMEGA_CCL_CHASSIS_PART_COUNT = 11,
    OMEGA_CCL_CHASSIS_CLASS_COUNT = 10
};

typedef enum OmegaCclResult {
    OMEGA_CCL_OK = 0,
    OMEGA_CCL_PROGRAM_OVERRUN,
    OMEGA_CCL_BAD_VARIABLE,
    OMEGA_CCL_BAD_TARGET,
    /*
     * There is NO bad-relation result.  ccl_compare (0x2A336) answers 0 for
     * any relation byte outside 0..5 -- the `moveq #0,%d0' its dense switch
     * defaults to at 0x2A3C0 -- and the statement then steps the pc past its
     * label like any other false IF.  This directory used to stop the pass
     * with OMEGA_CCL_BAD_COMPARISON there; the code is gone so that the
     * check cannot come back.
     */
    OMEGA_CCL_NO_RANDOM_SOURCE,
    OMEGA_CCL_NO_TURN_SINK,
    OMEGA_CCL_NO_EXECUTABLE_TANK,
    OMEGA_CCL_UNIMPLEMENTED_OPCODE
} OmegaCclResult;

/*
 * Mirrors the original helper's 0..inclusive_max result contract, so a
 * source is handed rand()'s own argument MINUS ONE -- rand(n) answers
 * 0..n-1 (recon/omega/rand.c; Macintosh 0x2EAAC).  The n <= 1 shortcut that
 * answers 0 without consulting the generator at all is applied by the caller
 * before this is reached, exactly as the original applies it inside rand();
 * it is what keeps `GET RANDOM TO 0' from asking for 0..65535.
 */
typedef uint8_t (*OmegaCclRandomBounded)(void *context, uint16_t inclusive_max);

/*
 * The DRAWING side of a turn: tnkturn() (Macintosh 0x5BF4, jump-table entry
 * 92) and tnkrot() (0x5B42, entry 102), which walk the sprite round one
 * heading at a time with a sound on each step and return nothing.  The VM
 * now applies the original's own guards (tread or weapon damage, the part,
 * fuel) before it gets here, so the faithful answer is always true; false is
 * kept as the host's veto for a world layer that is not reconstructed.
 *
 * The veto covers ONLY the heading register the statement is named for --
 * R_TANKDIR for the hull, R_SCANDIR for the turret.  It does NOT cover
 * R_DRAWDIR: both movers write register 62 OUTSIDE their `is this tank on
 * screen' guard, so it moves whatever the display is doing, and the VM
 * writes it whatever the sink answers.  src/simulation.c records the same
 * division for doscan()'s own tnkrot() call.
 */
typedef bool (*OmegaCclTurnTank)(void *context, uint8_t direction);
typedef bool (*OmegaCclTurnScanner)(void *context, uint8_t direction);

/*
 * The charge that empties the tank.  usefuel() books the tank out of the live
 * counts exactly as simkill() does -- out of tmlive[], onto the end of
 * killist[], numlive down -- but it does NOT set R_ISDEAD: the tank stays on
 * the map, still blocks and can be shot, and the interpreter keeps running its
 * program.  That bookkeeping belongs to the world layer, so it is a callback.
 */
typedef void (*OmegaCclRanDry)(void *context);

typedef enum OmegaCclDirection {
    OMEGA_CCL_NORTH = 0,
    OMEGA_CCL_NORTHEAST = 1,
    OMEGA_CCL_EAST = 2,
    OMEGA_CCL_SOUTHEAST = 3,
    OMEGA_CCL_SOUTH = 4,
    OMEGA_CCL_SOUTHWEST = 5,
    OMEGA_CCL_WEST = 6,
    OMEGA_CCL_NORTHWEST = 7
} OmegaCclDirection;

/*
 * commons.h's DIR_COUNT and DIR_MASK.  DIR_COUNT is not a count of anything
 * a loop here walks: it is the value dirto() answers for DUE NORTH, and
 * DIR_MASK is what folds it back to OMEGA_CCL_NORTH at opturn()/oprot()'s
 * `andiw #7' (Macintosh 0x2AADC and 0x2AA88).
 */
#define OMEGA_CCL_DIR_COUNT 8
#define OMEGA_CCL_DIR_MASK 7

/*
 * A host-safe view of the state accessed by the verified VM helpers.  System
 * variable indices are the low-seven-bit operand value minus 0x30.
 */
typedef struct OmegaCclVm {
    const uint8_t *program;
    size_t program_size;
    uint16_t pc;
    uint8_t user_variables[OMEGA_CCL_USER_VARIABLES];
    uint8_t system_variables[OMEGA_CCL_SYSTEM_VARIABLES];
    uint16_t return_pc[OMEGA_CCL_RETURN_DEPTH];
    uint8_t return_depth;
    /*
     * The cycle count the last opcode charged, the byte at tank + 68 that
     * the scheduler counts down.  It is not an action code.
     */
    uint8_t cooldown;
    /*
     * tr_part[] (tank + 9) and tr_spcl[] (tank + 14).  The Macintosh routines
     * read them at exactly these offsets: 0x2A3C6 fetches the drive part from
     * tank + 11 and the Energy Miser from tank + 14, and 0x2C384 the Shield
     * from tank + 21.
     */
    uint8_t parts[OMEGA_CCL_PART_COUNT];
    uint8_t specials[OMEGA_CCL_SPECIAL_COUNT];
    /*
     * The interpreter clock usefuel() spends.  The original keeps it outside
     * the record, in the parallel word array tkclock[] indexed by the tank's
     * number (batlset.c fills it, 0x2A3C6 reads and writes it through A5
     * -622); it is per tank, so the reconstruction keeps it with the tank.
     */
    int16_t fuel_clock;
    OmegaCclRandomBounded random_bounded;
    void *random_context;
    OmegaCclTurnTank turn_tank;
    void *turn_context;
    OmegaCclTurnScanner turn_scanner;
    void *scanner_context;
    OmegaCclRanDry ran_dry;
    void *ran_dry_context;
} OmegaCclVm;

void omega_ccl_vm_init(OmegaCclVm *vm, const uint8_t *program,
                       size_t program_size);
void omega_ccl_vm_set_random_source(OmegaCclVm *vm,
                                    OmegaCclRandomBounded random_bounded,
                                    void *context);
void omega_ccl_vm_set_turn_sink(OmegaCclVm *vm, OmegaCclTurnTank turn_tank,
                                void *context);
void omega_ccl_vm_set_scanner_sink(OmegaCclVm *vm,
                                   OmegaCclTurnScanner turn_scanner,
                                   void *context);
void omega_ccl_vm_set_ran_dry_sink(OmegaCclVm *vm, OmegaCclRanDry ran_dry,
                                   void *context);

/*
 * cpuspd[] (operand.c, 0x32EDA on the ST, A5 -644 on the Macintosh): what a
 * CPU/drive part is worth as a clock refill.  Out of range answers 0, which
 * is also what the real part 0 -- no drive -- is worth.
 */
uint16_t omega_ccl_drive_speed(uint8_t drive_part);

/*
 * mvcost[] (A5 -92): the cycles a chassis adds to a move's recharge.
 * cpuadj[] (A5 -81): what the CPU part takes off it -- SIGNED, and negative
 * from part 4 up, so a faster CPU moves sooner.
 * amphib[] (A5 -70): may this chassis cross water.
 * Out of range answers what part 0 -- no part at all -- is worth, as for
 * cpuspd[]; the originals bound none of the three.
 */
uint8_t omega_ccl_move_cost(uint8_t chassis_part);
int8_t omega_ccl_cpu_adjust(uint8_t drive_part);
int omega_ccl_amphibious(uint8_t chassis_part);

/*
 * simdrow[] and simdcol[] (recon/omega/operand.c; ST 0x32F06 and 0x32EF6):
 * the row and column step for each of the eight compass points, 0 = North
 * and clockwise from there.  They are WORD tables, not bytes, and they are
 * genuinely global -- `setdest' (movshld.c) reads them and so do the two
 * direction FIRE statements two modules away, which is the question
 * recon/omega/movshld.c left open and recon/omega/fireops.c answers.
 *
 * MACINTOSH EVIDENCE, and this revision read it out of the Macintosh rather
 * than inheriting it.  simdrow is at A5 -772 and simdcol at A5 -756: firscn
 * (0x2B34C) and firetdr (0x2B3C0) each load `lea %a5@(-772),%a0' with the
 * heading doubled for a word index, take `movew %a0@,%d0', scale it with
 * `lslw #2' and add register 23, then do the same from `lea %a5@(-756),%a0'
 * against register 22 -- so -772 is the ROW table and -756 the COLUMN one.
 * setdest (0x2C2A8) reads the same two offsets.
 *
 * The thirty-two bytes themselves are in the game's DATA resource,
 * `../files/omega_extract_all/other/DATA_0.bin': simdrow at file offset
 * 0xF92 and simdcol at 0xFA2, sixteen apart exactly as the two A5 offsets
 * are, followed at 0xFB2 by terrtyp[]'s ninety-six bytes (A5 -740, and
 * -756 + 16 = -740) and at 0x1012 by cpuspd[]'s eleven words (A5 -644, and
 * -740 + 96 = -644).  That run of four tables in A5 order is what
 * identifies these two: the same 32 bytes also occur at 0xB6, but nothing
 * resembling terrtyp[] follows them.  Both match the ST values.
 *
 * Out of range answers 0, the host adaptation the other tables here make;
 * neither original bounds the subscript, and neither needs to -- registers
 * 1 and 19 are written only by oprot()/opturn() (masked with 7) and by
 * calcdir() (0..7).
 */
int16_t omega_ccl_simdrow(int16_t direction);
int16_t omega_ccl_simdcol(int16_t direction);

/*
 * clsred[] (A5 -584): how far tnkhurt() shifts an amount right before it
 * applies it, by chassis class -- that is, by `tr_part[PART_CLASS] - 1'.
 * The original does not check that subscript, so a tank with no chassis at
 * all reads the byte in front of the table; this answers 0 there, the same
 * host adaptation the operand arrays make.
 */
uint8_t omega_ccl_class_damage_shift(uint8_t chassis_part);

/*
 * The three tables hittnk() is built out of (recon/omega/operand.c, defined
 * by usefuel.c; ST 0x32F7E, 0x32EF0 and 0x32F16):
 *
 *   hitdmg[row][wpn]  how much a round of weapon `wpn' does to the row'th
 *                     register.  A5 -574, read as `lea %a5@(-574),%a0 /
 *                     addal %d0,%a0 / addaw %fp@(-6),%a0' with the row
 *                     scaled by `asll #3' (0x2A5DE..0x2A5F0), which is what
 *                     fixes the stride at eight.
 *   hitreg[row]       which register that row is.  A5 -534 (0x2A61E).
 *   shldsft[wpn]      how far the amount is shifted right when the TARGET's
 *                     shield is up.  A5 -592 (0x2A60A).
 *
 * `wpn' is `tr_part[PART_WEAPON] - 1', so 0..7; the original does not check
 * it, and a weapon of 0 would read in front of both tables.  dofire() is
 * hittnk()'s only caller and refuses a tank with no weapon, so that cannot
 * happen in play; out of range answers 0 here, as the other operand tables do.
 *
 * EVIDENCE.  Unlike distreg[], these three could be read out of the Macintosh
 * itself: `files/omega_extract_all/other/DATA_0.bin', the game's DATA
 * resource, carries shldsft at file offset 0x102A, hitdmg at 0x103C and
 * hitreg at 0x1064, and the three A5 offsets above are 18 and 40 apart
 * exactly as those file offsets are.  All three match the ST byte for byte.
 */
uint8_t omega_ccl_hit_damage(unsigned row, int16_t wpn);
uint8_t omega_ccl_hit_register(unsigned row);
uint8_t omega_ccl_shield_shift(int16_t wpn);

/*
 * Battle setup for one tank's fuel (batlset.c): FUELLEVEL is the FUEL part
 * times ten and the first clock is cpuspd[] by the DRIVE part.  That first
 * fill is NOT doubled by the Energy Miser -- only a refill inside usefuel()
 * is -- so a Miser tank's first unit costs as many calls as anyone's.
 *
 * THE FUEL WRITE IS NOT CLAMPED, which this revision corrected.  The
 * Macintosh is `moveb %a0@(10),%d0 / extw / mulsw #10 / moveb %d0,%a0@(88)'
 * at 0x2D20A..0x2D21C -- a DIRECT byte store into register 18 with no INVSet
 * and so no 0..100 clamp, and the product is truncated to a byte.  A legal
 * design's fuel part is 1..10, which gives 10..100 and cannot reach the
 * difference; a `.TNK' whose byte is 26 arrives with 260 & 255 = 4 units of
 * fuel, where a clamp would give it 100.
 */
void omega_ccl_vm_load_fuel(OmegaCclVm *vm);

/*
 * usefuel(): take CLK_STEP off the clock, and on the call that runs it out
 * refill it and burn one unit of FUELLEVEL.  The unit that empties the tank
 * drops the shield and books the tank out through the ran-dry sink; the tank
 * is not killed.  An already-empty tank keeps ticking and burns nothing.
 */
void omega_ccl_use_fuel(OmegaCclVm *vm);

/*
 * The original calcdir: 0..7, North for the same square.
 */
OmegaCclDirection omega_ccl_direction_from_yx(int16_t from_y, int16_t from_x,
                                               int16_t to_y, int16_t to_x);

/*
 * The game's OTHER heading test, and not an alternative spelling of the one
 * above: dirto (Macintosh 0x2EA20, jump-table entry 180; recon/omega/rand.c,
 * ST 0x158ca) answers 1..8 clockwise from NORTH-EAST, with DIR_COUNT for due
 * north and -1 for the same square.  The answer is a WORD and not an
 * OmegaCclDirection precisely because -1 and 8 have to survive it.
 *
 * It has exactly five call sites in the image -- `jsr %a5@(1474)' at 0x5722,
 * 0x2B5AE, 0x2B5FA, 0x2C5A0 and 0x2C920 -- and FOUR of them fold the answer
 * with DIR_MASK, so 8 lands on OMEGA_CCL_NORTH and -1 on
 * OMEGA_CCL_NORTHWEST.  Both of those are reachable from play and both are
 * reproduced here.  Two of the four are turnxy (0x2C8FC) and rotxy
 * (0x2C57C), which fold inside opturn/oprot; the other two are the shared
 * tails of IF TANK IS FACING (0x2B58A) and IF TANK IS NOT FACING (0x2B5D6),
 * which fold with their own `andiw #7,%d0' at 0x2B5B4 and 0x2B600 and then
 * compare against register 19 -- three callers each, the same three squares
 * the TURN family takes.  Those six statements are not reconstructed yet;
 * they read the same two position registers the same way round, which is the
 * independent check on turnxy's argument order.
 *
 * The FIFTH call site is flddir (0x56DE, CODE 2, = recon/omega/flddir.c) and
 * it does NOT use DIR_MASK: it maps 8 to DIR_N with an explicit compare
 * (0x5734) and KEEPS -1 for "these two squares are the same", which is what
 * its caller tnkfire (0x57C0) tests to decide whether to print "Bad Shot".
 */
int16_t omega_ccl_dirto(int16_t from_y, int16_t from_x, int16_t to_y,
                        int16_t to_x);

OmegaCclResult omega_ccl_read_operand(OmegaCclVm *vm, uint16_t *value);
OmegaCclResult omega_ccl_read_label(OmegaCclVm *vm, uint16_t *label);
OmegaCclResult omega_ccl_if_then(OmegaCclVm *vm, bool condition);
OmegaCclResult omega_ccl_branch_or_gosub(OmegaCclVm *vm);
OmegaCclResult omega_ccl_do(OmegaCclVm *vm);
OmegaCclResult omega_ccl_return(OmegaCclVm *vm);

/*
 * unlscn() -- Macintosh 0x2C992, optab slot 25's whole body AND the helper
 * scnlock() drops a broken lock through.  It is declared here rather than
 * kept private because the original has one function with two callers and
 * they live in different layers of this reconstruction: the opcode is served
 * by omega_ccl_execute_opcode() and scnlock() is in src/simulation.c.
 */
void omega_ccl_unlscn(OmegaCclVm *vm);

/*
 * Execute only the currently reconstructed subset that a register file is
 * enough for.  The seven FIRE statements are NOT here: they need the grid and
 * the roster, so they are dispatched one layer up, by the scheduler in
 * src/simulation.c, and declared in omega_simulation.h.  An opcode this
 * function does not know answers OMEGA_CCL_UNIMPLEMENTED_OPCODE, FIRE
 * included, which is why nothing may call it in place of the scheduler.
 */
OmegaCclResult omega_ccl_execute_opcode(OmegaCclVm *vm, uint8_t opcode);

#endif
