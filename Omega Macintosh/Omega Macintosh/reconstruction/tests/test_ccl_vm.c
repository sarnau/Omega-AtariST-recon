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

static void test_turn_opcodes(void)
{
    const uint8_t program[] = {0x05, 2, 0x06, 3, 0x07, 15};
    OmegaCclVm vm;
    uint8_t captured_direction = 0xff;

    omega_ccl_vm_init(&vm, program, sizeof(program));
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
    puts("CCL VM control-flow tests passed");
    return 0;
}
