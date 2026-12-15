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

typedef struct OmegaSimTank {
    OmegaCclVm vm;
    bool dead;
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
     * number is in killist[] -- and above all this is NOT death: `dead'
     * (R_ISDEAD) stays clear, the tank keeps its square and the interpreter
     * keeps running its program.
     */
    bool booked_out;
    /* Set by omega_simulation_add_tank so the ran-dry sink can find the
       roster.  An OmegaSimulation must therefore not be copied by value. */
    struct OmegaSimulation *simulation;
} OmegaSimTank;

typedef void (*OmegaSimulationPostTick)(void *context, struct OmegaSimulation *simulation);

typedef struct OmegaSimulation {
    OmegaSimTank tanks[OMEGA_SIMULATION_MAX_TANKS];
    size_t tank_count;
    uint32_t rounds;
    bool alternate_pass;
    OmegaSimulationPostTick post_tick;
    void *post_tick_context;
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
} OmegaSimulation;

void omega_simulation_init(OmegaSimulation *simulation);
OmegaCclResult omega_simulation_add_tank(OmegaSimulation *simulation,
                                         const uint8_t *program,
                                         size_t program_size,
                                         OmegaSimTank **tank);
void omega_simulation_set_post_tick(OmegaSimulation *simulation,
                                    OmegaSimulationPostTick post_tick,
                                    void *context);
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
 * tnkmov() to carry the occupancy bit over.  The original's own answer --
 * 0 when the tank did not move, (BYTE) -1 when it did -- feeds `chg', which
 * only tnkdist() reads, so it is not carried here; the result stays the
 * host's error channel.
 *
 * Not modelled, and left as seams: simsfx(), simstat.stalltm = 0, and the
 * scnlock()/tnkdist() half of simexec's movement block.
 */
OmegaCclResult omega_simulation_advance_tank(OmegaSimulation *simulation,
                                             OmegaSimTank *tank);

#endif
