#include "omega_simulation.h"

#include <string.h>

void omega_simulation_init(OmegaSimulation *simulation)
{
    memset(simulation, 0, sizeof(*simulation));
}

/*
 * recon/omega/usefuel.c, the three lines simkill() also uses: the tank comes
 * out of its side's count in tmlive[], its number goes on the end of
 * killist[] at slot numtank - numlive, and numlive drops.  R_ISDEAD is NOT
 * set, so the tank is still on the map and still runs its program.  On the
 * Macintosh this is 0x2A466..0x2A49A, inside usefuel at 0x2A3C6.
 */
static void book_out_of_battle(void *context)
{
    OmegaSimTank *tank = context;
    OmegaSimulation *simulation = tank->simulation;
    size_t slot;

    if (simulation == NULL || simulation->live_count == 0) {
        return;
    }
    if (tank->team < OMEGA_SIM_TEAM_COUNT &&
        simulation->team_live[tank->team] > 0) {
        --simulation->team_live[tank->team];
    }
    slot = simulation->tank_count - simulation->live_count;
    if (slot < OMEGA_SIMULATION_MAX_TANKS) {
        simulation->killist[slot] = tank->index;
    }
    --simulation->live_count;
    tank->booked_out = true;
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
    new_tank = &simulation->tanks[simulation->tank_count];
    memset(new_tank, 0, sizeof(*new_tank));
    new_tank->at_destination = true;
    new_tank->index = (uint8_t)simulation->tank_count;
    new_tank->simulation = simulation;
    new_tank->team = OMEGA_SIM_TEAM_NONE;
    omega_ccl_vm_init(&new_tank->vm, program, program_size);
    omega_ccl_vm_set_ran_dry_sink(&new_tank->vm, book_out_of_battle, new_tank);
    /* batlset.c: numlive is numtank, and a tank with no team counts in
       tmlive[TEAM_NONE]. */
    ++simulation->tank_count;
    ++simulation->live_count;
    ++simulation->team_live[OMEGA_SIM_TEAM_NONE];
    if (tank != NULL) {
        *tank = new_tank;
    }
    return OMEGA_CCL_OK;
}

void omega_simulation_set_tank_team(OmegaSimulation *simulation,
                                    OmegaSimTank *tank, uint8_t team)
{
    if (team >= OMEGA_SIM_TEAM_COUNT || team == tank->team) {
        return;
    }
    if (!tank->booked_out) {
        if (simulation->team_live[tank->team] > 0) {
            --simulation->team_live[tank->team];
        }
        ++simulation->team_live[team];
    }
    tank->team = team;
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

/*
 * The coordinate half of tnkmove (Macintosh 0x0002CBE8, recon/omega's
 * tnkmove.c) and of the stepto it calls (0x0002A742, cansee.c): each axis
 * moves one square toward the destination pair, independently, so a diagonal
 * is one step of each.  What is not here is everything the original does with
 * the square it lands on -- the tank bit, the terrain classes and their
 * damage -- which is what the try_move sink stands in for, and the per-step
 * recharge of tr_wait with mvcost[class] + cpuadj[drive].
 *
 * What IS here of the fuel side: the move is abandoned outright when the
 * treads are destroyed or there is no drive part, and a step that is taken
 * spends two usefuel() calls (0x2CC80 and 0x2CC84) BEFORE the square is
 * examined -- so the charge is paid even when the world layer then refuses
 * the square.
 */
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
    /* tnkmove.c: destroyed treads or no drive part, and clrdest() stops the
       tank where it stands.  No fuel is spent on the refusal. */
    if (tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] >= OMEGA_CCL_DAMAGE_MAX ||
        tank->vm.parts[OMEGA_CCL_PART_DRIVE] == 0) {
        tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] = current_y;
        tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = current_x;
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
    omega_ccl_use_fuel(&tank->vm);
    omega_ccl_use_fuel(&tank->vm);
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
            /*
             * simexec.c, after the dispatch and outside the at-destination
             * test (Macintosh 0x2D466): a raised shield spends a charge on
             * every pass the tank acts -- including a pass on which it was
             * still between squares and fetched no opcode.  A RAISE SHIELD
             * therefore costs two calls in its own turn and a LOWER only
             * one, because the shield is already down when this runs.
             */
            if (tank->vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] != 0) {
                omega_ccl_use_fuel(&tank->vm);
            }
            /*
             * And the whole of the movement and scanning work is inside
             * `if (curtnk->tr_reg[R_FUELLEVEL])' (0x2D474): a dry tank takes
             * no step and tracks no lock.  Because simexec.c only fetches an
             * opcode at the destination, a tank that runs dry part way
             * through a move also freezes its program.
             */
            if (tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] != 0) {
                result = omega_simulation_advance_tank(simulation, tank);
                if (result != OMEGA_CCL_OK) {
                    return result;
                }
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
