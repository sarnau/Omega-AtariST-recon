#include "omega_ccl_vm.h"
#include "omega_simulation.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdio.h>

static void test_operand_decoding(void)
{
    const uint8_t program[] = {0x7f, 0x82, 0xb3};
    OmegaCclVm vm;
    uint16_t value;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.user_variables[2] = 19;
    vm.system_variables[3] = 61;

    assert(omega_ccl_read_operand(&vm, &value) == OMEGA_CCL_OK && value == 0x7f);
    assert(omega_ccl_read_operand(&vm, &value) == OMEGA_CCL_OK && value == 19);
    assert(omega_ccl_read_operand(&vm, &value) == OMEGA_CCL_OK && value == 61);
}

static void test_if_then_pc_paths(void)
{
    const uint8_t program[] = {0x00, 0x05, 0x00, 0x00, 0x00, 0x33};
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    assert(omega_ccl_if_then(&vm, false) == OMEGA_CCL_OK);
    assert(vm.pc == 2);

    vm.pc = 0;
    assert(omega_ccl_if_then(&vm, true) == OMEGA_CCL_OK);
    assert(vm.pc == 5);
}

static void test_do_return(void)
{
    const uint8_t program[] = {0x00, 0x04, 0xff, 0xff, 0x33};
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    assert(omega_ccl_do(&vm) == OMEGA_CCL_OK);
    assert(vm.pc == 4 && vm.return_depth == 1);
    assert(omega_ccl_return(&vm) == OMEGA_CCL_OK);
    assert(vm.pc == 2 && vm.return_depth == 0);
}

static void test_gosub_overflow_discards_oldest_frame(void)
{
    const uint8_t program[] = {0x00, 0x00};
    OmegaCclVm vm;
    uint8_t index;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.return_depth = OMEGA_CCL_RETURN_DEPTH;
    for (index = 0; index < OMEGA_CCL_RETURN_DEPTH; ++index) {
        vm.return_pc[index] = (uint16_t)(10u + index);
    }
    assert(omega_ccl_do(&vm) == OMEGA_CCL_OK);
    assert(vm.return_depth == OMEGA_CCL_RETURN_DEPTH && vm.pc == 0);
    assert(vm.return_pc[0] == 11 && vm.return_pc[6] == 17 && vm.return_pc[7] == 2);
}

static void test_known_broken_conditionals_leave_label(void)
{
    const uint8_t program[] = {0x10, 0x12, 0x34};
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.pc = 1; /* The dispatcher already consumed opcode 0x10. */
    assert(omega_ccl_execute_opcode(&vm, 0x10) == OMEGA_CCL_OK);
    assert(vm.pc == 1);
}

static void test_assignment_and_saturation(void)
{
    const uint8_t program[] = {
        0x34, 0x22, 99,          /* raw destination 0x22 aliases variable 2 */
        0x36, 0x02, 80, 40,      /* 80 + 40 clamps to 100 */
        0x37, 0x03, 4, 5         /* 4 - 5 wraps negative then clamps to 0 */
    };
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x34) == OMEGA_CCL_OK);
    assert(vm.user_variables[2] == 99 && vm.pc == 3);
    vm.pc = 4;
    assert(omega_ccl_execute_opcode(&vm, 0x36) == OMEGA_CCL_OK);
    assert(vm.user_variables[2] == 100 && vm.pc == 7);
    vm.pc = 8;
    assert(omega_ccl_execute_opcode(&vm, 0x37) == OMEGA_CCL_OK);
    assert(vm.user_variables[3] == 0 && vm.pc == sizeof(program));
}

static void test_general_conditional(void)
{
    uint8_t program[] = {0x40, 0xb0, 0x00, 7, 0x00, 0x00, 0x33};
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.system_variables[0] = 7;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x40) == OMEGA_CCL_OK);
    assert(vm.pc == 0);

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.system_variables[0] = 6;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x40) == OMEGA_CCL_OK);
    assert(vm.pc == 6); /* False path skips exactly the label word. */

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.pc = 1;
    vm.system_variables[0] = 7;
    program[2] = 1; /* 7 <> 7 is false. */
    assert(omega_ccl_execute_opcode(&vm, 0x40) == OMEGA_CCL_OK && vm.pc == 6);

    program[2] = 2; /* 7 < 7 is false. */
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x40) == OMEGA_CCL_OK && vm.pc == 6);
    program[2] = 3; /* 7 > 7 is false. */
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x40) == OMEGA_CCL_OK && vm.pc == 6);
    program[2] = 4; /* 7 >= 7 is true. */
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x40) == OMEGA_CCL_OK && vm.pc == 0);
    program[2] = 5; /* 7 <= 7 is true. */
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x40) == OMEGA_CCL_OK && vm.pc == 0);
    program[2] = 6;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x40) == OMEGA_CCL_BAD_COMPARISON);
}

static uint8_t largest_random_value(void *context, uint16_t inclusive_max)
{
    uint16_t *observed_limit = context;
    *observed_limit = inclusive_max;
    return (uint8_t)inclusive_max;
}

static bool capture_turn(void *context, uint8_t direction)
{
    uint8_t *captured_direction = context;
    *captured_direction = direction;
    return true;
}

static bool reject_turn(void *context, uint8_t direction)
{
    uint8_t *captured_direction = context;
    *captured_direction = direction;
    return false;
}

static void test_distance_and_random(void)
{
    const uint8_t program[] = {0x59, 11, 20, 0x68, 0x69, 12};
    OmegaCclVm vm;
    uint16_t observed_limit = 0;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 8;
    vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 14;
    vm.pc = 1;
    /* GET DISTANCE TO 11 20: the first operand is the column, the second
       the row, so this is |14 - 11| against |8 - 20|. */
    assert(omega_ccl_execute_opcode(&vm, 0x59) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_XY_DISTANCE] == 12);

    vm.pc = 4;
    assert(omega_ccl_execute_opcode(&vm, 0x68) == OMEGA_CCL_NO_RANDOM_SOURCE);
    omega_ccl_vm_set_random_source(&vm, largest_random_value, &observed_limit);
    assert(omega_ccl_execute_opcode(&vm, 0x68) == OMEGA_CCL_OK);
    assert(observed_limit == 99 && vm.system_variables[OMEGA_CCL_SYS_RANDOM_NUMBER] == 100);

    vm.pc = 5;
    assert(omega_ccl_execute_opcode(&vm, 0x69) == OMEGA_CCL_OK);
    assert(observed_limit == 12 && vm.system_variables[OMEGA_CCL_SYS_RANDOM_NUMBER] == 13);
}

static void test_direction_from_yx(void)
{
    assert(omega_ccl_direction_from_yx(10, 10, 9, 10) == OMEGA_CCL_NORTH);
    assert(omega_ccl_direction_from_yx(10, 10, 9, 11) == OMEGA_CCL_NORTHEAST);
    assert(omega_ccl_direction_from_yx(10, 10, 10, 11) == OMEGA_CCL_EAST);
    assert(omega_ccl_direction_from_yx(10, 10, 11, 11) == OMEGA_CCL_SOUTHEAST);
    assert(omega_ccl_direction_from_yx(10, 10, 11, 10) == OMEGA_CCL_SOUTH);
    assert(omega_ccl_direction_from_yx(10, 10, 11, 9) == OMEGA_CCL_SOUTHWEST);
    assert(omega_ccl_direction_from_yx(10, 10, 10, 9) == OMEGA_CCL_WEST);
    assert(omega_ccl_direction_from_yx(10, 10, 9, 9) == OMEGA_CCL_NORTHWEST);

    /* Native code chooses NORTH for an equal source and target coordinate. */
    assert(omega_ccl_direction_from_yx(10, 10, 10, 10) == OMEGA_CCL_NORTH);
}

static void test_move_destination(void)
{
    const uint8_t program[] = {0x01, 10, 0x02, 9};
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 2;
    vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 3;
    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_NORTHEAST;

    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x01) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] == 0);
    assert(vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] == 13);
    assert(vm.cooldown == OMEGA_CCL_CY_MOVE);

    vm.pc = 3;
    assert(omega_ccl_execute_opcode(&vm, 0x02) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] == 11);
    assert(vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] == 0);
}

/*
 * oprot.c's opturn and oprot each need a part and fuel before they will
 * turn anything; give a test tank the parts and the fuel a battle would.
 */
static void arm_tank(OmegaCclVm *vm, uint8_t drive_part, uint8_t fuel_part)
{
    vm->parts[OMEGA_CCL_PART_CLASS] = 1;
    vm->parts[OMEGA_CCL_PART_FUEL] = fuel_part;
    vm->parts[OMEGA_CCL_PART_DRIVE] = drive_part;
    vm->parts[OMEGA_CCL_PART_WEAPON] = 1;
    vm->parts[OMEGA_CCL_PART_SCANNER] = 1;
    omega_ccl_vm_load_fuel(vm);
}

static void test_turn_opcodes(void)
{
    const uint8_t program[] = {0x05, 2, 0x06, 3, 0x07, 15};
    OmegaCclVm vm;
    uint8_t captured_direction = 0xff;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    arm_tank(&vm, 1, 3);
    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_EAST;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x05) == OMEGA_CCL_NO_TURN_SINK);
    assert(vm.cooldown == OMEGA_CCL_CY_ROTATE);

    omega_ccl_vm_set_turn_sink(&vm, capture_turn, &captured_direction);
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x05) == OMEGA_CCL_OK);
    assert(captured_direction == OMEGA_CCL_NORTH &&
           vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] == OMEGA_CCL_NORTH);
    vm.pc = 3;
    assert(omega_ccl_execute_opcode(&vm, 0x06) == OMEGA_CCL_OK);
    assert(captured_direction == OMEGA_CCL_SOUTHEAST);
    vm.pc = 5;
    assert(omega_ccl_execute_opcode(&vm, 0x07) == OMEGA_CCL_OK);
    assert(captured_direction == OMEGA_CCL_NORTHWEST);

    omega_ccl_vm_set_turn_sink(&vm, reject_turn, &captured_direction);
    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_EAST;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x05) == OMEGA_CCL_OK);
    assert(captured_direction == OMEGA_CCL_NORTH &&
           vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] == OMEGA_CCL_EAST);
}

static void test_scanner_rotation_opcodes(void)
{
    const uint8_t program[] = {0x15, 2, 0x16, 3, 0x17, 15};
    OmegaCclVm vm;
    uint8_t captured_direction = 0xff;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    arm_tank(&vm, 1, 3);
    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] = OMEGA_CCL_EAST;
    omega_ccl_vm_set_scanner_sink(&vm, capture_turn, &captured_direction);

    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x15) == OMEGA_CCL_OK);
    assert(captured_direction == OMEGA_CCL_NORTH &&
           vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] == OMEGA_CCL_NORTH);
    vm.pc = 3;
    assert(omega_ccl_execute_opcode(&vm, 0x16) == OMEGA_CCL_OK);
    assert(captured_direction == OMEGA_CCL_SOUTHEAST);
    vm.pc = 5;
    assert(omega_ccl_execute_opcode(&vm, 0x17) == OMEGA_CCL_OK);
    assert(captured_direction == OMEGA_CCL_NORTHWEST);
}

static void test_alpha_tnk_control_flow_fixture(void)
{
    const char *path = "../Omega/OMEGA_USER/ALPHA.TNK";
    uint8_t *file_data;
    long file_size;
    FILE *file = fopen(path, "rb");
    OmegaCclVm vm;

    assert(file != NULL);
    assert(fseek(file, 0, SEEK_END) == 0);
    file_size = ftell(file);
    assert(file_size > 0x80);
    assert(fseek(file, 0, SEEK_SET) == 0);
    file_data = malloc((size_t)file_size);
    assert(file_data != NULL);
    assert(fread(file_data, 1, (size_t)file_size, file) == (size_t)file_size);
    assert(fclose(file) == 0);

    /*
     * ALPHA begins: DO 0009; DO 0034; BRANCH 0000.
     * At label 0009 it begins: DO 001D.  These bytes were also manually
     * cross-referenced against the original ALPHA.DSN source.
     */
    omega_ccl_vm_init(&vm, file_data + 0x80, (size_t)file_size - 0x80);
    assert(vm.program[0] == 0x32);
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x32) == OMEGA_CCL_OK);
    assert(vm.pc == 0x09 && vm.return_depth == 1 && vm.return_pc[0] == 3);
    assert(vm.program[vm.pc] == 0x32);
    ++vm.pc; /* Match the original dispatcher fetching opcode 0x32. */
    assert(omega_ccl_execute_opcode(&vm, 0x32) == OMEGA_CCL_OK);
    assert(vm.pc == 0x1d && vm.return_depth == 2 && vm.return_pc[1] == 0x0c);
    free(file_data);
}

static void count_post_tick(void *context, OmegaSimulation *simulation)
{
    unsigned *count = context;
    (void)simulation;
    ++*count;
}

static bool capture_move(void *context, OmegaSimTank *tank, uint8_t new_y,
                         uint8_t new_x)
{
    uint8_t *position = context;
    (void)tank;
    position[0] = new_y;
    position[1] = new_x;
    return true;
}

static bool reject_move(void *context, OmegaSimTank *tank, uint8_t new_y,
                        uint8_t new_x)
{
    (void)context;
    (void)tank;
    (void)new_y;
    (void)new_x;
    return false;
}

static void test_simulation_scheduler(void)
{
    const uint8_t return_program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *first;
    OmegaSimTank *second;
    unsigned post_ticks = 0;

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, return_program,
                                     sizeof(return_program), &first) == OMEGA_CCL_OK);
    assert(omega_simulation_add_tank(&simulation, return_program,
                                     sizeof(return_program), &second) == OMEGA_CCL_OK);
    omega_simulation_set_post_tick(&simulation, count_post_tick, &post_ticks);
    first->vm.cooldown = 1;
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(first->vm.cooldown == 0 && second->vm.pc == 1);
    assert(simulation.rounds == 1 && simulation.alternate_pass && post_ticks == 1);

    second->alternate_round_enabled = true;
    second->vm.pc = 0;
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(second->vm.pc == 1 && simulation.rounds == 2 &&
           !simulation.alternate_pass && post_ticks == 2);

    first->dead = true;
    second->dead = true;
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_NO_EXECUTABLE_TANK);
}

/*
 * The alternate pass belongs to a tank that carries the Accelerator AND owes
 * no more than OMEGA_CCL_CY_FASTPASS cycles (simexec: the skip test), and the
 * flag flips at the end of every pass, including ones in which nothing ran.
 */
static void test_alternate_pass_rules(void)
{
    const uint8_t return_program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *slow;
    OmegaSimTank *ready;

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, return_program,
                                     sizeof(return_program), &slow) == OMEGA_CCL_OK);
    assert(omega_simulation_add_tank(&simulation, return_program,
                                     sizeof(return_program), &ready) == OMEGA_CCL_OK);
    slow->alternate_round_enabled = true;
    ready->alternate_round_enabled = true;

    /* On the alternate pass a tank owing more than the bound is skipped
       entirely: it does not even pay a cycle.  `ready` ends the pass. */
    simulation.alternate_pass = true;
    slow->vm.cooldown = OMEGA_CCL_CY_FASTPASS + 1;
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(slow->vm.cooldown == OMEGA_CCL_CY_FASTPASS + 1);
    assert(simulation.rounds == 1);

    /* At the bound it is eligible, so it pays a cycle. */
    simulation.alternate_pass = true;
    slow->vm.cooldown = OMEGA_CCL_CY_FASTPASS;
    ready->vm.pc = 0;
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(slow->vm.cooldown == OMEGA_CCL_CY_FASTPASS - 1);
}

/*
 * The flag flips at the end of every pass, productive or not.  One tank
 * without the Accelerator, owing two cycles, starting on a normal pass:
 * pay, skip, pay, skip, run -- five passes.  Flipping only on a productive
 * pass would make it three.
 */
static void test_pass_flag_flips_when_idle(void)
{
    const uint8_t return_program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, return_program,
                                     sizeof(return_program), &tank) == OMEGA_CCL_OK);
    simulation.alternate_pass = false;
    tank->vm.cooldown = 2;
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(tank->vm.cooldown == 0 && simulation.rounds == 5);
}

/*
 * The register numbers themselves, by raw index rather than by name, so a
 * swap in the header cannot pass: TANKDESTX 20, TANKDESTY 21, TANKX 22,
 * TANKY 23 (tnkrec.h; and in the Macintosh binary 0x2C2A8 stores the row it
 * computed from tank+93 into tank+91 and the column from tank+92 into
 * tank+90).
 */
static void test_position_register_numbers(void)
{
    const uint8_t program[] = {0x01, 3};
    OmegaCclVm vm;

    assert(OMEGA_CCL_SYS_DESTINATION_X == 0x14);
    assert(OMEGA_CCL_SYS_DESTINATION_Y == 0x15);
    assert(OMEGA_CCL_SYS_TANK_X == 0x16);
    assert(OMEGA_CCL_SYS_TANK_Y == 0x17);

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.system_variables[0x16] = 10;              /* column */
    vm.system_variables[0x17] = 20;              /* row */
    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_EAST;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x01) == OMEGA_CCL_OK);
    /* Three squares east moves the column and leaves the row alone. */
    assert(vm.system_variables[0x14] == 13);
    assert(vm.system_variables[0x15] == 20);
}

/* A MOVE charges CY_MOVE, which the scheduler then counts down. */
static void test_move_charges_cooldown(void)
{
    const uint8_t move_program[] = {0x01, 1};
    const uint8_t filler[] = {0x33, 0x33, 0x33, 0x33};
    OmegaSimulation simulation;
    OmegaSimTank *mover;
    OmegaSimTank *other;
    uint8_t attempted_position[2] = {0, 0};

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, move_program,
                                     sizeof(move_program), &mover) == OMEGA_CCL_OK);
    assert(omega_simulation_add_tank(&simulation, filler, sizeof(filler),
                                     &other) == OMEGA_CCL_OK);
    omega_simulation_set_movement_sink(&simulation, capture_move, attempted_position);
    arm_tank(&mover->vm, 1, 3);
    mover->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 5;
    mover->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 6;
    mover->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 5;
    mover->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] = 6;
    mover->vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_EAST;
    mover->at_destination = true;

    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    /* East of (row 6, column 5) is column 6, same row, and the tank steps
       there: the row must not move.  The move costs CY_MOVE. */
    assert(mover->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] == 6 &&
           mover->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] == 6);
    assert(attempted_position[0] == 6 && attempted_position[1] == 6);
    assert(mover->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 6 &&
           mover->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] == 6);
    assert(mover->vm.cooldown == OMEGA_CCL_CY_MOVE);

    /* The next pass charges it one cycle; the other tank ends the pass. */
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(mover->vm.cooldown == OMEGA_CCL_CY_MOVE - 1);
}

static void test_native_movement_geometry(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;
    uint8_t attempted_position[2] = {0, 0};

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &tank) == OMEGA_CCL_OK);
    arm_tank(&tank->vm, 1, 3);
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 2;
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 3;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] = 4;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 1;
    tank->at_destination = false;
    assert(omega_simulation_advance_tank(&simulation, tank) == OMEGA_CCL_NO_MOVEMENT_SINK);

    omega_simulation_set_movement_sink(&simulation, capture_move, attempted_position);
    assert(omega_simulation_advance_tank(&simulation, tank) == OMEGA_CCL_OK);
    assert(attempted_position[0] == 3 && attempted_position[1] == 2);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] == 3 &&
           tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 2 && !tank->at_destination);

    omega_simulation_set_movement_sink(&simulation, reject_move, NULL);
    assert(omega_simulation_advance_tank(&simulation, tank) == OMEGA_CCL_OK);
    assert(tank->at_destination &&
           tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] == 3 &&
           tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] == 2);
}

/* ------------------------------------------------------------------ */
/* The fuel model: recon/omega/usefuel.c, batlset.c and simexec.c.     */
/* ------------------------------------------------------------------ */

/* cpuspd[] by raw part index (operand.c), so a reordering cannot pass. */
static void test_drive_speed_table(void)
{
    static const uint16_t expected[OMEGA_CCL_DRIVE_PART_COUNT] = {
        0, 159, 116, 95, 116, 159, 95, 116, 159, 116, 159
    };
    uint8_t part;

    for (part = 0; part < OMEGA_CCL_DRIVE_PART_COUNT; ++part) {
        assert(omega_ccl_drive_speed(part) == expected[part]);
    }
    /* Out of range is worth what part 0 -- no drive -- is worth. */
    assert(omega_ccl_drive_speed(OMEGA_CCL_DRIVE_PART_COUNT) == 0);
    assert(omega_ccl_drive_speed(255) == 0);
}

/*
 * batlset.c: FUELLEVEL is the FUEL part times ten, and the first clock is
 * cpuspd[] by the DRIVE part -- NOT doubled by the Miser.  Only a refill
 * inside usefuel() is doubled, so a Miser tank's first unit costs exactly as
 * many calls as anyone else's.
 */
static void test_battle_start_fuel(void)
{
    const uint8_t program[] = {0x33};
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.parts[OMEGA_CCL_PART_FUEL] = 3;
    vm.parts[OMEGA_CCL_PART_DRIVE] = 3; /* cpuspd[3] == 95 */
    vm.specials[OMEGA_CCL_SPECIAL_MISER] = 1;
    omega_ccl_vm_load_fuel(&vm);
    assert(vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 30);
    assert(vm.fuel_clock == 95);
}

/*
 * usefuel.c: three ticks a call, and a unit of FUELLEVEL only on the call
 * that takes the clock to zero or less.  ceil(95 / 3) == 32 calls per unit
 * for drive part 3; the thirty-second refills the clock and burns the unit.
 */
static void test_fuel_clock_ticks_before_it_burns(void)
{
    const uint8_t program[] = {0x33};
    OmegaCclVm vm;
    int call;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.parts[OMEGA_CCL_PART_FUEL] = 5;
    vm.parts[OMEGA_CCL_PART_DRIVE] = 3;
    omega_ccl_vm_load_fuel(&vm);
    assert(vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 50);

    omega_ccl_use_fuel(&vm);
    assert(vm.fuel_clock == 95 - OMEGA_CCL_CLK_STEP);
    assert(vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 50);

    for (call = 1; call < 32; ++call) {
        omega_ccl_use_fuel(&vm);
    }
    /* 32 calls take 96 off a 95-tick clock, so the last one runs it out. */
    assert(vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 49);
    assert(vm.fuel_clock == 95);
}

/* usefuel.c: the Energy Miser (tr_spcl[0]) doubles the REFILL only. */
static void test_energy_miser_doubles_the_refill(void)
{
    const uint8_t program[] = {0x33};
    OmegaCclVm plain;
    OmegaCclVm miser;
    int call;

    omega_ccl_vm_init(&plain, program, sizeof(program));
    plain.parts[OMEGA_CCL_PART_FUEL] = 5;
    plain.parts[OMEGA_CCL_PART_DRIVE] = 1; /* cpuspd[1] == 159 */
    omega_ccl_vm_load_fuel(&plain);

    omega_ccl_vm_init(&miser, program, sizeof(program));
    miser.parts[OMEGA_CCL_PART_FUEL] = 5;
    miser.parts[OMEGA_CCL_PART_DRIVE] = 1;
    miser.specials[OMEGA_CCL_SPECIAL_MISER] = 1;
    omega_ccl_vm_load_fuel(&miser);

    /* ceil(159 / 3) == 53 calls to the first unit, for both of them. */
    for (call = 0; call < 53; ++call) {
        omega_ccl_use_fuel(&plain);
        omega_ccl_use_fuel(&miser);
    }
    assert(plain.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 49);
    assert(miser.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 49);
    assert(plain.fuel_clock == 159);
    assert(miser.fuel_clock == 318);

    /* The second unit costs 53 calls plain and 106 with the Miser. */
    for (call = 0; call < 53; ++call) {
        omega_ccl_use_fuel(&plain);
        omega_ccl_use_fuel(&miser);
    }
    assert(plain.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 48);
    assert(miser.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 49);
    for (call = 0; call < 53; ++call) {
        omega_ccl_use_fuel(&miser);
    }
    assert(miser.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 48);
}

/*
 * Drive part 0 -- no drive -- has a refill of 0, so the clock is out again
 * on the very next call and every call burns a unit.  That is the shortest
 * road to an empty tank, which is what the running-dry tests use.
 */
static void test_no_drive_burns_every_call(void)
{
    const uint8_t program[] = {0x33};
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.parts[OMEGA_CCL_PART_FUEL] = 1;
    omega_ccl_vm_load_fuel(&vm);
    assert(vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 10);
    assert(vm.fuel_clock == 0);
    omega_ccl_use_fuel(&vm);
    assert(vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 9);
    omega_ccl_use_fuel(&vm);
    assert(vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 8);
}

/*
 * The part the ST audits got wrong for years.  The charge that takes
 * FUELLEVEL from 1 to 0 drops the shield and books the tank out of the live
 * counts -- tmlive[], killist[], numlive, the same three lines simkill()
 * uses -- but it does NOT kill it.  R_ISDEAD stays clear, the tank stays on
 * the map and the interpreter keeps fetching its opcodes.
 */
static void test_running_dry_books_out_without_killing(void)
{
    const uint8_t branch_to_self[] = {0x31, 0x00, 0x00};
    OmegaSimulation simulation;
    OmegaSimTank *dry;
    OmegaSimTank *other;
    uint16_t pc_before;

    omega_simulation_init(&simulation);
    /* The dry one is tank 1, not tank 0, so a killist[] slot that is merely
       zero-initialised cannot be mistaken for the booking. */
    assert(omega_simulation_add_tank(&simulation, branch_to_self,
                                     sizeof(branch_to_self), &other) == OMEGA_CCL_OK);
    assert(omega_simulation_add_tank(&simulation, branch_to_self,
                                     sizeof(branch_to_self), &dry) == OMEGA_CCL_OK);
    assert(dry->index == 1 && other->index == 0);
    omega_simulation_set_tank_team(&simulation, dry, OMEGA_SIM_TEAM_1);
    omega_simulation_set_tank_team(&simulation, other, OMEGA_SIM_TEAM_2);
    assert(simulation.live_count == 2);
    assert(simulation.team_live[OMEGA_SIM_TEAM_1] == 1);
    assert(simulation.team_live[OMEGA_SIM_TEAM_NONE] == 0);

    dry->vm.parts[OMEGA_CCL_PART_FUEL] = 0; /* no drive either: burn per call */
    omega_ccl_vm_load_fuel(&dry->vm);
    dry->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] = 1;
    dry->vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] = 1;

    omega_ccl_use_fuel(&dry->vm);
    assert(dry->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 0);
    assert(dry->vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] == 0);
    assert(simulation.live_count == 1);
    assert(simulation.team_live[OMEGA_SIM_TEAM_1] == 0);
    assert(simulation.team_live[OMEGA_SIM_TEAM_2] == 1);
    /* killist[] takes it at slot numtank - numlive, which was 2 - 2. */
    assert(simulation.killist[0] == dry->index && simulation.killist[1] == 0);
    assert(dry->booked_out && !dry->dead);

    /* It is out of the counts and it is still running. */
    pc_before = dry->vm.pc;
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(dry->vm.pc == 0 && pc_before == 0);
    assert(!dry->dead);

    /* A second charge on an empty tank books nothing and burns nothing:
       `fuel <= 0 && FUELLEVEL' is false once the register is already 0, and
       INVSet's clamp turns the -1 back into 0. */
    omega_ccl_use_fuel(&dry->vm);
    omega_ccl_use_fuel(&dry->vm);
    assert(dry->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 0);
    assert(simulation.live_count == 1);
    assert(simulation.team_live[OMEGA_SIM_TEAM_1] == 0);
}

/*
 * movshld.c's pair.  Both charge BEFORE their own tests, so a tank with no
 * shield still pays; raising needs the item and fuel, lowering only the
 * item; the waits are 10 and 5.
 */
static void test_shield_opcodes(void)
{
    const uint8_t program[] = {0x4d, 0x4e};
    OmegaCclVm vm;

    /* No Shield item: the charge is still taken, nothing else happens. */
    omega_ccl_vm_init(&vm, program, sizeof(program));
    arm_tank(&vm, 0, 2); /* no drive: every charge burns a unit */
    assert(vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 20);
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x4d) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 19);
    assert(vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] == 0);
    assert(vm.cooldown == 0);

    /* With the item: raised, 10 cycles. */
    vm.specials[OMEGA_CCL_SPECIAL_SHIELD] = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x4d) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 18);
    assert(vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] == 1);
    assert(vm.cooldown == OMEGA_CCL_CY_RAISE);

    /* Lowering: 5 cycles, and no fuel test of its own. */
    assert(omega_ccl_execute_opcode(&vm, 0x4e) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 17);
    assert(vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] == 0);
    assert(vm.cooldown == OMEGA_CCL_CY_LOWER);

    /* Dry: RAISE pays and refuses, LOWER pays and still works. */
    vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] = 0;
    vm.cooldown = 0;
    assert(omega_ccl_execute_opcode(&vm, 0x4d) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] == 0 && vm.cooldown == 0);
    vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x4e) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] == 0);
    assert(vm.cooldown == OMEGA_CCL_CY_LOWER);
}

/*
 * oprot.c: sixteen cycles always, but the charge and the turn only when the
 * part is fitted, the matching damage register is under 100 and there is
 * fuel.  opturn is gated on the TREADS and the DRIVE, oprot on the WEAPON --
 * the original really does gate a scanner rotation on the weapon.
 */
static void test_turn_and_rotate_fuel_guards(void)
{
    const uint8_t program[] = {0x07, 3, 0x17, 3};
    OmegaCclVm vm;
    uint8_t captured_direction = 0xff;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    arm_tank(&vm, 0, 2); /* no drive: the tank cannot turn, and every
                            charge that IS taken burns a unit */
    omega_ccl_vm_set_turn_sink(&vm, capture_turn, &captured_direction);
    omega_ccl_vm_set_scanner_sink(&vm, capture_turn, &captured_direction);

    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x07) == OMEGA_CCL_OK);
    assert(vm.cooldown == OMEGA_CCL_CY_ROTATE);
    assert(captured_direction == 0xff);
    assert(vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 20);

    /* The scanner has its weapon, so it turns and pays exactly one charge. */
    vm.pc = 3;
    assert(omega_ccl_execute_opcode(&vm, 0x17) == OMEGA_CCL_OK);
    assert(captured_direction == OMEGA_CCL_SOUTHEAST);
    assert(vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 19);

    /* Weapon destroyed: no charge, no turn, cycles all the same. */
    captured_direction = 0xff;
    vm.cooldown = 0;
    vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] = OMEGA_CCL_DAMAGE_MAX;
    vm.pc = 3;
    assert(omega_ccl_execute_opcode(&vm, 0x17) == OMEGA_CCL_OK);
    assert(vm.cooldown == OMEGA_CCL_CY_ROTATE && captured_direction == 0xff);
    assert(vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 19);

    /* With a drive the tank turns, and destroyed treads stop it again. */
    vm.parts[OMEGA_CCL_PART_DRIVE] = 1;
    vm.fuel_clock = 0;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x07) == OMEGA_CCL_OK);
    assert(captured_direction == OMEGA_CCL_SOUTHEAST);
    assert(vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 18);
    captured_direction = 0xff;
    vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = OMEGA_CCL_DAMAGE_MAX;
    vm.fuel_clock = 0;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x07) == OMEGA_CCL_OK);
    assert(captured_direction == 0xff);
    assert(vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 18);

    /* Dry: the cycles are charged, nothing turns. */
    vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = 0;
    vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] = 0;
    vm.cooldown = 0;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x07) == OMEGA_CCL_OK);
    assert(vm.cooldown == OMEGA_CCL_CY_ROTATE && captured_direction == 0xff);
}

/*
 * simexec.c's per-pass work.  A raised shield spends a charge on every pass
 * the tank acts (0x2D466), so a RAISE SHIELD turn costs two calls -- the
 * opcode's own and the drain -- while LOWER costs one, the shield being
 * already down when the drain test runs.
 */
static void test_shield_drain_per_pass(void)
{
    const uint8_t program[] = {0x4d, 0x33, 0x33, 0x4e, 0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &tank) == OMEGA_CCL_OK);
    arm_tank(&tank->vm, 0, 5); /* no drive: one unit per usefuel() call */
    tank->vm.specials[OMEGA_CCL_SPECIAL_SHIELD] = 1;
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 50);

    /* RAISE SHIELD: the opcode's charge and then the drain. */
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] == 1);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 48);
    assert(tank->vm.cooldown == OMEGA_CCL_CY_RAISE);

    /* The ten cycles are paid off without the tank acting, so no drain. */
    tank->vm.cooldown = 0;
    /* RESUME with an empty stack: no charge of its own, just the drain. */
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 47);
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 46);

    /* LOWER SHIELD: its own charge only, the drain test now failing. */
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] == 0);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 45);

    /* Shield down: a plain RESUME pass now costs nothing at all. */
    tank->vm.cooldown = 0;
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 45);
}

/*
 * tnkmove.c: the step spends two usefuel() calls, and it spends them before
 * the square is examined -- so a refusal from the world layer costs the same
 * as a successful step.  A destroyed set of treads (or no drive) abandons
 * the move without spending anything.
 *
 * Counted in CLOCK TICKS, not in units: a single call and a pair of calls
 * usually burn the same number of units, so only the clock tells them apart.
 */
static void test_move_step_charges_two(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;
    uint8_t attempted_position[2] = {0, 0};

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &tank) == OMEGA_CCL_OK);
    omega_simulation_set_movement_sink(&simulation, capture_move, attempted_position);
    arm_tank(&tank->vm, 0, 5); /* no drive part yet */
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 10;
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 10;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] = 10;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 14;
    tank->at_destination = false;
    tank->vm.fuel_clock = 9;

    /* No drive: clrdest(), no charge -- the clock does not even move. */
    assert(omega_simulation_advance_tank(&simulation, tank) == OMEGA_CCL_OK);
    assert(tank->at_destination);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] == 10);
    assert(tank->vm.fuel_clock == 9);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 50);

    /* A drive, but destroyed treads: the same refusal, still no charge. */
    tank->vm.parts[OMEGA_CCL_PART_DRIVE] = 1;
    tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = OMEGA_CCL_DAMAGE_MAX;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 14;
    tank->at_destination = false;
    assert(omega_simulation_advance_tank(&simulation, tank) == OMEGA_CCL_OK);
    assert(tank->vm.fuel_clock == 9);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 50);

    /* Treads intact: one step, and exactly two calls -- six ticks off a
       clock of nine, with no unit burnt because it has not run out. */
    tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = 0;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 14;
    tank->at_destination = false;
    assert(omega_simulation_advance_tank(&simulation, tank) == OMEGA_CCL_OK);
    assert(attempted_position[0] == 10 && attempted_position[1] == 11);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 11);
    assert(tank->vm.fuel_clock == 3);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 50);

    /* The FIRST of the next two runs the clock out: one unit, refilled from
       cpuspd[1] == 159, and the second then takes three off that refill.  A
       single call would have burnt the same unit but left the clock at 159. */
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 14;
    tank->at_destination = false;
    assert(omega_simulation_advance_tank(&simulation, tank) == OMEGA_CCL_OK);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 12);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 49);
    assert(tank->vm.fuel_clock == 159 - OMEGA_CCL_CLK_STEP);

    /* A refused square costs the same two calls, charged before the square
       is ever looked at. */
    omega_simulation_set_movement_sink(&simulation, reject_move, NULL);
    tank->vm.fuel_clock = 9;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 14;
    tank->at_destination = false;
    assert(omega_simulation_advance_tank(&simulation, tank) == OMEGA_CCL_OK);
    assert(tank->at_destination);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 12);
    assert(tank->vm.fuel_clock == 3);
}

/*
 * simexec.c gates the whole movement and scanning block on FUELLEVEL
 * (0x2D474).  A dry tank does not step; and because simexec.c fetches an
 * opcode only at the destination, a tank that is still between squares when
 * it runs dry stops fetching as well -- its program freezes.
 */
static void test_fuel_gates_movement(void)
{
    const uint8_t program[] = {0x33, 0x33, 0x33, 0x33, 0x33, 0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;
    uint8_t attempted_position[2] = {0, 0};

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &tank) == OMEGA_CCL_OK);
    omega_simulation_set_movement_sink(&simulation, capture_move, attempted_position);
    arm_tank(&tank->vm, 1, 1);
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 20;
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 20;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] = 20;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 25;
    tank->at_destination = false;

    /* With fuel: the pass steps once and does not fetch (still moving). */
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 21);
    assert(tank->vm.pc == 0);

    /* Dry: the same pass takes no step at all and still fetches nothing. */
    tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] = 0;
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 21);
    assert(tank->vm.pc == 0);
    assert(!tank->dead);
}

/* ------------------------------------------------------------------ */
/* Movement geometry: movshld.c `setdest' and cansee.c `stepto'.       */
/* ------------------------------------------------------------------ */

/*
 * setdest(dist, dir) is
 *      TANKDESTY = clamp(simdrow[dir] * dist + TANKY, 0, 63)
 *      TANKDESTX = clamp(simdcol[dir] * dist + TANKX, 0, 63)
 * with simdrow = {-1,-1,0,1,1,1,0,-1} and simdcol = {0,1,1,1,0,-1,-1,-1}
 * (operand.c), so heading 0 is north and the eight run clockwise.  MOVE
 * FORWARD hands the hull heading over unchanged and MOVE BACKWARD adds four
 * and masks with seven.  Everything is read back by RAW register index, so a
 * swapped header cannot pass.
 */
static void test_move_all_eight_headings(void)
{
    static const int8_t row_step[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
    static const int8_t column_step[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    static const uint8_t start_row = 30;
    static const uint8_t start_column = 40;
    static const int distance = 7;
    const uint8_t program[] = {0x01, 7, 0x02, 7};
    OmegaCclVm vm;
    unsigned heading;

    for (heading = 0; heading < 8; ++heading) {
        unsigned backward = (heading + 4u) & 7u;
        int expected_row = start_row + row_step[heading] * distance;
        int expected_column = start_column + column_step[heading] * distance;

        omega_ccl_vm_init(&vm, program, sizeof(program));
        vm.system_variables[0x17] = start_row;      /* TANKY, register 23 */
        vm.system_variables[0x16] = start_column;   /* TANKX, register 22 */
        vm.system_variables[0x13] = (uint8_t)heading; /* TANKDIR, register 19 */

        vm.pc = 1;
        assert(omega_ccl_execute_opcode(&vm, 0x01) == OMEGA_CCL_OK);
        assert(vm.system_variables[0x15] == expected_row);    /* TANKDESTY 21 */
        assert(vm.system_variables[0x14] == expected_column); /* TANKDESTX 20 */
        assert(vm.cooldown == OMEGA_CCL_CY_MOVE);
        /* The tank's own square is untouched. */
        assert(vm.system_variables[0x17] == start_row);
        assert(vm.system_variables[0x16] == start_column);

        /* BACKWARD is the opposite point of the compass, not a negated
           distance: the destination is the one FORWARD on heading + 4. */
        vm.pc = 3;
        assert(omega_ccl_execute_opcode(&vm, 0x02) == OMEGA_CCL_OK);
        assert(vm.system_variables[0x15] ==
               start_row + row_step[backward] * distance);
        assert(vm.system_variables[0x14] ==
               start_column + column_step[backward] * distance);
    }
}

/* setdest clamps each axis to 0..63 independently -- the battlefield is
   64 x 64 -- which a diagonal off a corner exercises on both axes. */
static void test_move_destination_clamps_to_the_map(void)
{
    const uint8_t program[] = {0x01, 40};
    OmegaCclVm vm;
    unsigned heading;

    /* From the north-west corner, every northward or westward component is
       clamped to 0 and every other one runs to at most 63. */
    for (heading = 0; heading < 8; ++heading) {
        omega_ccl_vm_init(&vm, program, sizeof(program));
        vm.system_variables[0x17] = 2;  /* TANKY */
        vm.system_variables[0x16] = 2;  /* TANKX */
        vm.system_variables[0x13] = (uint8_t)heading;
        vm.pc = 1;
        assert(omega_ccl_execute_opcode(&vm, 0x01) == OMEGA_CCL_OK);
        assert(vm.system_variables[0x15] <= 63);
        assert(vm.system_variables[0x14] <= 63);
    }

    /* Due south 40 from row 2 is row 42, no clamp; due north is clamped. */
    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.system_variables[0x17] = 2;
    vm.system_variables[0x16] = 2;
    vm.system_variables[0x13] = OMEGA_CCL_SOUTH;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x01) == OMEGA_CCL_OK);
    assert(vm.system_variables[0x15] == 42 && vm.system_variables[0x14] == 2);

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.system_variables[0x17] = 2;
    vm.system_variables[0x16] = 2;
    vm.system_variables[0x13] = OMEGA_CCL_NORTH;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x01) == OMEGA_CCL_OK);
    assert(vm.system_variables[0x15] == 0 && vm.system_variables[0x14] == 2);

    /* And south-east 40 from row 30 column 40 clamps the column at 63
       while the row, 70, clamps too. */
    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.system_variables[0x17] = 30;
    vm.system_variables[0x16] = 40;
    vm.system_variables[0x13] = OMEGA_CCL_SOUTHEAST;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x01) == OMEGA_CCL_OK);
    assert(vm.system_variables[0x15] == 63 && vm.system_variables[0x14] == 63);
}

/*
 * stepto (cansee.c, Macintosh 0x0002A742) moves each axis one square toward
 * the destination, independently: a diagonal is one step of each, a pure
 * row or column move leaves the other axis alone, and an axis that already
 * agrees does not move.  Driven here through the mover for all eight
 * relative directions, and read back by raw register index.
 */
static void test_stepto_semantics(void)
{
    static const int8_t row_step[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
    static const int8_t column_step[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    const uint8_t program[] = {0x33};
    unsigned heading;

    for (heading = 0; heading < 8; ++heading) {
        OmegaSimulation simulation;
        OmegaSimTank *tank;
        uint8_t attempted_position[2] = {0, 0};
        int destination_row = 30 + row_step[heading] * 5;
        int destination_column = 40 + column_step[heading] * 5;

        omega_simulation_init(&simulation);
        assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                         &tank) == OMEGA_CCL_OK);
        omega_simulation_set_movement_sink(&simulation, capture_move,
                                           attempted_position);
        arm_tank(&tank->vm, 1, 5);
        tank->vm.system_variables[0x17] = 30;
        tank->vm.system_variables[0x16] = 40;
        tank->vm.system_variables[0x15] = (uint8_t)destination_row;
        tank->vm.system_variables[0x14] = (uint8_t)destination_column;
        tank->at_destination = false;

        assert(omega_simulation_advance_tank(&simulation, tank) == OMEGA_CCL_OK);
        /* One square on each axis that disagrees, and none on one that
           already agrees. */
        assert(attempted_position[0] == 30 + row_step[heading]);
        assert(attempted_position[1] == 40 + column_step[heading]);
        assert(tank->vm.system_variables[0x17] == 30 + row_step[heading]);
        assert(tank->vm.system_variables[0x16] == 40 + column_step[heading]);
        assert(!tank->at_destination);
    }
}

/*
 * The whole way: MOVE TANK FORWARD 3 north-east, then the mover walking the
 * three squares, one per pass, with the destination reached exactly.
 */
static void test_move_opcode_then_mover_walks_it(void)
{
    const uint8_t program[] = {0x01, 3, 0x33, 0x33, 0x33, 0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;
    uint8_t attempted_position[2] = {0, 0};
    int step;

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &tank) == OMEGA_CCL_OK);
    omega_simulation_set_movement_sink(&simulation, capture_move, attempted_position);
    arm_tank(&tank->vm, 1, 5);
    tank->vm.system_variables[0x17] = 12;  /* TANKY */
    tank->vm.system_variables[0x16] = 12;  /* TANKX */
    tank->vm.system_variables[0x15] = 12;  /* TANKDESTY */
    tank->vm.system_variables[0x14] = 12;  /* TANKDESTX */
    tank->vm.system_variables[0x13] = OMEGA_CCL_NORTHEAST;

    /* The opcode aims at (9, 15) and the same pass takes the first step. */
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(tank->vm.system_variables[0x15] == 9);
    assert(tank->vm.system_variables[0x14] == 15);
    assert(tank->vm.system_variables[0x17] == 11);
    assert(tank->vm.system_variables[0x16] == 13);
    assert(!tank->at_destination);

    for (step = 0; step < 2; ++step) {
        tank->vm.cooldown = 0;
        assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    }
    assert(tank->vm.system_variables[0x17] == 9);
    assert(tank->vm.system_variables[0x16] == 15);
    assert(tank->at_destination);
    /* Only now does it fetch again. */
    assert(tank->vm.pc == 2);
}

int main(void)
{
    test_operand_decoding();
    test_if_then_pc_paths();
    test_do_return();
    test_gosub_overflow_discards_oldest_frame();
    test_known_broken_conditionals_leave_label();
    test_assignment_and_saturation();
    test_general_conditional();
    test_distance_and_random();
    test_direction_from_yx();
    test_move_destination();
    test_turn_opcodes();
    test_scanner_rotation_opcodes();
    test_alpha_tnk_control_flow_fixture();
    test_simulation_scheduler();
    test_native_movement_geometry();
    test_position_register_numbers();
    test_alternate_pass_rules();
    test_pass_flag_flips_when_idle();
    test_move_charges_cooldown();
    test_drive_speed_table();
    test_battle_start_fuel();
    test_fuel_clock_ticks_before_it_burns();
    test_energy_miser_doubles_the_refill();
    test_no_drive_burns_every_call();
    test_running_dry_books_out_without_killing();
    test_shield_opcodes();
    test_turn_and_rotate_fuel_guards();
    test_shield_drain_per_pass();
    test_move_step_charges_two();
    test_fuel_gates_movement();
    test_move_all_eight_headings();
    test_move_destination_clamps_to_the_map();
    test_stepto_semantics();
    test_move_opcode_then_mover_walks_it();
    puts("CCL VM control-flow, fuel and movement tests passed");
    return 0;
}
