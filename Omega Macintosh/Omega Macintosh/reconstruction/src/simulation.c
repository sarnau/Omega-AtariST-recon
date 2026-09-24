#include "omega_simulation.h"

#include <string.h>

void omega_simulation_init(OmegaSimulation *simulation)
{
    memset(simulation, 0, sizeof(*simulation));
}

OmegaCclResult omega_simulation_add_tank(OmegaSimulation *simulation,
                                         const uint8_t *program,
                                         size_t program_size,
                                         OmegaSimTank **tank)
{
    OmegaSimTank *new_tank;

    if (simulation->tank_count == OMEGA_SIMULATION_MAX_TANKS) {
        return OMEGA_CCL_BAD_TARGET;
    }
    new_tank = &simulation->tanks[simulation->tank_count++];
    memset(new_tank, 0, sizeof(*new_tank));
    new_tank->at_destination = true;
    omega_ccl_vm_init(&new_tank->vm, program, program_size);
    if (tank != NULL) {
        *tank = new_tank;
    }
    return OMEGA_CCL_OK;
}

void omega_simulation_set_post_tick(OmegaSimulation *simulation,
                                    OmegaSimulationPostTick post_tick,
                                    void *context)
{
    simulation->post_tick = post_tick;
    simulation->post_tick_context = context;
}

void omega_simulation_set_movement_sink(OmegaSimulation *simulation,
                                        OmegaSimulationTryMove try_move,
                                        void *context)
{
    simulation->try_move = try_move;
    simulation->movement_context = context;
}

/* Deterministic coordinate half of FUN_0002CBE8 / FUN_0002A742. */
OmegaCclResult omega_simulation_advance_tank(OmegaSimulation *simulation,
                                             OmegaSimTank *tank)
{
    uint8_t current_y = tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y];
    uint8_t current_x = tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X];
    uint8_t destination_y = tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y];
    uint8_t destination_x = tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X];
    uint8_t new_y = current_y;
    uint8_t new_x = current_x;

    if (current_y == destination_y && current_x == destination_x) {
        tank->at_destination = true;
        return OMEGA_CCL_OK;
    }
    if (simulation->try_move == NULL) {
        return OMEGA_CCL_NO_MOVEMENT_SINK;
    }
    if (current_x < destination_x) {
        ++new_x;
    } else if (current_x > destination_x) {
        --new_x;
    }
    if (current_y < destination_y) {
        ++new_y;
    } else if (current_y > destination_y) {
        --new_y;
    }
    if (!simulation->try_move(simulation->movement_context, tank, new_y, new_x)) {
        /* Native FUN_0002CBA4 cancels the target when movement cannot continue. */
        tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] = current_y;
        tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = current_x;
        tank->at_destination = true;
        return OMEGA_CCL_OK;
    }
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = new_y;
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = new_x;
    tank->at_destination = new_y == destination_y && new_x == destination_x;
    return OMEGA_CCL_OK;
}

static OmegaCclResult run_opcode(OmegaSimTank *tank)
{
    uint8_t opcode;

    if (!tank->at_destination) {
        return OMEGA_CCL_OK;
    }
    if (tank->vm.pc >= tank->vm.program_size) {
        return OMEGA_CCL_PROGRAM_OVERRUN;
    }
    opcode = tank->vm.program[tank->vm.pc++];
    if (opcode > 0x6b) {
        return OMEGA_CCL_UNIMPLEMENTED_OPCODE;
    }
    return omega_ccl_execute_opcode(&tank->vm, opcode);
}

/*
 * Reconstructed from the scheduling loop at 0x0002D33E, which is the ST's
 * simexec().  Each pass walks the roster: a dead tank is skipped, and so is
 * one that has not earned the alternate pass -- the Accelerator item AND a
 * cooldown of OMEGA_CCL_CY_FASTPASS or less.  A tank that owes cycles pays
 * one and is skipped; otherwise it runs an opcode and moves.  The
 * alternate-pass flag flips at the end of EVERY pass, productive or not.
 */
OmegaCclResult omega_simulation_step(OmegaSimulation *simulation)
{
    size_t attempts = 0;
    size_t index;

    if (simulation->tank_count == 0) {
        return OMEGA_CCL_NO_EXECUTABLE_TANK;
    }
    while (attempts++ < 256u) {
        bool ran_tank = false;
        ++simulation->rounds;
        for (index = 0; index < simulation->tank_count; ++index) {
            OmegaSimTank *tank = &simulation->tanks[index];
            OmegaCclResult result;

            if (tank->dead ||
                (simulation->alternate_pass &&
                 (!tank->alternate_round_enabled ||
                  tank->vm.cooldown > OMEGA_CCL_CY_FASTPASS))) {
                continue;
            }
            if (tank->vm.cooldown != 0) {
                --tank->vm.cooldown;
                continue;
            }
            ran_tank = true;
            result = run_opcode(tank);
            if (result != OMEGA_CCL_OK) {
                return result;
            }
            result = omega_simulation_advance_tank(simulation, tank);
            if (result != OMEGA_CCL_OK) {
                return result;
            }
        }
        if (ran_tank && simulation->post_tick != NULL) {
            simulation->post_tick(simulation->post_tick_context, simulation);
        }
        simulation->alternate_pass = !simulation->alternate_pass;
        if (ran_tank) {
            return OMEGA_CCL_OK;
        }
    }
    return OMEGA_CCL_NO_EXECUTABLE_TANK;
}
