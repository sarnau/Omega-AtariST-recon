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
    assert(omega_ccl_execute_opcode(&vm, 0x59) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_XY_DISTANCE] == 6);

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
    assert(vm.last_action_code == 0x28);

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
    assert(vm.last_action_code == 0x10);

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
    first->cooldown = 1;
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(first->cooldown == 0 && second->vm.pc == 1);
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
    puts("CCL VM control-flow tests passed");
    return 0;
}
