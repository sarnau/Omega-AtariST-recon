#ifndef OMEGA_SIMULATION_H
#define OMEGA_SIMULATION_H

#include "omega_ccl_vm.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { OMEGA_SIMULATION_MAX_TANKS = 15 };

typedef struct OmegaSimTank {
    OmegaCclVm vm;
    bool dead;
    bool at_destination;
    /* The Accelerator special item: it earns the alternate pass, but only
       while the tank owes OMEGA_CCL_CY_FASTPASS cycles or fewer. */
    bool alternate_round_enabled;
} OmegaSimTank;

struct OmegaSimulation;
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

/* Run native scheduling rounds until one eligible tank leaves cooldown. */
OmegaCclResult omega_simulation_step(OmegaSimulation *simulation);

/* One native mover step (0x0002CBE8) without its unrecovered collision tables. */
OmegaCclResult omega_simulation_advance_tank(OmegaSimulation *simulation,
                                             OmegaSimTank *tank);

#endif
