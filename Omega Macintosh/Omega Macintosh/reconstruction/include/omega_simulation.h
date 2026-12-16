#ifndef OMEGA_SIMULATION_H
#define OMEGA_SIMULATION_H

#include "omega_ccl_vm.h"
#include "omega_field.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { OMEGA_SIMULATION_MAX_TANKS = 15 };

/* commons.h's TEAM_NONE, TEAM_1 and TEAM_2, which index simstat.tmlive[]. */
enum {
    OMEGA_SIM_TEAM_NONE = 0,
    OMEGA_SIM_TEAM_1 = 1,
    OMEGA_SIM_TEAM_2 = 2,
    OMEGA_SIM_TEAM_COUNT = 3
};

struct OmegaSimulation;

/*
 * status.h's STALL_MAX: the number of passes without anything happening that
 * ends a battle.  simover() (0x2D540) and endbatl() (0x2D56A) both compare
 * simstat.stalltm with it.
 */
enum { OMEGA_STALL_MAX = 5120 };

/*
 * The seven finishing places simcpu.tkranks[] counts (commons.h:
 * `BYTE tkranks[NTANK][7]', +167 in the 272-byte simcpu record).  Seven is
 * not a guess: prnsim.c prints the columns as "1 2 3 4 5 6 7" under
 * [ CUMULATIVE RANKINGS ], and endbatl() caps the place it computes with
 * min(6, ...) so the last column catches everybody past seventh.
 *
 * The stride is read off the Macintosh: endbatl's `mulsw #7,%d0' at 0x2D652
 * before `lea %a5@(-2009),%a0', and -2009 is simcpu + 167 given numtank at
 * A5 -2176.
 */
enum { OMEGA_SIM_PLACES = 7 };

/*
 * commons.h's SM_*: which of runsim()'s three screens owns the machine.
 * `simmode' is A5 -1750 on the Macintosh and it is a WORD, as the ST
 * declares it, and it is compared against 1, 2 and 3 and NOTHING ELSE
 * anywhere in OMEGA_flat.bin -- twenty-three `cmpiw #n,%a5@(-1750)' sites,
 * which is what identifies the three values without a symbol.  0x26D3E, the
 * `simexec(simmode == SM_TEST)' inside simidle(), is the one that fixes 3 as
 * the test run.
 */
enum {
    OMEGA_SM_SIM = 1,
    OMEGA_SM_EVAL = 2,
    OMEGA_SM_TEST = 3
};

/*
 * runsim.h's RS_MENU and DB_STEP and menu.h's MA_CHECK, which BREAK pushes
 * into mnuitem() as the literals 2, 6 and 18 (0x2B22A, 0x2B226, 0x2B222).
 * MA_CHECK is MA_FLAG + 2 and MA_FLAG is 16.
 */
enum {
    OMEGA_RS_MENU = 2,
    OMEGA_DB_STEP = 6,
    OMEGA_MA_CHECK = 18
};

/*
 * SCANTBL.DAT, the ray book the sweep engine walks.  1024 bytes: forty
 * big-endian WORD offsets -- five scanner-angle rows of eight headings -- and
 * then, from byte 80 on, the four-byte delta records the offsets point into.
 *
 * The Macintosh file is BYTE-IDENTICAL to the Atari ST's (and to the Amiga's):
 * md5 7aba2b1aeda0618ced5febe1c4b3724f for all of them, 1024 bytes each.  So
 * the table needed no re-derivation, only the reader and the walk.
 */
enum { OMEGA_SCANTBL_SIZE = 1024 };

typedef struct OmegaSimTank {
    OmegaCclVm vm;
    /*
     * THERE IS NO `dead' FLAG.  Death is register 61, R_ISDEAD, inside
     * vm.system_variables[OMEGA_CCL_SYS_IS_DEAD], and nothing else -- an
     * earlier revision kept a host flag beside it, which was not the
     * register and could not reproduce the fact that the register's two
     * readers deliberately disagree:
     *
     *   the scheduler (0x2D36C, `tstb %a0@(131) / bne') skips a tank whose
     *   register is NON-ZERO, so a DEAD_HIT tank stops running at once;
     *
     *   tnkat() (0x545C) and tnkhere() (0x2A976) skip a tank whose register
     *   is NEGATIVE, so a DEAD_HIT tank still blocks its square and can
     *   still be hit, right up to the end of the pass.
     *
     * Both are in, as they are, and simkill() (0x2C9B0) is what closes the
     * gap between them by writing DEAD_GONE.
     */
    /*
     * DERIVED, not a register and not the original's test: simexec.c asks
     * `tr_reg[R_TANKY] == tr_reg[R_TANKDESTY] && tr_reg[R_TANKX] ==
     * tr_reg[R_TANKDESTX]' on every pass, and that is what gates the fetch
     * here too.  This mirrors the answer for a host or a test to read.
     */
    bool at_destination;
    /* The Accelerator special item: it earns the alternate pass, but only
       while the tank owes OMEGA_CCL_CY_FASTPASS cycles or fewer. */
    bool alternate_round_enabled;
    /* TEAMOF(i), the low nibble of simcpu.tkteams[i] (commons.h). */
    uint8_t team;
    /* simcur for this tank, the index usefuel() writes into killist[]. */
    uint8_t index;
    /*
     * Derived, not a register: the tank's number is in killist[] and it is
     * out of numlive.  The original has no such flag -- it asks whether the
     * number is in killist[] -- and when usefuel() is what books the tank
     * out this is NOT death: R_ISDEAD stays clear, the tank keeps its square
     * and the interpreter keeps running its program.  simkill() books a tank
     * out through the same three lines, and that one IS death.
     */
    bool booked_out;
    /* Set by omega_simulation_add_tank so the ran-dry sink can find the
       roster.  An OmegaSimulation must therefore not be copied by value. */
    struct OmegaSimulation *simulation;
} OmegaSimTank;

typedef void (*OmegaSimulationPostTick)(void *context, struct OmegaSimulation *simulation);

/*
 * tnkfire() -- the name recon/omega/dofire.c calls it by; the module is
 * drwshot.c and the Macintosh routine is jump-table entry 88, 0x57C0 in
 * CODE 2, reached from dofire() as `jsr %a5@(738)' at 0x2B19A.  It is
 * identified beyond doubt: optchk(1), the (8013, 8008)-(8085, 8080) clip
 * rectangle that is the nine-square tactical viewport, and the two INVGet()s
 * of registers 23 and 22 are the first thing it does.
 *
 * Drawing the round is rendering, which this directory has not started, so
 * the call is a SINK rather than a reconstruction -- the same treatment
 * OmegaCclTurnTank and OmegaCclRanDry get.  It carries the four arguments
 * dofire() pushes, in that order: the firing tank's own number, the square
 * the round reached and which of the four shot kinds it was.
 */
typedef void (*OmegaSimulationDrawShot)(void *context, int16_t tank,
                                        int16_t row, int16_t col,
                                        int16_t kind);

/*
 * beep() -- the refusal tone the BEEP statement plays, jump-table entry 136,
 * 0x8546 in CODE 2, reached from opbeep() as `jsr %a5@(1122)' at 0x2B1FE.
 * Identified from its body and not from the name: it reads the tick counter
 * (entry 241), adds 3, plays a fixed note (1781) at full volume (127) on
 * voice 0 through the sound routine at entry 223, waits out the three ticks
 * and silences the voice again.  recon/omega/dlgtone.c's `beep' at 0x2cfac
 * is the ST's.
 *
 * Sound is not reconstructed here, so the call is a SINK, the same treatment
 * OmegaSimulationDrawShot and OmegaCclTurnTank get.  A host that wants a
 * beep installs one; the statement's GUARD is the part that is reconstructed.
 */
typedef void (*OmegaSimulationBeep)(void *context);

/*
 * mnuitem() -- jump-table entry 350, 0x1350C in CODE 4, reached from
 * opbreak() as `jsr %a5@(2834)' at 0x2B22E with three WORDs.  Set one
 * attribute of one menu line; BREAK uses it to TICK the Single Step item.
 * Menus are UI, so this too is a sink, and the three arguments are passed
 * through in the order the original pushes them: the menu, the item and the
 * attribute.
 */
typedef void (*OmegaSimulationMenuItem)(void *context, int16_t menu,
                                        int16_t item, int16_t attribute);

typedef struct OmegaSimulation {
    OmegaSimTank tanks[OMEGA_SIMULATION_MAX_TANKS];
    size_t tank_count;
    uint32_t rounds;
    bool alternate_pass;
    OmegaSimulationPostTick post_tick;
    void *post_tick_context;
    /* tnkfire()'s seam -- see OmegaSimulationDrawShot above. */
    OmegaSimulationDrawShot draw_shot;
    void *draw_shot_context;
    /*
     * The battlefield, commons.h's fldmap[64][64], and simcpu.strty[] /
     * strtx[], the two teams' fixed start squares.  batlset.c fills all
     * three from the battle file; there is no battle-file reader here yet,
     * so a host loads the grid with omega_rdfld() and names the start
     * squares with omega_simulation_set_start_square().
     */
    OmegaField field;
    uint8_t start_y[OMEGA_START_SQUARES];
    uint8_t start_x[OMEGA_START_SQUARES];
    /*
     * scantbl -- recon/omega/rdscan.c, Macintosh 0x26E16, which is the whole
     * of the original's loader: `scantbl = mempool' (the pool pointer at A5
     * -18744 into the global at A5 -528) and then one 1024-byte read, true
     * only on a full-length one.  doscan() is its only reader, through
     * `addl %a5@(-528),%d0' at 0x2AC5E.
     *
     * The original keeps it as a POINTER into the memory pool; an array in
     * the record is the same host adaptation OmegaField is.  A simulation
     * starts with it all zero, which is not a legal table -- offset 0 and a
     * ray of (0, 0, 0, 0) -- so omega_rdscan() has to be called before any
     * SCAN or DETECT means anything.
     */
    uint8_t scantbl[OMEGA_SCANTBL_SIZE];
    /*
     * rand()'s seed, rseed (recon/omega/rand.c; Macintosh A5 -17508, read
     * and written by rand at 0x2EAAC).  rndinit() seeds it from XBIOS
     * Random() once at startup, which is a host step; the reconstruction
     * starts it at 1 and omega_simulation_set_seed() replaces it.
     */
    int32_t rseed;
    /*
     * A test and host seam, not an original: when set it replaces rand()
     * for the simulation layer, so a test can force the 1-in-4 crush roll
     * and tnkhurt()'s randomisation.  Unset, the simulation uses the real
     * generator over `rseed' above.  The original has ONE rand(); the VM's
     * own OmegaCclVm::random_bounded is a second handle to it, and a host
     * that wants one stream should drive both from omega_rand().
     */
    OmegaCclRandomBounded random_bounded;
    void *random_context;
    /*
     * The live counts usefuel() and simkill() keep: simstat.numlive,
     * simstat.tmlive[] and killist[], which takes the numbers in the order
     * they leave, at slot numtank - numlive.
     */
    size_t live_count;
    uint8_t team_live[OMEGA_SIM_TEAM_COUNT];
    uint8_t killist[OMEGA_SIMULATION_MAX_TANKS];
    /*
     * The scoreboard endbatl() (0x2D56A) keeps, and the only part of
     * simcpu other than numtank that this reconstruction needs.  All three
     * are BYTEs or WORDs of the original's own globals, located from
     * numtank at A5 -2176 (commons.h's `struct simcpu'):
     *
     *   tkranks  A5 -2009, simcpu + 167, BYTE[NTANK][7] -- how often each
     *            tank has finished in each of the seven places.  endbatl
     *            bumps one cell per tank per battle with `addqb #1,%a0@'
     *            (0x2D660), so a cell wraps at 256 as the original's does.
     *   numbatl  A5 -2174, simcpu + 2, a BYTE -- battles fought.  Bumped
     *            with `addqb #1,%a5@(-2174)' (0x2D672), the last thing
     *            endbatl does, and printed by prnsim.c as `numbatl & 255'.
     *   batlcur  A5 -1824, a WORD and NOT part of simcpu -- which battle of
     *            the series is running.  It is simidle()'s, not endbatl's:
     *            `cmpiw #99,%a5@(-1824) / bge' at 0x26D60 steps it and wraps
     *            it to 0 past 99.
     *
     * batltot (A5 -1826), which simidle compares batlcur with to decide
     * whether to set up another battle through rstbatl(), is a seam: there
     * is no between-battle setup here.
     */
    uint8_t tkranks[OMEGA_SIMULATION_MAX_TANKS][OMEGA_SIM_PLACES];
    uint8_t numbatl;
    int16_t batlcur;
    /*
     * simstat.stalltm, the first word of the 48-byte status record -- A5
     * -846 on the Macintosh, which is how the whole record was located
     * (tmlive[0] at -844, numlive at -838, simkey at -832, simflip at -831).
     * It counts passes since anything last happened: batlset clears it at
     * battle start (0x2D326), simexec bumps it once a pass (0x2D34A), and a
     * move (tnkmove, 0x2CC88) or a shot (dofire, 0x2B08A -- firing is not
     * reconstructed) clears it again.  omega_simover() is what tests it.
     *
     * It is a WORD the original bumps with `addq.w', so it wraps; the
     * increment below is written to wrap in C as well, which matters only
     * because this reconstruction has no battle driver to stop at
     * OMEGA_STALL_MAX.  `rounds' beside it counts passes and is never
     * reset, so it is NOT this counter.
     */
    int16_t stall_time;
    /*
     * simstat.delrow / delcol, the record's +10 and +12 (A5 -836 and -834
     * on the Macintosh): how far the view has to scroll to keep the locked
     * square in sight.  scnlock() writes them -- and ONLY for the tank the
     * display is following -- at 0x2CB3A and 0x2CB4E.  Nothing here reads
     * them; the view that would is rendering, which is a seam.  They are
     * reconstructed because they are what makes `curtank' load-bearing.
     */
    int16_t del_row;
    int16_t del_col;
    /*
     * curtank (A5 -19304), the tank the display follows.  scnlock() compares
     * it with simcur at 0x2CB1E before it touches delrow/delcol, and
     * picktnk() -- UI, not reconstructed -- is what moves it.  batlset
     * leaves it at zero, so tank 0 is followed until a host says otherwise.
     */
    uint8_t curtank;
    /*
     * simmode (A5 -1750, a WORD), simrun (A5 -1818) and simstep (A5 -1817),
     * the three globals BREAK writes or reads.  They belong to the battle
     * dispatcher, which is not reconstructed; they are here because the
     * statement needs them and because the Macintosh settles which byte is
     * which, a question recon/omega/fireops.c could only answer
     * provisionally for the ST:
     *
     *   0x27A1E  simstep = mnuqry(2, 6, 18)  -- A5 -1817 IS the state of the
     *            Single Step menu item, so it is the MODE flag
     *   0x26D36  tstb %a5@(-1818) / beq      -- simidle() runs only while
     *            A5 -1818 is set, so it is the RUN flag
     *   0x26CF0  in SM_TEST, `if (simstep) simrun = -1'; at 0x26D08, in
     *            SM_SIM, `if (simrun) { simrun = 0; simstep = -1; }' -- the
     *            pair that separates them, which is 0xAF12's job on the ST
     *
     * Both are BYTEs (`moveb'/`clrb' at every site) and simstep is written
     * as -1, so it is kept signed.
     *
     * omega_simulation_init() leaves simmode at 0, which is none of the three
     * screens -- runsim() is what sets it in the original and runsim() is a
     * seam here.  A host that wants BREAK to bite sets OMEGA_SM_TEST itself.
     */
    int16_t simmode;
    int8_t simrun;
    int8_t simstep;
    /* BEEP's tone and BREAK's menu tick -- see the typedefs above. */
    OmegaSimulationBeep beep;
    void *beep_context;
    OmegaSimulationMenuItem menu_item;
    void *menu_item_context;
} OmegaSimulation;

void omega_simulation_init(OmegaSimulation *simulation);
OmegaCclResult omega_simulation_add_tank(OmegaSimulation *simulation,
                                         const uint8_t *program,
                                         size_t program_size,
                                         OmegaSimTank **tank);
void omega_simulation_set_post_tick(OmegaSimulation *simulation,
                                    OmegaSimulationPostTick post_tick,
                                    void *context);
void omega_simulation_set_draw_shot(OmegaSimulation *simulation,
                                    OmegaSimulationDrawShot draw_shot,
                                    void *context);
void omega_simulation_set_beep(OmegaSimulation *simulation,
                               OmegaSimulationBeep beep, void *context);
void omega_simulation_set_menu_item(OmegaSimulation *simulation,
                                    OmegaSimulationMenuItem menu_item,
                                    void *context);

/*
 * BEEP -- optab slot 106, Macintosh opbeep 0x2B1F2 = recon/omega/fireops.c
 * `opbeep'.  Six instructions:
 *
 *   0x2B1F2  moveb %a5@(-19304),%d0 / extw  -- curtank, the tank the display
 *            follows, as a BYTE, sign-extended
 *   0x2B1F8  cmpw %a5@(-782),%d0 / bnes     -- against simcur, a WORD
 *   0x2B1FE  jsr %a5@(1122)                 -- beep()
 *
 * So ONLY THE TANK BEING WATCHED IS HEARD: fifteen tanks running the same
 * program make one noise between them, not fifteen.  The BYTE-against-WORD
 * comparison is not a slip either -- commons.h declares `BYTE curtank' and
 * operand.c `WORD simcur', and the Macintosh reads each at its own width.
 *
 * Nothing else happens: no cycle charge, no fuel, no register write.
 */
void omega_opbeep(OmegaSimulation *simulation, OmegaSimTank *curtnk);

/*
 * BREAK -- optab slot 107, Macintosh opbreak 0x2B204 = recon/omega/fireops.c
 * `opbreak'.  The same `simcur == curtank' guard as BEEP and then one more:
 *
 *   0x2B210  cmpiw #3,%a5@(-1750) / bnes  -- simmode == SM_TEST, so BREAK is
 *            inert on the simulation and evaluation screens and only the
 *            debugger can be stopped by a tank's own program
 *   0x2B218  moveq #-1 / moveb %d0,%a5@(-1817)  -- simstep = -1
 *   0x2B21E  clrb %a5@(-1818)                   -- simrun = 0
 *   0x2B222  movew #18 / #6 / #2 / jsr %a5@(2834)
 *            -- mnuitem(RS_MENU, DB_STEP, MA_CHECK): tick Single Step, which
 *            is the same item 0x27A1E reads simstep back out of
 *
 * The order matters to a reader even though it cannot matter to the machine:
 * the flags are set first and the menu is told afterwards.  Stopping the run
 * and ticking the item are the whole statement; there is no charge and no
 * register write here either.
 */
void omega_opbreak(OmegaSimulation *simulation, OmegaSimTank *curtnk);
/*
 * rand() -- recon/omega/rand.c, Macintosh 0x2EAAC: a 30-bit linear
 * congruential generator, `seed = seed * 27941 + 1', whose answer is
 * (seed & 0x3fffffff) / ((0x3fffffff + n) / n), so 0..n-1, and 0 for
 * n <= 1.  The multiply wraps on the 68000; it is computed unsigned here
 * so that it wraps in C as well.
 */
int16_t omega_rand(int32_t *seed, int16_t n);

/* Replace rseed (the host's rndinit), or override rand() altogether. */
void omega_simulation_set_seed(OmegaSimulation *simulation, int32_t seed);
void omega_simulation_set_random_source(OmegaSimulation *simulation,
                                        OmegaCclRandomBounded random_bounded,
                                        void *context);

/* simcpu.strty[i] / strtx[i], which fldok() refuses outright. */
void omega_simulation_set_start_square(OmegaSimulation *simulation,
                                       unsigned which, uint8_t y, uint8_t x);

/*
 * rdscan() -- recon/omega/rdscan.c, Macintosh 0x26E16: read SCANTBL.DAT's
 * 1024 bytes, true only on a full-length read.  Like omega_rdfld() it takes a
 * path where the original takes a GEMDOS (here a Macintosh) file handle, and
 * like it the table is left half-written when the read is short, because the
 * original reads straight into the pool and only then checks the length.
 */
bool omega_rdscan(OmegaSimulation *simulation, const char *path);

/*
 * INVGet / INVSet -- recon/omega/invget.c, Macintosh 0x83AC and 0x8410: the
 * range-checked register accessors every roster-wide routine goes through.
 * INVGet sign-extends tr_reg[r], which is a signed BYTE; INVSet stores
 * max(0, min(v, 100)).  An out-of-range tank or register calls Error() in
 * the original and then goes on to read or write anyway; here the read
 * answers 0 and the write is dropped, which is the same host adaptation the
 * VM's register arrays make.
 *
 * The register file is split across OmegaCclVm::system_variables (tr_reg[0]
 * up) and ::user_variables (tr_reg[R_USER] up), so r below 66 reaches the
 * first and 66..97 the second.
 */
int16_t omega_invget(const OmegaSimulation *simulation, int16_t t, int16_t r);
void omega_invset(OmegaSimulation *simulation, int16_t t, int16_t r,
                  int16_t v);

/*
 * tnkhurt() -- recon/omega/usefuel.c, Macintosh 0x2A4B8.  Damage one
 * register of one tank: the amount is shifted right by clsred[] on the
 * target's chassis class, randomised to 1..amt, added to the register and
 * capped at DMG_MAX.  R_INTDAMAGE or R_ARMORDAMAGE reaching DMG_MAX sets
 * R_ISDEAD to DEAD_HIT if it is still clear -- and nothing acts on that
 * here, because simkill() is not reconstructed.
 */
void omega_tnkhurt(OmegaSimulation *simulation, int16_t tank, int16_t reg,
                   int16_t amt);

/*
 * hittnk() -- recon/omega/usefuel.c, Macintosh 0x2A56A.  A round has landed
 * on a square with a tank on it.  The five rows of hitdmg[] for the FIRING
 * tank's weapon are applied to the five registers hitreg[] names -- 17
 * (internals), 25 (armour), 24 (treads), 28 (the weapon) and 4 (the scanner)
 * -- in that order, each through tnkhurt(), so each is shifted by the
 * TARGET's chassis class and randomised to 1..amt on the way in.
 *
 * `curtnk' is the tank that fired, not the one that is hit: the weapon comes
 * out of A5 -780 at 0x2A5C6, and the target out of tnkhere() at 0x2A576.
 * Those are two different tanks, and a shot that lands on the firing tank's
 * own square makes them the same one.
 *
 * THE SHIELD IS THE TARGET'S, and it is asked once per row (0x2A5F8,
 * INVGet(tank, 60)), so a weapon with a large shldsft[] is nearly harmless
 * against a raised shield: a piercing round shifted three times does 1 to
 * every register it touches, which tnkhurt()'s `rand(amt) + 1' floor keeps
 * from being nothing at all.
 *
 * A square with no live tank on it is reported through Error() and looked up
 * AGAIN (0x2A5BC) -- which answers the same -1, because nothing between the
 * two calls changes the roster.  Error() is a host seam; the second lookup is
 * reproduced, and a tank of -1 then flows into tnkhurt(), where INVGet
 * answers 0 and INVSet drops the write, so the five rows cost nothing but
 * five rolls of the generator.
 */
void omega_hittnk(OmegaSimulation *simulation, OmegaSimTank *curtnk,
                  int16_t row, int16_t col);

/*
 * hitfld() -- recon/omega/usefuel.c, Macintosh 0x2A64A.  A round has landed
 * on terrain.  Two classes are left alone -- TT_WALL and TT_WATER, tested for
 * EQUALITY at 0x2A670 and 0x2A680 -- and everything else is rewritten through
 * fldset(): code 83 becomes 84 and wipes a side's tmlive[] word, 90 and 91
 * become 52, and anything else becomes TR_CRATER.
 *
 * WORTH READING BESIDE THE MOVER'S DEFECT.  tnkmove()'s `t == TR_HQ' can
 * never match, because by then `t' holds the terrain class; this is the same
 * line written correctly. The switch dispatches on fp@(-2) at 0x2A688 and the
 * case-83 arm reads fp@(-2) at 0x2A6A0 -- the same slot, which still holds
 * the terrain CODE, because hitfld() keeps the class in registers and never
 * writes it back. So a headquarters shelled from a distance really does fall
 * and really does wipe its side out, while one crushed under a tank's treads
 * does not. Both behaviours are the original's and both are reproduced.
 */
void omega_hitfld(OmegaSimulation *simulation, int16_t row, int16_t col);

/*
 * dofire() -- recon/omega/dofire.c, Macintosh 0x2B04C.  Put a round on a
 * square.  `curtnk' is the firing tank and (row, col) the square the
 * statement asked for -- ROW first, which the callee's own body fixes.
 *
 * It burns fuel TWICE before it tests anything, so a shot that is refused
 * still costs two charges.  Then it refuses outright, with nothing else
 * spent and the stall counter untouched, if the weapon is wrecked (register
 * 28 at DMG_MAX), not fitted (tr_part[PART_WEAPON] == 0), the tank is dry
 * (register 18) or ITS OWN SHIELD IS UP (register 60) -- a tank cannot fire
 * out from behind its shield, which is the trade RAISE SHIELD buys.
 *
 * Otherwise it clears simstat.stalltm -- a shot counts as something
 * happening -- charges tr_wait by weapon class, clamps the target onto the
 * board with fldclip(), and walks at most OMEGA_CCL_FIRE_RANGE steps along
 * the line with stpline(), stopping early at a tank or at terrain of class
 * TT_DEBRIS or above.  The round lands on whatever it stopped at: hittnk()
 * if that square carries FM_TANK, hitfld() otherwise.
 *
 * THE RANGE IS THE WALK, NOT A REFUSAL.  See OMEGA_CCL_FIRE_RANGE.
 *
 * The seven FIRE statements that call it are optab slots 3, 30, 53, 90, 91,
 * 92 and 99 (recon/omega/fireops.c) and all seven are now in, below.
 * tnkfire(), the animation, is the other seam and is the draw-shot sink.
 */
void omega_dofire(OmegaSimulation *simulation, OmegaSimTank *curtnk,
                  int16_t row, int16_t col);

/*
 * THE SEVEN FIRE STATEMENTS -- recon/omega/fireops.c, and the whole of what
 * joins dofire() to play.  Each works out one square and hands it over ROW
 * FIRST; none of them tests anything, charges anything or touches a register,
 * so every refusal and every cost is dofire()'s.
 *
 * The optab slot of each is read out of the Macintosh image itself rather
 * than assumed.  optab[] is 108 longs at A5 -524 and the dispatcher indexes
 * it with `asll #2' at 0x2D450; each long is a jump-table pointer, and
 * `../omega_symbols.txt' numbers the jump table, so optab[i] is entry
 * 505 + i.  Entry 505 is 0x2C51C (RESUME, slot 0) and entry 612 is 0x2B204
 * (opbreak, slot 107) -- 108 entries exactly, with entry 613 outside the
 * table -- and twenty-odd slots in between land on handlers this directory
 * had already identified independently (0x2C36A at 506, 0x2C34A at 507,
 * 0x2C8BA/8D4/8EE at 510..512, 0x2C53A/554/56E at 526..528, 0x2C384 at 582,
 * 0x2C286 at 583, 0x2B434 at 594, 0x2B490/4A6 at 609/610).
 *
 *   omega_firobj    slot   3   0x2B30C   FIRE WEAPON AT CLOSEST OBJECT
 *   omega_firetnk   slot  30   0x2B3A0   FIRE WEAPON AT ENEMY TANK
 *   omega_firexy    slot  53   0x2B414   FIRE WEAPON AT <n> <n>
 *   omega_firetdr   slot  90   0x2B3C0   FIRE WEAPON AT TANK DIRECTION
 *   omega_firscn    slot  91   0x2B34C   FIRE WEAPON AT SCANNER DIRECTION
 *   omega_firobs    slot  92   0x2B32C   FIRE WEAPON AT OBSTRUCTION
 *   omega_firehq    slot  99   0x2B2EC   FIRE WEAPON AT ENEMY HQ
 *
 * Four of them are one line: they pass on a square a SCAN or a DETECT left
 * in a register pair, and if nothing was ever scanned that pair is (0, 0) and
 * the round is aimed at the top-left corner of the board.  Nothing checks.
 *
 * The two direction forms have no stored square, so they build one FOUR
 * squares along a heading -- register 1 for the scanner head, register 19 for
 * the hull -- out of simdrow[]/simdcol[].  See the note on omega_firetdr.
 *
 * FIRE AT <n> <n> is the one with an operand order to get wrong, and it is
 * settled in omega_firexy's own comment.
 */
void omega_firobj(OmegaSimulation *simulation, OmegaSimTank *curtnk);
void omega_firetnk(OmegaSimulation *simulation, OmegaSimTank *curtnk);
void omega_firobs(OmegaSimulation *simulation, OmegaSimTank *curtnk);
void omega_firehq(OmegaSimulation *simulation, OmegaSimTank *curtnk);
void omega_firscn(OmegaSimulation *simulation, OmegaSimTank *curtnk);
void omega_firetdr(OmegaSimulation *simulation, OmegaSimTank *curtnk);
/*
 * The only one that can fail: it reads two operands, and running off the end
 * of the program image is a host error the original does not have.
 */
OmegaCclResult omega_firexy(OmegaSimulation *simulation, OmegaSimTank *curtnk);

/*
 * doscan() -- recon/omega/doscan.c, Macintosh 0x2AB06..0x2B04C (1350 bytes,
 * one `link %fp,#-38' frame: the ST's thirty-two bytes of declared locals plus
 * six of compiler temporaries, which is what identifies the local set).  It
 * ends where committed dofire() (0x2B04C) begins.  The largest single routine
 * this directory has taken on, and the body of all six scan statements.
 *
 * `what' is one of the SK_* kinds and `lastreg' names the four-register answer
 * block it fills, TOP register first: 8 for CLOSEST OBJECT (8/7/6/5), 12 for
 * ENEMY (12/11/10/9), 45 for ENEMY HQ (45/44/43/42) and 16 for OBSTACLE
 * (16/15/14/13), which all three DETECT forms share.  The engine reaches them
 * as `curtnk + lastreg' plus a constant displacement -- `moveaw %fp@(10),%a0 /
 * addal %a5@(-780),%a0 / clrb %a0@(70)' at 0x2AB42, then 69, 68 and 67 -- so
 * the block is lastreg, lastreg - 1 (the distance), lastreg - 2 (the row) and
 * lastreg - 3 (the column).
 *
 * WHAT IT DOES, in the order the image does it:
 *
 *   R_SCANMODE = what, a direct byte store (0x2AB0E), not an INVSet().
 *
 *   `what >= SK_OBSDIR' -- the one test everything else hangs off (0x2AB14):
 *   a DETECT charges CY_DETECT and leaves R_SCANLOCK alone, a SCAN clears
 *   R_SCANLOCK and charges CY_SCAN (0x2AB2C, 0x2AB36).
 *
 *   The answer block is cleared -- EXCEPT that `lastreg' itself survives an
 *   HQ scan (0x2AB3A, `cmpiw #3 / beqs' skipping only the first clear).  That
 *   asymmetry is deliberate and not a defect: the HQ block is only the three
 *   registers 44/43/42 (ENEMYHQDIST, ENEMYHQY, ENEMYHQX), with the DISTANCE
 *   and not a type register as its found flag -- recon/omega/simthen.c's IF
 *   ENEMY HQ WAS FOUND tests `tr_reg[44] && <= 4' -- and 45 is RANDOMNUM,
 *   which GET RANDOM owns.  An HQ scan neither clears nor writes 45; it is
 *   the only kind that leaves `lastreg' untouched on both paths.
 *
 *   For a SCAN by the tank the display follows, simstat.delrow/delcol are
 *   zeroed (0x2AB86); a DETECT never touches them.
 *
 *   usefuel() (0x2AB8E) -- once, and BEFORE any refusal, so a refused scan
 *   still spends its charge.
 *
 *   THE REFUSALS APPLY TO A SCAN ONLY (0x2ABE2..0x2AC04): a wrecked scanner
 *   (R_SCANDAMAGE at DMG_MAX), no scanner part (tr_part[PART_SCANNER]) or an
 *   empty tank (R_FUELLEVEL) each return with the block already cleared and
 *   the cycles already charged.  A DETECT reaches none of them: it works with
 *   a wrecked scanner, with no scanner at all and on an empty tank.  That
 *   settles against the manual a point this project has met before -- the
 *   DETECT forms are not scanner statements, they are a one-square feel ahead.
 *
 *   THE HEADING.  `dir' starts as R_SCANDIR (0x2AB96) and the obstruction
 *   forms override it: SK_OBSDIR takes opval() & DIR_MASK (0x2ABB0), the
 *   engine's only operand read and so the only way this can fail on the host;
 *   SK_OBSTANK takes R_TANKDIR (0x2ABCA); SK_OBSSCAN keeps R_SCANDIR.
 *
 *   THE FAN.  A DETECT fixes angle row 0 and THREE rays (0x2ABD4).  A SCAN
 *   takes the row from R_SCANANGLE and the ray count from R_SCANRANGE -- see
 *   the note on those two in omega_ccl_vm.h, which is where the Macintosh
 *   evidence for which is which lives -- halves the count when the tank's own
 *   SHIELD is up (`asrw', 0x2AC2E) and doubles it on a DIAGONAL heading
 *   (`btst #0' on the heading, `lslw', 0x2AC32).  Both in that order, so a
 *   shielded tank facing a diagonal gets its count back.
 *
 *   tnkrot(simcur, dir) and drwstep(simcur) (0x2AC46, 0x2AC50).  Both are
 *   animation and are seams here, but tnkrot's closing `INVSet(tank, 62, dir)'
 *   is not: R_DRAWDIR is written on every sweep, which is the one register a
 *   DETECT AT <n> changes besides its own answer block.
 *
 *   THE RAYS.  `base = p = scantbl + 80 + *(WORD *)(scantbl + (row << 4) +
 *   (dir << 1))' (0x2AC56..0x2AC78).  Each ray is four SIGNED bytes -- two
 *   deltas for the near end of the ray and two for the far end, applied to the
 *   tank's own square cumulatively -- and a first byte of 0x8n restarts the
 *   stream n bytes in from `base', which is how a long scan sweeps the same
 *   fan over and over (0x2ACC0..0x2ACF0).
 *
 *   THE WALK.  Both ends are pulled onto the board with fldclip() and the
 *   squares between them are walked one at a time, major axis first, until
 *   the walk arrives (0x2AF1C..0x2AF6A).  The first square that answers writes
 *   the block and stops the whole sweep; the distance is
 *   `max(abs(sr - r), abs(sc - c))', the library's own two WORD routines
 *   (jump-table entries 386 and 365).  For a SCAN by the followed tank,
 *   delrow/delcol take the relative square (0x2B030).
 *
 *   WHEN IT GIVES UP.  After each ray, if BOTH ends have run off the same
 *   edge -- both rows 0, both columns 0, both rows at MAPLAST or both columns
 *   at MAPLAST -- the sweep stops early (0x2AF6C..0x2AFA8).
 *
 * WHAT ANSWERS, by kind.  A square carrying FM_TANK is only ever a tank: the
 * terrain under it is never consulted, and for an HQ scan a tank's square is
 * skipped outright (0x2AD74), so a headquarters with a cybertank standing on
 * it cannot be found.  A tank answers when tnkhere() knows it, it is not the
 * scanning tank, and either this is a DETECT, or the scanner has no team, or
 * the tank is on the other team; a SCAN FOR ENEMY TANK also needs cansee().
 * Otherwise SK_OBJECT takes terrtyp[] >= TT_DEBRIS, the obstruction forms
 * terrtyp[] >= TT_WATER, SK_HQ the raw code TR_HQ -- the enemy's one, when the
 * scanner has a team -- plus cansee(), and SK_ENEMY nothing at all.
 *
 * Returns OMEGA_CCL_OK except for DETECT OBSTRUCTION AT <n> running off the
 * end of the program image, which is a host error the original does not have.
 */
OmegaCclResult omega_doscan(OmegaSimulation *simulation, OmegaSimTank *curtnk,
                            int16_t what, int16_t lastreg);

/*
 * THE SIX SCAN STATEMENTS -- recon/omega/scnfor.c and recon/omega/fireops.c.
 * Every one is two pushes and a call, and nothing else; the engine above owns
 * every test, every charge and every register.
 *
 * The optab slot of each is READ OUT OF THE IMAGE, not assumed, the same way
 * the seven FIRE slots were.  optab[] is 108 longs at A5 -524 and the
 * dispatcher takes `optab[op]' with `asll #2 / lea %a5@(-524),%a0 / moveal
 * %a0@,%a0 / jsr %a0@' at 0x2D44E..0x2D45A; each long is the ADDRESS of a
 * jump-table entry, and `../omega_symbols.txt' numbers the table, so
 * optab[i] is entry 505 + i.  The table itself is in the game's DATA
 * resource: `../files/omega_extract_all/other/DATA_0.bin' carries 108
 * consecutive longs at file offset 0x106C, 0x00000FEA up to 0x00001342 in
 * steps of eight, and those are jump-table displacements -- (0xFEA - 34) / 8
 * is 505 and (0x1342 - 34) / 8 is 612, which is 108 entries exactly.  That
 * perfectly regular run is self-identifying, so this one did not need the
 * neighbouring-table trick the DATA resource usually does.
 *
 *   omega_scnobj   slot  20  entry 525  0x2C602  doscan(1, 8)
 *   omega_scnenm   slot  58  entry 563  0x2C612  doscan(2, 12)
 *   omega_scnehq   slot  13  entry 518  0x2C5F2  doscan(3, 45)
 *   omega_detobs   slot  10  entry 515  0x2B2BC  doscan(4, 16)
 *   omega_dettnk   slot  36  entry 541  0x2B2DC  doscan(5, 16)
 *   omega_detscn   slot  37  entry 542  0x2B2CC  doscan(6, 16)
 *
 * The three DETECT forms were left as named seams by an earlier revision at
 * 0x2B2BC, 0x2B2DC and 0x2B2CC; all three are confirmed, and so is which is
 * which -- the immediates 4, 5 and 6 are in the handlers themselves.
 *
 * SELF DESTRUCT (slot 4) sits immediately after the SCAN FOR trio in the ST's
 * scnfor.c; it is in as of the lock revision, in the VM layer, because the
 * whole of it is one register of the running tank (Macintosh 0x2C622).
 */
void omega_scnobj(OmegaSimulation *simulation, OmegaSimTank *curtnk);
void omega_scnenm(OmegaSimulation *simulation, OmegaSimTank *curtnk);
void omega_scnehq(OmegaSimulation *simulation, OmegaSimTank *curtnk);
void omega_dettnk(OmegaSimulation *simulation, OmegaSimTank *curtnk);
void omega_detscn(OmegaSimulation *simulation, OmegaSimTank *curtnk);
/*
 * The only one that can fail, for the same reason omega_firexy() can: it is
 * the one that reads an operand -- inside the engine, after the fuel has been
 * spent and the answer block cleared.
 */
OmegaCclResult omega_detobs(OmegaSimulation *simulation, OmegaSimTank *curtnk);

/*
 * The four statements of the lock group that need the ROSTER, and so cannot
 * live in the VM layer beside LOCK, UNLOCK and the six scanner IF forms:
 *
 *   omega_notscan  slot   9  entry 514  0x2B93C  IF TANK IS NOT BEING SCANNED
 *   omega_jamscan  slot  33  entry 538  0x2BEE0  JAM SCANNER SIGNAL
 *   omega_scanned  slot  34  entry 539  0x2BC96  IF TANK IS BEING SCANNED
 *   omega_launscn  slot  35  entry 540  0x2BF48  LAUNCH REMOTE SCANNER
 *
 * = recon/omega/simthen.c `notscan', jamscan.c `jamscan', ifscan.c `scanned'
 * and launscn.c `launscn'.  Every slot is read out of the Macintosh optab[]
 * itself (108 longs at DATA_0.bin + 0x106A, each the jump-table displacement
 * 0xFEA + 8i, so optab[i] is entry 505 + i) and not taken from the ST.
 *
 * The two IF forms answer through omega_ccl_if_then(), so they can fail the
 * way every IF can -- a label that runs off the end of the program.  LAUNCH
 * and JAM cannot fail: neither reads an operand.
 */
OmegaCclResult omega_notscan(OmegaSimulation *simulation,
                             OmegaSimTank *curtnk);
OmegaCclResult omega_scanned(OmegaSimulation *simulation,
                             OmegaSimTank *curtnk);
void omega_jamscan(OmegaSimulation *simulation, OmegaSimTank *curtnk);
void omega_launscn(OmegaSimulation *simulation, OmegaSimTank *curtnk);

/*
 * simkill() -- recon/omega/simkill.c, Macintosh 0x2C9B0.  The death sweep:
 * walk the roster, and for every tank whose R_ISDEAD is POSITIVE -- that is,
 * DEAD_HIT, the mark tnkhurt() and the SELF DESTRUCT opcode leave -- write
 * the DEAD_GONE the rest of the game understands, blow the tank up through
 * explode() with the crater flag set, and, if it was still operational
 * (R_FUELLEVEL non-zero), book it dead through the same three lines
 * usefuel()'s running-dry path uses.
 *
 * The store of DEAD_GONE is a DIRECT register write (0x2C9D8:
 * `moveq #-1 / moveb %d0,%a0@(131)'), not an INVSet(): INVSet clamps to
 * 0..100 and would turn -1 into 0.
 *
 * It runs once at the END of a productive pass, not inside the opcode or the
 * damage, which is why a doomed tank finishes the turn it was already taking
 * and is only then removed.  Its single Macintosh call site is 0x2D4E4, in
 * the scheduler, between the roster loop and the pass-flag flip at 0x2D4E8.
 */
void omega_simkill(OmegaSimulation *simulation);

/*
 * simover() -- recon/omega/simctl.c, Macintosh 0x2D540, a leaf with no stack
 * frame that reads five words of simstat and nothing else: the battle is over
 * when one tank or fewer is alive, or the stall counter has reached
 * OMEGA_STALL_MAX, or -- with nobody left in the free-for-all pool -- either
 * team has been wiped out.
 *
 * The battle DRIVER that calls this is omega_simidle() below, which is the
 * scoring half of recon/omega/simchar.c's simidle() (Macintosh 0x26D36).
 */
bool omega_simover(const OmegaSimulation *simulation);

/*
 * memchr() -- recon/omega/mem.c, Macintosh 0x15036, jump-table entry 369.
 *
 * NOT the standard C function, and the difference is load-bearing.  Origin's
 * own library takes (pointer, LENGTH, value) and answers an INDEX, or the
 * length itself when the value is not there -- which is what lets endbatl()
 * ask "where in the kill roll is tank i, and is it in it at all?" with one
 * call.  A reconstruction written against <string.h>'s memchr would compile,
 * run, and rank every tank wrongly.
 *
 * The Macintosh stream settles all three, independently of the ST header:
 *
 *   0x1503E  moveal %fp@(8),%a4      the pointer, a LONG, parameter one
 *   0x15042  movew %fp@(12),%d6      the length, a WORD, parameter two
 *   0x15046  moveb %fp@(15),%d7      the value, the low BYTE of the WORD
 *                                    pushed as parameter three
 *   0x1504A  moveq #0,%d5            i = 0
 *   0x15050  cmpw %d6,%d5 / bge      while (i < n), SIGNED, so n <= 0
 *                                    answers 0 at once
 *   0x15058  cmpb %a4@+,%d7 / bne    ... && c != *s++, then i++
 *   0x1505C  movew %d5,%d0           return i -- the INDEX, not a pointer,
 *                                    and n when nothing matched
 *
 * memset in this tree is likewise (p, n, c) rather than (p, c, n); it has no
 * caller here, so it is not reconstructed.  memchr has twelve call sites in
 * the Macintosh image; endbatl()'s (0x2D612) is the only one reconstructed.
 *
 * `c' is taken as an int16_t because the original pushes a WORD and reads
 * only its low byte.  That truncation is INERT for endbatl(), whose `c' is a
 * tank number in 0..14; it is reproduced because the routine is shared with
 * strsearch.c, which is not reconstructed here.
 */
int16_t omega_memchr(const uint8_t *s, int16_t n, int16_t c);

/*
 * endbatl() -- recon/omega/endbatl.c, Macintosh 0x2D56A..0x2D678, 272 bytes
 * and one `linkw %fp,#-4' frame, sitting between simover() (0x2D540) and
 * simval() (0x2D67A) exactly as the ST's 0x1c7a4 sits between 0x1c754 and
 * 0x1c8e6.  Score a battle that simover() has just called over.
 *
 * Two passes over the roster and one counter:
 *
 *   The win.  Unless the battle was a STALEMATE -- `cmpiw #5120,%a5@(-846)
 *   / bge' at 0x2D56E, the same stall counter against the same STALL_MAX
 *   simover() tests at 0x2D548 -- every tank that is still standing
 *   (R_ISDEAD clear), still has fuel (R_FUELLEVEL non-zero) and whose SIDE
 *   still has a tank alive (simstat.tmlive[TEAMOF(i)] non-zero) collects one
 *   R_WINS, read and written back through INVGet/INVSet.
 *
 *   The place.  killist[] is the roll of the dead in the order they died, and
 *   its length is numtank - numlive.  memchr() answers where tank i is in it,
 *   or that length when it is not in it at all; a tank that is not in it
 *   survived and finished FIRST, place 0.  Otherwise the tank that died j-th
 *   finished min(6, numtank - j - 1), so the FIRST to die comes LAST and
 *   everybody past seventh shares the seventh column.  simcpu.tkranks[i][n]++.
 *
 *   The battle.  simcpu.numbatl++.
 *
 * Out of scope and named as seams: savesim() and the `.SIM' file simidle()
 * writes after this, the between-battle screens, and all of the rendering.
 */
void omega_endbatl(OmegaSimulation *simulation);

/*
 * simidle() -- recon/omega/simchar.c, Macintosh 0x26D36..0x26E14, the battle
 * screen's idle step and endbatl()'s ONE caller in either image (the only
 * `jsr %pc@(0x2d56a)' in OMEGA_flat.bin is at 0x26D5C).
 *
 * Only the scoring half is reconstructed, which is the first four things it
 * does:
 *
 *   0x26D4C  simexec(simmode == SM_TEST)  -- one battle pass
 *   0x26D52  simover()                    -- is the battle over?
 *   0x26D5C  endbatl()                    -- and if so, score it
 *   0x26D60  batlcur = batlcur < 99 ? batlcur + 1 : 0
 *
 * Everything after that is screen and file work and is a seam: simval(3)
 * (0x2D67A), statdrw() (0x273D4), the `.SIM' write through wrtsim, rstbatl()
 * and drwdisp() for the next battle of the series, msgwait()/SCR_PROMO when
 * batlcur reaches batltot, and mapblnk() under the satellite view.  The
 * `simrun' gate around the whole of it (A5 -1818, `tstb' at 0x26D36) is the
 * host's loop here.
 *
 * `over' is set to whether the battle ended on this call; it may be NULL.
 * The original's simexec() answers nothing, so the OmegaCclResult below is a
 * host adaptation: a pass that cannot run any tank stops the driver instead
 * of spinning.
 */
OmegaCclResult omega_simidle(OmegaSimulation *simulation, bool *over);

/*
 * Move a tank between the tmlive[] counts.  batlset.c does this while it
 * lays the roster out, from simcpu.tkteams[]; the reconstruction has no
 * battle-file reader yet, so it is a separate step.  A tank starts in
 * TEAM_NONE, which is where batlset.c puts a tank with no team.
 */
void omega_simulation_set_tank_team(OmegaSimulation *simulation,
                                    OmegaSimTank *tank, uint8_t team);

/* Run native scheduling rounds until one eligible tank leaves cooldown. */
OmegaCclResult omega_simulation_step(OmegaSimulation *simulation);

/*
 * tnkmove() -- recon/omega/tnkmove.c, Macintosh 0x2CBE8.  One square toward
 * the destination, with the whole of the original's decision: the two
 * refusals, stepto(), the two fuel charges, the tr_wait recharge, the
 * tank-on-tank collision, the five terrain classes and their damage, and
 * tnkmov() to carry the occupancy bit over.
 *
 * It answers the original's own BYTE: 0 when the tank did not move and
 * (BYTE) -1 when it did (`moveq #0' at 0x2CF78 and the rest, `moveq #-1' at
 * 0x2CFA2, after tnkmov() and the two register writes).  That answer is what
 * the scheduler ORs into `chg', and `chg' is what decides whether tnkdist()
 * runs -- which is why it is carried out of here now and was not before.
 *
 * Not modelled, and left as a seam: simsfx().  simstat.stalltm = 0
 * (0x2CC88) and the scnlock()/tnkdist() half of simexec's movement block
 * are both in.
 */
int8_t omega_simulation_advance_tank(OmegaSimulation *simulation,
                                     OmegaSimTank *tank);

/*
 * scnlock() -- recon/omega/scnlock.c, Macintosh 0x2CA42.  Track the square a
 * locked-on scanner is following, once a pass, for one tank.  Answers the
 * original's BOOLEAN: (BYTE) -1 if it re-aimed the scanner, 0 otherwise.
 *
 * Its caller runs it only when the tank has fuel, register 4 (SCANDAMAGE) is
 * under DMG_MAX and register 3 (SCANANGLE) is non-zero -- the scheduler's
 * own gate at 0x2D484 and 0x2D490, which this function does NOT repeat.
 *
 * Register 59 is the lock word: the scan mode in its high nibble and the
 * locked tank in FT_WHO.  Nothing locked answers 0 and costs nothing, which
 * is the common case.  A lock whose FT_TANK bit is set was taken on
 * something that is not a tank; an empty type register, a dead tank or a
 * blocked sight line breaks the lock.  Each of those four goes through
 * unlscn(), which clears register 59 and charges CY_LOCK -- but only if the
 * tank carries the Scanner Lock item.
 *
 * Otherwise the locked tank's square is copied into the found-object
 * record's own X and Y -- `slot - 3' and `slot - 2', so 5/6 for an OBJECT
 * lock and 9/10 for an ENEMY one -- and the scanner head is pointed at it
 * with calcdir().  Those writes are DIRECT register stores, not INVSet()s,
 * exactly as the image has them (0x2CB0A, 0x2CB18, 0x2CB96).
 */
int8_t omega_scnlock(OmegaSimulation *simulation, OmegaSimTank *curtnk);

/*
 * tnkdist() -- recon/omega/tnkdist.c, Macintosh 0x2CFA8.  Recompute one
 * tank's eight tracked ranges: for each DIST register in distreg[], the
 * Chebyshev distance from the tank's own square (registers 22 and 23) to the
 * (X, Y) pair that sits two and one registers below it.  An X of zero means
 * nothing is sensed and the range goes to zero.
 *
 * Unlike scnlock() this one goes entirely through INVGet()/INVSet(), so
 * every range it writes is clamped to 0..100.
 */
void omega_tnkdist(OmegaSimulation *simulation, int16_t t);

/*
 * distreg[] -- recon/omega/operand.c, defined by tnkdist.c, A5 -59 on the
 * Macintosh (`lea %a5@(-59),%a0' at 0x2CFB4, 0x2CFE2, 0x2D020, 0x2D062 and
 * 0x2D082).  Entry i is the DIST member of the i'th (X, Y, DIST) triple and
 * the table ends with a zero.  Out of range answers 0, which ends the walk.
 */
uint8_t omega_distreg(unsigned i);

#endif
