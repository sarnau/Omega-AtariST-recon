#ifndef OMEGA_SIMULATION_H
#define OMEGA_SIMULATION_H

#include "omega_ccl_vm.h"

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
/* Returns true when the native collision/world layer accepts the new tile. */
typedef bool (*OmegaSimulationTryMove)(void *context, OmegaSimTank *tank,
                                       uint8_t new_y, uint8_t new_x);

typedef struct OmegaSimulation {
    OmegaSimTank tanks[OMEGA_SIMULATION_MAX_TANKS];
    size_t tank_count;
    uint32_t rounds;
    bool alternate_pass;
    OmegaSimulationPostTick post_tick;
    void *post_tick_context;
    OmegaSimulationTryMove try_move;
    void *movement_context;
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
void omega_simulation_set_movement_sink(OmegaSimulation *simulation,
                                        OmegaSimulationTryMove try_move,
                                        void *context);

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

/* One native mover step (0x0002CBE8) without its unrecovered collision tables. */
OmegaCclResult omega_simulation_advance_tank(OmegaSimulation *simulation,
                                             OmegaSimTank *tank);

#endif
