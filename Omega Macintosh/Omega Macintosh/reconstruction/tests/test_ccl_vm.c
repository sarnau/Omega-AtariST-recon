#include "omega_ccl_vm.h"
#include "omega_field.h"
#include "omega_simulation.h"
#include "omega_viewport.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
}

/*
 * ccl_compare (0x2A336) defaults to `moveq #0,%d0' at 0x2A3C0 for any
 * relation byte outside its 0..5 switch bounds, and the handler then calls
 * ccl_if_then like any other.  So an unknown relation is FALSE and the pc
 * still steps past the label; it is NOT an error, and this directory used to
 * stop the pass with OMEGA_CCL_BAD_COMPARISON here.  All three handlers that
 * reach ccl_compare are checked, because the result code was shared.
 */
static void test_an_unknown_relation_is_false_and_still_steps_the_label(void)
{
    uint8_t compare_only[] = {0x40, 7, 6, 7, 0x00, 0x00, 0x33};
    uint8_t with_sum[] = {0x42, 10, 6, 4, 6, 0x00, 0x00, 0x33};
    static const uint8_t relations[] = {6, 7, 100, 128, 255};
    OmegaCclVm vm;
    size_t i;

    for (i = 0; i < sizeof(relations); ++i) {
        compare_only[2] = relations[i];
        omega_ccl_vm_init(&vm, compare_only, sizeof(compare_only));
        vm.pc = 1;
        assert(omega_ccl_execute_opcode(&vm, 0x40) == OMEGA_CCL_OK);
        assert(vm.pc == 6);

        with_sum[2] = relations[i];
        omega_ccl_vm_init(&vm, with_sum, sizeof(with_sum));
        vm.pc = 1;
        assert(omega_ccl_execute_opcode(&vm, 0x42) == OMEGA_CCL_OK);
        assert(vm.pc == 7);

        omega_ccl_vm_init(&vm, with_sum, sizeof(with_sum));
        vm.pc = 1;
        assert(omega_ccl_execute_opcode(&vm, 0x43) == OMEGA_CCL_OK);
        assert(vm.pc == 7);
    }
}

/*
 * optab slots 66 and 67, the last two of the 108: Macintosh ifadd 0x2BE34
 * and ifsub 0x2BE7E = recon/omega/ifops.c, ST 0x1A8A2 and 0x1A8FA.  Both
 * are `IF <value> <rel> <value> +/- <value> THEN': one operand, a raw
 * relation byte, two more operands and a label.
 */
static void test_if_add_and_if_sub_compare_against_a_sum(void)
{
    /* IF 10 <rel> 4 + 6 THEN 0 -- the sum is 10, the difference 254. */
    uint8_t program[] = {0x42, 10, 0, 4, 6, 0x00, 0x00, 0x33};
    /* ==, <>, <, >, >=, <= against a sum of 10 and a difference of 254. */
    static const bool sum_true[6] = {true, false, false, false, true, true};
    static const bool difference_true[6] = {false, true, true,
                                            false, false, true};
    OmegaCclVm vm;
    uint8_t relation;

    for (relation = 0; relation < 6; ++relation) {
        program[2] = relation;

        omega_ccl_vm_init(&vm, program, sizeof(program));
        vm.pc = 1;
        assert(omega_ccl_execute_opcode(&vm, 0x42) == OMEGA_CCL_OK);
        assert(vm.pc == (sum_true[relation] ? 0 : 7));

        omega_ccl_vm_init(&vm, program, sizeof(program));
        vm.pc = 1;
        assert(omega_ccl_execute_opcode(&vm, 0x43) == OMEGA_CCL_OK);
        assert(vm.pc == (difference_true[relation] ? 0 : 7));
    }
    /* Neither statement charges a cycle or burns a drop of fuel. */
    assert(vm.cooldown == 0);
}

/*
 * The one thing about these two that a program CAN see of the asymmetry
 * recon/omega/ifops.c writes into the two bodies: ifsub's minuend is the
 * operand fetched FIRST.  Both images say so in their own stream -- the
 * first opval() is parked (Macintosh `movew %d0,%fp@(-6)' at 0x2BE9E, ST the
 * same at 0x1A922) and the second is what is taken off it.  For ifadd the
 * order is inert, so the sum is pinned only as a sum.
 */
static void test_if_sub_subtracts_the_second_operand_from_the_first(void)
{
    /* IF var1 = 20 - 5 THEN: 15 one way round, 5 - 20 = 241 the other. */
    uint8_t program[] = {0x43, 0x81, 0, 20, 5, 0x00, 0x00, 0x33};
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.user_variables[1] = 15;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x43) == OMEGA_CCL_OK);
    assert(vm.pc == 0);

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.user_variables[1] = 241; /* What an exchanged pair would produce. */
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x43) == OMEGA_CCL_OK);
    assert(vm.pc == 7);

    /* And slot 66 over the same two operands adds them: 20 + 5 is 25. */
    program[0] = 0x42;
    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.user_variables[1] = 25;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x42) == OMEGA_CCL_OK);
    assert(vm.pc == 0);
}

/*
 * ccl_compare masks BOTH operands to 0..255 before it compares them --
 * `andiw #255,%fp@(8)' and `andiw #255,%fp@(12)' at 0x2A33A and 0x2A340, the
 * relation at %fp@(10) between them left alone.  The arithmetic above it is
 * a WORD `addw'/`subw', so a sum that runs past a byte and a negative
 * difference both wrap before anybody looks at them.
 *
 * The mask is also what makes the host's value model inert here.  The
 * original's opval() SIGN-extends a register byte (`moveb / extw'), so a
 * register of 200 arrives as -56 where this directory's uint8_t registers
 * make it 200 -- and 0xFFC8 + 100 and 200 + 100 have the same low byte, so
 * the two agree on every answer in this family.
 */
static void test_the_sum_and_the_difference_wrap_before_the_comparison(void)
{
    /* IF 44 = var5 + 100 THEN, with var5 at 200: 300 wraps to 44. */
    uint8_t over[] = {0x42, 44, 0, 0x85, 100, 0x00, 0x00, 0x33};
    /* IF 0 = var6 + 1 THEN, with var6 at 255: 256 wraps to 0. */
    uint8_t exactly[] = {0x42, 0, 0, 0x86, 1, 0x00, 0x00, 0x33};
    /* IF var7 = 5 - 10 THEN, with var7 at 251: -5 wraps to 251.  The left
       side has to be a variable because an operand byte of 251 has bit 7
       set and would name a register, not stand for the number. */
    uint8_t under[] = {0x43, 0x87, 0, 5, 10, 0x00, 0x00, 0x33};
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, over, sizeof(over));
    vm.user_variables[5] = 200;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x42) == OMEGA_CCL_OK);
    assert(vm.pc == 0);

    /* 44 < 44 is false where an unmasked 44 < 300 would be true. */
    over[2] = 2;
    omega_ccl_vm_init(&vm, over, sizeof(over));
    vm.user_variables[5] = 200;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x42) == OMEGA_CCL_OK);
    assert(vm.pc == 7);

    omega_ccl_vm_init(&vm, exactly, sizeof(exactly));
    vm.user_variables[6] = 255;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x42) == OMEGA_CCL_OK);
    assert(vm.pc == 0);

    omega_ccl_vm_init(&vm, under, sizeof(under));
    vm.user_variables[7] = 251;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x43) == OMEGA_CCL_OK);
    assert(vm.pc == 0);

    /* 251 < 251 is false where an unmasked 251 < 65531 would be true. */
    under[2] = 2;
    omega_ccl_vm_init(&vm, under, sizeof(under));
    vm.user_variables[7] = 251;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x43) == OMEGA_CCL_OK);
    assert(vm.pc == 7);
}

/*
 * `rel = *simpc++' and nothing else: the three handlers that take a relation
 * read it with the bare pointer idiom (0x2BE02, 0x2BE40, 0x2BE8A) and never
 * through opval(), and -- unlike slot 94's key byte, which is the only other
 * raw read in the table with a mask on it -- they do not fold it with
 * `andiw #127'.  Two consequences a program can see, and both are checked:
 * an operand encoding in the relation slot is the NUMBER and not the
 * variable it would name, and a relation of 128 is 128 and not 0.
 */
static void test_the_relation_byte_is_raw_neither_an_operand_nor_masked(void)
{
    /* 0x82 would name user variable 2 to opval(); raw it is relation 130. */
    uint8_t as_variable[] = {0x42, 10, 0x82, 4, 6, 0x00, 0x00, 0x33};
    /* 0x80 masked to seven bits would be `=' and so would branch. */
    uint8_t high_bit[] = {0x42, 10, 0x80, 4, 6, 0x00, 0x00, 0x33};
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, as_variable, sizeof(as_variable));
    vm.user_variables[2] = 0; /* `=', had the byte been decoded. */
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x42) == OMEGA_CCL_OK);
    assert(vm.pc == 7);

    omega_ccl_vm_init(&vm, high_bit, sizeof(high_bit));
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x42) == OMEGA_CCL_OK);
    assert(vm.pc == 7);
}

static uint8_t largest_random_value(void *context, uint16_t inclusive_max)
{
    uint16_t *observed_limit = context;
    *observed_limit = inclusive_max;
    return (uint8_t)inclusive_max;
}

/*
 * The game's own rand() behind the VM's source seam, so a test can ask the
 * real generator what GET RANDOM can produce.  The contract is 0..inclusive
 * max, which is rand()'s argument minus one.
 */
static uint8_t original_random_value(void *context, uint16_t inclusive_max)
{
    int32_t *seed = context;
    return (uint8_t)omega_rand(seed, (int16_t)(inclusive_max + 1u));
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
    /* getrand is rand(99) + 1 and rand answers 0..n-1, so the source is asked
       for 0..98 and the register tops out at 99. */
    assert(observed_limit == 98 && vm.system_variables[OMEGA_CCL_SYS_RANDOM_NUMBER] == 99);

    vm.pc = 5;
    assert(omega_ccl_execute_opcode(&vm, 0x69) == OMEGA_CCL_OK);
    assert(observed_limit == 11 && vm.system_variables[OMEGA_CCL_SYS_RANDOM_NUMBER] == 12);
}

/*
 * GET DISTANCE TO <n> <n> -- optab slot 89, Macintosh getdist 0x2B434.  The
 * FIRST operand is the column and the second the row: 0x2B43C parks the first
 * in fp@(-2) and 0x2B462 subtracts it from register 22, TANKX, while the
 * second stays in d0 and is subtracted from register 23, TANKY, at 0x2B44E.
 *
 * The asymmetric square below is the point of the test: exchanging the two
 * operands, or exchanging TANKX and TANKY, changes the answer, and doing BOTH
 * does not -- which is how this bug class hid itself here before.  So the
 * distance is checked AND the two registers are checked apart, by asking the
 * same square from two tank positions that differ only in which axis is far.
 */
static void test_getdist_fetches_the_column_first(void)
{
    const uint8_t program[] = {0x59, 11, 20};
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    /* Column 14 against operand 11 is 3; row 8 against operand 20 is 12. */
    vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 14;
    vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 8;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x59) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_XY_DISTANCE] == 12);

    /* Swap the tank's own axes and the answer must change: now the column is
       8 against 11 (3 the other way is 3) and the row 14 against 20 is 6. */
    vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 8;
    vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 14;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x59) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_XY_DISTANCE] == 6);

    /* The answer is a BYTE store with no INVSet clamp, so a distance the
       0..100 clamp would cut survives: column 0 against operand 120. */
    {
        const uint8_t far_program[] = {0x59, 120, 0};
        omega_ccl_vm_init(&vm, far_program, sizeof(far_program));
        vm.pc = 1;
        assert(omega_ccl_execute_opcode(&vm, 0x59) == OMEGA_CCL_OK);
        assert(vm.system_variables[OMEGA_CCL_SYS_XY_DISTANCE] == 120);
    }
}

/*
 * GET RANDOM is rand(99) + 1 and GET RANDOM TO <v> is rand(v) + 1, over
 * Origin's own rand() (0x2EAAC), which answers 0..n-1.  So the ceiling is 99
 * and v respectively, never 100 and never v + 1 -- which is what this
 * directory had wrong before the statement was disassembled.
 */
static void test_get_random_tops_out_at_99(void)
{
    const uint8_t program[] = {0x68, 0x69, 50};
    OmegaCclVm vm;
    uint16_t observed_limit = 0;
    int32_t seed = 1;
    uint8_t seen_99 = 0;
    unsigned i;

    /* The real generator, so the ceiling is the generator's and not a stub's.
       rand(99) must be able to reach 98 and must never reach 99. */
    omega_ccl_vm_init(&vm, program, sizeof(program));
    omega_ccl_vm_set_random_source(&vm, original_random_value, &seed);
    for (i = 0; i < 500u; ++i) {
        vm.pc = 1;
        assert(omega_ccl_execute_opcode(&vm, 0x68) == OMEGA_CCL_OK);
        assert(vm.system_variables[OMEGA_CCL_SYS_RANDOM_NUMBER] >= 1 &&
               vm.system_variables[OMEGA_CCL_SYS_RANDOM_NUMBER] <= 99);
        if (vm.system_variables[OMEGA_CCL_SYS_RANDOM_NUMBER] == 99) {
            seen_99 = 1;
        }
    }
    assert(seen_99);

    /* GET RANDOM TO 50 likewise tops out at 50, not 51. */
    omega_ccl_vm_set_random_source(&vm, largest_random_value, &observed_limit);
    vm.pc = 2;
    assert(omega_ccl_execute_opcode(&vm, 0x69) == OMEGA_CCL_OK);
    assert(observed_limit == 49 &&
           vm.system_variables[OMEGA_CCL_SYS_RANDOM_NUMBER] == 50);
}

/*
 * rand()'s `cmpiw #1 / bgt' shortcut at 0x2EAB0 answers 0 without consulting
 * the generator, so GET RANDOM TO 0 and GET RANDOM TO 1 both store 1 -- and
 * both do so with no random source installed at all, which is how the test
 * tells the shortcut from a source that happens to answer 0.
 */
static void test_get_random_to_zero_and_one_answer_one(void)
{
    const uint8_t program[] = {0x69, 0, 0x69, 1, 0x69, 2};
    OmegaCclVm vm;
    uint16_t observed_limit = 0xffff;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x69) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_RANDOM_NUMBER] == 1);
    vm.pc = 3;
    assert(omega_ccl_execute_opcode(&vm, 0x69) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_RANDOM_NUMBER] == 1);
    assert(observed_limit == 0xffff);

    /* Two is the first operand that does reach the generator. */
    vm.pc = 5;
    assert(omega_ccl_execute_opcode(&vm, 0x69) == OMEGA_CCL_NO_RANDOM_SOURCE);
    omega_ccl_vm_set_random_source(&vm, largest_random_value, &observed_limit);
    vm.pc = 5;
    assert(omega_ccl_execute_opcode(&vm, 0x69) == OMEGA_CCL_OK);
    assert(observed_limit == 1 &&
           vm.system_variables[OMEGA_CCL_SYS_RANDOM_NUMBER] == 2);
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

/*
 * ALIGN TANK WITH SCANNER -- optab slot 38, Macintosh algntnk 0x2B1CA.  It
 * reads register 1, the SCANNER head (`moveb %a0@(71)'), and hands it to
 * opturn, the CHASSIS mover, which writes register 19.  Swapping the two
 * register numbers -- which the statement's own name invites -- fails here.
 */
static void test_align_tank_with_scanner_drives_the_chassis(void)
{
    const uint8_t program[] = {0x26};
    OmegaCclVm vm;
    uint8_t captured_direction = 0xff;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    arm_tank(&vm, 1, 3);
    omega_ccl_vm_set_turn_sink(&vm, capture_turn, &captured_direction);
    omega_ccl_vm_set_scanner_sink(&vm, capture_turn, &captured_direction);
    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] = OMEGA_CCL_SOUTHWEST;
    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_EAST;

    assert(omega_ccl_execute_opcode(&vm, 0x26) == OMEGA_CCL_OK);
    assert(captured_direction == OMEGA_CCL_SOUTHWEST);
    /* The HULL moved to the scanner's heading and the scanner did not move. */
    assert(vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] ==
           OMEGA_CCL_SOUTHWEST);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_SOUTHWEST);
    assert(vm.cooldown == OMEGA_CCL_CY_ROTATE);

    /* It is opturn, so it is the TREADS and the DRIVE part that gate it --
       a wrecked weapon does not stop ALIGN TANK. */
    vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] = OMEGA_CCL_DAMAGE_MAX;
    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] = OMEGA_CCL_NORTH;
    assert(omega_ccl_execute_opcode(&vm, 0x26) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] ==
           OMEGA_CCL_NORTH);
    vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = OMEGA_CCL_DAMAGE_MAX;
    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] = OMEGA_CCL_SOUTH;
    assert(omega_ccl_execute_opcode(&vm, 0x26) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] ==
           OMEGA_CCL_NORTH);
}

/*
 * ALIGN SCANNER WITH TANK -- optab slot 80, Macintosh algnscn 0x2B1DE.  It
 * reads register 19, the HULL heading (`moveb %a0@(89)'), and hands it to
 * oprot, the TURRET mover, which writes register 1.
 */
static void test_align_scanner_with_tank_drives_the_turret(void)
{
    const uint8_t program[] = {0x50};
    OmegaCclVm vm;
    uint8_t captured_direction = 0xff;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    arm_tank(&vm, 1, 3);
    omega_ccl_vm_set_turn_sink(&vm, capture_turn, &captured_direction);
    omega_ccl_vm_set_scanner_sink(&vm, capture_turn, &captured_direction);
    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] = OMEGA_CCL_EAST;
    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_NORTHWEST;

    assert(omega_ccl_execute_opcode(&vm, 0x50) == OMEGA_CCL_OK);
    assert(captured_direction == OMEGA_CCL_NORTHWEST);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_NORTHWEST);
    assert(vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] ==
           OMEGA_CCL_NORTHWEST);
    assert(vm.cooldown == OMEGA_CCL_CY_ROTATE);
}

/*
 * THE SURPRISE IN oprot(), named so that nobody "fixes" it: turning the
 * SCANNER needs the WEAPON, and turning the hull needs the TREADS, and
 * neither routine looks at the scanner's own damage register at all.
 * Macintosh 0x2AA6C `cmpib #100,%a0@(98)' (register 28, the weapon) against
 * 0x2AAC0 `cmpib #100,%a0@(94)' (register 24, the treads), and 0x2AA78
 * `tstb %a0@(12)' (tr_part[3]) against 0x2AACC `tstb %a0@(11)'
 * (tr_part[2]).  Both charge CY_ROTATE before the guard and spend fuel only
 * inside it.
 */
static void test_the_scanner_mover_is_gated_on_the_weapon(void)
{
    const uint8_t program[] = {0x17, 3};
    OmegaCclVm vm;
    uint8_t captured_direction = 0xff;
    uint8_t fuel_before;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    arm_tank(&vm, 1, 3);
    omega_ccl_vm_set_scanner_sink(&vm, capture_turn, &captured_direction);

    /* A WRECKED SCANNER does not stop the turret turning. */
    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] = OMEGA_CCL_DAMAGE_MAX;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x17) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_SOUTHEAST);

    /* NO SCANNER PART does not stop it either. */
    vm.parts[OMEGA_CCL_PART_SCANNER] = 0;
    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] = OMEGA_CCL_NORTH;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x17) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_SOUTHEAST);

    /* A WRECKED WEAPON does: the cycles are still charged and the fuel is
       not spent, and the scanner head does not move. */
    vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] = OMEGA_CCL_DAMAGE_MAX;
    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] = OMEGA_CCL_NORTH;
    vm.cooldown = 0;
    vm.fuel_clock = 1;
    fuel_before = vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL];
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x17) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_NORTH);
    assert(vm.cooldown == OMEGA_CCL_CY_ROTATE);
    assert(vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == fuel_before);

    /* And so does NO WEAPON PART, with the weapon register clear again. */
    vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] = 0;
    vm.parts[OMEGA_CCL_PART_WEAPON] = 0;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x17) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_NORTH);

    /* The hull mover is the mirror image: the weapon is irrelevant to it and
       the treads are what stop it. */
    {
        const uint8_t turn_program[] = {0x07, 3};
        uint8_t hull_direction = 0xff;

        omega_ccl_vm_init(&vm, turn_program, sizeof(turn_program));
        arm_tank(&vm, 1, 3);
        omega_ccl_vm_set_turn_sink(&vm, capture_turn, &hull_direction);
        vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] = OMEGA_CCL_DAMAGE_MAX;
        vm.parts[OMEGA_CCL_PART_WEAPON] = 0;
        vm.pc = 1;
        assert(omega_ccl_execute_opcode(&vm, 0x07) == OMEGA_CCL_OK);
        assert(vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] ==
               OMEGA_CCL_SOUTHEAST);
        vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = OMEGA_CCL_DAMAGE_MAX;
        vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_NORTH;
        vm.pc = 1;
        assert(omega_ccl_execute_opcode(&vm, 0x07) == OMEGA_CCL_OK);
        assert(vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] ==
               OMEGA_CCL_NORTH);
    }
}

/*
 * COPY COMMLINK DATA -- optab slot 62, Macintosh comcpy 0x2B266.  Eight
 * coordinates from register 29 into register 48, then 39 into 56 and 47 into
 * 46, and nothing at all without the Comm-Link item.
 */
static void test_comcpy_moves_eight_plus_two(void)
{
    const uint8_t program[] = {0x3e};
    OmegaCclVm vm;
    unsigned i;

    /* The register numbers the Macintosh reads at tank + 70 + r: offsets 99,
       109, 117, 118 and 126 (0x2B28A, 0x2B2A4, 0x2B2B2), and the two loop
       bounds at 0x2B294 and 0x2B25A. */
    assert(OMEGA_CCL_SYS_ALLY_X == 29 && OMEGA_CCL_SYS_ALLY_CODE == 39 &&
           OMEGA_CCL_SYS_ALLY_NUM == 47 && OMEGA_CCL_SYS_COPY_X == 48 &&
           OMEGA_CCL_SYS_COPY_CODE == 56 && OMEGA_CCL_SYS_COPY_NUM == 46);
    assert(OMEGA_CCL_COMMLINK_COPY == 8 && OMEGA_CCL_COMMLINK_CLEAR == 10);

    omega_ccl_vm_init(&vm, program, sizeof(program));
    for (i = 0; i < 11u; ++i) {
        vm.system_variables[OMEGA_CCL_SYS_ALLY_X + i] = (uint8_t)(10 + i);
    }
    vm.system_variables[OMEGA_CCL_SYS_ALLY_NUM] = 77;

    /* Without the item: nothing moves. */
    assert(omega_ccl_execute_opcode(&vm, 0x3e) == OMEGA_CCL_OK);
    for (i = 0; i < OMEGA_CCL_COMMLINK_COPY; ++i) {
        assert(vm.system_variables[OMEGA_CCL_SYS_COPY_X + i] == 0);
    }
    assert(vm.system_variables[OMEGA_CCL_SYS_COPY_CODE] == 0);
    assert(vm.system_variables[OMEGA_CCL_SYS_COPY_NUM] == 0);

    vm.specials[OMEGA_CCL_SPECIAL_COMMLINK] = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x3e) == OMEGA_CCL_OK);
    for (i = 0; i < OMEGA_CCL_COMMLINK_COPY; ++i) {
        assert(vm.system_variables[OMEGA_CCL_SYS_COPY_X + i] ==
               (uint8_t)(10 + i));
    }
    /* Register 39 is the code, and it is the ELEVENTH of the run from 29 --
       so a copy of ten would have put it in the ninth copy slot instead. */
    assert(vm.system_variables[OMEGA_CCL_SYS_COPY_CODE] ==
           vm.system_variables[OMEGA_CCL_SYS_ALLY_CODE]);
    assert(vm.system_variables[OMEGA_CCL_SYS_COPY_NUM] == 77);
    /* THE LOOP IS EIGHT LONG, and register 57 -- R_ALLYHQX, which is not part
       of the copy block at all -- is what proves it: a ten-long loop would
       write register 38 into it.  (A NINE-long loop cannot be told apart
       here: it would write register 37 into 56 and the code's own line then
       overwrites 56 with register 39.  Only the tenth step is observable.) */
    assert(vm.system_variables[OMEGA_CCL_SYS_COPY_CODE + 1] == 0);
    /* And the source is left alone. */
    assert(vm.system_variables[OMEGA_CCL_SYS_ALLY_X] == 10);
}

/*
 * A DEFECT OF THE SHIPPED GAME, REPRODUCED AND PINNED -- CLEAR COMMLINK DATA
 * (optab slot 88, Macintosh comclr 0x2B236) clears TEN registers from 29 and
 * the mailbox is not ten long.  `cmpiw #10,%fp@(-2)' at 0x2B25A against
 * comcpy's `cmpiw #8' at 0x2B294, the same pair recon/omega/fireops.c reads
 * off the ST.  So the statement throws away the tank's REPAIR KITS (register
 * 37) and its REMOTE SCANNERS (register 38), which have nothing to do with
 * the Comm-Link, and leaves the ally CODE (39) and NUMBER (47) -- the two it
 * was meant to clear -- standing.  Do not fix it.
 */
static void test_comclr_clears_ten_registers_and_that_is_the_bug(void)
{
    const uint8_t program[] = {0x58};
    OmegaCclVm vm;
    unsigned i;

    /* 37 and 38 by value, so that a rename cannot move them out of the run.
       tnkrec.h: R_KITSLEFT 37, R_REMOTESLEFT 38 -- repair.c spends the first
       and launscn.c the second. */
    assert(OMEGA_CCL_SYS_KITS_LEFT == 37 && OMEGA_CCL_SYS_REMOTES_LEFT == 38);
    assert(OMEGA_CCL_SYS_ALLY_X + OMEGA_CCL_COMMLINK_CLEAR > 38);

    omega_ccl_vm_init(&vm, program, sizeof(program));
    for (i = 0; i < 20u; ++i) {
        vm.system_variables[OMEGA_CCL_SYS_ALLY_X + i] = (uint8_t)(1 + i);
    }

    /* Without the item: nothing is cleared -- and the repair kits survive. */
    assert(omega_ccl_execute_opcode(&vm, 0x58) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_ALLY_X] == 1);
    assert(vm.system_variables[OMEGA_CCL_SYS_KITS_LEFT] != 0);

    vm.specials[OMEGA_CCL_SPECIAL_COMMLINK] = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x58) == OMEGA_CCL_OK);
    for (i = 0; i < OMEGA_CCL_COMMLINK_CLEAR; ++i) {
        assert(vm.system_variables[OMEGA_CCL_SYS_ALLY_X + i] == 0);
    }
    /* THE DEFECT: registers 37 and 38 are inside that run. */
    assert(vm.system_variables[OMEGA_CCL_SYS_KITS_LEFT] == 0);
    assert(vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] == 0);
    /* And the run stops one short of the code it was meant to clear, and
       never reaches the number at all. */
    assert(vm.system_variables[OMEGA_CCL_SYS_ALLY_CODE] != 0);
    assert(vm.system_variables[OMEGA_CCL_SYS_ALLY_NUM] != 0);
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

/*
 * rand() stubs for the simulation layer.  rand(n) is 0..n-1, so returning
 * the bound gives n - 1 -- the roll that STOPS a tank crushing a building,
 * and the largest amount tnkhurt() can pick -- and returning zero gives the
 * one-in-four crush and tnkhurt()'s smallest, `rand(amt) + 1' = 1.
 */
static uint8_t zero_random(void *context, uint16_t inclusive_max)
{
    (void)context;
    (void)inclusive_max;
    return 0;
}

static uint8_t max_random(void *context, uint16_t inclusive_max)
{
    (void)context;
    return (uint8_t)inclusive_max;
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

    /* Death is the register, not a host flag (0x2D36C). */
    first->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] = OMEGA_CCL_DEAD_HIT;
    second->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] = OMEGA_CCL_DEAD_HIT;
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

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, move_program,
                                     sizeof(move_program), &mover) == OMEGA_CCL_OK);
    assert(omega_simulation_add_tank(&simulation, filler, sizeof(filler),
                                     &other) == OMEGA_CCL_OK);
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
    assert(mover->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 6 &&
           mover->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] == 6);
    /*
     * The opcode charged CY_MOVE, and then the mover's own step recharged
     * tr_wait over it: CY_MOVE + mvcost[chassis 1] + cpuadj[drive 1], which
     * is 40 + 5 + 8.  arm_tank() gives the tank chassis 1 and this one drive
     * part 1.
     */
    assert(mover->vm.cooldown == OMEGA_CCL_CY_MOVE + 5 + 8);

    /* The next pass charges it one cycle; the other tank ends the pass. */
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(mover->vm.cooldown == OMEGA_CCL_CY_MOVE + 5 + 8 - 1);
}

static void test_native_movement_geometry(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &tank) == OMEGA_CCL_OK);
    omega_simulation_set_random_source(&simulation, max_random, NULL);
    arm_tank(&tank->vm, 1, 3);
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 2;
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 3;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] = 4;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 1;
    tank->at_destination = false;

    /* Open ground, so the step lands: one square on each axis. */
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] == 3 &&
           tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 2 && !tank->at_destination);
    /* And tnkmov() carried the occupancy bit onto it. */
    assert(simulation.field.cell[3][2] & OMEGA_FM_TANK);

    /* A wall on the next square: the move is abandoned where it stands. */
    simulation.field.cell[4][1] = OMEGA_TR_EDGE;
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->at_destination &&
           tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] == 3 &&
           tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 2 &&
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
    assert(dry->booked_out &&
           dry->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] ==
               OMEGA_CCL_DEAD_NO);

    /* It is out of the counts and it is still running. */
    pc_before = dry->vm.pc;
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(dry->vm.pc == 0 && pc_before == 0);
    assert(dry->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] ==
           OMEGA_CCL_DEAD_NO);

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

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &tank) == OMEGA_CCL_OK);
    omega_simulation_set_random_source(&simulation, max_random, NULL);
    arm_tank(&tank->vm, 0, 5); /* no drive part yet */
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 10;
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 10;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] = 10;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 14;
    tank->at_destination = false;
    tank->vm.fuel_clock = 9;

    /* No drive: clrdest(), no charge -- the clock does not even move. */
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->at_destination);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] == 10);
    assert(tank->vm.fuel_clock == 9);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 50);

    /* A drive, but destroyed treads: the same refusal, still no charge. */
    tank->vm.parts[OMEGA_CCL_PART_DRIVE] = 1;
    tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = OMEGA_CCL_DAMAGE_MAX;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 14;
    tank->at_destination = false;
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.fuel_clock == 9);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 50);

    /* Treads intact: one step, and exactly two calls -- six ticks off a
       clock of nine, with no unit burnt because it has not run out. */
    tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = 0;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 14;
    tank->at_destination = false;
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 11);
    assert(tank->vm.fuel_clock == 3);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 50);

    /* The FIRST of the next two runs the clock out: one unit, refilled from
       cpuspd[1] == 159, and the second then takes three off that refill.  A
       single call would have burnt the same unit but left the clock at 159. */
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 14;
    tank->at_destination = false;
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 12);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 49);
    assert(tank->vm.fuel_clock == 159 - OMEGA_CCL_CLK_STEP);

    /* A refused square costs the same two calls, charged before the square
       is ever looked at: a wall on the next square over. */
    simulation.field.cell[10][13] = OMEGA_TR_EDGE;
    tank->vm.fuel_clock = 9;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 14;
    tank->at_destination = false;
    (void)omega_simulation_advance_tank(&simulation, tank);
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

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &tank) == OMEGA_CCL_OK);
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
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] ==
           OMEGA_CCL_DEAD_NO);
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
        int destination_row = 30 + row_step[heading] * 5;
        int destination_column = 40 + column_step[heading] * 5;

        omega_simulation_init(&simulation);
        assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                         &tank) == OMEGA_CCL_OK);
        arm_tank(&tank->vm, 1, 5);
        tank->vm.system_variables[0x17] = 30;
        tank->vm.system_variables[0x16] = 40;
        tank->vm.system_variables[0x15] = (uint8_t)destination_row;
        tank->vm.system_variables[0x14] = (uint8_t)destination_column;
        tank->at_destination = false;

        (void)omega_simulation_advance_tank(&simulation, tank);
        /* One square on each axis that disagrees, and none on one that
           already agrees. */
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
    int step;

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &tank) == OMEGA_CCL_OK);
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

/* ------------------------------------------------------------------ */
/* The battlefield: commons.c's fldmap[], operand.c's terrtyp[], and    */
/* onmap.c, fldclr.c, clrtnks.c, fldocc.c, tnkat.c, fldset.c, fldok.c,  */
/* tnkmov.c and rdfld.c.                                                */
/* ------------------------------------------------------------------ */

/*
 * terrtyp[] by RAW terrain code, all 96 of them (operand.c, Macintosh
 * A5 -740).  The classes are what decides whether a square is free going,
 * water, a building or a wall, so a single wrong entry changes the game;
 * this is the whole table, not a sample.
 */
static void test_terrain_class_table(void)
{
    static const uint8_t expected[OMEGA_TERRAIN_CODES] = {
        0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1,
        1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2,
        2, 2, 2, 2, 2, 0, 4, 0, 0, 1, 1, 1, 1, 6, 6, 6,
        6, 5, 5, 5, 5, 0, 2, 2, 5, 5, 5, 5, 4, 1, 0, 0,
        3, 3, 6, 5, 3, 6, 6, 6, 4, 1, 1, 1, 6, 4, 6, 0
    };
    unsigned code;

    for (code = 0; code < OMEGA_TERRAIN_CODES; ++code) {
        assert(omega_terrtyp((uint8_t)code) == expected[code]);
    }
    /* The codes the simulation writes itself, by name. */
    assert(omega_terrtyp(OMEGA_TR_CRATER) == OMEGA_TT_ROAD);
    assert(omega_terrtyp(OMEGA_TR_STUMPS) == OMEGA_TT_DEBRIS);
    assert(omega_terrtyp(OMEGA_TR_EDGE) == OMEGA_TT_WALL);
    assert(omega_terrtyp(OMEGA_TR_HQ) == OMEGA_TT_HOUSE);
    assert(omega_terrtyp(OMEGA_TR_HQRUIN) == OMEGA_TT_DEBRIS);
    /* Past the table, which fldset() is what keeps a cell out of. */
    assert(omega_terrtyp(OMEGA_TERRAIN_CODES) == OMEGA_TT_ROAD);
}

/* onmap.c (0x510A): row >= 0 && row < 64 && col >= 0 && col < 64. */
static void test_onmap_bounds(void)
{
    assert(omega_onmap(0, 0));
    assert(omega_onmap(OMEGA_MAP_LAST, OMEGA_MAP_LAST));
    assert(!omega_onmap(-1, 0));
    assert(!omega_onmap(0, -1));
    assert(!omega_onmap(OMEGA_MAP_SIZE, 0));
    assert(!omega_onmap(0, OMEGA_MAP_SIZE));
}

/* fldocc.c (0x6BDE), fldclr.c (0x5182) and its forwarder clrtnks.c. */
static void test_occupancy_bit_set_and_cleared_in_bulk(void)
{
    OmegaField field;
    int i;

    memset(&field, 0, sizeof(field));
    field.cell[7][9] = 53;
    omega_fldocc(&field, 7, 9);
    assert(field.cell[7][9] == (53 | OMEGA_FM_TANK));

    /* fldclr wipes the bit from all 4096 and leaves the terrain alone. */
    field.cell[0][0] = OMEGA_TR_EDGE | OMEGA_FM_TANK;
    field.cell[63][63] = 42 | OMEGA_FM_TANK;
    omega_fldclr(&field);
    assert(field.cell[7][9] == 53);
    assert(field.cell[0][0] == OMEGA_TR_EDGE);
    assert(field.cell[63][63] == 42);
    for (i = 0; i < OMEGA_MAP_SIZE * OMEGA_MAP_SIZE; ++i) {
        assert(((&field.cell[0][0])[i] & OMEGA_FM_TANK) == 0);
    }

    /* clrtnks is nothing but a named forwarder to fldclr. */
    omega_fldocc(&field, 1, 1);
    assert(field.cell[1][1] & OMEGA_FM_TANK);
    omega_clrtnks(&field);
    assert((field.cell[1][1] & OMEGA_FM_TANK) == 0);
}

/*
 * tnkat.c (0x545C) answers the tank's number PLUS ONE, or zero; tnkhere
 * (0x2A976) the number itself, or -1.  Both scan registers 23 then 22 and
 * then skip a tank whose R_ISDEAD is NEGATIVE -- DEAD_GONE, not DEAD_HIT --
 * so a hit tank still occupies its square and a wreck does not.
 */
static void test_tnkat_and_tnkhere(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *first;
    OmegaSimTank *second;

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &first) == OMEGA_CCL_OK);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &second) == OMEGA_CCL_OK);
    first->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 11;
    first->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 12;
    second->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 30;
    second->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 31;

    assert(omega_tnkat(&simulation, 11, 12) == 1);
    assert(omega_tnkhere(&simulation, 11, 12) == 0);
    assert(omega_tnkat(&simulation, 30, 31) == 2);
    assert(omega_tnkhere(&simulation, 30, 31) == 1);
    assert(omega_tnkat(&simulation, 11, 31) == 0);
    assert(omega_tnkhere(&simulation, 11, 31) == -1);

    /* DEAD_HIT still blocks the square. */
    second->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] = OMEGA_CCL_DEAD_HIT;
    assert(omega_tnkat(&simulation, 30, 31) == 2);
    /* DEAD_GONE does not: the test is signed. */
    second->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] =
        (uint8_t)OMEGA_CCL_DEAD_GONE;
    assert(omega_tnkat(&simulation, 30, 31) == 0);
    assert(omega_tnkhere(&simulation, 30, 31) == -1);
}

/*
 * fldset.c (0x558E): the code is bounded to 0..95 and the square to the map,
 * the WHOLE cell byte is rewritten -- which clears FM_TANK -- and the bit is
 * then put back by asking tnkat().  Code 83, the start marker, skips that
 * restore, so a start square is never left flagged as occupied.
 */
static void test_fldset_rewrites_the_cell_and_restores_occupancy(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &tank) == OMEGA_CCL_OK);
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 20;
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 21;

    /* An empty square: the byte becomes exactly the code. */
    simulation.field.cell[5][5] = 53;
    omega_fldset(&simulation, 5, 5, 61);
    assert(simulation.field.cell[5][5] == 61);

    /* A square with a tank on it: the bit comes back. */
    simulation.field.cell[20][21] = 53 | OMEGA_FM_TANK;
    omega_fldset(&simulation, 20, 21, OMEGA_TR_CRATER);
    assert(simulation.field.cell[20][21] ==
           (OMEGA_TR_CRATER | OMEGA_FM_TANK));

    /* Code 83 is the exception, even with the tank standing right there. */
    omega_fldset(&simulation, 20, 21, OMEGA_TR_HQ);
    assert(simulation.field.cell[20][21] == OMEGA_TR_HQ);

    /* And a square with no tank on it does not gain the bit. */
    simulation.field.cell[6][6] = OMEGA_FM_TANK;
    omega_fldset(&simulation, 6, 6, 1);
    assert(simulation.field.cell[6][6] == 1);

    /* The three gates: a negative code, 96 and up, and an off-map square. */
    simulation.field.cell[5][5] = 61;
    omega_fldset(&simulation, 5, 5, -1);
    assert(simulation.field.cell[5][5] == 61);
    omega_fldset(&simulation, 5, 5, (int8_t)OMEGA_TERRAIN_CODES);
    assert(simulation.field.cell[5][5] == 61);
    omega_fldset(&simulation, 5, OMEGA_MAP_SIZE, 1);
    omega_fldset(&simulation, OMEGA_MAP_LAST, OMEGA_MAP_SIZE, 1);
    assert(simulation.field.cell[5][5] == 61);
    /* Column 64 of row 5 is column 0 of row 6, so dropping the onmap() gate
       would be visible here as well as out of the grid altogether. */
    assert(simulation.field.cell[6][0] == 0);
    /* 95 is the last code it will take. */
    omega_fldset(&simulation, 5, 5, OMEGA_TERRAIN_CODES - 1);
    assert(simulation.field.cell[5][5] == OMEGA_TERRAIN_CODES - 1);
}

/*
 * fldok.c (0x63BE).  The third argument splits the question two ways: a tank
 * number is the mover's -- its own square is allowed and only noenter[]
 * terrain is refused -- and -1 is the placer's, which refuses nostart[] as
 * well.  Both refuse the two start squares outright.
 */
static void test_fldok_mover_and_placer(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *first;
    OmegaSimTank *second;

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &first) == OMEGA_CCL_OK);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &second) == OMEGA_CCL_OK);
    first->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 10;
    first->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 10;
    second->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 50;
    second->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 50;
    omega_simulation_set_start_square(&simulation, 0, 2, 3);
    omega_simulation_set_start_square(&simulation, 1, 4, 5);

    /* Plain open ground. */
    simulation.field.cell[20][20] = 53;
    assert(omega_fldok(&simulation, 20, 20, 0) != 0);
    assert(omega_fldok(&simulation, 20, 20, -1) != 0);

    /* Tank 0's own square: tank 0 may stand there, nobody else may. */
    simulation.field.cell[10][10] = 53 | OMEGA_FM_TANK;
    assert(omega_fldok(&simulation, 10, 10, 0) != 0);
    assert(omega_fldok(&simulation, 10, 10, 1) == 0);
    assert(omega_fldok(&simulation, 10, 10, -1) == 0);

    /* noenter[]: '=' is 61, refused whoever is asking. */
    simulation.field.cell[21][21] = '=';
    assert(omega_fldok(&simulation, 21, 21, 0) == 0);
    assert(omega_fldok(&simulation, 21, 21, -1) == 0);
    /* The last of the twenty, '^' = 94, so the loop really runs to 20. */
    simulation.field.cell[21][22] = '^';
    assert(omega_fldok(&simulation, 21, 22, 0) == 0);

    /* nostart[]: ',' is 44, passable but not a start square. */
    simulation.field.cell[22][22] = ',';
    assert(omega_fldok(&simulation, 22, 22, 0) != 0);
    assert(omega_fldok(&simulation, 22, 22, -1) == 0);
    /* 'G' = 71 is the eleventh and last one the loop looks at. */
    simulation.field.cell[22][23] = 'G';
    assert(omega_fldok(&simulation, 22, 23, 0) != 0);
    assert(omega_fldok(&simulation, 22, 23, -1) == 0);

    /* The start squares themselves, for either question. */
    simulation.field.cell[2][3] = 53;
    simulation.field.cell[4][5] = 53;
    assert(omega_fldok(&simulation, 2, 3, 0) == 0);
    assert(omega_fldok(&simulation, 4, 5, -1) == 0);
}

/*
 * A real battlefield.  rdfld.c reads the whole 4096-byte grid and nothing
 * else; the Macintosh `.FL' files are byte-identical to the Atari ST's
 * (checked for all three), so this is original data and not a fixture.
 */
static void test_real_battlefield_loads(void)
{
    OmegaField austin;
    OmegaField houston;
    int i;

    memset(&austin, 0, sizeof(austin));
    assert(omega_rdfld(&austin, "../Omega/OMEGA_DATA/AUSTIN.FL"));
    assert(!omega_rdfld(&austin, "../Omega/OMEGA_DATA/NO_SUCH.FL"));
    /* "true only on a full-length read": a 192-byte file is not a field. */
    assert(!omega_rdfld(&austin, "../Omega/OMEGA_USER/ALPHA.TNK"));
    /* The partial read must not have been kept, so reload. */
    assert(omega_rdfld(&austin, "../Omega/OMEGA_DATA/AUSTIN.FL"));

    /* commons.h: the outer ring is the wall border, and it really is one
       code -- TR_EDGE, whose class is TT_WALL. */
    for (i = 0; i < OMEGA_MAP_SIZE; ++i) {
        assert(austin.cell[0][i] == OMEGA_TR_EDGE);
        assert(austin.cell[OMEGA_MAP_LAST][i] == OMEGA_TR_EDGE);
        assert(austin.cell[i][0] == OMEGA_TR_EDGE);
        assert(austin.cell[i][OMEGA_MAP_LAST] == OMEGA_TR_EDGE);
    }
    assert(omega_terrtyp(OMEGA_TR_EDGE) == OMEGA_TT_WALL);

    /* No cell in a shipped file carries FM_TANK: occupancy is the running
       battle's, not the file's. */
    for (i = 0; i < OMEGA_MAP_SIZE * OMEGA_MAP_SIZE; ++i) {
        assert(((&austin.cell[0][0])[i] & OMEGA_FM_TANK) == 0);
    }
    /* Every code in the file is inside terrtyp[]. */
    for (i = 0; i < OMEGA_MAP_SIZE * OMEGA_MAP_SIZE; ++i) {
        assert((&austin.cell[0][0])[i] < OMEGA_TERRAIN_CODES);
    }

    memset(&houston, 0, sizeof(houston));
    assert(omega_rdfld(&houston, "../Omega/OMEGA_DATA/HOUSTON.FL"));
    assert(memcmp(&austin, &houston, sizeof(austin)) != 0);
}

/* ------------------------------------------------------------------ */
/* rand(), the per-part tables, and tnkhurt().                          */
/* ------------------------------------------------------------------ */

/*
 * rand() -- recon/omega/rand.c, Macintosh 0x2EAAC.  Pinned by its own
 * output: seed 1 gives this sequence and no other generator does.
 */
static void test_rand_is_the_original_generator(void)
{
    static const int16_t hundreds[] = {0, 72, 15, 43, 69, 97, 98, 59};
    static const int16_t fours[] = {0, 2, 0, 1, 2, 3, 3, 2};
    int32_t seed;
    unsigned i;

    seed = 1;
    for (i = 0; i < sizeof(hundreds) / sizeof(hundreds[0]); ++i) {
        assert(omega_rand(&seed, 100) == hundreds[i]);
    }
    seed = 1;
    for (i = 0; i < sizeof(fours) / sizeof(fours[0]); ++i) {
        assert(omega_rand(&seed, 4) == fours[i]);
    }
    /* n <= 1 answers 0 without touching the seed. */
    seed = 12345;
    assert(omega_rand(&seed, 1) == 0 && seed == 12345);
    assert(omega_rand(&seed, 0) == 0 && seed == 12345);
}

/*
 * mvcost[], cpuadj[], amphib[] and clsred[] by RAW part index (operand.c),
 * so a reordering cannot pass.  cpuadj[] is signed from part 4 up.
 */
static void test_part_tables(void)
{
    static const uint8_t move_cost[OMEGA_CCL_CHASSIS_PART_COUNT] = {
        0, 5, 10, 0, 5, 5, 0, 10, 5, 5, 0
    };
    static const int8_t cpu_adjust[OMEGA_CCL_CHASSIS_PART_COUNT] = {
        0, 8, 4, 0, -3, -6, -7, -10, -13, -17, -20
    };
    static const uint8_t amphibious[OMEGA_CCL_CHASSIS_PART_COUNT] = {
        0, 0, 1, 0, 0, 1, 0, 0, 1, 1, 1
    };
    static const uint8_t class_shift[OMEGA_CCL_CHASSIS_CLASS_COUNT] = {
        0, 0, 0, 2, 0, 2, 1, 2, 1, 1
    };
    unsigned part;

    for (part = 0; part < OMEGA_CCL_CHASSIS_PART_COUNT; ++part) {
        assert(omega_ccl_move_cost((uint8_t)part) == move_cost[part]);
        assert(omega_ccl_cpu_adjust((uint8_t)part) == cpu_adjust[part]);
        assert(omega_ccl_amphibious((uint8_t)part) == (amphibious[part] != 0));
    }
    /* clsred[] is indexed by the chassis part MINUS ONE. */
    for (part = 1; part <= OMEGA_CCL_CHASSIS_CLASS_COUNT; ++part) {
        assert(omega_ccl_class_damage_shift((uint8_t)part) ==
               class_shift[part - 1]);
    }
    assert(omega_ccl_move_cost(OMEGA_CCL_CHASSIS_PART_COUNT) == 0);
    assert(omega_ccl_cpu_adjust(OMEGA_CCL_CHASSIS_PART_COUNT) == 0);
    assert(!omega_ccl_amphibious(OMEGA_CCL_CHASSIS_PART_COUNT));
    /* Chassis 0 is the subscript the original reads in front of the table. */
    assert(omega_ccl_class_damage_shift(0) == 0);
}

/*
 * tnkhurt() -- usefuel.c, Macintosh 0x2A4B8.  The amount is shifted right by
 * clsred[] on the TARGET's chassis class, randomised to 1..amt, added to the
 * register and capped at DMG_MAX.
 */
static void test_tnkhurt_shifts_randomises_and_caps(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &tank) == OMEGA_CCL_OK);
    omega_simulation_set_random_source(&simulation, max_random, NULL);

    /* Chassis 1, clsred[0] = 0: no shift, and the largest roll gives amt. */
    tank->vm.parts[OMEGA_CCL_PART_CLASS] = 1;
    omega_tnkhurt(&simulation, 0, OMEGA_CCL_SYS_TREAD_DAMAGE, 12);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] == 12);
    /* It ADDS to what is already there. */
    omega_tnkhurt(&simulation, 0, OMEGA_CCL_SYS_TREAD_DAMAGE, 12);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] == 24);

    /* Chassis 4, clsred[3] = 2: 12 >> 2 is 3. */
    tank->vm.parts[OMEGA_CCL_PART_CLASS] = 4;
    tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = 0;
    omega_tnkhurt(&simulation, 0, OMEGA_CCL_SYS_TREAD_DAMAGE, 12);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] == 3);

    /* The smallest roll is rand(amt) + 1, which is 1 however big amt is. */
    omega_simulation_set_random_source(&simulation, zero_random, NULL);
    tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = 0;
    omega_tnkhurt(&simulation, 0, OMEGA_CCL_SYS_TREAD_DAMAGE, 99);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] == 1);

    /* And an amount the shift drives to zero still costs one point. */
    tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = 0;
    omega_tnkhurt(&simulation, 0, OMEGA_CCL_SYS_TREAD_DAMAGE, 2);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] == 1);

    /* min(DMG_MAX, ...): the register caps, it does not wrap. */
    omega_simulation_set_random_source(&simulation, max_random, NULL);
    tank->vm.parts[OMEGA_CCL_PART_CLASS] = 1;
    tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = 99;
    omega_tnkhurt(&simulation, 0, OMEGA_CCL_SYS_TREAD_DAMAGE, 40);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] ==
           OMEGA_CCL_DAMAGE_MAX);
}

/*
 * tnkhurt() marks R_ISDEAD only for the two registers that kill outright,
 * R_INTDAMAGE and R_ARMORDAMAGE, only at DMG_MAX, and only while the
 * register is still clear.  Nothing acts on it here: simkill() is the next
 * stage, so a DEAD_HIT tank keeps running and keeps blocking its square.
 */
static void test_tnkhurt_marks_dead_only_for_internals_or_armour(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &tank) == OMEGA_CCL_OK);
    omega_simulation_set_random_source(&simulation, max_random, NULL);
    tank->vm.parts[OMEGA_CCL_PART_CLASS] = 1;

    /* Treads at 100: the part is gone, the tank is not. */
    tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = 99;
    omega_tnkhurt(&simulation, 0, OMEGA_CCL_SYS_TREAD_DAMAGE, 5);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] ==
           OMEGA_CCL_DAMAGE_MAX);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] ==
           OMEGA_CCL_DEAD_NO);
    /* So are the scanner and the weapon. */
    tank->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] = 99;
    omega_tnkhurt(&simulation, 0, OMEGA_CCL_SYS_SCANNER_DAMAGE, 5);
    tank->vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] = 99;
    omega_tnkhurt(&simulation, 0, OMEGA_CCL_SYS_WEAPON_DAMAGE, 5);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] ==
           OMEGA_CCL_DEAD_NO);

    /* Short of 100 the armour does not either. */
    tank->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] = 90;
    omega_tnkhurt(&simulation, 0, OMEGA_CCL_SYS_ARMOR_DAMAGE, 5);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 95);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] ==
           OMEGA_CCL_DEAD_NO);
    /* At 100 it does. */
    omega_tnkhurt(&simulation, 0, OMEGA_CCL_SYS_ARMOR_DAMAGE, 20);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] ==
           OMEGA_CCL_DAMAGE_MAX);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] ==
           OMEGA_CCL_DEAD_HIT);
    /* R_ISDEAD is NOT set when it is still clear: a wreck stays DEAD_GONE. */
    tank->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] =
        (uint8_t)OMEGA_CCL_DEAD_GONE;
    tank->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] = 99;
    omega_tnkhurt(&simulation, 0, OMEGA_CCL_SYS_INTERNAL_DAMAGE, 5);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] ==
           OMEGA_CCL_DAMAGE_MAX);
    assert((int8_t)tank->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] ==
           OMEGA_CCL_DEAD_GONE);
    /* tnkhurt() never books anybody out: that is simkill()'s half. */
    assert(simulation.live_count == 1);
}

/* ------------------------------------------------------------------ */
/* The mover's real decision: tnkmove.c over stepto and tnkmov.        */
/* ------------------------------------------------------------------ */

/*
 * One tank at (20, 20) heading east along row 20, with `code' on the square
 * it is about to step onto.  arm_tank() gives it drive part 1 and fuel part
 * 5; `chassis' replaces the chassis it sets.
 */
static OmegaSimTank *stage_mover(OmegaSimulation *simulation,
                                 const uint8_t *program, size_t size,
                                 uint8_t chassis, uint8_t code)
{
    OmegaSimTank *tank;

    assert(omega_simulation_add_tank(simulation, program, size, &tank) ==
           OMEGA_CCL_OK);
    arm_tank(&tank->vm, 1, 5);
    tank->vm.parts[OMEGA_CCL_PART_CLASS] = chassis;
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 20;
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 20;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] = 20;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 24;
    tank->at_destination = false;
    simulation->field.cell[20][20] = 53;
    simulation->field.cell[20][21] = code;
    omega_fldocc(&simulation->field, 20, 20);
    return tank;
}

/*
 * The per-step recharge the ledger recorded as missing: tr_wait becomes
 * CY_MOVE + mvcost[tr_part[PART_CLASS]] + cpuadj[tr_part[PART_DRIVE]]
 * (0x2CC8C..0x2CCBE), replacing setdest's flat 40.  The two subscripts are
 * different tables on different parts, so this is checked with a chassis and
 * a drive whose entries cannot be confused: chassis 7 costs 10 and drive 9
 * takes 17 off, which is 33; reading them the other way round would give 35.
 */
static void test_move_recharges_tr_wait_from_both_tables(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    omega_simulation_init(&simulation);
    tank = stage_mover(&simulation, program, sizeof(program), 7, 53);
    tank->vm.parts[OMEGA_CCL_PART_DRIVE] = 9;
    tank->vm.cooldown = OMEGA_CCL_CY_MOVE;
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 21);
    assert(tank->vm.cooldown == OMEGA_CCL_CY_MOVE + 10 - 17);

    /* And the recharge is paid even when the square turns the tank back:
       0x2CC8C runs before fldmap is read at all. */
    simulation.field.cell[20][22] = OMEGA_TR_EDGE;
    tank->vm.cooldown = 0;
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 21);
    assert(tank->vm.cooldown == OMEGA_CCL_CY_MOVE + 10 - 17);
}

/*
 * Bit 7 of the destination cell is another tank: both take damage -- the
 * mover 3/2/1 on armour, internals and treads and the tank already standing
 * there 7/4/2 -- and the move is abandoned.  The amounts are shifted by the
 * TARGET's chassis class, so the two tanks are given different ones: the
 * mover is class 1 (no shift) and the other class 4 (shift 2), which turns
 * 7, 4 and 2 into 1, 1 and 1.
 */
static void test_tank_collision_damages_both_and_stops(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *mover;
    OmegaSimTank *other;

    omega_simulation_init(&simulation);
    omega_simulation_set_random_source(&simulation, max_random, NULL);
    mover = stage_mover(&simulation, program, sizeof(program), 1, 53);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &other) == OMEGA_CCL_OK);
    other->vm.parts[OMEGA_CCL_PART_CLASS] = 4;
    other->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 20;
    other->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 21;
    omega_fldocc(&simulation.field, 20, 21);

    (void)omega_simulation_advance_tank(&simulation, mover);
    /* The mover did not move, and its destination was cancelled. */
    assert(mover->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 20);
    assert(mover->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] == 20);
    assert(mover->at_destination);
    assert(mover->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 3);
    assert(mover->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 2);
    assert(mover->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] == 1);
    assert(other->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 1);
    assert(other->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 1);
    assert(other->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] == 1);
    /* Neither square changed hands. */
    assert(simulation.field.cell[20][20] & OMEGA_FM_TANK);
    assert(simulation.field.cell[20][21] & OMEGA_FM_TANK);
}

/*
 * TT_WATER: a chassis amphib[] does not mark takes 2 on the armour, 25 on
 * the internals and 4 on the treads -- and crosses anyway, which is what
 * makes water most of a kill rather than a wall.  An amphibious hull takes
 * nothing.
 */
static void test_water_damages_only_a_non_amphibious_hull(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    /* Chassis 1: amphib[1] is 0. */
    omega_simulation_init(&simulation);
    omega_simulation_set_random_source(&simulation, max_random, NULL);
    tank = stage_mover(&simulation, program, sizeof(program), 1, 45);
    assert(omega_terrtyp(45) == OMEGA_TT_WATER);
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 21);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 2);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 25);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] == 4);
    /* The water is still water: nothing is written back. */
    assert(simulation.field.cell[20][21] == (45 | OMEGA_FM_TANK));

    /* Chassis 2: amphib[2] is 1. */
    omega_simulation_init(&simulation);
    omega_simulation_set_random_source(&simulation, max_random, NULL);
    tank = stage_mover(&simulation, program, sizeof(program), 2, 45);
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 21);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 0);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 0);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] == 0);
}

/* TT_DEBRIS is a noise and nothing else: no damage, no terrain change. */
static void test_debris_costs_nothing(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    omega_simulation_init(&simulation);
    omega_simulation_set_random_source(&simulation, max_random, NULL);
    tank = stage_mover(&simulation, program, sizeof(program), 1,
                       OMEGA_TR_STUMPS);
    assert(omega_terrtyp(OMEGA_TR_STUMPS) == OMEGA_TT_DEBRIS);
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 21);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 0);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 0);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] == 0);
    assert(simulation.field.cell[20][21] ==
           (OMEGA_TR_STUMPS | OMEGA_FM_TANK));
}

/*
 * TT_TREES: 5/2/3, then `if (rand(4)) { clrdest(); return 0; }'.  rand(n) is
 * 0..n-1, so the tank is stopped THREE times in four and the trees go down
 * to TR_STUMPS only on the roll of zero -- and the damage is taken either
 * way, because the roll comes after it.
 */
static void test_trees_crush_one_time_in_four(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    assert(omega_terrtyp(54) == OMEGA_TT_TREES);

    /* A non-zero roll: damage, and the tank stays where it is. */
    omega_simulation_init(&simulation);
    omega_simulation_set_random_source(&simulation, max_random, NULL);
    tank = stage_mover(&simulation, program, sizeof(program), 1, 54);
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 20);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] == 20);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 5);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 2);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] == 3);
    assert(simulation.field.cell[20][21] == 54);

    /* A zero roll: the trees are flattened and the tank drives on, and
       fldset() leaves the new square flagged because tnkmov() follows. */
    omega_simulation_init(&simulation);
    omega_simulation_set_random_source(&simulation, zero_random, NULL);
    tank = stage_mover(&simulation, program, sizeof(program), 1, 54);
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 21);
    assert(simulation.field.cell[20][21] ==
           (OMEGA_TR_STUMPS | OMEGA_FM_TANK));
    assert((simulation.field.cell[20][20] & OMEGA_FM_TANK) == 0);
    /* The smallest roll also gives the smallest damage, one point each. */
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 1);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 1);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] == 1);
}

/*
 * TT_HOUSE: 3/2/2 and the same one-in-four roll, and then the crushed
 * building becomes TR_CRATER.
 *
 * THE ORIGINAL'S OWN BUG, and the point of this test: the arm that should
 * turn a headquarters into TR_HQRUIN and wipe that side's strength word
 * tests `t == TR_HQ' against the frame slot that by then holds the terrain
 * CLASS, which is never more than 6.  So a crushed HQ -- terrain code 83,
 * whose class is 5 -- becomes crater 79 like any other building, and
 * simstat.tmlive[] is left alone.  Macintosh 0x2CEBA compares 83 against
 * fp@(-8), the same slot the switch at 0x2CD82 dispatched on.  Reproduced
 * deliberately; this test fails if someone "fixes" it.
 */
static void test_crushed_hq_becomes_a_plain_crater(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    /* An ordinary house first, so the crater is not an accident. */
    omega_simulation_init(&simulation);
    omega_simulation_set_random_source(&simulation, zero_random, NULL);
    tank = stage_mover(&simulation, program, sizeof(program), 1, 65);
    assert(omega_terrtyp(65) == OMEGA_TT_HOUSE);
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 21);
    assert(simulation.field.cell[20][21] ==
           (OMEGA_TR_CRATER | OMEGA_FM_TANK));

    /* A non-zero roll stops the tank and leaves the house standing. */
    omega_simulation_init(&simulation);
    omega_simulation_set_random_source(&simulation, max_random, NULL);
    tank = stage_mover(&simulation, program, sizeof(program), 1, 65);
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 20);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 3);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 2);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] == 2);
    assert(simulation.field.cell[20][21] == 65);

    /* And now the headquarters, standing on team 1's own start square. */
    omega_simulation_init(&simulation);
    omega_simulation_set_random_source(&simulation, zero_random, NULL);
    tank = stage_mover(&simulation, program, sizeof(program), 1, OMEGA_TR_HQ);
    omega_simulation_set_start_square(&simulation, 0, 20, 21);
    assert(simulation.team_live[OMEGA_SIM_TEAM_1] == 0);
    simulation.team_live[OMEGA_SIM_TEAM_1] = 5;
    simulation.team_live[OMEGA_SIM_TEAM_2] = 6;
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 21);
    /* Crater 79, NOT ruin 84. */
    assert(simulation.field.cell[20][21] ==
           (OMEGA_TR_CRATER | OMEGA_FM_TANK));
    /* And neither strength word was touched. */
    assert(simulation.team_live[OMEGA_SIM_TEAM_1] == 5);
    assert(simulation.team_live[OMEGA_SIM_TEAM_2] == 6);
}

/*
 * TT_WALL: the heaviest of the five, on FIVE registers rather than three --
 * 9 on the armour, 7 on the internals, 6 on the treads, 3 on the scanner and
 * 3 on the weapon -- and the tank is stopped outright with no roll at all.
 * This is also the only terrain that reaches SCANDAMAGE and WEAPDAMAGE from
 * play, so it is what makes those two guards reachable without a test
 * writing them.
 */
static void test_wall_stops_the_tank_and_hits_five_registers(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    omega_simulation_init(&simulation);
    omega_simulation_set_random_source(&simulation, max_random, NULL);
    tank = stage_mover(&simulation, program, sizeof(program), 1,
                       OMEGA_TR_EDGE);
    assert(omega_terrtyp(OMEGA_TR_EDGE) == OMEGA_TT_WALL);
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 20);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] == 20);
    assert(tank->at_destination);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 9);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 7);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] == 6);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] == 3);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] == 3);
    /* The wall is still a wall. */
    assert(simulation.field.cell[20][21] == OMEGA_TR_EDGE);
}

/*
 * The damage the mover deals is now enough to reach the guards that read
 * TREADDAMAGE: once the treads are at DMG_MAX the mover abandons every
 * further move, and it does so before spending anything.  Walking a tank
 * into a wall often enough does it from play alone -- which is what the
 * ledger meant by those guards having been test-only.
 */
static void test_wall_damage_eventually_immobilises_the_tank(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;
    int16_t clock_before;
    int attempt;

    omega_simulation_init(&simulation);
    omega_simulation_set_random_source(&simulation, max_random, NULL);
    tank = stage_mover(&simulation, program, sizeof(program), 1,
                       OMEGA_TR_EDGE);
    tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] = 100;

    for (attempt = 0; attempt < 20; ++attempt) {
        tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 24;
        (void)omega_simulation_advance_tank(&simulation, tank);
    }
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] ==
           OMEGA_CCL_DAMAGE_MAX);

    /* And now the first refusal costs nothing at all. */
    clock_before = tank->vm.fuel_clock;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 24;
    tank->vm.cooldown = 7;
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.fuel_clock == clock_before);
    assert(tank->vm.cooldown == 7);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] == 20);
}

/* ------------------------------------------------------------------ */
/* Deaths: simkill.c over explode.c, and the stall counter.            */
/* ------------------------------------------------------------------ */

/*
 * Put `count' tanks on the roster of a fresh simulation, each running the
 * one-byte RESUME program, and hand back the one at `which'.  Every tank is
 * given fuel so that simkill()'s R_FUELLEVEL guard is satisfied; the tests
 * that care about that guard clear it themselves.
 */
static OmegaSimTank *stage_roster(OmegaSimulation *simulation,
                                  const uint8_t *program, size_t size,
                                  size_t count, size_t which)
{
    OmegaSimTank *tank = NULL;
    size_t i;

    omega_simulation_init(simulation);
    for (i = 0; i < count; ++i) {
        OmegaSimTank *added;

        assert(omega_simulation_add_tank(simulation, program, size, &added) ==
               OMEGA_CCL_OK);
        arm_tank(&added->vm, 1, 5);
        if (i == which) {
            tank = added;
        }
    }
    assert(tank != NULL);
    return tank;
}

/* Put a tank on (y, x) with its destination there too, and mark the cell. */
static void park(OmegaSimulation *simulation, OmegaSimTank *tank, int16_t y,
                 int16_t x, uint8_t code)
{
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = (uint8_t)y;
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = (uint8_t)x;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] = (uint8_t)y;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = (uint8_t)x;
    tank->at_destination = true;
    simulation->field.cell[y][x] = code;
    omega_fldocc(&simulation->field, y, x);
}

/*
 * simkill() (0x2C9B0) over explode() (0x5F34), the whole of what a death
 * does.  A DEAD_HIT tank becomes DEAD_GONE -- written straight into the
 * register, because INVSet's 0..100 clamp would make it 0 -- its square
 * becomes TR_BLAST, the wreck tile, and the three booking lines take it out
 * of tmlive[], onto the end of killist[] and out of numlive.
 *
 * The occupancy bit is the part worth watching: explode() does not clear it,
 * fldset() does, by rewriting the whole cell byte and then asking tnkat()
 * whether to put it back.  Because DEAD_GONE went in FIRST, tnkat()'s signed
 * test no longer counts the wreck and the square comes free.
 */
static void test_simkill_wrecks_the_square_and_books_the_tank_out(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *doomed;

    /* The dying tank is number 1, so a zero-initialised killist[] slot
       cannot be mistaken for the booking. */
    doomed = stage_roster(&simulation, program, sizeof(program), 2, 1);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[0],
                                   OMEGA_SIM_TEAM_2);
    omega_simulation_set_tank_team(&simulation, doomed, OMEGA_SIM_TEAM_1);
    park(&simulation, &simulation.tanks[0], 40, 40, 53);
    park(&simulation, doomed, 20, 20, 53);
    assert(omega_terrtyp(53) != OMEGA_TT_WATER);
    doomed->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] = OMEGA_CCL_DEAD_HIT;
    assert(simulation.live_count == 2);

    omega_simkill(&simulation);

    assert((int8_t)doomed->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] ==
           OMEGA_CCL_DEAD_GONE);
    /* The wreck tile, and it is debris: a wreck stops shots. */
    assert(simulation.field.cell[20][20] == OMEGA_TR_BLAST);
    assert(omega_terrtyp(OMEGA_TR_BLAST) == OMEGA_TT_DEBRIS);
    /* The square is free, by both readers. */
    assert(omega_tnkat(&simulation, 20, 20) == 0);
    assert(omega_tnkhere(&simulation, 20, 20) == -1);
    /* The three booking lines, at slot numtank - numlive = 2 - 2. */
    assert(simulation.live_count == 1);
    assert(simulation.team_live[OMEGA_SIM_TEAM_1] == 0);
    assert(simulation.team_live[OMEGA_SIM_TEAM_2] == 1);
    assert(simulation.killist[0] == 1 && simulation.killist[1] == 0);
    assert(doomed->booked_out);
    /* The bystander is untouched. */
    assert(simulation.field.cell[40][40] == (53 | OMEGA_FM_TANK));
}

/*
 * explode()'s one exception (0x5F88, `cmpib #2,%a0@'): wreckage cannot be
 * laid on water, so a tank that dies on a TT_WATER square leaves the water
 * as it is.  The cell is still rewritten -- fldset() gets the code it
 * already had -- so the occupancy bit still goes.
 */
static void test_simkill_leaves_water_alone(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *doomed;

    doomed = stage_roster(&simulation, program, sizeof(program), 1, 0);
    assert(omega_terrtyp(44) == OMEGA_TT_WATER);
    park(&simulation, doomed, 20, 20, 44);
    doomed->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] = OMEGA_CCL_DEAD_HIT;

    omega_simkill(&simulation);

    assert(simulation.field.cell[20][20] == 44);
    assert(omega_tnkat(&simulation, 20, 20) == 0);
}

/*
 * And the other side of routing the write through fldset(): if a second,
 * LIVE tank is standing on the same square, tnkat() still answers and the
 * occupancy bit goes straight back on.  Writing the cell byte directly
 * instead of calling fldset() would lose it.
 */
static void test_simkill_restores_the_bit_for_a_second_live_tank(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *doomed;

    doomed = stage_roster(&simulation, program, sizeof(program), 2, 1);
    park(&simulation, &simulation.tanks[0], 20, 20, 53);
    park(&simulation, doomed, 20, 20, 53);
    doomed->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] = OMEGA_CCL_DEAD_HIT;

    omega_simkill(&simulation);

    assert(simulation.field.cell[20][20] == (OMEGA_TR_BLAST | OMEGA_FM_TANK));
    assert(omega_tnkat(&simulation, 20, 20) == 1);
    assert(omega_tnkhere(&simulation, 20, 20) == 0);
}

/*
 * `if (curtnk->tr_reg[R_FUELLEVEL])' (0x2C9F0) is a guard on the BOOKING
 * only, not on the death: a tank that had already run dry -- usefuel()'s
 * path, which books it out and leaves the register at 0 -- is destroyed and
 * wrecked like anyone else, and is not booked out a second time.
 */
static void test_simkill_books_out_only_an_operational_tank(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *doomed;

    doomed = stage_roster(&simulation, program, sizeof(program), 2, 1);
    park(&simulation, &simulation.tanks[0], 40, 40, 53);
    park(&simulation, doomed, 20, 20, 53);
    doomed->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] = 0;
    doomed->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] = OMEGA_CCL_DEAD_HIT;

    omega_simkill(&simulation);

    assert((int8_t)doomed->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] ==
           OMEGA_CCL_DEAD_GONE);
    assert(simulation.field.cell[20][20] == OMEGA_TR_BLAST);
    assert(simulation.live_count == 2);
    assert(simulation.killist[0] == 0 && !doomed->booked_out);
}

/*
 * The sweep's test is `tr_reg[R_ISDEAD] > DEAD_NO' and it is SIGNED
 * (0x2C9CE, `tstb / bles'), so it passes over both a live tank and a wreck.
 * That is what makes the sweep idempotent: running it twice does not wreck
 * the square again or book the tank out twice.
 */
static void test_simkill_ignores_dead_no_and_dead_gone(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    tank = stage_roster(&simulation, program, sizeof(program), 1, 0);
    park(&simulation, tank, 20, 20, 53);

    /* DEAD_NO: nothing happens at all. */
    omega_simkill(&simulation);
    assert(simulation.field.cell[20][20] == (53 | OMEGA_FM_TANK));
    assert(simulation.live_count == 1 && !tank->booked_out);

    /* DEAD_HIT: the one case it acts on. */
    tank->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] = OMEGA_CCL_DEAD_HIT;
    omega_simkill(&simulation);
    assert(simulation.field.cell[20][20] == OMEGA_TR_BLAST);
    assert(simulation.live_count == 0);

    /* DEAD_GONE: passed over, so a second sweep changes nothing. */
    simulation.field.cell[20][20] = 53;
    omega_simkill(&simulation);
    assert(simulation.field.cell[20][20] == 53);
    assert(simulation.live_count == 0);
}

/*
 * THE TWO READERS DISAGREE, DELIBERATELY.  The scheduler's test (0x2D36C) is
 * `tstb / bne' -- any non-zero R_ISDEAD and the tank does not run -- while
 * tnkat()/tnkhere() (0x545C, 0x2A976) skip a tank only when the register is
 * NEGATIVE.  So a DEAD_HIT tank stops its program at once and yet goes on
 * blocking its square and taking hits, right up to the sweep at the end of
 * the pass, which is the moment it becomes DEAD_GONE and the square comes
 * free.  Unifying the two tests would break one of these halves.
 */
static void test_dead_hit_stops_the_program_but_still_blocks_the_square(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *doomed;

    doomed = stage_roster(&simulation, program, sizeof(program), 2, 1);
    park(&simulation, &simulation.tanks[0], 10, 10, 53);
    park(&simulation, doomed, 30, 31, 53);
    doomed->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] = OMEGA_CCL_DEAD_HIT;

    /* Before the pass: the map still has it. */
    assert(omega_tnkat(&simulation, 30, 31) == 2);
    assert(omega_tnkhere(&simulation, 30, 31) == 1);
    assert(simulation.field.cell[30][31] == (53 | OMEGA_FM_TANK));

    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);

    /* The live tank ran its opcode; the doomed one never fetched. */
    assert(simulation.tanks[0].vm.pc == 1);
    assert(doomed->vm.pc == 0);
    /* And the sweep at the end of that same pass took it off the map. */
    assert((int8_t)doomed->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] ==
           OMEGA_CCL_DEAD_GONE);
    assert(simulation.field.cell[30][31] == OMEGA_TR_BLAST);
    assert(omega_tnkat(&simulation, 30, 31) == 0);
    assert(simulation.live_count == 1 && doomed->booked_out);
}

/*
 * WHO CALLS simkill(), end to end.  tnkhurt() marks a tank DEAD_HIT and does
 * nothing else; the sweep is at 0x2D4E4, after the whole roster has had its
 * pass.  So a tank whose armour is finished by the wall it drives into
 * completes that step -- all five of the wall's registers are charged -- and
 * is only then destroyed, wrecked and booked out, inside the same
 * omega_simulation_step() call.
 */
static void test_doomed_tank_dies_at_the_end_of_its_own_pass(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    omega_simulation_init(&simulation);
    omega_simulation_set_random_source(&simulation, max_random, NULL);
    tank = stage_mover(&simulation, program, sizeof(program), 1,
                       OMEGA_TR_EDGE);
    tank->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] =
        OMEGA_CCL_DAMAGE_MAX - 1;
    assert(simulation.field.cell[20][20] == (53 | OMEGA_FM_TANK));

    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);

    /* The step it was already taking was taken in full. */
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] ==
           OMEGA_CCL_DAMAGE_MAX);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] == 3);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] == 3);
    /* And then the sweep ran: DEAD_HIT became DEAD_GONE, and the tank's own
       square -- not the wall's -- is the one that carries the wreck. */
    assert((int8_t)tank->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] ==
           OMEGA_CCL_DEAD_GONE);
    assert(simulation.field.cell[20][20] == OMEGA_TR_BLAST);
    assert(simulation.field.cell[20][21] == OMEGA_TR_EDGE);
    assert(simulation.live_count == 0 && tank->booked_out);
    assert(simulation.killist[0] == 0);
    /* With nobody left to run, the next call finds no tank. */
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_NO_EXECUTABLE_TANK);
}

/*
 * THE STALL COUNTER, simstat.stalltm (A5 -846).  simexec bumps it once per
 * pass at the top of the while body (0x2D34A), so it counts passes and not
 * tanks, and tnkmove clears it at 0x2CC88 -- which is AFTER the two
 * usefuel() calls and BEFORE the square is read, so a step a wall turns
 * back has still counted as something happening.  Only the two refusals
 * above stepto(), which return before that line, leave it standing.
 */
static void test_stall_counter_counts_passes_and_a_move_clears_it(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    /* Battle setup clears it (batlset, 0x2D326). */
    tank = stage_roster(&simulation, program, sizeof(program), 1, 0);
    assert(simulation.stall_time == 0);

    /*
     * A tank owing three cycles, starting on a normal pass: pay, skip, pay,
     * skip, pay, skip, run -- seven passes, and the counter sees all seven,
     * including the productive one, because nothing cleared it.  The tank
     * stands on its destination, so no step is taken.
     */
    tank->vm.cooldown = 3;
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(simulation.rounds == 7 && simulation.stall_time == 7);

    /* A step clears it -- even one a wall turns back. */
    omega_simulation_init(&simulation);
    omega_simulation_set_random_source(&simulation, max_random, NULL);
    tank = stage_mover(&simulation, program, sizeof(program), 1,
                       OMEGA_TR_EDGE);
    simulation.stall_time = 1234;
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 20);
    assert(simulation.stall_time == 0);

    /* The refusals above stepto() do not: they return first. */
    simulation.stall_time = 1234;
    tank->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] =
        OMEGA_CCL_DAMAGE_MAX;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 24;
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(simulation.stall_time == 1234);
}

/*
 * simover() (0x2D540), the only thing in the game that reads the stall
 * counter during a battle: one tank or fewer alive, or STALL_MAX passes
 * without anything happening, or -- with the free-for-all pool empty --
 * either team wiped out.  The three tmlive[] words are read separately and
 * in that order.
 */
static void test_simover_ends_the_battle(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;

    (void)stage_roster(&simulation, program, sizeof(program), 3, 0);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[0],
                                   OMEGA_SIM_TEAM_1);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[1],
                                   OMEGA_SIM_TEAM_2);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[2],
                                   OMEGA_SIM_TEAM_1);
    assert(simulation.team_live[OMEGA_SIM_TEAM_NONE] == 0);
    assert(!omega_simover(&simulation));

    /* The stall limit, and not one pass earlier. */
    simulation.stall_time = OMEGA_STALL_MAX - 1;
    assert(!omega_simover(&simulation));
    simulation.stall_time = OMEGA_STALL_MAX;
    assert(omega_simover(&simulation));
    simulation.stall_time = 0;

    /* Either side wiped out ends it -- but only with the pool empty. */
    simulation.team_live[OMEGA_SIM_TEAM_2] = 0;
    assert(omega_simover(&simulation));
    simulation.team_live[OMEGA_SIM_TEAM_NONE] = 1;
    assert(!omega_simover(&simulation));
    simulation.team_live[OMEGA_SIM_TEAM_NONE] = 0;
    simulation.team_live[OMEGA_SIM_TEAM_2] = 1;
    simulation.team_live[OMEGA_SIM_TEAM_1] = 0;
    assert(omega_simover(&simulation));
    simulation.team_live[OMEGA_SIM_TEAM_1] = 2;

    /* And the last tank standing ends it however the sides look. */
    assert(!omega_simover(&simulation));
    simulation.live_count = 1;
    assert(omega_simover(&simulation));
}

/*
 * INVGet / INVSet -- invget.c, Macintosh 0x83AC and 0x8410.  The getter
 * sign-extends tr_reg[r], which is a signed BYTE, and the setter stores
 * max(0, min(v, 100)).  r below R_USER reaches the system registers and
 * 66..97 the 32 user variables, which is how the original's one tr_reg[]
 * maps onto this reconstruction's two arrays.
 */
static void test_invget_and_invset_clamp_and_reach(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &tank) == OMEGA_CCL_OK);

    /* The clamp, both ends. */
    omega_invset(&simulation, 0, OMEGA_CCL_SYS_TREAD_DAMAGE, 150);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_TREAD_DAMAGE) ==
           OMEGA_CCL_DAMAGE_MAX);
    omega_invset(&simulation, 0, OMEGA_CCL_SYS_TREAD_DAMAGE, -5);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_TREAD_DAMAGE) == 0);

    /* A user variable, through the same accessor. */
    omega_invset(&simulation, 0, OMEGA_CCL_REGISTER_USER + 3, 44);
    assert(tank->vm.user_variables[3] == 44);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_REGISTER_USER + 3) == 44);

    /* Out of range: the original reports it, this answers 0 and drops the
       write.  Nothing in the game reaches here. */
    assert(omega_invget(&simulation, -1, OMEGA_CCL_SYS_TREAD_DAMAGE) == 0);
    assert(omega_invget(&simulation, 1, OMEGA_CCL_SYS_TREAD_DAMAGE) == 0);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_REGISTER_COUNT) == 0);
    omega_invset(&simulation, 1, OMEGA_CCL_SYS_TREAD_DAMAGE, 7);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_TREAD_DAMAGE) == 0);
}

/*
 * simexec.c gates the opcode fetch on the REGISTERS -- `tr_reg[R_TANKY] ==
 * tr_reg[R_TANKDESTY] && tr_reg[R_TANKX] == tr_reg[R_TANKDESTX]' -- and not
 * on any flag of its own.  Now that tnkmove() and clrdest() keep those
 * registers, that is the test the scheduler asks: a tank whose squares
 * disagree does not fetch even if a host has left at_destination set, and
 * one whose squares agree does fetch even if it is clear.
 */
static void test_fetch_gate_reads_the_registers(void)
{
    const uint8_t program[] = {0x33, 0x33, 0x33, 0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     &tank) == OMEGA_CCL_OK);
    arm_tank(&tank->vm, 1, 5);
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 20;
    tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 20;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] = 20;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 22;
    tank->at_destination = true;        /* a stale flag, deliberately */

    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(tank->vm.pc == 0);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 21);

    /* On its destination it fetches, whatever the flag says. */
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 21;
    tank->at_destination = false;
    tank->vm.cooldown = 0;
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(tank->vm.pc == 1);
}

/* ------------------------------------------------------------------ */
/* Sight geometry: stpline() and cansee(), the scanning half's own two. */
/* ------------------------------------------------------------------ */

/*
 * stpline() (0x2A79E) walks from the DESTINATION, not from where you are:
 * every call recomputes the square from the far end, which is why its `n'
 * shrinks each time.  Both walks below are pinned square by square, and the
 * two are not the same line -- that is where cansee()'s asymmetry comes from.
 */
static void test_stpline_walks_in_from_the_destination(void)
{
    static const int8_t forward[][2] = {
        {10, 11}, {11, 12}, {11, 13}, {11, 14}, {11, 15},
        {12, 16}, {12, 17}, {12, 18}, {13, 19}, {13, 20}
    };
    static const int8_t backward[][2] = {
        {13, 19}, {12, 18}, {12, 17}, {12, 16}, {12, 15},
        {11, 14}, {11, 13}, {11, 12}, {10, 11}, {10, 10}
    };
    int16_t r;
    int16_t c;
    size_t i;

    r = 10;
    c = 10;
    for (i = 0; i < sizeof(forward) / sizeof(forward[0]); ++i) {
        omega_stpline(10, 10, &r, &c, 13, 20);
        assert(r == forward[i][0] && c == forward[i][1]);
    }

    r = 13;
    c = 20;
    for (i = 0; i < sizeof(backward) / sizeof(backward[0]); ++i) {
        omega_stpline(13, 20, &r, &c, 10, 10);
        assert(r == backward[i][0] && c == backward[i][1]);
    }

    /* The two differ: the fifth square of the line is not the same square. */
    assert(forward[4][0] != backward[4][0]);

    /* And the same line stood on its end, which takes the OTHER arm of the
       `if (dy >= dx)' -- the row is the major axis here. */
    {
        static const int8_t steep[][2] = {
            {11, 10}, {12, 11}, {13, 11}, {14, 11}, {15, 11},
            {16, 12}, {17, 12}, {18, 12}, {19, 13}, {20, 13}
        };
        static const int8_t steep_back[][2] = {
            {19, 13}, {18, 12}, {17, 12}, {16, 12}, {15, 12},
            {14, 11}, {13, 11}, {12, 11}, {11, 10}, {10, 10}
        };

        r = 10;
        c = 10;
        for (i = 0; i < sizeof(steep) / sizeof(steep[0]); ++i) {
            omega_stpline(10, 10, &r, &c, 20, 13);
            assert(r == steep[i][0] && c == steep[i][1]);
        }
        r = 20;
        c = 13;
        for (i = 0; i < sizeof(steep_back) / sizeof(steep_back[0]); ++i) {
            omega_stpline(20, 13, &r, &c, 10, 10);
            assert(r == steep_back[i][0] && c == steep_back[i][1]);
        }
        assert(steep[4][1] != steep_back[4][1]);
    }

    /*
     * The first two arguments are the line's own SOURCE end and stay put
     * while (*r, *c) moves: they fix the whole line's dy and dx, and so the
     * slope the rounding uses.  Handing it the square the walk has reached
     * instead -- which looks equivalent, because the destination is where
     * the arithmetic starts from -- bends the line: the second square of
     * this one comes out (20, 22) rather than (21, 22).
     */
    r = 20;
    c = 20;
    omega_stpline(20, 20, &r, &c, 21, 23);
    assert(r == 20 && c == 21);
    omega_stpline(20, 20, &r, &c, 21, 23);
    assert(r == 21 && c == 22);
    omega_stpline(20, 20, &r, &c, 21, 23);
    assert(r == 21 && c == 23);

    /* A zero distance on the major axis writes nothing at all. */
    r = 13;
    c = 20;
    omega_stpline(10, 10, &r, &c, 13, 20);
    assert(r == 13 && c == 20);
    r = 20;
    c = 13;
    omega_stpline(10, 10, &r, &c, 20, 13);
    assert(r == 20 && c == 13);
}

/*
 * cansee() (0x2A8F4).  From TT_TREES up a square blocks sight, and so does
 * any square with FM_TANK set; water (TT_WATER) and a wreck (TT_DEBRIS) do
 * not, even though both stop a shot.  Arrival is tested BEFORE the cell is
 * read, so the destination's own square never blocks.
 */
static void test_cansee_blocks_on_sight_blockers_only(void)
{
    OmegaField field;

    memset(&field, 0, sizeof(field));
    assert(omega_cansee(&field, 20, 20, 20, 25));
    /* The same square answers yes without reading anything. */
    assert(omega_cansee(&field, 20, 20, 20, 20));

    /* Trees: class 4, the threshold. */
    field.cell[20][22] = 54;
    assert(omega_terrtyp(54) == OMEGA_TT_TREES);
    assert(!omega_cansee(&field, 20, 20, 20, 25));

    /* A wall, class 6. */
    field.cell[20][22] = OMEGA_TR_EDGE;
    assert(omega_terrtyp(OMEGA_TR_EDGE) == OMEGA_TT_WALL);
    assert(!omega_cansee(&field, 20, 20, 20, 25));

    /* Water and a wreck stop shots but not sight. */
    field.cell[20][22] = 44;
    assert(omega_terrtyp(44) == OMEGA_TT_WATER);
    assert(omega_cansee(&field, 20, 20, 20, 25));
    field.cell[20][22] = OMEGA_TR_BLAST;
    assert(omega_terrtyp(OMEGA_TR_BLAST) == OMEGA_TT_DEBRIS);
    assert(omega_cansee(&field, 20, 20, 20, 25));

    /* A tank does, whatever is under it. */
    field.cell[20][22] = OMEGA_FM_TANK;
    assert(!omega_cansee(&field, 20, 20, 20, 25));

    /* But the far end never blocks: the loop checks arrival first. */
    memset(&field, 0, sizeof(field));
    field.cell[20][25] = 54;
    assert(omega_cansee(&field, 20, 20, 20, 25));
    field.cell[20][25] = OMEGA_FM_TANK;
    assert(omega_cansee(&field, 20, 20, 20, 25));
}

/*
 * AND THE SQUARE IT STARTS ON IS NEVER TESTED, because the first thing the
 * loop does is step.  A tank standing in a wood sees out of it.  That is the
 * original's shape on both platforms and is reproduced deliberately.
 */
static void test_cansee_never_tests_the_square_it_starts_on(void)
{
    OmegaField field;

    memset(&field, 0, sizeof(field));
    field.cell[20][20] = 54;
    assert(omega_terrtyp(54) == OMEGA_TT_TREES);
    assert(omega_cansee(&field, 20, 20, 20, 25));
    /* Looking the other way the same square IS on the line, and blocks. */
    assert(!omega_cansee(&field, 20, 15, 20, 25));
}

/*
 * A DELIBERATE DEFECT, reproduced: cansee() is not symmetric.  stpline()
 * rounds the minor axis towards the destination, so the line from A to B and
 * the line from B to A need not be the same squares -- and one tree in the
 * right place is enough to separate them.  The Amiga audit found this first;
 * both the Macintosh and the ST have it, and nothing here corrects it.
 */
static void test_cansee_is_not_symmetric(void)
{
    OmegaField field;

    memset(&field, 0, sizeof(field));
    field.cell[20][21] = 54;
    assert(!omega_cansee(&field, 20, 20, 21, 22));
    assert(omega_cansee(&field, 21, 22, 20, 20));

    /*
     * And the line itself is exactly the one stpline() draws from the
     * source end: (20, 20) to (21, 23) goes through (21, 22) and not
     * through (20, 22).  A tree on each in turn says which.
     */
    memset(&field, 0, sizeof(field));
    field.cell[21][22] = 54;
    assert(!omega_cansee(&field, 20, 20, 21, 23));
    memset(&field, 0, sizeof(field));
    field.cell[20][22] = 54;
    assert(omega_cansee(&field, 20, 20, 21, 23));
}

/* ------------------------------------------------------------------ */
/* The scanning half of a pass: scnlock(), tnkdist() and `chg'.         */
/* ------------------------------------------------------------------ */

/*
 * A scanner fixture: two tanks on a clear field, the watcher (tank 0) at
 * (20, 20) with the Scanner Lock item and a working scanner, and its target
 * (tank 1) at (23, 25).  Both are standing on their destinations, so the
 * mover answers 0 and anything the pass does to the distances came from the
 * scanner.  Register 59 is left clear; each test writes the lock it wants.
 */
static OmegaSimTank *stage_scanner(OmegaSimulation *simulation,
                                   const uint8_t *program, size_t size)
{
    OmegaSimTank *watcher = stage_roster(simulation, program, size, 2, 0);

    park(simulation, watcher, 20, 20, 53);
    park(simulation, &simulation->tanks[1], 23, 25, 53);
    watcher->vm.specials[OMEGA_CCL_SPECIAL_LOCK] = 1;
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] = 1;
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] = 0;
    return watcher;
}

/*
 * The common case, and the one that must cost nothing: register 59 clear.
 * scnlock() answers 0 before it looks at anything else (0x2CA54).
 */
static void test_scnlock_with_no_lock_costs_nothing(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *watcher = stage_scanner(&simulation, program,
                                          sizeof(program));

    watcher->vm.cooldown = 0;
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] = 7;

    assert(omega_scnlock(&simulation, watcher) == 0);
    assert(watcher->vm.cooldown == 0);
    assert(watcher->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] == 7);
}

/*
 * The lock word's high nibble picks the found-object record, and the switch
 * at 0x2CA76 has exactly ONE case: LK_ENEMY.  LK_OBJECT -- and every other
 * value -- arrives at the default and uses the OBJ record.  The square goes
 * into `slot - 3' and `slot - 2', so 9/10 for an enemy lock and 5/6 for an
 * object one, and the scanner head is pointed at it with calcdir().
 */
static void test_scnlock_follows_the_locked_tank(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *watcher = stage_scanner(&simulation, program,
                                          sizeof(program));

    /* An ENEMY lock on tank 1, with the type register a scan would leave. */
    watcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] =
        (uint8_t)(OMEGA_FT_TANK | 1);
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 1);

    assert(omega_scnlock(&simulation, watcher) == (int8_t)-1);
    assert(watcher->vm.system_variables[9] == 25);   /* ENEMYX  = slot - 3 */
    assert(watcher->vm.system_variables[10] == 23);  /* ENEMYY  = slot - 2 */
    /* calcdir(20, 20, 23, 25) is south-east, and it is a direct store. */
    assert(watcher->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_SOUTHEAST);
    /* The lock itself is untouched, and nothing was charged. */
    assert(watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           (OMEGA_LK_ENEMY | 1));
    assert(watcher->vm.cooldown == 0);

    /* An OBJECT lock writes the other record. */
    watcher->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] =
        (uint8_t)(OMEGA_FT_TANK | 1);
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_OBJECT | 1);
    assert(omega_scnlock(&simulation, watcher) == (int8_t)-1);
    assert(watcher->vm.system_variables[5] == 25);   /* OBJX */
    assert(watcher->vm.system_variables[6] == 23);   /* OBJY */

    /* And so does a mode the switch has no case for: 3 is not 2. */
    watcher->vm.system_variables[5] = 0;
    watcher->vm.system_variables[6] = 0;
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = (uint8_t)(0x30 | 1);
    assert(omega_scnlock(&simulation, watcher) == (int8_t)-1);
    assert(watcher->vm.system_variables[5] == 25);
    assert(watcher->vm.system_variables[6] == 23);
}

/*
 * calcdir()'s four arguments, in order (0x2CB6C..0x2CB8C pushes x, y, the
 * tank's own column and then its own row, so the call is
 * calcdir(tr_reg[23], tr_reg[22], y, x)).  calcdir compares SIGNS only, so
 * the orders are told apart only from a square whose row and column differ
 * and a target that is north of it: from (20, 18) to (19, 25) the answer is
 * north-east, and every other ordering of those four gives south-east.
 */
static void test_scnlock_points_the_scanner_with_calcdir(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *watcher = stage_roster(&simulation, program,
                                         sizeof(program), 2, 0);

    park(&simulation, watcher, 20, 18, 53);
    park(&simulation, &simulation.tanks[1], 19, 25, 53);
    watcher->vm.specials[OMEGA_CCL_SPECIAL_LOCK] = 1;
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] = 1;
    watcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] =
        (uint8_t)(OMEGA_FT_TANK | 1);
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 1);

    assert(omega_scnlock(&simulation, watcher) == (int8_t)-1);
    assert(watcher->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_NORTHEAST);
}

/*
 * `tank = lock & FT_WHO' (0x2CA66, `moveq #15,%d0 / andw'): FOUR bits, so
 * the lock can name any of the fifteen tanks a battle can hold.  Tank 9 is
 * the smallest number that tells a four-bit mask from a three-bit one.
 */
static void test_scnlock_reads_the_tank_out_of_the_low_nibble(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *watcher = stage_roster(&simulation, program,
                                         sizeof(program), 10, 0);
    size_t i;

    park(&simulation, watcher, 20, 20, 53);
    for (i = 1; i < 9; ++i) {
        park(&simulation, &simulation.tanks[i], (int16_t)(40 + i), 40, 53);
    }
    park(&simulation, &simulation.tanks[9], 23, 25, 53);
    watcher->vm.specials[OMEGA_CCL_SPECIAL_LOCK] = 1;
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] = 1;
    watcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] =
        (uint8_t)(OMEGA_FT_TANK | 9);
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 9);

    assert(omega_scnlock(&simulation, watcher) == (int8_t)-1);
    assert(watcher->vm.system_variables[9] == 25);
    assert(watcher->vm.system_variables[10] == 23);
}

/*
 * The four ways a lock is dropped, all through unlscn() (0x2C992), which
 * clears register 59 and charges CY_LOCK: the lock's FT_TANK bit set -- what
 * was locked was not a tank at all -- an empty type register, a tank that is
 * dead, and a sight line that is blocked.
 *
 * The dead test is INVGet(tank, R_ISDEAD) read as a TRUTH value, so unlike
 * tnkat()'s signed test BOTH DEAD_HIT and DEAD_GONE break a lock.  A tank
 * that is doomed but has not yet been swept still blocks its own square and
 * can still be shot -- but it can no longer be followed.
 */
static void test_scnlock_drops_a_broken_lock(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *watcher;

    /* 1. FT_TANK set: the lock was taken on terrain. */
    watcher = stage_scanner(&simulation, program, sizeof(program));
    watcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] = 4;
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = OMEGA_FT_TANK;
    assert(omega_scnlock(&simulation, watcher) == 0);
    assert(watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] == 0);
    assert(watcher->vm.cooldown == OMEGA_CCL_CY_LOCK);

    /* 2. The type register has been cleared by a scan that found nothing. */
    watcher = stage_scanner(&simulation, program, sizeof(program));
    watcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] = 0;
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 1);
    assert(omega_scnlock(&simulation, watcher) == 0);
    assert(watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] == 0);
    assert(watcher->vm.cooldown == OMEGA_CCL_CY_LOCK);

    /* 3. The tank is dead -- and DEAD_HIT is enough, before the sweep. */
    watcher = stage_scanner(&simulation, program, sizeof(program));
    watcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] =
        (uint8_t)(OMEGA_FT_TANK | 1);
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 1);
    simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] =
        OMEGA_CCL_DEAD_HIT;
    assert(omega_tnkhere(&simulation, 23, 25) == 1);  /* still on its square */
    assert(omega_scnlock(&simulation, watcher) == 0);
    assert(watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] == 0);
    assert(watcher->vm.cooldown == OMEGA_CCL_CY_LOCK);

    /* 4. The sight line is blocked. */
    watcher = stage_scanner(&simulation, program, sizeof(program));
    watcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] =
        (uint8_t)(OMEGA_FT_TANK | 1);
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 1);
    simulation.field.cell[21][22] = 54;
    assert(!omega_cansee(&simulation.field, 20, 20, 23, 25));
    assert(omega_scnlock(&simulation, watcher) == 0);
    assert(watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] == 0);
    assert(watcher->vm.cooldown == OMEGA_CCL_CY_LOCK);
    /* Nothing was copied into the record on the way out. */
    assert(watcher->vm.system_variables[9] == 0);
    assert(watcher->vm.system_variables[10] == 0);
}

/*
 * WHICH WAY the sight line is asked matters, because cansee() is not
 * symmetric: 0x2CAD8 pushes the locked tank's square LAST and the watcher's
 * own row and column first, so the question is "can the watcher see the
 * target", and the answer can differ from "can the target see the watcher".
 * One tree in the right place separates them, and the lock goes.
 */
static void test_scnlock_asks_whether_the_watcher_can_see_the_target(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *watcher = stage_roster(&simulation, program,
                                         sizeof(program), 2, 0);

    park(&simulation, watcher, 20, 20, 53);
    park(&simulation, &simulation.tanks[1], 21, 22, 53);
    simulation.field.cell[20][21] = 54;
    assert(!omega_cansee(&simulation.field, 20, 20, 21, 22));
    assert(omega_cansee(&simulation.field, 21, 22, 20, 20));

    watcher->vm.specials[OMEGA_CCL_SPECIAL_LOCK] = 1;
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] = 1;
    watcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] =
        (uint8_t)(OMEGA_FT_TANK | 1);
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 1);

    assert(omega_scnlock(&simulation, watcher) == 0);
    assert(watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] == 0);
    assert(watcher->vm.cooldown == OMEGA_CCL_CY_LOCK);
}

/*
 * unlscn()'s own gate (0x2C996, `tstb %a0@(17)'): without the Scanner Lock
 * special item NOTHING happens -- the lock is not cleared and the five
 * cycles are not charged.  So a tank that somehow holds a lock it could not
 * have taken keeps it for the rest of the battle, free, and scnlock()
 * answers 0 for it on every pass.
 */
static void test_unlscn_needs_the_scanner_lock_item(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *watcher = stage_scanner(&simulation, program,
                                          sizeof(program));

    watcher->vm.specials[OMEGA_CCL_SPECIAL_LOCK] = 0;
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = OMEGA_FT_TANK;

    assert(omega_scnlock(&simulation, watcher) == 0);
    assert(watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           OMEGA_FT_TANK);
    assert(watcher->vm.cooldown == 0);
}

/*
 * delrow/delcol (simstat +10 and +12, A5 -836 and -834) are written only for
 * the tank the display is following: 0x2CB1E compares curtank with simcur
 * first.  Nothing here reads them -- the view that would is rendering -- but
 * the comparison is the original's and is in.
 */
static void test_scnlock_scrolls_the_view_only_for_the_followed_tank(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *watcher = stage_scanner(&simulation, program,
                                          sizeof(program));

    watcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] =
        (uint8_t)(OMEGA_FT_TANK | 1);
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 1);

    simulation.curtank = 0;                     /* the watcher is followed */
    assert(omega_scnlock(&simulation, watcher) == (int8_t)-1);
    assert(simulation.del_row == 3 && simulation.del_col == 5);

    simulation.del_row = 0;
    simulation.del_col = 0;
    simulation.curtank = 1;                     /* and now it is not */
    assert(omega_scnlock(&simulation, watcher) == (int8_t)-1);
    assert(simulation.del_row == 0 && simulation.del_col == 0);
}

/*
 * distreg[] by raw index: the DIST member of each of the eight (X, Y, DIST)
 * triples, in the table's own order, and the zero that ends the walk.  The
 * values are the ST table's -- the Macintosh keeps them in A5 data that is
 * not in OMEGA_flat.bin -- but the subscripts the code builds from them,
 * `- 2' for the X and `- 1' for the Y, are the image's.
 */
static void test_distreg_table(void)
{
    static const uint8_t expected[] = {7, 11, 15, 31, 35, 50, 54, 44, 0};
    unsigned i;

    for (i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        assert(omega_distreg(i) == expected[i]);
    }
    assert(omega_distreg(9) == 0);
}

/*
 * tnkdist() (0x2CFA8): the Chebyshev distance from the tank's own square to
 * each sensed square, and zero wherever the X register is zero -- which is
 * how "nothing sensed" is spelled.  Written through INVSet(), so a range
 * would be clamped to 0..100; a 64-square board cannot produce more than 63.
 */
static void test_tnkdist_recomputes_the_eight_ranges(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank = stage_roster(&simulation, program, sizeof(program),
                                      1, 0);

    /* Row 20, column 25: NOT on the diagonal, so the X register and the Y
       register cannot be exchanged without changing an answer. */
    park(&simulation, tank, 20, 25, 53);
    tank->vm.system_variables[0] = 42;          /* the terminator's victim */
    tank->vm.system_variables[5] = 24;          /* OBJ at (23, 24) */
    tank->vm.system_variables[6] = 23;
    tank->vm.system_variables[9] = 0;           /* ENEMY: nothing sensed */
    tank->vm.system_variables[10] = 40;
    tank->vm.system_variables[11] = 99;         /* a stale range to clear */
    tank->vm.system_variables[13] = 20;         /* OBSTACLE */
    tank->vm.system_variables[14] = 10;
    tank->vm.system_variables[29] = 10;         /* ALLY in the same row */
    tank->vm.system_variables[30] = 20;
    tank->vm.system_variables[33] = 1;          /* ALLYENEMY */
    tank->vm.system_variables[34] = 1;
    tank->vm.system_variables[48] = 63;         /* COPY in the far corner */
    tank->vm.system_variables[49] = 63;
    tank->vm.system_variables[52] = 25;         /* COPYENEMY on this square */
    tank->vm.system_variables[53] = 20;
    tank->vm.system_variables[42] = 5;          /* ENEMYHQ */
    tank->vm.system_variables[43] = 35;

    omega_tnkdist(&simulation, 0);

    assert(tank->vm.system_variables[7] == 3);      /* max(1, 3) */
    assert(tank->vm.system_variables[11] == 0);     /* X zero wins */
    assert(tank->vm.system_variables[15] == 10);    /* max(5, 10) */
    assert(tank->vm.system_variables[31] == 15);    /* max(15, 0) */
    assert(tank->vm.system_variables[35] == 24);    /* max(24, 19) */
    assert(tank->vm.system_variables[50] == 43);    /* max(38, 43) */
    assert(tank->vm.system_variables[54] == 0);
    assert(tank->vm.system_variables[44] == 20);    /* max(20, 15) */
    /* The X and Y registers themselves are not touched. */
    assert(tank->vm.system_variables[5] == 24 &&
           tank->vm.system_variables[6] == 23);
    /* And the walk stops at the table's zero rather than after eight: a
       ninth round would write register 0, which nothing else ever does. */
    assert(tank->vm.system_variables[0] == 42);
}

/*
 * tnkmove()'s own answer, which the scheduler ORs into `chg': 0 for every
 * refusal and (BYTE) -1 only after tnkmov() has run (0x2CF78 against
 * 0x2CFA2).  An earlier revision threw this away, because nothing read it.
 */
static void test_the_mover_answers_the_byte_the_scheduler_ors(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    omega_simulation_init(&simulation);
    omega_simulation_set_random_source(&simulation, max_random, NULL);
    tank = stage_mover(&simulation, program, sizeof(program), 1, 53);
    assert(omega_simulation_advance_tank(&simulation, tank) == (int8_t)-1);

    /* On its destination: nothing to do, answer 0. */
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] =
        tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X];
    assert(omega_simulation_advance_tank(&simulation, tank) == 0);

    /* Stopped by a wall: answer 0, even though it paid for the step. */
    omega_simulation_init(&simulation);
    omega_simulation_set_random_source(&simulation, max_random, NULL);
    tank = stage_mover(&simulation, program, sizeof(program), 1,
                       OMEGA_TR_EDGE);
    assert(omega_simulation_advance_tank(&simulation, tank) == 0);

    /* Refused outright -- no drive part: answer 0. */
    omega_simulation_init(&simulation);
    tank = stage_mover(&simulation, program, sizeof(program), 1, 53);
    tank->vm.parts[OMEGA_CCL_PART_DRIVE] = 0;
    assert(omega_simulation_advance_tank(&simulation, tank) == 0);
}

/*
 * The pass's scanning half end to end (0x2D474..0x2D4CA): inside the fuel
 * gate the scanner is tracked first, the mover runs second, and if either
 * changed anything the distances are recomputed -- for THIS tank, by its own
 * number (`movew %a5@(-782),%sp@-' at 0x2D4C2, which is simcur).
 */
static void test_the_pass_tracks_the_lock_and_then_refreshes_the_ranges(void)
{
    const uint8_t program[] = {0x33, 0x33};
    OmegaSimulation simulation;
    OmegaSimTank *watcher = stage_scanner(&simulation, program,
                                          sizeof(program));

    watcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] =
        (uint8_t)(OMEGA_FT_TANK | 1);
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 1);
    watcher->vm.system_variables[11] = 99;      /* a stale ENEMYDIST */

    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);

    /* scnlock() copied the square in ... */
    assert(watcher->vm.system_variables[9] == 25);
    assert(watcher->vm.system_variables[10] == 23);
    assert(watcher->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_SOUTHEAST);
    /* ... and tnkdist() turned it into a range: max(5, 3). */
    assert(watcher->vm.system_variables[11] == 5);
}

/*
 * The first copy of the scanner gate (0x2D484, 0x2D490) keeps scnlock() from
 * being called at all.  That is observable, because scnlock() would drop the
 * lock and charge five cycles: a tank with no scanner arc keeps its lock
 * untouched and pays nothing.
 */
static void test_the_scanner_gate_keeps_a_dead_scanner_out_of_scnlock(void)
{
    const uint8_t program[] = {0x33, 0x33};
    OmegaSimulation simulation;
    OmegaSimTank *watcher = stage_scanner(&simulation, program,
                                          sizeof(program));

    /* A lock that scnlock() would drop on sight, and no arc to scan with. */
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = OMEGA_FT_TANK;
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] = 0;
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           OMEGA_FT_TANK);
    assert(watcher->vm.cooldown == 0);

    /* And the other half of the gate: a wholly destroyed scanner. */
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] = 1;
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] =
        OMEGA_CCL_DAMAGE_MAX;
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           OMEGA_FT_TANK);
    assert(watcher->vm.cooldown == 0);
}

/*
 * `chg |= tnkmove()' and not `chg = tnkmove()' (0x2D4A2, `orb %d0,%fp@(-2)').
 * A tank that tracked its lock but did not move still gets its distances
 * recomputed -- the scanner's answer survives the mover's zero.
 */
static void test_chg_ors_the_scanner_and_the_mover(void)
{
    const uint8_t program[] = {0x33, 0x33};
    OmegaSimulation simulation;
    OmegaSimTank *watcher = stage_scanner(&simulation, program,
                                          sizeof(program));

    watcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] =
        (uint8_t)(OMEGA_FT_TANK | 1);
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 1);
    watcher->vm.system_variables[11] = 99;
    /* It is standing on its destination, so the mover answers 0. */
    assert(omega_simulation_advance_tank(&simulation, watcher) == 0);

    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(watcher->vm.system_variables[11] == 5);
}

/*
 * `if (chg && ...)' and the number tnkdist() is given.  A tank whose scanner
 * works but which neither tracked a lock nor moved leaves `chg' at 0 -- the
 * gate passed, so scnlock() DID write it, with its own zero -- and its
 * ranges are left as they are.  Meanwhile the tank that did track a lock is
 * tank 1, not tank 0, and it is tank 1's ranges that are recomputed:
 * 0x2D4C2 pushes simcur.
 */
static void test_nothing_changed_means_no_distance_refresh(void)
{
    const uint8_t program[] = {0x33, 0x33};
    OmegaSimulation simulation;
    OmegaSimTank *idle = stage_roster(&simulation, program, sizeof(program),
                                      2, 0);
    OmegaSimTank *watcher = &simulation.tanks[1];

    park(&simulation, idle, 20, 20, 53);
    park(&simulation, watcher, 23, 25, 53);

    /* Tank 0: a working scanner, no lock, standing still. */
    idle->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] = 1;
    idle->vm.system_variables[5] = 30;
    idle->vm.system_variables[6] = 23;
    idle->vm.system_variables[7] = 99;

    /* Tank 1: the Scanner Lock item and an enemy lock on tank 0. */
    watcher->vm.specials[OMEGA_CCL_SPECIAL_LOCK] = 1;
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] = 1;
    watcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] = OMEGA_FT_TANK;
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = OMEGA_LK_ENEMY;
    watcher->vm.system_variables[11] = 99;

    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);

    assert(idle->vm.system_variables[7] == 99);     /* nothing changed */
    assert(watcher->vm.system_variables[9] == 20);  /* the lock was tracked */
    assert(watcher->vm.system_variables[10] == 20);
    assert(watcher->vm.system_variables[11] == 5);  /* max(5, 3) */
}

/*
 * A DELIBERATE DEFECT, reproduced: the original READS `chg' BEFORE IT IS
 * WRITTEN.  The slot is written only inside the scanner gate (0x2D496) and
 * OR-ed into unconditionally (0x2D49E), so on a tank whose scanner is dead
 * the OR reads whatever the previous tank left in simexec's frame.  The
 * reconstruction does not initialise it either.
 *
 * What this test pins is why that is harmless, which is the only part of it
 * that can be observed at all: the gate on tnkdist() repeats the SAME two
 * scanner tests, so a stale `chg' is thrown away by the very condition that
 * stopped it being written.  Tank 0 below leaves a -1 in the slot; tank 1
 * has no scanner arc and its ranges are not refreshed, whatever is in there.
 */
static void test_chg_is_read_before_it_is_written_on_purpose(void)
{
    const uint8_t program[] = {0x33, 0x33};
    OmegaSimulation simulation;
    OmegaSimTank *watcher = stage_scanner(&simulation, program,
                                          sizeof(program));
    OmegaSimTank *blind = &simulation.tanks[1];

    /* Tank 0 tracks a lock, so it leaves -1 in the frame slot. */
    watcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] =
        (uint8_t)(OMEGA_FT_TANK | 1);
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 1);

    /* Tank 1 has a sensed object and a stale range, but no arc to scan. */
    blind->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] = 0;
    blind->vm.system_variables[5] = 30;
    blind->vm.system_variables[6] = 23;
    blind->vm.system_variables[7] = 99;

    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);

    assert(watcher->vm.system_variables[11] == 5);  /* tank 0 was refreshed */
    assert(blind->vm.system_variables[7] == 99);    /* tank 1 was not */
}

/*
 * The SECOND copy of the scanner gate (0x2D4B0, 0x2D4BC) is re-read from the
 * registers after tnkmove() has run, and that is not redundant: a wall is
 * the one thing in the mover that raises SCANDAMAGE.  A tank whose scanner
 * is at 97 tracks its lock, drives into a wall, loses the scanner on impact
 * -- and does NOT get its distances refreshed, even though `chg' is set.
 */
static void test_a_wall_can_cancel_the_distance_refresh(void)
{
    const uint8_t program[] = {0x33, 0x33};
    OmegaSimulation simulation;
    OmegaSimTank *watcher = stage_scanner(&simulation, program,
                                          sizeof(program));

    omega_simulation_set_random_source(&simulation, max_random, NULL);
    watcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] =
        (uint8_t)(OMEGA_FT_TANK | 1);
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 1);
    watcher->vm.system_variables[11] = 99;
    watcher->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] = 97;
    /* A wall one square west, and a destination beyond it. */
    simulation.field.cell[20][19] = OMEGA_TR_EDGE;
    watcher->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 15;

    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);

    /* The lock was tracked: the square went in. */
    assert(watcher->vm.system_variables[9] == 25);
    assert(watcher->vm.system_variables[10] == 23);
    /* The wall took the scanner out ... */
    assert(watcher->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] ==
           OMEGA_CCL_DAMAGE_MAX);
    /* ... and the stale range stands. */
    assert(watcher->vm.system_variables[11] == 99);
}

/* ------------------------------------------------------------------ */
/* Firing: dofire(), hittnk(), hitfld(), fldclip() and the hit tables.  */
/* ------------------------------------------------------------------ */

/*
 * The three tables hittnk() is built out of, by RAW index, exactly as the
 * image addresses them: hitdmg[] five rows of eight at A5 -574 with the row
 * scaled by `asll #3', hitreg[] five bytes at A5 -534 and shldsft[] eight at
 * A5 -592.  All three were read out of the Macintosh DATA resource as well as
 * the ST module, so the values are not taken on trust.
 *
 * The stride is the point of the nested loop: reading hitdmg[] as eight rows
 * of five instead of five of eight gives a different answer in 34 of the 40
 * cells, and the two rows the game cares about most -- the weapon and the
 * scanner -- differ from each other only at weapons 6 and 7.
 */
static void test_hit_tables(void)
{
    static const uint8_t expected[OMEGA_CCL_HIT_ROWS][OMEGA_CCL_WEAPON_COUNT] = {
        { 10, 15, 18, 23, 28, 15, 40, 61 },
        {  8, 10, 23, 28, 40, 56, 23, 61 },
        {  4, 10, 15, 18, 35, 15, 45, 45 },
        {  4, 10, 15, 10, 15, 15, 61, 45 },
        {  4, 10, 15, 10, 15, 61, 61, 45 }
    };
    static const uint8_t registers[OMEGA_CCL_HIT_ROWS] = {17, 25, 24, 28, 4};
    static const uint8_t shifts[OMEGA_CCL_WEAPON_COUNT] = {3, 3, 3, 2, 2, 1, 1, 1};
    unsigned row;
    unsigned wpn;

    for (row = 0; row < OMEGA_CCL_HIT_ROWS; ++row) {
        assert(omega_ccl_hit_register(row) == registers[row]);
        for (wpn = 0; wpn < OMEGA_CCL_WEAPON_COUNT; ++wpn) {
            assert(omega_ccl_hit_damage(row, (int16_t)wpn) ==
                   expected[row][wpn]);
        }
    }
    for (wpn = 0; wpn < OMEGA_CCL_WEAPON_COUNT; ++wpn) {
        assert(omega_ccl_shield_shift((int16_t)wpn) == shifts[wpn]);
    }
    /* The five registers really are the ones the VM names. */
    assert(registers[0] == OMEGA_CCL_SYS_INTERNAL_DAMAGE);
    assert(registers[1] == OMEGA_CCL_SYS_ARMOR_DAMAGE);
    assert(registers[2] == OMEGA_CCL_SYS_TREAD_DAMAGE);
    assert(registers[3] == OMEGA_CCL_SYS_WEAPON_DAMAGE);
    assert(registers[4] == OMEGA_CCL_SYS_SCANNER_DAMAGE);
    /* Out of range -- including the wpn == -1 a weapon-less tank would
       produce -- answers 0 rather than reading in front of the table. */
    assert(omega_ccl_hit_damage(0, -1) == 0);
    assert(omega_ccl_hit_damage(OMEGA_CCL_HIT_ROWS, 0) == 0);
    assert(omega_ccl_shield_shift(-1) == 0);
    assert(omega_ccl_hit_register(OMEGA_CCL_HIT_ROWS) == 0);
}

/*
 * fldclip() (0x2A6EE): each axis clamped to 0..MAPLAST on its own, so a
 * target off two edges is pulled in on both, and an on-board square is left
 * exactly as it is.
 */
static void test_fldclip_clamps_both_axes(void)
{
    int16_t row;
    int16_t col;

    row = -5;
    col = 200;
    omega_fldclip(&row, &col);
    assert(row == 0 && col == OMEGA_MAP_LAST);

    row = 200;
    col = -1;
    omega_fldclip(&row, &col);
    assert(row == OMEGA_MAP_LAST && col == 0);

    row = 20;
    col = 41;
    omega_fldclip(&row, &col);
    assert(row == 20 && col == 41);

    /*
     * MAPLAST itself comes through untouched -- but that is NOT a test of
     * the `> MAPLAST' spelling, and no test can be: `>=' would write
     * MAPLAST back over MAPLAST.  The spelling is in the code because the
     * image has `cmpiw #63 / bles', and it is noted there as inert.
     */
    row = OMEGA_MAP_LAST;
    col = 0;
    omega_fldclip(&row, &col);
    assert(row == OMEGA_MAP_LAST && col == 0);
}

/* The draw-shot sink: what tnkfire() would have been handed. */
typedef struct ShotRecord {
    unsigned shots;
    int16_t tank;
    int16_t row;
    int16_t col;
    int16_t kind;
} ShotRecord;

static void record_shot(void *context, int16_t tank, int16_t row, int16_t col,
                        int16_t kind)
{
    ShotRecord *shot = context;

    ++shot->shots;
    shot->tank = tank;
    shot->row = row;
    shot->col = col;
    shot->kind = kind;
}

/*
 * A gunner fixture: two tanks on an empty field -- every cell is terrain code
 * 0, which is TT_ROAD, so nothing blocks a round and nothing blocks sight.
 * The gunner is tank 0 at (20, 20), armed, undamaged, shield down and
 * standing on its destination; tank 1 is parked far away at (40, 40) so that
 * it is not in any line a test draws unless the test puts it there.
 */
static OmegaSimTank *stage_gunner(OmegaSimulation *simulation,
                                  const uint8_t *program, size_t size,
                                  uint8_t weapon)
{
    OmegaSimTank *gunner = stage_roster(simulation, program, size, 2, 0);

    park(simulation, gunner, 20, 20, 53);
    park(simulation, &simulation->tanks[1], 40, 40, 53);
    gunner->vm.parts[OMEGA_CCL_PART_WEAPON] = weapon;
    /* The roll is forced to its top so that every amount below is the table
       entry itself: tnkhurt()'s rand(amt) + 1 becomes amt. */
    omega_simulation_set_random_source(simulation, max_random, NULL);
    return gunner;
}

/*
 * THE RANGE RULE, and it is not a refusal.  The walk runs at most four steps
 * (0x2B182, `cmpiw #4') and then fires at wherever it got to.  A FIRE ten
 * squares away therefore lands FOUR squares along the line: the square at
 * (20, 24) takes the round and becomes a crater, the asked-for square at
 * (20, 30) is never touched, and the shot is charged in full.
 *
 * The second half is the other side of the same loop: a target INSIDE four is
 * reached, and the remaining iterations write nothing, because stpline()
 * returns without touching (r, c) once the walk has arrived.
 */
static void test_dofire_lands_four_squares_along_the_line(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *gunner;
    ShotRecord shot;

    memset(&shot, 0, sizeof(shot));
    gunner = stage_gunner(&simulation, program, sizeof(program), 1);
    omega_simulation_set_draw_shot(&simulation, record_shot, &shot);

    omega_dofire(&simulation, gunner, 20, 30);

    assert(shot.shots == 1 && shot.tank == 0);
    assert(shot.row == 20 && shot.col == 24);
    assert(simulation.field.cell[20][24] == OMEGA_TR_CRATER);
    /* Everything past the fourth square is untouched, the asked-for square
       included. */
    assert(simulation.field.cell[20][25] == 0);
    assert(simulation.field.cell[20][30] == 0);
    /* And the shot was paid for in full. */
    assert(gunner->vm.cooldown == OMEGA_CCL_CY_SHELL);

    /* A target two squares off is reached, not overshot. */
    omega_dofire(&simulation, gunner, 20, 18);
    assert(shot.shots == 2 && shot.row == 20 && shot.col == 18);
    assert(simulation.field.cell[20][18] == OMEGA_TR_CRATER);
}

/*
 * fldclip() is called on dofire's OWN parameters (0x2B112, two pea's), so a
 * FIRE off the board is not refused -- it is aimed at the edge square the
 * clamp produces, and the walk then runs its four steps towards that.
 */
static void test_dofire_clips_the_target_onto_the_board(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *gunner;
    ShotRecord shot;

    memset(&shot, 0, sizeof(shot));
    gunner = stage_gunner(&simulation, program, sizeof(program), 1);
    omega_simulation_set_draw_shot(&simulation, record_shot, &shot);

    /* North of the board: the row clamps to 0 and the round goes four
       squares that way. */
    omega_dofire(&simulation, gunner, -40, 20);
    assert(shot.row == 16 && shot.col == 20);
    assert(simulation.field.cell[16][20] == OMEGA_TR_CRATER);

    /* East of it, from a square close enough that the clamped target is
       inside the walk: (20, 60) at (20, 200) lands on column MAPLAST. */
    park(&simulation, gunner, 20, 60, 53);
    omega_dofire(&simulation, gunner, 20, 200);
    assert(shot.row == 20 && shot.col == OMEGA_MAP_LAST);
    assert(simulation.field.cell[20][OMEGA_MAP_LAST] == OMEGA_TR_CRATER);
}

/*
 * The walk stops early at a tank or at terrain of class TT_DEBRIS or above
 * (0x2B160 and 0x2B178), and the round lands on the blocker -- not past it.
 * Trees are class 4, so a wood two squares off eats a round aimed at
 * something ten squares off, and the squares behind it are untouched.
 */
static void test_dofire_stops_at_the_first_blocker(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *gunner;
    ShotRecord shot;

    memset(&shot, 0, sizeof(shot));
    gunner = stage_gunner(&simulation, program, sizeof(program), 1);
    omega_simulation_set_draw_shot(&simulation, record_shot, &shot);
    assert(omega_terrtyp(54) == OMEGA_TT_TREES);
    simulation.field.cell[20][22] = 54;

    omega_dofire(&simulation, gunner, 20, 30);

    assert(shot.row == 20 && shot.col == 22);
    assert(simulation.field.cell[20][22] == OMEGA_TR_CRATER);
    assert(simulation.field.cell[20][23] == 0);
    assert(simulation.field.cell[20][24] == 0);

    /*
     * TT_DEBRIS is the LOWEST class that stops a round, which is the whole
     * point of the `>= 3' at 0x2B178 -- a wreck or a crater is cover.  Trees
     * above would pass a `>= TT_TREES' reading of that test too, so this is
     * the half that pins the number.
     */
    assert(omega_terrtyp(OMEGA_TR_BLAST) == OMEGA_TT_DEBRIS);
    park(&simulation, gunner, 40, 20, 53);
    simulation.field.cell[40][22] = OMEGA_TR_BLAST;
    omega_dofire(&simulation, gunner, 40, 30);
    assert(shot.row == 40 && shot.col == 22);
    assert(simulation.field.cell[40][22] == OMEGA_TR_CRATER);
    assert(simulation.field.cell[40][24] == 0);

    /* Water is class 2 and does NOT stop a round -- it is below TT_DEBRIS --
       so a round crosses it and lands four squares out as usual. */
    assert(omega_terrtyp(44) == OMEGA_TT_WATER);
    park(&simulation, gunner, 30, 20, 53);
    simulation.field.cell[30][22] = 44;
    omega_dofire(&simulation, gunner, 30, 30);
    assert(shot.row == 30 && shot.col == 24);
    assert(simulation.field.cell[30][22] == 44);
    assert(simulation.field.cell[30][24] == OMEGA_TR_CRATER);
}

/*
 * The two charges come FIRST (0x2B050), before any of the four refusals, so a
 * shot that is refused still costs two units off the interpreter clock -- and
 * nothing else: no cooldown, no stall clear, no round.
 *
 * All four refusals are here, each one on its own, with the weapon-damage
 * test read as the image reads it: `cmpib #100 / bge', so 99 fires and 100
 * does not.
 */
static void test_dofire_burns_two_charges_and_then_refuses(void)
{
    const uint8_t program[] = {0x33};
    static const int refusal_count = 4;
    int refusal;

    for (refusal = 0; refusal < refusal_count; ++refusal) {
        OmegaSimulation simulation;
        OmegaSimTank *gunner = stage_gunner(&simulation, program,
                                            sizeof(program), 1);
        ShotRecord shot;
        int16_t clock_before;

        memset(&shot, 0, sizeof(shot));
        omega_simulation_set_draw_shot(&simulation, record_shot, &shot);
        switch (refusal) {
        case 0:
            gunner->vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] =
                OMEGA_CCL_DAMAGE_MAX;
            break;
        case 1:
            gunner->vm.parts[OMEGA_CCL_PART_WEAPON] = OMEGA_CCL_WP_NONE;
            break;
        case 2:
            gunner->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] = 0;
            break;
        default:
            /* ITS OWN shield: a tank cannot shoot out from behind it. */
            gunner->vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] = 1;
            break;
        }
        gunner->vm.cooldown = 7;
        simulation.stall_time = 42;
        clock_before = gunner->vm.fuel_clock;

        omega_dofire(&simulation, gunner, 20, 30);

        /* Two usefuel()s went through, and nothing else did. */
        assert(gunner->vm.fuel_clock ==
               clock_before - 2 * OMEGA_CCL_CLK_STEP);
        assert(gunner->vm.cooldown == 7);
        assert(simulation.stall_time == 42);
        assert(shot.shots == 0);
        assert(simulation.field.cell[20][24] == 0);
    }
}

/*
 * 99 is not 100: the refusal is `>= DMG_MAX', so a weapon one point from
 * destroyed still fires, at full effect.  This is the boundary the `bge' at
 * 0x2B062 draws, and it is the line that makes WEAPDAMAGE worth tracking.
 */
static void test_dofire_fires_with_a_nearly_wrecked_weapon(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *gunner = stage_gunner(&simulation, program, sizeof(program),
                                        1);

    gunner->vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] =
        OMEGA_CCL_DAMAGE_MAX - 1;
    omega_dofire(&simulation, gunner, 20, 30);
    assert(simulation.field.cell[20][24] == OMEGA_TR_CRATER);
    assert(gunner->vm.cooldown == OMEGA_CCL_CY_SHELL);
}

/*
 * The stall counter: `clrw %a5@(-846)' at 0x2B08A, AFTER the four refusals
 * and before the switch.  So a shot that goes off counts as something
 * happening and a shot that is refused does not -- which is the half of
 * simstat.stalltm the death revision had to leave out because firing was not
 * reconstructed.
 */
static void test_dofire_clears_the_stall_counter(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *gunner = stage_gunner(&simulation, program, sizeof(program),
                                        1);

    simulation.stall_time = 1000;
    omega_dofire(&simulation, gunner, 20, 30);
    assert(simulation.stall_time == 0);
}

/*
 * tr_wait and the shot kind, by weapon, from the switch at 0x2B09C: the three
 * shells and the nuke cost CY_SHELL and fire kind 0, the two lasers cost
 * CY_BEAM and fire kind 3, and the gauss and plasma cost CY_GAUSS and fire
 * kind `wpn - (WP_GAUSS - SH_GAUSS)', which is 1 and 2.
 *
 * The nuke is the entry worth having a test for: it is weapon EIGHT and it
 * shares an arm with weapons 1, 2 and 3, which no amount of reading the
 * weapon list in order would suggest.
 */
static void test_dofire_charges_tr_wait_by_weapon_class(void)
{
    static const uint8_t cost[] = {
        0, OMEGA_CCL_CY_SHELL, OMEGA_CCL_CY_SHELL, OMEGA_CCL_CY_SHELL,
        OMEGA_CCL_CY_BEAM, OMEGA_CCL_CY_BEAM, OMEGA_CCL_CY_GAUSS,
        OMEGA_CCL_CY_GAUSS, OMEGA_CCL_CY_SHELL
    };
    static const int16_t kinds[] = {
        0, OMEGA_CCL_SH_SHELL, OMEGA_CCL_SH_SHELL, OMEGA_CCL_SH_SHELL,
        OMEGA_CCL_SH_BEAM, OMEGA_CCL_SH_BEAM, OMEGA_CCL_SH_GAUSS,
        OMEGA_CCL_SH_PLASMA, OMEGA_CCL_SH_SHELL
    };
    const uint8_t program[] = {0x33};
    uint8_t weapon;

    for (weapon = OMEGA_CCL_WP_PIERCING; weapon <= OMEGA_CCL_WP_NUKE;
         ++weapon) {
        OmegaSimulation simulation;
        OmegaSimTank *gunner = stage_gunner(&simulation, program,
                                            sizeof(program), weapon);
        ShotRecord shot;

        memset(&shot, 0, sizeof(shot));
        omega_simulation_set_draw_shot(&simulation, record_shot, &shot);
        omega_dofire(&simulation, gunner, 20, 30);
        assert(gunner->vm.cooldown == cost[weapon]);
        assert(shot.shots == 1 && shot.kind == kinds[weapon]);
    }
}

/*
 * hittnk() (0x2A56A): the five rows of hitdmg[] go into registers 17, 25, 24,
 * 28 and 4 in that order.  With the roll forced to its top and a class-1
 * chassis -- clsred[0] is 0, so nothing is shifted -- each register ends up
 * holding its own table entry, which is what separates the rows: a piercing
 * round does 10 to internals and 8 to armour, and reading hitreg[] in any
 * other order would swap them.
 *
 * The weapon is the FIRING tank's (A5 -780 at 0x2A5C6), not the target's,
 * which the second half pins: the gunner carries a nuke and the target a
 * piercing gun, and the target takes nuke damage.
 */
static void test_hittnk_applies_five_rows_in_order(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *gunner = stage_gunner(&simulation, program, sizeof(program),
                                        OMEGA_CCL_WP_PIERCING);
    OmegaSimTank *target = &simulation.tanks[1];

    park(&simulation, target, 20, 24, 53);
    omega_hittnk(&simulation, gunner, 20, 24);

    assert(target->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 10);
    assert(target->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 8);
    assert(target->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] == 4);
    assert(target->vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] == 4);
    assert(target->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] == 4);
    /* The gunner is untouched: hittnk damages one tank, not two. */
    assert(gunner->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 0);

    /* The same square again, with the GUNNER re-armed as a nuke: the amounts
       jump to the nuke's column even though the target's weapon part has not
       changed. */
    gunner->vm.parts[OMEGA_CCL_PART_WEAPON] = OMEGA_CCL_WP_NUKE;
    target->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] = 0;
    target->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] = 0;
    omega_hittnk(&simulation, gunner, 20, 24);
    assert(target->vm.parts[OMEGA_CCL_PART_WEAPON] == OMEGA_CCL_WP_PIERCING);
    assert(target->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 61);
    assert(target->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 61);
}

/*
 * The shield shift (0x2A5F8 / 0x2A60A), and it is the TARGET's shield, asked
 * once per row.  A nuke is shldsft[7] == 1, so its 61/61/45/45/45 becomes
 * 30/30/22/22/22 -- the shield halves a nuke, where it divides a piercing
 * round by eight.
 */
static void test_hittnk_shifts_every_row_by_the_targets_shield(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *gunner = stage_gunner(&simulation, program, sizeof(program),
                                        OMEGA_CCL_WP_NUKE);
    OmegaSimTank *target = &simulation.tanks[1];

    park(&simulation, target, 20, 24, 53);
    target->vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] = 1;
    /* The GUNNER's shield is irrelevant here -- and down, or dofire would
       have refused; hittnk() itself never looks at it. */
    assert(gunner->vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] == 0);

    omega_hittnk(&simulation, gunner, 20, 24);

    assert(target->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 30);
    assert(target->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 30);
    assert(target->vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] == 22);
    assert(target->vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] == 22);
    assert(target->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] == 22);
}

static unsigned counted_rolls;

static uint8_t counting_random(void *context, uint16_t inclusive_max)
{
    (void)context;
    ++counted_rolls;
    return (uint8_t)inclusive_max;
}

/*
 * hittnk() on a square with no live tank on it: the original reports it with
 * Error() and then ASKS THE SAME QUESTION AGAIN (0x2A5BC), which answers the
 * same -1, and then runs all five rows anyway with a tank number of -1.
 *
 * Reproduced.  Nothing is damaged -- INVGet answers 0 for an out-of-range
 * tank and INVSet drops the write -- but the five rolls of rand() are still
 * spent, which is what makes the loop observable at all: a reconstruction
 * that returned early would leave the generator in a different place and
 * every later roll in the battle would differ.
 */
static void test_hittnk_on_an_empty_square_still_runs_its_five_rows(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *gunner = stage_gunner(&simulation, program, sizeof(program),
                                        OMEGA_CCL_WP_NUKE);

    omega_simulation_set_random_source(&simulation, counting_random, NULL);
    counted_rolls = 0;
    assert(omega_tnkhere(&simulation, 20, 24) == -1);

    omega_hittnk(&simulation, gunner, 20, 24);

    assert(counted_rolls == OMEGA_CCL_HIT_ROWS);
    assert(simulation.tanks[1].vm.system_variables
               [OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 0);
    assert(gunner->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 0);
}

/*
 * A CONSEQUENCE OF THE WALK, not a separate rule: a tank that fires at its
 * own square shoots itself.  stpline() writes nothing once the walk has
 * arrived, and it has arrived before the first step when the target IS the
 * source, so (r, c) stays on the tank, that cell carries FM_TANK, and
 * hittnk() hands the whole five-row table to tnkhere()'s answer -- the firing
 * tank.  Nothing in dofire() excludes it, on either platform.
 */
static void test_firing_at_your_own_square_hits_yourself(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *gunner = stage_gunner(&simulation, program, sizeof(program),
                                        OMEGA_CCL_WP_PIERCING);
    ShotRecord shot;

    memset(&shot, 0, sizeof(shot));
    omega_simulation_set_draw_shot(&simulation, record_shot, &shot);

    omega_dofire(&simulation, gunner, 20, 20);

    assert(shot.shots == 1 && shot.row == 20 && shot.col == 20);
    assert(gunner->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 10);
    assert(gunner->vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 8);
    /* The square keeps its terrain: hittnk() ran, hitfld() did not. */
    assert(simulation.field.cell[20][20] == (53 | OMEGA_FM_TANK));
}

/*
 * A round that lands on a tank goes to hittnk() and a round that lands on
 * terrain to hitfld(), decided by the same FM_TANK bit the walk broke on
 * (0x2B1A0).  The two arms are mutually exclusive, which is what this watches:
 * the tank in the way takes damage and its square keeps its terrain code.
 */
static void test_dofire_hits_the_tank_in_the_way(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *gunner = stage_gunner(&simulation, program, sizeof(program),
                                        OMEGA_CCL_WP_NUKE);
    OmegaSimTank *target = &simulation.tanks[1];

    park(&simulation, target, 20, 22, 53);
    omega_dofire(&simulation, gunner, 20, 30);

    assert(target->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 61);
    assert(simulation.field.cell[20][22] == (53 | OMEGA_FM_TANK));
    /* And nothing behind it was cratered. */
    assert(simulation.field.cell[20][23] == 0);
    assert(simulation.field.cell[20][24] == 0);
}

/*
 * hitfld()'s two exemptions (0x2A670, 0x2A680), tested for EQUALITY on the
 * class: TT_WALL and TT_WATER are left exactly as they are, and every other
 * class is cratered.  A wall is therefore the one thing in the game a round
 * neither passes nor marks -- it stops the shot and shrugs it off.
 */
static void test_hitfld_leaves_wall_and_water_alone(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;

    (void)stage_gunner(&simulation, program, sizeof(program), 1);
    assert(omega_terrtyp(OMEGA_TR_EDGE) == OMEGA_TT_WALL);
    assert(omega_terrtyp(44) == OMEGA_TT_WATER);
    assert(omega_terrtyp(65) == OMEGA_TT_HOUSE);
    assert(omega_terrtyp(54) == OMEGA_TT_TREES);

    simulation.field.cell[10][10] = OMEGA_TR_EDGE;
    simulation.field.cell[10][11] = 44;
    simulation.field.cell[10][12] = 65;
    simulation.field.cell[10][13] = 54;
    simulation.field.cell[10][14] = OMEGA_TR_BLAST;

    omega_hitfld(&simulation, 10, 10);
    omega_hitfld(&simulation, 10, 11);
    omega_hitfld(&simulation, 10, 12);
    omega_hitfld(&simulation, 10, 13);
    omega_hitfld(&simulation, 10, 14);

    assert(simulation.field.cell[10][10] == OMEGA_TR_EDGE);
    assert(simulation.field.cell[10][11] == 44);
    assert(simulation.field.cell[10][12] == OMEGA_TR_CRATER);
    assert(simulation.field.cell[10][13] == OMEGA_TR_CRATER);
    /* Debris is class 3: it stops a round and it IS cratered. */
    assert(simulation.field.cell[10][14] == OMEGA_TR_CRATER);
}

/*
 * THE SAME LINE THE MOVER GETS WRONG.  hitfld()'s switch dispatches on the
 * frame slot that holds the terrain CODE (0x2A688) and its case-83 arm reads
 * that same slot (0x2A6A0), so shelling a headquarters really does turn it
 * into the ruin, code 84, and really does wipe a side's tmlive[] word.
 *
 * tnkmove()'s `t == TR_HQ' cannot match, because by the time it is asked `t'
 * holds the terrain class -- test_crushed_hq_becomes_a_plain_crater pins that
 * defect.  The two together are the point: driving over an HQ does nothing
 * special, shelling one ends the battle.
 *
 * Which side loses is decided by start square 0 alone, so a code-83 square
 * that is not it takes TEAM_2 out whatever it is.  That is the original's
 * logic, and the second half here reproduces it.
 */
static void test_hitfld_shells_the_headquarters_down(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;

    (void)stage_gunner(&simulation, program, sizeof(program), 1);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[0],
                                   OMEGA_SIM_TEAM_1);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[1],
                                   OMEGA_SIM_TEAM_2);
    omega_simulation_set_start_square(&simulation, 0, 30, 30);
    omega_simulation_set_start_square(&simulation, 1, 31, 31);
    simulation.field.cell[30][30] = OMEGA_TR_HQ;
    simulation.field.cell[31][31] = OMEGA_TR_HQ;
    assert(simulation.team_live[OMEGA_SIM_TEAM_1] == 1);
    assert(simulation.team_live[OMEGA_SIM_TEAM_2] == 1);

    omega_hitfld(&simulation, 30, 30);
    assert(simulation.field.cell[30][30] == OMEGA_TR_HQRUIN);
    assert(simulation.team_live[OMEGA_SIM_TEAM_1] == 0);
    assert(simulation.team_live[OMEGA_SIM_TEAM_2] == 1);

    omega_hitfld(&simulation, 31, 31);
    assert(simulation.field.cell[31][31] == OMEGA_TR_HQRUIN);
    assert(simulation.team_live[OMEGA_SIM_TEAM_2] == 0);
    /* numlive is NOT touched -- only the two team words are -- and simover()
       is what turns that into the end of the battle. */
    assert(simulation.live_count == 2);
    assert(omega_simover(&simulation));
}

/*
 * The switch's other arm: codes 90 and 91 share a displacement (0x2A696 and
 * 0x2A69A both resolve to 0x2A6CA) and become 52, which terrtyp[] makes
 * WATER -- so destroying one of those two tiles leaves open water where a
 * round cannot be marked again.  They are ground before the shot and water
 * after it, which is the shape of a bridge going down.
 */
static void test_hitfld_codes_90_and_91_leave_water(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;

    (void)stage_gunner(&simulation, program, sizeof(program), 1);
    assert(omega_terrtyp(90) == OMEGA_TT_GROUND);
    assert(omega_terrtyp(91) == OMEGA_TT_GROUND);
    assert(omega_terrtyp(52) == OMEGA_TT_WATER);

    simulation.field.cell[12][12] = 90;
    simulation.field.cell[12][13] = 91;
    omega_hitfld(&simulation, 12, 12);
    omega_hitfld(&simulation, 12, 13);
    assert(simulation.field.cell[12][12] == 52);
    assert(simulation.field.cell[12][13] == 52);

    /* And a second round on the same square now finds water and does
       nothing, where a crater would have been cratered again. */
    omega_hitfld(&simulation, 12, 12);
    assert(simulation.field.cell[12][12] == 52);
}

/*
 * Firing is wired to the deaths the previous revision put in: a round that
 * caps a target's internals marks R_ISDEAD as DEAD_HIT through tnkhurt(), and
 * the sweep turns that into DEAD_GONE and a wreck.  dofire() itself does not
 * kill anything; this is the join between firing and simkill().
 */
static void test_a_round_that_caps_the_internals_dooms_the_tank(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *gunner = stage_gunner(&simulation, program, sizeof(program),
                                        OMEGA_CCL_WP_NUKE);
    OmegaSimTank *target = &simulation.tanks[1];

    park(&simulation, target, 20, 22, 53);
    target->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] =
        (uint8_t)(OMEGA_CCL_DAMAGE_MAX - 1);

    omega_dofire(&simulation, gunner, 20, 22);

    assert(target->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] ==
           OMEGA_CCL_DAMAGE_MAX);
    assert(target->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] ==
           OMEGA_CCL_DEAD_HIT);
    /* Still blocking its square until the sweep runs. */
    assert(omega_tnkhere(&simulation, 20, 22) == 1);

    omega_simkill(&simulation);
    assert((int8_t)target->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] ==
           OMEGA_CCL_DEAD_GONE);
    assert(simulation.field.cell[20][22] == OMEGA_TR_BLAST);
    assert(omega_tnkhere(&simulation, 20, 22) == -1);
}

/*
 * simdrow[] and simdcol[] by raw compass point -- the two WORD tables at A5
 * -772 and -756, read for this revision out of the game's own DATA resource
 * (file offsets 0xF92 and 0xFA2 of DATA_0.bin) rather than inherited from the
 * ST.  They are what setdest() and the two direction FIRE forms share.
 */
static void test_simdrow_and_simdcol_tables(void)
{
    static const int16_t row_step[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
    static const int16_t col_step[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    int16_t dir;

    for (dir = 0; dir < 8; ++dir) {
        assert(omega_ccl_simdrow(dir) == row_step[dir]);
        assert(omega_ccl_simdcol(dir) == col_step[dir]);
    }
    /* Heading 0 is North and the eight run clockwise. */
    assert(omega_ccl_simdrow(OMEGA_CCL_NORTH) == -1);
    assert(omega_ccl_simdcol(OMEGA_CCL_NORTH) == 0);
    assert(omega_ccl_simdcol(OMEGA_CCL_EAST) == 1);
    assert(omega_ccl_simdrow(OMEGA_CCL_EAST) == 0);
    /* Out of range answers 0 rather than reading past the table. */
    assert(omega_ccl_simdrow(-1) == 0 && omega_ccl_simdcol(-1) == 0);
    assert(omega_ccl_simdrow(8) == 0 && omega_ccl_simdcol(8) == 0);
}

/*
 * THE FOUR STORED-SQUARE FIRE FORMS -- optab slots 3, 30, 92 and 99, the
 * Macintosh handlers at 0x2B30C, 0x2B3A0, 0x2B32C and 0x2B2EC.  Each hands
 * dofire() one register pair and nothing else.
 *
 * The four targets below are deliberately MIRRORED in pairs -- (18, 22)
 * against (22, 18) and (17, 20) against (20, 17) -- so that a handler that
 * read its pair the wrong way round would crater another form's square
 * instead of its own, and so that reading the wrong PAIR lands on a square
 * no test asked for.  All four are inside the four-square walk, so the round
 * reaches exactly the square the register pair names.
 *
 * The pairs are written by raw register index: 5/6 OBJ, 9/10 ENEMY, 13/14
 * OBSTACLE, 42/43 ENEMYHQ, X first in each.
 */
static void test_the_four_stored_square_fire_forms(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *gunner;
    ShotRecord shot;

    assert(OMEGA_CCL_SYS_OBJECT_X == 5 && OMEGA_CCL_SYS_OBJECT_Y == 6);
    assert(OMEGA_CCL_SYS_ENEMY_X == 9 && OMEGA_CCL_SYS_ENEMY_Y == 10);
    assert(OMEGA_CCL_SYS_OBSTACLE_X == 13 && OMEGA_CCL_SYS_OBSTACLE_Y == 14);
    assert(OMEGA_CCL_SYS_ENEMY_HQ_X == 42 && OMEGA_CCL_SYS_ENEMY_HQ_Y == 43);

    memset(&shot, 0, sizeof(shot));
    gunner = stage_gunner(&simulation, program, sizeof(program), 1);
    omega_simulation_set_draw_shot(&simulation, record_shot, &shot);
    gunner->vm.system_variables[5] = 22;   /* OBJX */
    gunner->vm.system_variables[6] = 18;   /* OBJY */
    gunner->vm.system_variables[9] = 18;   /* ENEMYX */
    gunner->vm.system_variables[10] = 22;  /* ENEMYY */
    gunner->vm.system_variables[13] = 20;  /* OBSTACLEX */
    gunner->vm.system_variables[14] = 17;  /* OBSTACLEY */
    gunner->vm.system_variables[42] = 17;  /* ENEMYHQX */
    gunner->vm.system_variables[43] = 20;  /* ENEMYHQY */

    omega_firobj(&simulation, gunner);
    assert(shot.shots == 1 && shot.row == 18 && shot.col == 22);
    assert(simulation.field.cell[18][22] == OMEGA_TR_CRATER);
    assert(simulation.field.cell[22][18] == 0);

    omega_firetnk(&simulation, gunner);
    assert(shot.shots == 2 && shot.row == 22 && shot.col == 18);
    assert(simulation.field.cell[22][18] == OMEGA_TR_CRATER);

    omega_firobs(&simulation, gunner);
    assert(shot.shots == 3 && shot.row == 17 && shot.col == 20);
    assert(simulation.field.cell[17][20] == OMEGA_TR_CRATER);
    assert(simulation.field.cell[20][17] == 0);

    omega_firehq(&simulation, gunner);
    assert(shot.shots == 4 && shot.row == 20 && shot.col == 17);
    assert(simulation.field.cell[20][17] == OMEGA_TR_CRATER);

    /* Every one of the four paid the same full price dofire() charges. */
    assert(gunner->vm.cooldown == OMEGA_CCL_CY_SHELL);
    assert(simulation.stall_time == 0);
}

/*
 * NOTHING CHECKS WHETHER ANYTHING WAS EVER SCANNED.  A tank whose OBJ pair is
 * still (0, 0) -- which is what batlset leaves and what a failed SCAN leaves
 * behind -- fires at the top-left corner of the board, so the round walks its
 * four squares up the diagonal and craters whatever is there.  This is the
 * original's behaviour on both platforms: the handler is three instructions
 * and a call, with no test in it, and dofire()'s four refusals are about the
 * weapon and the tank, never about the square.
 */
static void test_a_fire_form_with_nothing_scanned_aims_at_the_corner(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *gunner;
    ShotRecord shot;

    memset(&shot, 0, sizeof(shot));
    gunner = stage_gunner(&simulation, program, sizeof(program), 1);
    omega_simulation_set_draw_shot(&simulation, record_shot, &shot);
    assert(gunner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_X] == 0);
    assert(gunner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_Y] == 0);

    omega_firobj(&simulation, gunner);

    assert(shot.shots == 1 && shot.row == 16 && shot.col == 16);
    assert(simulation.field.cell[16][16] == OMEGA_TR_CRATER);
}

/*
 * THE OPERAND ORDER OF FIRE WEAPON AT <n> <n> -- optab slot 53, Macintosh
 * 0x2B414, and the one place in this slice where getting it backwards would
 * look plausible.
 *
 * The image settles it: `jsr opval / movew %d0,%fp@(-2)' parks the FIRST
 * operand in the frame, the second `jsr opval' leaves the SECOND in d0, and
 * then `movew %fp@(-2),%sp@-' pushes the temp before `movew %d0,%sp@-'
 * pushes d0.  The last push is parameter one, which dofire's own body fixes
 * as the row, so the FIRST operand fetched is the COLUMN.
 *
 * This test fails if the two are swapped: the gunner stands at (20, 20) and
 * the operands are 22 then 18, so the round must land on row 18, column 22.
 * Swapping them puts it on row 22, column 18 -- a different square, which is
 * asserted to be untouched.
 */
static void test_firexy_fetches_the_column_first(void)
{
    const uint8_t program[] = {0x35, 22, 18};
    OmegaSimulation simulation;
    OmegaSimTank *gunner;
    ShotRecord shot;

    memset(&shot, 0, sizeof(shot));
    gunner = stage_gunner(&simulation, program, sizeof(program), 1);
    omega_simulation_set_draw_shot(&simulation, record_shot, &shot);
    gunner->vm.pc = 1; /* The dispatcher has already consumed the opcode. */

    assert(omega_firexy(&simulation, gunner) == OMEGA_CCL_OK);

    assert(shot.shots == 1);
    assert(shot.row == 18 && shot.col == 22);
    assert(simulation.field.cell[18][22] == OMEGA_TR_CRATER);
    assert(simulation.field.cell[22][18] == 0);
    /* Both operand bytes were consumed, and only those two. */
    assert(gunner->vm.pc == 3);

    /*
     * And the operands really are operands: a variable reference reaches the
     * same two parameters in the same order.  0xB6 is system register 6 and
     * 0xB5 register 5, so this is `FIRE AT OBJX OBJY' written out by hand.
     */
    {
        const uint8_t indirect[] = {0x35, 0xb5, 0xb6};
        OmegaSimTank *second;

        memset(&shot, 0, sizeof(shot));
        second = stage_gunner(&simulation, indirect, sizeof(indirect), 1);
        omega_simulation_set_draw_shot(&simulation, record_shot, &shot);
        second->vm.system_variables[5] = 23; /* OBJX, the column */
        second->vm.system_variables[6] = 19; /* OBJY, the row */
        second->vm.pc = 1;
        assert(omega_firexy(&simulation, second) == OMEGA_CCL_OK);
        assert(shot.row == 19 && shot.col == 23);
    }
}

/*
 * THE TWO DIRECTION FORMS -- optab slots 90 and 91, Macintosh 0x2B3C0 and
 * 0x2B34C.  Neither has a stored square, so each builds one four squares
 * along a heading: `simdrow[dir] * 4 + tr_reg[R_TANKY]' and
 * `simdcol[dir] * 4 + tr_reg[R_TANKX]'.
 *
 * Which heading is the whole difference between the two statements, and the
 * two registers are set to DIFFERENT headings here so that a handler reading
 * the other one lands on another square: firscn reads register 1 (the scanner
 * head, offset 71 at 0x2B350) and firetdr register 19 (the hull, offset 89 at
 * 0x2B3C4).
 */
static void test_the_two_direction_fire_forms_reach_four_squares_out(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *gunner;
    ShotRecord shot;
    int16_t dir;

    assert(OMEGA_CCL_SYS_SCANNER_DIRECTION == 1);
    assert(OMEGA_CCL_SYS_MOVE_DIRECTION == 19);

    /* All eight headings, each from a fresh field so no earlier crater can
       stop a later round. */
    for (dir = 0; dir < 8; ++dir) {
        int16_t row = (int16_t)(20 + omega_ccl_simdrow(dir) * 4);
        int16_t col = (int16_t)(20 + omega_ccl_simdcol(dir) * 4);

        memset(&shot, 0, sizeof(shot));
        gunner = stage_gunner(&simulation, program, sizeof(program), 1);
        omega_simulation_set_draw_shot(&simulation, record_shot, &shot);
        gunner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] =
            (uint8_t)dir;
        /* The hull points the opposite way throughout. */
        gunner->vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] =
            (uint8_t)((dir + 4) & 7);

        omega_firscn(&simulation, gunner);
        assert(shot.shots == 1 && shot.row == row && shot.col == col);
        assert(simulation.field.cell[row][col] == OMEGA_TR_CRATER);

        omega_firetdr(&simulation, gunner);
        assert(shot.shots == 2);
        assert(shot.row == (int16_t)(20 - omega_ccl_simdrow(dir) * 4));
        assert(shot.col == (int16_t)(20 - omega_ccl_simdcol(dir) * 4));
    }

    /*
     * The multiplier is four and not one: three squares along the heading
     * are left untouched in front of the round, which is also the proof that
     * the walk went all the way rather than stopping where it started.
     */
    memset(&shot, 0, sizeof(shot));
    gunner = stage_gunner(&simulation, program, sizeof(program), 1);
    omega_simulation_set_draw_shot(&simulation, record_shot, &shot);
    gunner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] =
        OMEGA_CCL_EAST;
    omega_firscn(&simulation, gunner);
    assert(shot.row == 20 && shot.col == 24);
    assert(simulation.field.cell[20][21] == 0);
    assert(simulation.field.cell[20][22] == 0);
    assert(simulation.field.cell[20][23] == 0);
    assert(simulation.field.cell[20][24] == OMEGA_TR_CRATER);
}

/*
 * FIRING ALONG A HEADING FROM THE EDGE OF THE BOARD.  The handler builds its
 * square with no clamp at all, so a tank two rows from the top firing North
 * hands dofire() row -2; dofire's fldclip() then pulls the row to 0 and the
 * walk arrives there after two of its four steps, the other two writing
 * nothing.  There is no refusal anywhere in that path.
 *
 * Note what this does NOT test, and cannot.  Whether the HANDLER clamps is
 * inert: fldclip() applies the same 0..MAPLAST clamp to the same two axes
 * that setdest() applies to a MOVE destination, so clamping in the handler
 * would give the identical square.  The code says so beside the line.  What
 * is observable is the absence of a refusal, which is what is asserted here.
 *
 * The second half is the case that matters in play: on a real battlefield row
 * 0 is TR_EDGE, whose class is TT_WALL, so the walk stops on it and hitfld()
 * -- which leaves a wall alone -- does nothing at all.  A shot fired into the
 * border is a shot thrown away, at full price.
 */
static void test_fire_along_a_heading_from_the_edge_is_not_refused(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *gunner;
    ShotRecord shot;
    int16_t col;

    memset(&shot, 0, sizeof(shot));
    gunner = stage_gunner(&simulation, program, sizeof(program), 1);
    omega_simulation_set_draw_shot(&simulation, record_shot, &shot);
    park(&simulation, gunner, 2, 20, 53);
    gunner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] =
        OMEGA_CCL_NORTH;

    omega_firscn(&simulation, gunner);

    assert(shot.shots == 1 && shot.row == 0 && shot.col == 20);
    assert(simulation.field.cell[0][20] == OMEGA_TR_CRATER);
    assert(gunner->vm.cooldown == OMEGA_CCL_CY_SHELL);

    /* Now the border as the shipped battlefields have it. */
    memset(&shot, 0, sizeof(shot));
    gunner = stage_gunner(&simulation, program, sizeof(program), 1);
    omega_simulation_set_draw_shot(&simulation, record_shot, &shot);
    for (col = 0; col < OMEGA_MAP_SIZE; ++col) {
        simulation.field.cell[0][col] = OMEGA_TR_EDGE;
    }
    assert(omega_terrtyp(OMEGA_TR_EDGE) == OMEGA_TT_WALL);
    park(&simulation, gunner, 2, 20, 53);
    gunner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] =
        OMEGA_CCL_NORTH;

    omega_firscn(&simulation, gunner);

    assert(shot.shots == 1 && shot.row == 0 && shot.col == 20);
    assert(simulation.field.cell[0][20] == OMEGA_TR_EDGE);
    assert(gunner->vm.cooldown == OMEGA_CCL_CY_SHELL);
}

/*
 * THE SEVEN OPTAB SLOTS, dispatched by the scheduler rather than called by
 * hand.  optab[i] is jump-table entry 505 + i in `../omega_symbols.txt', and
 * the seven FIRE handlers sit at entries 508, 535, 558, 595, 596, 597 and 604
 * -- so slots 3, 30, 53, 90, 91, 92 and 99.  This walks all seven as opcode
 * bytes in a tank's own program and insists each one puts a round on the
 * board; a slot wired to the wrong number fires nothing.
 */
static void test_the_seven_fire_slots_run_from_the_opcode_stream(void)
{
    static const uint8_t slots[] = {0x03, 0x1e, 0x35, 0x5a, 0x5b, 0x5c, 0x63};
    size_t which;

    for (which = 0; which < sizeof(slots) / sizeof(slots[0]); ++which) {
        uint8_t program[3];
        OmegaSimulation simulation;
        OmegaSimTank *gunner;
        ShotRecord shot;

        program[0] = slots[which];
        program[1] = 22; /* FIRE AT <x> <y>'s two operands; ignored by the */
        program[2] = 18; /* other six, which take none. */
        memset(&shot, 0, sizeof(shot));
        gunner = stage_gunner(&simulation, program, sizeof(program), 1);
        omega_simulation_set_draw_shot(&simulation, record_shot, &shot);
        /* Keep the second tank off the board's business for this pass. */
        simulation.tanks[1].vm.cooldown = 200;
        /* One reachable square in every pair a FIRE form might read, and a
           heading that puts the direction forms on the board too. */
        gunner->vm.system_variables[5] = 22;
        gunner->vm.system_variables[6] = 18;
        gunner->vm.system_variables[9] = 22;
        gunner->vm.system_variables[10] = 18;
        gunner->vm.system_variables[13] = 22;
        gunner->vm.system_variables[14] = 18;
        gunner->vm.system_variables[42] = 22;
        gunner->vm.system_variables[43] = 18;
        gunner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] =
            OMEGA_CCL_EAST;
        gunner->vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] =
            OMEGA_CCL_EAST;

        assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);

        assert(shot.shots == 1 && shot.tank == 0);
        assert(gunner->vm.cooldown == OMEGA_CCL_CY_SHELL);
        /* The opcode byte was consumed, and FIRE AT <x> <y>'s operands with
           it -- the other six leave the program counter at one. */
        assert(gunner->vm.pc == (slots[which] == 0x35 ? 3u : 1u));
    }
}

/* ------------------------------------------------------------------ */
/* The sweep engine (doscan) and the six scan statements.              */
/* ------------------------------------------------------------------ */

/*
 * A sweep fixture: three tanks, an empty field (terrain code 0, TT_ROAD, so
 * nothing answers any kind of scan and nothing blocks sight), the real
 * SCANTBL.DAT loaded, and the scanner (tank 0) at (20, 20) looking EAST with
 * angle code 1 -- the narrow fan -- and range 20.  The other two are parked
 * far away at (40, 40) and (50, 50), outside every fan a test draws unless the
 * test moves them.  Tank 0 is also the tank the display follows, which is
 * where simstat.delrow/delcol come from.
 *
 * Angle 1 going east is the fan worth building tests on, because its ray `i'
 * covers exactly column 20 + i: rays 1..3 are the single squares (20, 21),
 * (20, 22) and (20, 23), and from ray 4 on each ray is a short vertical
 * segment at the next column out.  So "found at column 20 + k" means "ray k",
 * and the ray count is directly observable.
 */
static OmegaSimTank *stage_sweeper(OmegaSimulation *simulation,
                                   const uint8_t *program, size_t size)
{
    OmegaSimTank *scanner = stage_roster(simulation, program, size, 3, 0);

    assert(omega_rdscan(simulation, "../Omega/OMEGA_DATA/SCANTBL.DAT"));
    park(simulation, scanner, 20, 20, 0);
    park(simulation, &simulation->tanks[1], 40, 40, 0);
    park(simulation, &simulation->tanks[2], 50, 50, 0);
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] = 1;
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_RANGE] = 20;
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] =
        OMEGA_CCL_EAST;
    return scanner;
}

/*
 * SCANTBL.DAT, and the one platform question this slice had to settle: the
 * Macintosh file is the Atari ST's, byte for byte.  Both copies are read here
 * and compared, so the claim is in the suite and not only in the ledger.
 *
 * The rest pins the format rdscan() and doscan() agree on -- 1024 bytes,
 * forty big-endian WORD offsets, five angle rows of eight headings, every
 * offset landing past the 80-byte header and inside the file -- and the one
 * row a DETECT uses, row 0, whose eight streams are the single square one
 * step along each heading.  A short file is not a table, and the partial read
 * is NOT discarded, because the original reads into the pool first and checks
 * the length afterwards.
 */
static void test_scantbl_dat_is_the_file_the_st_ships(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimulation atari;
    int i;

    (void)stage_sweeper(&simulation, program, sizeof(program));

    assert(!omega_rdscan(&simulation, "../Omega/OMEGA_DATA/NO_SUCH.DAT"));
    /* 192 bytes is not 1024. */
    assert(!omega_rdscan(&simulation, "../Omega/OMEGA_USER/ALPHA.TNK"));
    assert(omega_rdscan(&simulation, "../Omega/OMEGA_DATA/SCANTBL.DAT"));

    omega_simulation_init(&atari);
    assert(omega_rdscan(&atari, "../../../OMEGA/OMEGA.DSK/SCANTBL.DAT"));
    assert(memcmp(simulation.scantbl, atari.scantbl,
                  sizeof(atari.scantbl)) == 0);

    for (i = 0; i < 40; ++i) {
        int offset = (simulation.scantbl[i * 2] << 8) |
                     simulation.scantbl[i * 2 + 1];

        assert(offset >= 0 && 80 + offset < OMEGA_SCANTBL_SIZE);
    }
    /* Row 0, the DETECT fan: eight streams five bytes apart, each one
       record and a restart byte. */
    for (i = 0; i < 8; ++i) {
        int offset = (simulation.scantbl[i * 2] << 8) |
                     simulation.scantbl[i * 2 + 1];

        assert(offset == i * 5);
        /* Both ends of the record are the same square, and it is one step
           along heading i. */
        assert((int8_t)simulation.scantbl[80 + offset] ==
               (int8_t)omega_ccl_simdrow((int16_t)i));
        assert((int8_t)simulation.scantbl[80 + offset + 1] ==
               (int8_t)omega_ccl_simdcol((int16_t)i));
        assert(simulation.scantbl[80 + offset + 2] ==
               simulation.scantbl[80 + offset]);
        assert(simulation.scantbl[80 + offset + 3] ==
               simulation.scantbl[80 + offset + 1]);
        /* And the fifth byte restarts the stream where it began. */
        assert(simulation.scantbl[80 + offset + 4] == 0x80);
    }
}

/*
 * THE ONE TEST EVERYTHING ELSE HANGS OFF: `what >= SK_OBSDIR'.  A DETECT
 * charges CY_DETECT and leaves the scanner lock standing; a SCAN charges
 * CY_SCAN, twice as much, and clears the lock on the way past.  Both file
 * `what' in R_SCANMODE, which is the only register the two kinds share.
 */
static void test_a_detect_charges_four_and_a_scan_eight(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *scanner = stage_sweeper(&simulation, program,
                                          sizeof(program));

    /* The two costs and the mode register by their literal numbers, so that
       renumbering any of them is caught here and not only where it is used:
       tnkrec.h CY_DETECT 4, CY_SCAN 8, R_SCANMODE 63. */
    assert(OMEGA_CCL_CY_DETECT == 4 && OMEGA_CCL_CY_SCAN == 8);
    assert(OMEGA_CCL_SYS_SCAN_MODE == 63);

    scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 1);
    omega_detscn(&simulation, scanner);
    assert(scanner->vm.cooldown == OMEGA_CCL_CY_DETECT);
    assert(scanner->vm.system_variables[63] == OMEGA_SK_OBSSCAN);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           (OMEGA_LK_ENEMY | 1));
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] ==
           OMEGA_SK_OBSSCAN);

    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.cooldown == OMEGA_CCL_CY_SCAN);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] == 0);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] ==
           OMEGA_SK_OBJECT);

    /* And every kind files its own number, so R_SCANMODE really is `what'. */
    omega_scnenm(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] ==
           OMEGA_SK_ENEMY);
    omega_scnehq(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] ==
           OMEGA_SK_HQ);
    omega_dettnk(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] ==
           OMEGA_SK_OBSTANK);
}

/*
 * THE ASYMMETRY.  Every kind clears the three registers below `lastreg'; only
 * an HQ scan leaves `lastreg' ITSELF alone, and it never writes it either.
 * The reason is that the HQ answer is only three registers wide -- 44, 43, 42,
 * with the DISTANCE as its found flag -- and 45 above them is RANDOMNUM, which
 * GET RANDOM owns.  So a SCAN FOR ENEMY HQ is the one scan that does not
 * destroy an answer another statement put there.
 */
static void test_the_hq_scan_is_the_only_one_that_keeps_its_top_register(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *scanner = stage_sweeper(&simulation, program,
                                          sizeof(program));
    int i;

    for (i = 42; i <= 45; ++i) {
        scanner->vm.system_variables[i] = 77;
    }
    omega_scnehq(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_RANDOM_NUMBER] == 77);
    assert(scanner->vm.system_variables[44] == 0);
    assert(scanner->vm.system_variables[43] == 0);
    assert(scanner->vm.system_variables[42] == 0);

    /* Every other kind clears all four. */
    for (i = 5; i <= 8; ++i) {
        scanner->vm.system_variables[i] = 77;
    }
    omega_scnobj(&simulation, scanner);
    for (i = 5; i <= 8; ++i) {
        assert(scanner->vm.system_variables[i] == 0);
    }
    for (i = 13; i <= 16; ++i) {
        scanner->vm.system_variables[i] = 77;
    }
    omega_detscn(&simulation, scanner);
    for (i = 13; i <= 16; ++i) {
        assert(scanner->vm.system_variables[i] == 0);
    }
}

/*
 * THE THREE REFUSALS, and they are a SCAN's alone.  A wrecked scanner, no
 * scanner part and an empty tank each stop the sweep -- but only after the
 * answer block has been cleared, the cycles charged and the fuel clock
 * stepped, so a refused scan is not a free one.  The wall two squares away is
 * what a working scanner would have found.
 */
static void test_a_scan_refuses_a_wrecked_or_missing_scanner_or_no_fuel(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *scanner;
    int16_t clock_before;
    int which;

    for (which = 0; which < 3; ++which) {
        scanner = stage_sweeper(&simulation, program, sizeof(program));
        simulation.field.cell[20][22] = OMEGA_TR_EDGE;
        scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] = 77;
        switch (which) {
        case 0:
            scanner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] =
                OMEGA_CCL_DAMAGE_MAX;
            break;
        case 1:
            scanner->vm.parts[OMEGA_CCL_PART_SCANNER] = 0;
            break;
        default:
            scanner->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] = 0;
            break;
        }
        clock_before = scanner->vm.fuel_clock;

        omega_scnobj(&simulation, scanner);

        assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] == 0);
        assert(scanner->vm.cooldown == OMEGA_CCL_CY_SCAN);
        assert(scanner->vm.fuel_clock ==
               (int16_t)(clock_before - OMEGA_CCL_CLK_STEP));
    }

    /* The same scanner, intact, finds the wall. */
    scanner = stage_sweeper(&simulation, program, sizeof(program));
    simulation.field.cell[20][22] = OMEGA_TR_EDGE;
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] ==
           OMEGA_TT_WALL);
}

/*
 * AND A DETECT REACHES NONE OF THEM.  With the scanner wrecked, unfitted and
 * the tank bone dry all at once, DETECT OBSTRUCTION still answers.  That
 * settles a point where this game's manual and this game disagree: the DETECT
 * forms are not scanner statements at all, they are a one-square feel ahead
 * that costs four cycles and works on a wreck.
 */
static void test_a_detect_works_with_no_scanner_and_no_fuel(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *scanner = stage_sweeper(&simulation, program,
                                          sizeof(program));

    simulation.field.cell[20][21] = OMEGA_TR_EDGE;
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] =
        OMEGA_CCL_DAMAGE_MAX;
    scanner->vm.parts[OMEGA_CCL_PART_SCANNER] = 0;
    scanner->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] = 0;

    omega_detscn(&simulation, scanner);

    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_TYPE] ==
           OMEGA_TT_WALL);
    assert(scanner->vm.system_variables[15] == 1);
    assert(scanner->vm.system_variables[14] == 20);
    assert(scanner->vm.system_variables[13] == 21);
    assert(scanner->vm.cooldown == OMEGA_CCL_CY_DETECT);
}

/*
 * WHICH HEADING EACH DETECT FORM TAKES, and the register tnkrot() writes on
 * the way.  All three share one answer block, so only the heading tells them
 * apart: AT <n> takes an operand, AT TANK DIRECTION the hull (register 19),
 * AT SCANNER DIRECTION the scanner head (register 1).  A wall is put one
 * square along each of the three so that each form can only find its own.
 *
 * R_DRAWDIR is the side effect worth having: doscan calls tnkrot() on every
 * sweep and tnkrot ends `INVSet(tank, 62, dir)' outside its drawing guard, so
 * a DETECT AT <n> swings the drawn turret to the operand heading while
 * leaving R_SCANDIR exactly where it was.
 */
static void test_the_three_detect_forms_take_three_different_headings(void)
{
    const uint8_t program[] = {OMEGA_CCL_WEST};
    OmegaSimulation simulation;
    OmegaSimTank *scanner = stage_sweeper(&simulation, program,
                                          sizeof(program));

    scanner->vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] =
        OMEGA_CCL_SOUTH;
    /* East: the scanner head.  South: the hull.  West: the operand. */
    simulation.field.cell[20][21] = OMEGA_TR_EDGE;
    simulation.field.cell[21][20] = 44;              /* water, class 2 */
    simulation.field.cell[20][19] = OMEGA_TR_BLAST;  /* debris, class 3 */

    omega_detscn(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_TYPE] ==
           OMEGA_TT_WALL);
    assert(scanner->vm.system_variables[13] == 21);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_DRAW_DIR] ==
           OMEGA_CCL_EAST);

    omega_dettnk(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_TYPE] ==
           OMEGA_TT_WATER);
    assert(scanner->vm.system_variables[14] == 21);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_DRAW_DIR] ==
           OMEGA_CCL_SOUTH);

    scanner->vm.pc = 0;
    assert(omega_detobs(&simulation, scanner) == OMEGA_CCL_OK);
    assert(scanner->vm.pc == 1);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_TYPE] ==
           OMEGA_TT_DEBRIS);
    assert(scanner->vm.system_variables[13] == 19);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_DRAW_DIR] ==
           OMEGA_CCL_WEST);
    /* And none of the three touched the scanner head itself. */
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_EAST);

    /*
     * A DETECT uses ANGLE ROW 0, and only a diagonal can show it: row 0 going
     * north-east is the three squares (19, 21), (18, 22) and (17, 23), while
     * row 1 -- the narrowest scanner fan -- opens sideways instead and its
     * first three rays stop at (18, 22).  Along the four straight headings the
     * two rows are identical for three rays, which is why the straight cases
     * above cannot tell them apart.
     */
    scanner = stage_sweeper(&simulation, program, sizeof(program));
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] =
        OMEGA_CCL_NORTHEAST;
    simulation.field.cell[17][23] = OMEGA_TR_EDGE;
    omega_detscn(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_TYPE] ==
           OMEGA_TT_WALL);
    assert(scanner->vm.system_variables[15] == 3);
    assert(scanner->vm.system_variables[14] == 17);
    assert(scanner->vm.system_variables[13] == 23);

    /* Running off the end of the program is the host error only AT <n> can
       reach, and it happens after the block has been cleared. */
    scanner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_TYPE] = 77;
    scanner->vm.pc = (uint16_t)sizeof(program);
    assert(omega_detobs(&simulation, scanner) == OMEGA_CCL_PROGRAM_OVERRUN);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_TYPE] == 0);
}

/*
 * WHICH OF REGISTERS 2 AND 3 IS WHICH, which is the question the ST source's
 * local names get backwards.  Register 3 is the ANGLE CODE and picks one of
 * five fan shapes; register 2 is the RANGE and is the number of rays walked.
 * The two are not interchangeable, and this is what says so: a wall at
 * (18, 22) is two rows off the line of sight, so it is inside the WIDE fan's
 * second ray and outside the narrow fan altogether.
 *
 *   angle 4, range 3  -- the 90-degree fan, three rays: found.
 *   angle 1, range 3  -- the narrow fan, three rays: the rays are the three
 *                        single squares straight ahead, so nothing.
 *   angle 3, range 4  -- the two values swapped: still nothing, because the
 *                        60-degree fan's second ray is (20, 22)-(21, 22).
 */
static void test_the_angle_picks_the_fan_and_the_range_counts_the_rays(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *scanner;

    scanner = stage_sweeper(&simulation, program, sizeof(program));
    simulation.field.cell[18][22] = OMEGA_TR_EDGE;
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] = 4;
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_RANGE] = 3;
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] ==
           OMEGA_TT_WALL);
    assert(scanner->vm.system_variables[6] == 18);
    assert(scanner->vm.system_variables[5] == 22);

    scanner = stage_sweeper(&simulation, program, sizeof(program));
    simulation.field.cell[18][22] = OMEGA_TR_EDGE;
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] = 1;
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_RANGE] = 3;
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] == 0);

    scanner = stage_sweeper(&simulation, program, sizeof(program));
    simulation.field.cell[18][22] = OMEGA_TR_EDGE;
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] = 3;
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_RANGE] = 4;
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] == 0);

    /* And the count really is a count: ray k of the narrow fan going east
       covers column 20 + k, so a range of two stops one square short. */
    scanner = stage_sweeper(&simulation, program, sizeof(program));
    simulation.field.cell[20][23] = OMEGA_TR_EDGE;
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_RANGE] = 2;
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] == 0);
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_RANGE] = 3;
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] ==
           OMEGA_TT_WALL);
}

/*
 * THE SHIELD HALVES THE RAY COUNT AND A DIAGONAL DOUBLES IT, in that order,
 * so a shielded tank facing a diagonal gets its whole range back.
 *
 * The halving is watched going EAST, where ray 11 is the first to reach
 * column 31: a range of 20 reaches it, the same range behind a raised shield
 * does not.  The doubling is watched going NORTH-EAST with a range of FOUR,
 * where the square (15, 24) is first touched by ray 8 -- so it is found only
 * because the diagonal doubled four rays into eight.
 */
static void test_the_shield_halves_the_rays_and_a_diagonal_doubles_them(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *scanner;

    scanner = stage_sweeper(&simulation, program, sizeof(program));
    simulation.field.cell[20][31] = OMEGA_TR_EDGE;
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] ==
           OMEGA_TT_WALL);
    assert(scanner->vm.system_variables[5] == 31);

    scanner->vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] = 1;
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] == 0);

    scanner = stage_sweeper(&simulation, program, sizeof(program));
    simulation.field.cell[15][24] = OMEGA_TR_EDGE;
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] =
        OMEGA_CCL_NORTHEAST;
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_RANGE] = 4;
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] ==
           OMEGA_TT_WALL);
    assert(scanner->vm.system_variables[6] == 15);
    assert(scanner->vm.system_variables[5] == 24);

    /* Shield up as well: halved to two and doubled to four, so ray 8 is
       out of reach again. */
    scanner->vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] = 1;
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] == 0);
}

/*
 * WHAT EACH KIND ACCEPTS, read off one square at a time.  The thresholds are
 * different and the ordering of terrtyp[]'s classes is what makes them
 * different: a SCAN FOR CLOSEST OBJECT takes TT_DEBRIS and up, so it walks
 * straight through water, while every DETECT OBSTRUCTION takes TT_WATER and
 * up, so water obstructs a tank that neither sight nor a shell cares about.
 * A SCAN FOR ENEMY TANK takes no terrain at all, at any class.
 */
static void test_the_three_kinds_have_three_different_terrain_thresholds(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *scanner = stage_sweeper(&simulation, program,
                                          sizeof(program));

    /* Water one square ahead, a wall three squares ahead. */
    simulation.field.cell[20][21] = 44;
    simulation.field.cell[20][23] = OMEGA_TR_EDGE;
    assert(omega_terrtyp(44) == OMEGA_TT_WATER);

    omega_detscn(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_TYPE] ==
           OMEGA_TT_WATER);
    assert(scanner->vm.system_variables[13] == 21);

    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] ==
           OMEGA_TT_WALL);
    assert(scanner->vm.system_variables[5] == 23);

    omega_scnenm(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] == 0);

    /* TT_DEBRIS is the object threshold exactly: a wreck answers, ground
       does not. */
    scanner = stage_sweeper(&simulation, program, sizeof(program));
    simulation.field.cell[20][22] = OMEGA_TR_BLAST;
    assert(omega_terrtyp(OMEGA_TR_BLAST) == OMEGA_TT_DEBRIS);
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] ==
           OMEGA_TT_DEBRIS);
}

/*
 * A FOUND TANK, and the two different ways the two kinds report one.  A SCAN
 * puts FT_TANK plus the tank's own number in its type register -- so the
 * number survives in FT_WHO and a reader can tell which tank it was -- while
 * an OBSTRUCTION scan puts the flat OB_TANK, 7, one past TT_WALL, because all
 * it is answering is "something is in the way".
 *
 * The square, the distance and the row/column order come with it: the
 * distance is the SQUARE COUNT, max(|dy|, |dx|), not a diagonal, and the row
 * goes in lastreg - 2 with the column below it in lastreg - 3.
 */
static void test_a_scan_names_the_tank_and_a_detect_just_says_tank(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *scanner = stage_sweeper(&simulation, program,
                                          sizeof(program));

    park(&simulation, &simulation.tanks[1], 20, 23, 0);

    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] ==
           (OMEGA_FT_TANK | 1));
    assert((scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] &
            OMEGA_FT_WHO) == 1);
    assert(scanner->vm.system_variables[7] == 3);
    assert(scanner->vm.system_variables[6] == 20);
    assert(scanner->vm.system_variables[5] == 23);

    omega_detscn(&simulation, scanner);
    /* 7 by its literal value: one past TT_WALL, and not a terrain class at
       all, which is the whole point of OB_TANK. */
    assert(OMEGA_OB_TANK == 7 && OMEGA_OB_TANK == OMEGA_TT_WALL + 1);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_TYPE] == 7);
    assert(scanner->vm.system_variables[15] == 3);
    assert(scanner->vm.system_variables[14] == 20);
    assert(scanner->vm.system_variables[13] == 23);

    /* Off the straight line, so the distance is the larger of the two legs
       and not their sum: ray 7 of the narrow fan reaches (19, 27). */
    scanner = stage_sweeper(&simulation, program, sizeof(program));
    park(&simulation, &simulation.tanks[1], 19, 27, 0);
    omega_scnenm(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] ==
           (OMEGA_FT_TANK | 1));
    assert(scanner->vm.system_variables[11] == 7);
    assert(scanner->vm.system_variables[10] == 19);
    assert(scanner->vm.system_variables[9] == 27);
}

/*
 * WHICH TANKS COUNT.  The scanning tank is never its own answer, a team-mate
 * is invisible to a SCAN but not to a DETECT -- an ally still blocks the road
 * -- and a tank with no team at all treats everyone as fair game, because the
 * guard is `!simcpu.tkteams[simcur]' on the SCANNER and not on the target.
 */
static void test_a_scan_skips_a_team_mate_and_a_detect_does_not(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *scanner = stage_sweeper(&simulation, program,
                                          sizeof(program));

    park(&simulation, &simulation.tanks[1], 20, 23, 0);

    /* No teams: found. */
    omega_scnenm(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] ==
           (OMEGA_FT_TANK | 1));

    /* Both on team 1: not found by a SCAN. */
    omega_simulation_set_tank_team(&simulation, scanner, OMEGA_SIM_TEAM_1);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[1],
                                   OMEGA_SIM_TEAM_1);
    omega_scnenm(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] == 0);
    /* But a DETECT still reports it: an ally is still in the way. */
    omega_detscn(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_TYPE] ==
           OMEGA_OB_TANK);

    /* The other team: found again. */
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[1],
                                   OMEGA_SIM_TEAM_2);
    omega_scnenm(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] ==
           (OMEGA_FT_TANK | 1));

    /*
     * A SQUARE WHOSE OCCUPANCY BIT OUTLIVES ITS TANK answers nothing at all.
     * tnkhere() skips a tank whose R_ISDEAD is NEGATIVE, so a DEAD_GONE tank
     * still carries FM_TANK until explode()/fldset() take the bit away -- and
     * because FM_TANK is tested first and the terrain under it is never read,
     * the wall code written under this one is invisible too.
     */
    scanner = stage_sweeper(&simulation, program, sizeof(program));
    park(&simulation, &simulation.tanks[1], 20, 23, OMEGA_TR_EDGE);
    simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] =
        (uint8_t)OMEGA_CCL_DEAD_GONE;
    assert((simulation.field.cell[20][23] & OMEGA_FM_TANK) != 0);
    assert(omega_tnkhere(&simulation, 20, 23) == -1);
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] == 0);

    /*
     * AND THE SCANNER IS NEVER ITS OWN ANSWER, which is reachable because
     * fldclip() can pull a ray back onto the square it started from: a tank
     * in column 0 looking WEST has its first ray clamped to its own square.
     * tnkhere() answers the scanner itself there and `t != simcur' drops it,
     * so nothing is found; without that test the tank would report itself as
     * FT_TANK | 0 and stop the sweep on the spot.
     */
    scanner = stage_sweeper(&simulation, program, sizeof(program));
    park(&simulation, scanner, 20, 0, 0);
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] =
        OMEGA_CCL_WEST;
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] == 0);
}

/*
 * SIGHT IS ASKED FOR TWO OF THE SIX KINDS ONLY: SCAN FOR ENEMY TANK and SCAN
 * FOR ENEMY HQ.  Trees between the two tanks stop an enemy scan dead, while
 * the same trees are themselves what a SCAN FOR CLOSEST OBJECT reports, and a
 * DETECT reports them too -- neither of those calls cansee() at all.
 *
 * Note what the ray does NOT do: terrain never stops the sweep for an enemy
 * scan, so the ray walks through the trees and reaches the tank; it is
 * cansee() alone that refuses.
 */
static void test_only_the_two_enemy_scans_ask_for_a_sight_line(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *scanner = stage_sweeper(&simulation, program,
                                          sizeof(program));

    park(&simulation, &simulation.tanks[1], 20, 23, 0);
    simulation.field.cell[20][22] = 54;
    assert(omega_terrtyp(54) == OMEGA_TT_TREES);

    omega_scnenm(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] == 0);

    /* The trees themselves answer the other two. */
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] ==
           OMEGA_TT_TREES);
    assert(scanner->vm.system_variables[5] == 22);
    omega_detscn(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_TYPE] ==
           OMEGA_TT_TREES);

    /* Clear the line and the enemy scan finds the tank behind them. */
    simulation.field.cell[20][22] = 0;
    omega_scnenm(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] ==
           (OMEGA_FT_TANK | 1));
}

/*
 * SCAN FOR ENEMY HQ, which is the one kind that tests a RAW terrain code and
 * not a class.  Both TR_HQ (class TT_HOUSE) and TR_HQRUIN (class TT_DEBRIS)
 * are answers for the other kinds, so only the equality on 83 tells a
 * standing headquarters from a shelled one.  A tank with a team
 * must find the OTHER team's, which `2 - TEAMOF(simcur)' picks out of the two
 * start squares.  A cybertank parked on top of a headquarters hides it
 * completely, because a square carrying FM_TANK never has its terrain read.
 */
static void test_the_hq_scan_wants_the_enemy_square_and_a_sight_line(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *scanner;

    /* No team: any standing headquarters, and nothing else. */
    scanner = stage_sweeper(&simulation, program, sizeof(program));
    simulation.field.cell[20][23] = OMEGA_TR_HQ;
    omega_scnehq(&simulation, scanner);
    assert(scanner->vm.system_variables[44] == 3);
    assert(scanner->vm.system_variables[43] == 20);
    assert(scanner->vm.system_variables[42] == 23);
    /* And still nothing in 45, on the found path as well as the empty one. */
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_RANDOM_NUMBER] == 0);

    /* A shelled headquarters is not one: the test is `t == 83' on the raw
       code.  Its class is TT_DEBRIS, so a CLOSEST OBJECT scan still reports
       the same square -- which is what shows the HQ kind is not reading the
       class at all. */
    simulation.field.cell[20][23] = OMEGA_TR_HQRUIN;
    assert(omega_terrtyp(OMEGA_TR_HQRUIN) == OMEGA_TT_DEBRIS);
    assert(omega_terrtyp(OMEGA_TR_HQ) == OMEGA_TT_HOUSE);
    omega_scnehq(&simulation, scanner);
    assert(scanner->vm.system_variables[44] == 0);
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] ==
           OMEGA_TT_DEBRIS);

    /*
     * A DIFFERENT building, code 65, shares TR_HQ's class exactly -- both are
     * TT_HOUSE -- and the HQ scan ignores it while a CLOSEST OBJECT scan
     * reports it.  That is the other half of "the raw code, not the class".
     */
    simulation.field.cell[20][23] = 65;
    assert(omega_terrtyp(65) == OMEGA_TT_HOUSE);
    omega_scnehq(&simulation, scanner);
    assert(scanner->vm.system_variables[44] == 0);
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] ==
           OMEGA_TT_HOUSE);

    /* Team 1 looks at start square 1, team 2 at start square 0. */
    scanner = stage_sweeper(&simulation, program, sizeof(program));
    simulation.field.cell[20][23] = OMEGA_TR_HQ;
    omega_simulation_set_tank_team(&simulation, scanner, OMEGA_SIM_TEAM_1);
    omega_simulation_set_start_square(&simulation, 0, 20, 23);
    omega_scnehq(&simulation, scanner);
    assert(scanner->vm.system_variables[44] == 0);
    omega_simulation_set_start_square(&simulation, 1, 20, 23);
    omega_scnehq(&simulation, scanner);
    assert(scanner->vm.system_variables[44] == 3);

    /* Trees in the way: the square is right but the sight line is not. */
    simulation.field.cell[20][22] = 54;
    omega_scnehq(&simulation, scanner);
    assert(scanner->vm.system_variables[44] == 0);
    simulation.field.cell[20][22] = 0;

    /* A tank standing on it hides it. */
    park(&simulation, &simulation.tanks[1], 20, 23, OMEGA_TR_HQ);
    omega_scnehq(&simulation, scanner);
    assert(scanner->vm.system_variables[44] == 0);
}

/*
 * THE FIRST SQUARE THAT ANSWERS ENDS THE WHOLE SWEEP, not just the ray it is
 * on, and simstat.delrow/delcol take the relative square -- but only for the
 * tank the display is following and only for a SCAN.  A DETECT never scrolls
 * the view, which is the other half of the `what < SK_OBSDIR' test at the top
 * of the engine.
 */
static void test_the_nearest_answer_wins_and_only_a_scan_scrolls_the_view(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *scanner = stage_sweeper(&simulation, program,
                                          sizeof(program));

    simulation.field.cell[20][22] = OMEGA_TR_BLAST;
    simulation.field.cell[20][23] = OMEGA_TR_EDGE;

    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] ==
           OMEGA_TT_DEBRIS);
    assert(scanner->vm.system_variables[5] == 22);
    assert(simulation.del_row == 0 && simulation.del_col == 2);

    /* A DETECT finds the same square and leaves the view alone -- it does not
       even clear it. */
    simulation.del_row = 9;
    simulation.del_col = 9;
    omega_detscn(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_TYPE] ==
           OMEGA_TT_DEBRIS);
    assert(simulation.del_row == 9 && simulation.del_col == 9);

    /* Nor does a scan by a tank the display is NOT following. */
    simulation.curtank = 2;
    simulation.del_row = 9;
    simulation.del_col = 9;
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] ==
           OMEGA_TT_DEBRIS);
    assert(simulation.del_row == 9 && simulation.del_col == 9);

    /* A scan that finds nothing still zeroes them for the followed tank. */
    simulation.curtank = 0;
    simulation.field.cell[20][22] = 0;
    simulation.field.cell[20][23] = 0;
    simulation.del_row = 9;
    simulation.del_col = 9;
    omega_scnobj(&simulation, scanner);
    assert(simulation.del_row == 0 && simulation.del_col == 0);
}

/*
 * WHEN THE SWEEP GIVES UP.  After every ray the engine asks whether BOTH ends
 * have run off the same edge -- both rows 0, both columns 0, or both at
 * MAPLAST -- and stops if they have, however many rays the range still allows.
 *
 * A tank one row from the top scanning NORTH hits that on its very first ray:
 * both ends clip to row 0, so the sweep ends there.  The wreck at (0, 19) is
 * inside ray 4 of the same fan and is never seen, which is what makes this
 * observable at all -- take the test out and ray 4 finds it.
 */
static void test_the_sweep_stops_when_both_ends_leave_the_map(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *scanner = stage_sweeper(&simulation, program,
                                          sizeof(program));

    park(&simulation, scanner, 1, 20, 0);
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] =
        OMEGA_CCL_NORTH;
    simulation.field.cell[0][19] = OMEGA_TR_BLAST;

    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] == 0);

    /* The same wreck IS found from three rows further down, which is what
       shows the fan reaches it: ray 4 is the first to spread sideways, and
       from row 4 it lands on row 0 without any earlier ray having put BOTH
       ends there. */
    scanner = stage_sweeper(&simulation, program, sizeof(program));
    park(&simulation, scanner, 4, 20, 0);
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] =
        OMEGA_CCL_NORTH;
    simulation.field.cell[0][19] = OMEGA_TR_BLAST;
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] ==
           OMEGA_TT_DEBRIS);
    assert(scanner->vm.system_variables[6] == 0);
    assert(scanner->vm.system_variables[5] == 19);

    /*
     * THE WALK DOES NOT STOP WHEN THE ROW ARRIVES.  Ray 4 of the narrow fan
     * going north is a HORIZONTAL segment -- (-4, -1) to (-4, +1) -- so its
     * row has already arrived on the very first square and only the column
     * still has to run.  The wreck at the far END of that segment is what
     * says the walk keeps going: `else if (c == c2) break' and not a plain
     * `else break'.  The distance is the row leg, four, not the column's one.
     */
    scanner = stage_sweeper(&simulation, program, sizeof(program));
    park(&simulation, scanner, 4, 20, 0);
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] =
        OMEGA_CCL_NORTH;
    simulation.field.cell[0][21] = OMEGA_TR_BLAST;
    omega_scnobj(&simulation, scanner);
    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] ==
           OMEGA_TT_DEBRIS);
    assert(scanner->vm.system_variables[7] == 4);
    assert(scanner->vm.system_variables[6] == 0);
    assert(scanner->vm.system_variables[5] == 21);
}

/*
 * THE RAY STREAM RESTARTS FOUR BYTES IN, not at its beginning.  A record whose
 * first byte is 0x8n sends the cursor to `base + n', and the shipped
 * SCANTBL.DAT uses exactly two of the sixteen: 0x80 for the fans whose whole
 * stream repeats, and 0x84 -- skip the first record -- for every heading of
 * the 45-degree and 60-degree fans and for the four diagonals of the narrow
 * one.
 *
 * The 45-degree fan going east is the cheapest place to watch it: it restarts
 * at ray 4, and with `base' instead of `base + 4' that ray re-applies the
 * opening record and the fan climbs one row slower from there on.  The wall at
 * (18, 24) is inside ray 4 of the real stream and outside every ray of the
 * broken one.
 */
static void test_the_ray_stream_restarts_four_bytes_in(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *scanner = stage_sweeper(&simulation, program,
                                          sizeof(program));

    scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] = 2;
    scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_RANGE] = 8;
    simulation.field.cell[18][24] = OMEGA_TR_EDGE;

    omega_scnobj(&simulation, scanner);

    assert(scanner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] ==
           OMEGA_TT_WALL);
    assert(scanner->vm.system_variables[7] == 4);
    assert(scanner->vm.system_variables[6] == 18);
    assert(scanner->vm.system_variables[5] == 24);

    /* And the marker is an equality on the whole high nibble: 0x84 is a
       restart, and the two the file uses are the only ones it uses. */
    assert((0x84 & 240) == 128 && (0x84 & 15) == 4);
}

/*
 * THE SIX SLOTS, run the way the game runs them: one opcode byte out of the
 * tank's own program, through the scheduler's optab.  The slot numbers are
 * the ones read out of the DATA resource's optab[] -- 10, 13, 20, 36, 37 and
 * 58 -- and the only one that takes an operand is DETECT OBSTRUCTION AT <n>,
 * which is why five of the six leave the program counter at one.
 */
static void test_the_six_scan_slots_run_from_the_opcode_stream(void)
{
    static const uint8_t slots[] = {0x0a, 0x0d, 0x14, 0x24, 0x25, 0x3a};
    static const uint8_t modes[] = {
        OMEGA_SK_OBSDIR, OMEGA_SK_HQ, OMEGA_SK_OBJECT,
        OMEGA_SK_OBSTANK, OMEGA_SK_OBSSCAN, OMEGA_SK_ENEMY
    };
    size_t which;

    for (which = 0; which < sizeof(slots) / sizeof(slots[0]); ++which) {
        uint8_t program[2];
        OmegaSimulation simulation;
        OmegaSimTank *scanner;

        program[0] = slots[which];
        program[1] = OMEGA_CCL_EAST; /* AT <n>'s operand; the other five take
                                        none and never read it. */
        scanner = stage_sweeper(&simulation, program, sizeof(program));
        simulation.tanks[1].vm.cooldown = 200;
        simulation.tanks[2].vm.cooldown = 200;
        scanner->vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] =
            OMEGA_CCL_EAST;

        assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);

        assert(scanner->vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] ==
               modes[which]);
        assert(scanner->vm.cooldown == (modes[which] >= OMEGA_SK_OBSDIR
                                            ? OMEGA_CCL_CY_DETECT
                                            : OMEGA_CCL_CY_SCAN));
        assert(scanner->vm.pc == (slots[which] == 0x0a ? 2u : 1u));
    }
}

/*
 * memchr() -- recon/omega/mem.c, Macintosh 0x15036, jump-table entry 369.
 *
 * THE TRAP in endbatl(), pinned on its own.  Origin's library does not have
 * the C standard's memchr: it takes (pointer, LENGTH, value), not
 * (pointer, value, length), and it answers an INDEX, or the length itself
 * when the value is not there.  A reconstruction written against <string.h>
 * compiles, runs, and ranks every tank wrongly, so this is tested before
 * anything that depends on it.
 */
static void test_memchr_answers_an_index_and_not_a_pointer(void)
{
    static const uint8_t roll[] = {3, 1, 4, 1, 5};

    /* The answer is a position in the array, counted from zero. */
    assert(omega_memchr(roll, 5, 3) == 0);
    assert(omega_memchr(roll, 5, 4) == 2);
    assert(omega_memchr(roll, 5, 5) == 4);
    /* The FIRST match, because the walk stops at it (0x15058, `cmpb'). */
    assert(omega_memchr(roll, 5, 1) == 1);

    /* Absent: the answer is the LENGTH.  This is the case endbatl() turns
       into "this tank never died, so it finished first". */
    assert(omega_memchr(roll, 5, 9) == 5);

    /* And the length really bounds the search: 5 is in the array but not in
       its first four bytes, so the answer is 4 -- the length -- and not the
       index 4 that a longer search would have found. */
    assert(omega_memchr(roll, 4, 5) == 4);
    assert(omega_memchr(roll, 3, 1) == 1);

    /* n <= 0 answers 0 without reading the pointer at all: the test at
       0x15050 is a SIGNED `cmpw %d6,%d5 / bge' made before the first load.
       This is what a battle nobody died in hands it. */
    assert(omega_memchr(NULL, 0, 7) == 0);
    assert(omega_memchr(NULL, -1, 7) == 0);
}

/*
 * THE WIN -- endbatl()'s first pass, 0x2D578..0x2D5E6.  Three separate tests
 * guard it in the image and all three are isolated here: a tank collects an
 * R_WINS only when it is still standing (R_ISDEAD clear, 0x2D58E), still has
 * fuel (R_FUELLEVEL non-zero, 0x2D5A0) AND its own side still has a tank
 * alive (simstat.tmlive[TEAMOF(i)] non-zero, 0x2D5C2).
 */
static void test_a_win_needs_standing_fuelled_and_a_side_still_alive(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;

    (void)stage_roster(&simulation, program, sizeof(program), 4, 0);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[0],
                                   OMEGA_SIM_TEAM_1);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[1],
                                   OMEGA_SIM_TEAM_1);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[2],
                                   OMEGA_SIM_TEAM_1);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[3],
                                   OMEGA_SIM_TEAM_2);

    /*
     * Tank 1 is a wreck.  DEAD_GONE is -1 and INVGet sign-extends, so the
     * `tstw / bne' at 0x2D58E sees it exactly as it would see DEAD_HIT.
     */
    simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] =
        (uint8_t)OMEGA_CCL_DEAD_GONE;
    /* Tank 2 is still standing but ran dry, which usefuel() does without
       touching R_ISDEAD at all -- so this is the guard that catches it. */
    simulation.tanks[2].vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] = 0;
    /* Tank 3 is untouched; its whole SIDE is gone. */
    simulation.team_live[OMEGA_SIM_TEAM_2] = 0;

    omega_endbatl(&simulation);

    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_WINS) == 1);
    assert(omega_invget(&simulation, 1, OMEGA_CCL_SYS_WINS) == 0);
    assert(omega_invget(&simulation, 2, OMEGA_CCL_SYS_WINS) == 0);
    assert(omega_invget(&simulation, 3, OMEGA_CCL_SYS_WINS) == 0);
}

/*
 * A STALEMATE PAYS NOBODY -- the guard at 0x2D56E, `cmpiw #5120,%a5@(-846)
 * / bgew', which is the SAME word and the SAME literal simover() tests at
 * 0x2D548.  So the number that ends a battle for want of anything happening
 * is the number that refuses to pay for it, and the boundary is shared.
 *
 * The ranking pass is OUTSIDE the guard, so a draw is still ranked and still
 * counted as a battle fought.
 */
static void test_a_stalemate_pays_nobody_but_is_still_ranked(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;

    (void)stage_roster(&simulation, program, sizeof(program), 2, 0);

    /* One pass short of the limit is not a draw. */
    simulation.stall_time = OMEGA_STALL_MAX - 1;
    omega_endbatl(&simulation);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_WINS) == 1);
    assert(omega_invget(&simulation, 1, OMEGA_CCL_SYS_WINS) == 1);

    /* At the limit exactly, nobody is paid. */
    omega_invset(&simulation, 0, OMEGA_CCL_SYS_WINS, 0);
    omega_invset(&simulation, 1, OMEGA_CCL_SYS_WINS, 0);
    simulation.stall_time = OMEGA_STALL_MAX;
    omega_endbatl(&simulation);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_WINS) == 0);
    assert(omega_invget(&simulation, 1, OMEGA_CCL_SYS_WINS) == 0);

    /* Both battles were ranked all the same: nobody died in either, so both
       tanks finished first both times, and both battles were counted. */
    assert(simulation.tkranks[0][0] == 2 && simulation.tkranks[1][0] == 2);
    assert(simulation.numbatl == 2);
}

/*
 * THE PLACE -- endbatl()'s second pass, 0x2D5FE..0x2D662.  killist[] is the
 * roll of the dead in the order they died and its length is
 * numtank - numlive; memchr() says where a tank is in it.
 *
 * A tank that is NOT in the roll survived and finished FIRST, place 0
 * (0x2D62C, `clrw %fp@(-4)' when memchr ran off the end).  The tank that
 * died j-th finished numtank - j - 1, so the FIRST to die comes LAST.
 */
static void test_the_kill_roll_becomes_finishing_places(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    size_t i;

    (void)stage_roster(&simulation, program, sizeof(program), 4, 0);

    /* Three of the four died, in the order 2, 0, 3; tank 1 is the one left
       standing.  simkill()/usefuel() write exactly this, at slot
       numtank - numlive, and their own tests pin that; here the roll is set
       by hand so that the ORDER is the only thing under test. */
    simulation.killist[0] = 2;
    simulation.killist[1] = 0;
    simulation.killist[2] = 3;
    simulation.live_count = 1;
    for (i = 0; i < 4; ++i) {
        if (i != 1) {
            simulation.tanks[i].vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] =
                (uint8_t)OMEGA_CCL_DEAD_GONE;
        }
    }

    omega_endbatl(&simulation);

    assert(simulation.tkranks[1][0] == 1); /* survived      -> first  */
    assert(simulation.tkranks[0][2] == 1); /* died second   -> third  */
    assert(simulation.tkranks[3][1] == 1); /* died third    -> second */
    assert(simulation.tkranks[2][3] == 1); /* died FIRST    -> last   */

    /* Exactly one cell per tank, and nothing in any other column. */
    for (i = 0; i < 4; ++i) {
        size_t n;
        unsigned total = 0;

        for (n = 0; n < OMEGA_SIM_PLACES; ++n) {
            total += simulation.tkranks[i][n];
        }
        assert(total == 1);
    }

    /* And only the survivor was paid. */
    assert(omega_invget(&simulation, 1, OMEGA_CCL_SYS_WINS) == 1);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_WINS) == 0);
    assert(omega_invget(&simulation, 2, OMEGA_CCL_SYS_WINS) == 0);
    assert(omega_invget(&simulation, 3, OMEGA_CCL_SYS_WINS) == 0);
}

/*
 * THE CAP AT SIX -- `min(6, numtank - n - 1)' at 0x2D640, jump-table entry
 * 362 (0x14DA0) with #6 pushed last and so the left argument.  tkranks[] has
 * seven columns, the seven prnsim.c prints as "1 2 3 4 5 6 7", so everybody
 * who finished worse than seventh is counted in the seventh.
 *
 * Ten tanks that died in roster order is the only shape that shows it: the
 * first FOUR to die all share the last column.
 */
static void test_the_seventh_place_catches_everybody_past_it(void)
{
    const uint8_t program[] = {0x33};
    /* Place by tank: min(6, 10 - j - 1) for the tank that died j-th. */
    static const uint8_t expected[10] = {6, 6, 6, 6, 5, 4, 3, 2, 1, 0};
    OmegaSimulation simulation;
    size_t i;

    (void)stage_roster(&simulation, program, sizeof(program), 10, 0);
    for (i = 0; i < 10; ++i) {
        simulation.killist[i] = (uint8_t)i;
        simulation.tanks[i].vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] =
            (uint8_t)OMEGA_CCL_DEAD_GONE;
    }
    simulation.live_count = 0;

    omega_endbatl(&simulation);

    for (i = 0; i < 10; ++i) {
        size_t n;

        for (n = 0; n < OMEGA_SIM_PLACES; ++n) {
            assert(simulation.tkranks[i][n] == (n == expected[i] ? 1 : 0));
        }
    }
    /* Nobody survived, so nobody was paid even without a stalemate. */
    for (i = 0; i < 10; ++i) {
        assert(omega_invget(&simulation, (int16_t)i, OMEGA_CCL_SYS_WINS) == 0);
    }
}

/*
 * R_WINS IS REGISTER 40 and the write goes THROUGH INVSet, so a victory
 * count is clamped to 0..100 like a damage register.  The literal 40 is
 * pushed twice in endbatl, at 0x2D5C6 into INVGet (jump-table entry 131,
 * 0x83AC) and at 0x2D5D8 into INVSet (entry 128, 0x8410); the register is
 * read and written by RAW INDEX here so that renaming the constant cannot
 * hide a move.
 *
 * numbatl is simcpu + 2 (A5 -2174) and a BYTE bumped with `addqb' at
 * 0x2D672, so it wraps at 256 -- which is why prnsim.c prints it masked.
 */
static void test_r_wins_is_register_forty_and_invset_clamps_it(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;

    assert(OMEGA_CCL_SYS_WINS == 40);

    (void)stage_roster(&simulation, program, sizeof(program), 1, 0);
    simulation.tanks[0].vm.system_variables[40] = 7;
    omega_endbatl(&simulation);
    assert(simulation.tanks[0].vm.system_variables[40] == 8);

    /* INVSet's clamp: a tank on 100 victories stays on 100.  Nothing here
       lifts the clamp, because the original does not. */
    simulation.tanks[0].vm.system_variables[40] = OMEGA_CCL_DAMAGE_MAX;
    omega_endbatl(&simulation);
    assert(simulation.tanks[0].vm.system_variables[40] == OMEGA_CCL_DAMAGE_MAX);

    /* Three battles so far, and the counter is a BYTE that wraps. */
    omega_endbatl(&simulation);
    assert(simulation.numbatl == 3);
    simulation.numbatl = 255;
    omega_endbatl(&simulation);
    assert(simulation.numbatl == 0);
}

/*
 * THE DRIVER -- simidle() (0x26D36), whose `jsr %pc@(0x2d56a)' at 0x26D5C is
 * the only call to endbatl() in the whole image.  One pass, then simover(),
 * and only on yes endbatl() and the battle counter:
 *
 *   0x26D4C  simexec()
 *   0x26D52  simover()
 *   0x26D5C  endbatl()
 *   0x26D60  batlcur = batlcur < 99 ? batlcur + 1 : 0
 *
 * The order matters: the tank that dies during the pass is booked out by the
 * sweep at the END of that pass, which is what makes simover() answer yes on
 * the very call that killed it.
 */
static void test_the_driver_scores_the_battle_simover_calls_over(void)
{
    const uint8_t program[] = {0x33, 0x33, 0x33, 0x33,
                               0x33, 0x33, 0x33, 0x33};
    OmegaSimulation simulation;
    bool over = true;

    (void)stage_roster(&simulation, program, sizeof(program), 2, 0);
    park(&simulation, &simulation.tanks[0], 10, 10, 0);
    park(&simulation, &simulation.tanks[1], 20, 20, 0);

    /* Two tanks alive in the pool: simover() says no, so nothing is scored
       and the battle counter does not move. */
    assert(omega_simidle(&simulation, &over) == OMEGA_CCL_OK);
    assert(!over);
    assert(simulation.numbatl == 0 && simulation.batlcur == 0);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_WINS) == 0);

    /* Tank 1 takes a fatal hit.  simkill() runs at the end of this pass and
       books it out, numlive drops to one, and simover() says yes. */
    simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] =
        (uint8_t)OMEGA_CCL_DEAD_HIT;
    assert(omega_simidle(&simulation, &over) == OMEGA_CCL_OK);
    assert(over);
    assert(simulation.live_count == 1 && simulation.killist[0] == 1);
    assert(simulation.numbatl == 1 && simulation.batlcur == 1);
    /* The survivor took the win and finished first; the wreck finished
       second, which with two tanks is also last. */
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_WINS) == 1);
    assert(omega_invget(&simulation, 1, OMEGA_CCL_SYS_WINS) == 0);
    assert(simulation.tkranks[0][0] == 1);
    assert(simulation.tkranks[1][1] == 1);

    /*
     * batlcur steps once a battle and wraps past 99 rather than growing.
     * With one tank left simover() is true on every call, so each further
     * call scores another battle -- which is also the original's behaviour:
     * endbatl() resets nothing, and rstbatl() (a seam here) is what would
     * set the next battle up.
     */
    simulation.batlcur = 98;
    assert(omega_simidle(&simulation, &over) == OMEGA_CCL_OK && over);
    assert(simulation.batlcur == 99 && simulation.numbatl == 2);
    assert(omega_simidle(&simulation, &over) == OMEGA_CCL_OK && over);
    assert(simulation.batlcur == 0 && simulation.numbatl == 3);
}

/* BEEP's and BREAK's two seams. */
static void count_beep(void *context)
{
    ++*(unsigned *)context;
}

typedef struct MenuTick {
    unsigned calls;
    int16_t menu;
    int16_t item;
    int16_t attribute;
} MenuTick;

static void record_menu_item(void *context, int16_t menu, int16_t item,
                             int16_t attribute)
{
    MenuTick *tick = context;

    ++tick->calls;
    tick->menu = menu;
    tick->item = item;
    tick->attribute = attribute;
}

/*
 * BEEP -- optab slot 106, Macintosh opbeep 0x2B1F2.  `moveb %a5@(-19304)'
 * (curtank, the tank the display follows) against `cmpw %a5@(-782)' (simcur,
 * the tank being run): ONLY the tank being watched is heard.  Nothing else
 * happens -- no cycle charge, no fuel, no register write -- so a BEEP from
 * an unwatched tank is indistinguishable from no statement at all.
 */
static void test_only_the_watched_tank_beeps(void)
{
    const uint8_t program[] = {0x6a};
    OmegaSimulation simulation;
    OmegaSimTank *second;
    unsigned beeps = 0;
    uint8_t fuel_before;
    uint8_t cooldown_before;

    second = stage_roster(&simulation, program, sizeof(program), 3, 1);
    omega_simulation_set_beep(&simulation, count_beep, &beeps);

    /* curtank starts at 0, so tank 1 is not being watched. */
    assert(simulation.curtank == 0);
    fuel_before = second->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL];
    cooldown_before = second->vm.cooldown;
    omega_opbeep(&simulation, second);
    assert(beeps == 0);
    assert(second->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] ==
           fuel_before);
    assert(second->vm.cooldown == cooldown_before);

    /* Tank 0 is, so it is heard. */
    omega_opbeep(&simulation, &simulation.tanks[0]);
    assert(beeps == 1);

    /* Follow tank 1 instead and the answer swaps over. */
    simulation.curtank = 1;
    omega_opbeep(&simulation, second);
    assert(beeps == 2);
    omega_opbeep(&simulation, &simulation.tanks[0]);
    assert(beeps == 2);
}

/*
 * BREAK -- optab slot 107, Macintosh opbreak 0x2B204.  The same `simcur ==
 * curtank' guard as BEEP and then `cmpiw #3,%a5@(-1750)': ONLY in SM_TEST,
 * the debugger's screen.  On the simulation and evaluation screens a tank's
 * own BREAK does nothing at all, which is what keeps a downloaded program
 * from stopping someone else's battle.
 *
 * What it then does is stop the run and tick the menu item that records it:
 * simstep = -1, simrun = 0, mnuitem(2, 6, 18).  The two flags are what
 * 0x27A1E reads back -- simstep IS the state of the Single Step item -- so
 * writing the flags and ticking the item are one act, and the test checks
 * them together.
 */
static void test_break_only_stops_a_watched_test_run(void)
{
    const uint8_t program[] = {0x6b};
    OmegaSimulation simulation;
    OmegaSimTank *second;
    MenuTick tick;

    /* The four literals BREAK and its guard carry, as the image pushes and
       compares them: `cmpiw #3,%a5@(-1750)' at 0x2B210 and `#18 / #6 / #2'
       at 0x2B222..0x2B22A.  Checked by value so that renaming the constants
       cannot hide a changed number. */
    assert(OMEGA_SM_TEST == 3 && OMEGA_SM_SIM == 1 && OMEGA_SM_EVAL == 2);
    assert(OMEGA_RS_MENU == 2 && OMEGA_DB_STEP == 6 && OMEGA_MA_CHECK == 18);

    memset(&tick, 0, sizeof(tick));
    second = stage_roster(&simulation, program, sizeof(program), 2, 1);
    omega_simulation_set_menu_item(&simulation, record_menu_item, &tick);
    simulation.simmode = OMEGA_SM_TEST;
    simulation.simrun = -1;
    simulation.simstep = 0;

    /* Not the watched tank: nothing moves. */
    omega_opbreak(&simulation, second);
    assert(simulation.simrun == -1 && simulation.simstep == 0);
    assert(tick.calls == 0);

    /* The watched tank, but the wrong screen: still nothing. */
    simulation.simmode = OMEGA_SM_SIM;
    omega_opbreak(&simulation, &simulation.tanks[0]);
    assert(simulation.simrun == -1 && simulation.simstep == 0);
    assert(tick.calls == 0);
    simulation.simmode = OMEGA_SM_EVAL;
    omega_opbreak(&simulation, &simulation.tanks[0]);
    assert(simulation.simrun == -1 && simulation.simstep == 0);
    assert(tick.calls == 0);

    /* The watched tank on the test screen: the run stops. */
    simulation.simmode = OMEGA_SM_TEST;
    omega_opbreak(&simulation, &simulation.tanks[0]);
    assert(simulation.simstep == -1 && simulation.simrun == 0);
    assert(tick.calls == 1 && tick.menu == OMEGA_RS_MENU &&
           tick.item == OMEGA_DB_STEP && tick.attribute == OMEGA_MA_CHECK);
}

/*
 * The two statements through the scheduler, so the optab slots themselves are
 * exercised and not only the handlers.  The pass must come back OK: an
 * unimplemented slot would stop it.
 */
static void test_beep_and_break_are_optab_slots_106_and_107(void)
{
    const uint8_t program[] = {0x6a, 0x6b, 0x33};
    OmegaSimulation simulation;
    unsigned beeps = 0;
    MenuTick tick;

    memset(&tick, 0, sizeof(tick));
    (void)stage_roster(&simulation, program, sizeof(program), 1, 0);
    omega_simulation_set_beep(&simulation, count_beep, &beeps);
    omega_simulation_set_menu_item(&simulation, record_menu_item, &tick);
    simulation.simmode = OMEGA_SM_TEST;
    simulation.simrun = -1;
    park(&simulation, &simulation.tanks[0], 10, 10, 0);

    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(beeps == 1 && simulation.tanks[0].vm.pc == 1);
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(tick.calls == 1 && simulation.simrun == 0 &&
           simulation.simstep == -1);
    assert(simulation.tanks[0].vm.pc == 2);
}

/*
 * The two GET RANDOM statements through the scheduler as well: until this
 * revision the VM's random source was never wired to the simulation's, so a
 * program containing one stopped the pass with OMEGA_CCL_NO_RANDOM_SOURCE.
 * The original has ONE rand() and both go through it.
 */
static void test_get_random_runs_inside_a_battle(void)
{
    const uint8_t program[] = {0x68, 0x69, 40, 0x33};
    OmegaSimulation simulation;

    (void)stage_roster(&simulation, program, sizeof(program), 1, 0);
    park(&simulation, &simulation.tanks[0], 10, 10, 0);

    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(simulation.tanks[0].vm.system_variables
               [OMEGA_CCL_SYS_RANDOM_NUMBER] >= 1 &&
           simulation.tanks[0].vm.system_variables
               [OMEGA_CCL_SYS_RANDOM_NUMBER] <= 99);
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(simulation.tanks[0].vm.system_variables
               [OMEGA_CCL_SYS_RANDOM_NUMBER] >= 1 &&
           simulation.tanks[0].vm.system_variables
               [OMEGA_CCL_SYS_RANDOM_NUMBER] <= 40);
}

/* ------------------------------------------------------------------ */
/* The lock group: slots 24, 25, 26, 27, 28, 29, 33, 34, 35, 45, 46,   */
/* 9 and SELF DESTRUCT, slot 4.                                        */
/* ------------------------------------------------------------------ */

/*
 * One IF statement over a two-byte label whose target is the byte right
 * AFTER the label, so the pc lands on 4 when the branch is taken and on 2
 * when it is not and the two cannot be confused with an overrun.
 */
static const uint8_t if_program[] = {0x00, 0x04, 0xff, 0xff, 0x33};

static bool if_answer(OmegaCclVm *vm, uint8_t opcode)
{
    vm->pc = 0;
    assert(omega_ccl_execute_opcode(vm, opcode) == OMEGA_CCL_OK);
    assert(vm->pc == 4 || vm->pc == 2);
    return vm->pc == 4;
}

/* A VM with the Scanner Lock item, a live scanner and a live weapon: what
   LOCK SCANNER needs before it looks at the scan mode at all. */
static void arm_locker(OmegaCclVm *vm, const uint8_t *program, size_t size)
{
    omega_ccl_vm_init(vm, program, size);
    arm_tank(vm, 1, 5);
    vm->specials[OMEGA_CCL_SPECIAL_LOCK] = 1;
    vm->system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] = 0;
    vm->system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] = 0;
}

/*
 * THE ASYMMETRY: LOCK burns fuel before any test, UNLOCK burns none.
 * `jsr %pc@(0x2A3C6)' is lokscan's first instruction after the link
 * (0x2C1B6), ahead of the load of curtnk; unlscn (0x2C992) has no link, no
 * frame and no jsr in it at all.  So a tank with no Scanner Lock item pays
 * for a LOCK that does nothing and pays nothing for an UNLOCK that does
 * nothing -- and both charge the same five cycles when they do work.
 */
static void test_lock_burns_fuel_first_and_unlock_burns_none(void)
{
    const uint8_t program[] = {0x33};
    OmegaCclVm vm;
    int16_t clock_before;

    /* LOCK with no item: the fuel goes, nothing else moves. */
    arm_locker(&vm, program, sizeof(program));
    vm.specials[OMEGA_CCL_SPECIAL_LOCK] = 0;
    vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] = OMEGA_SK_ENEMY;
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] = (uint8_t)(OMEGA_FT_TANK | 3);
    clock_before = vm.fuel_clock;
    assert(omega_ccl_execute_opcode(&vm, 0x18) == OMEGA_CCL_OK);
    assert(vm.fuel_clock < clock_before);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] == 0);
    assert(vm.cooldown == 0);

    /* And with the item it costs the fuel AND five cycles. */
    arm_locker(&vm, program, sizeof(program));
    vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] = OMEGA_SK_ENEMY;
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] = (uint8_t)(OMEGA_FT_TANK | 3);
    clock_before = vm.fuel_clock;
    assert(omega_ccl_execute_opcode(&vm, 0x18) == OMEGA_CCL_OK);
    assert(vm.fuel_clock < clock_before);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           (OMEGA_LK_ENEMY | 3));
    assert(vm.cooldown == OMEGA_CCL_CY_LOCK);

    /* UNLOCK with no item: nothing at all, the fuel clock included. */
    arm_locker(&vm, program, sizeof(program));
    vm.specials[OMEGA_CCL_SPECIAL_LOCK] = 0;
    vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = (uint8_t)(OMEGA_LK_ENEMY | 3);
    clock_before = vm.fuel_clock;
    assert(omega_ccl_execute_opcode(&vm, 0x19) == OMEGA_CCL_OK);
    assert(vm.fuel_clock == clock_before);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           (OMEGA_LK_ENEMY | 3));
    assert(vm.cooldown == 0);

    /* UNLOCK with the item: the lock goes and five cycles are charged, and
       the fuel clock STILL does not move. */
    vm.specials[OMEGA_CCL_SPECIAL_LOCK] = 1;
    clock_before = vm.fuel_clock;
    assert(omega_ccl_execute_opcode(&vm, 0x19) == OMEGA_CCL_OK);
    assert(vm.fuel_clock == clock_before);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] == 0);
    assert(vm.cooldown == OMEGA_CCL_CY_LOCK);
}

/*
 * LOCK IS GATED ON THE WEAPON'S DAMAGE REGISTER, the same asymmetry oprot()
 * has: `cmpib #100,%a0@(74)' at 0x2C1CA is register 4, the scanner, and
 * `cmpib #100,%a0@(98)' at 0x2C1D8 is register 28, the WEAPON.  Nothing in
 * the 212 bytes reads tr_part[PART_SCANNER], so a tank with no scanner
 * fitted locks happily -- which is why IF SCANNER IS LOCKED, which DOES ask
 * about the part, can answer FALSE while register 59 holds a lock.
 *
 * Note the test is for EQUALITY with 100, not `>=': 99 locks.
 */
static void test_lock_is_gated_on_the_weapon_and_not_on_the_scanner_part(void)
{
    const uint8_t program[] = {0x33};
    OmegaCclVm vm;

    /* A wrecked WEAPON stops it. */
    arm_locker(&vm, program, sizeof(program));
    vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] = OMEGA_SK_ENEMY;
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] = (uint8_t)(OMEGA_FT_TANK | 3);
    vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] = OMEGA_CCL_DAMAGE_MAX;
    assert(omega_ccl_execute_opcode(&vm, 0x18) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] == 0);
    assert(vm.cooldown == 0);

    /* One point short of wrecked and it locks. */
    vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] =
        (uint8_t)(OMEGA_CCL_DAMAGE_MAX - 1);
    assert(omega_ccl_execute_opcode(&vm, 0x18) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           (OMEGA_LK_ENEMY | 3));

    /* A wrecked SCANNER stops it too -- the register, not the part. */
    arm_locker(&vm, program, sizeof(program));
    vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] = OMEGA_SK_ENEMY;
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] = (uint8_t)(OMEGA_FT_TANK | 3);
    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] = OMEGA_CCL_DAMAGE_MAX;
    assert(omega_ccl_execute_opcode(&vm, 0x18) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] == 0);

    /* But NO SCANNER PART does not: the handler never asks.  The label
       bytes are there so the same tank can be put to IF SCANNER IS LOCKED
       straight afterwards. */
    arm_locker(&vm, if_program, sizeof(if_program));
    vm.parts[OMEGA_CCL_PART_SCANNER] = 0;
    vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] = OMEGA_SK_ENEMY;
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] = (uint8_t)(OMEGA_FT_TANK | 3);
    assert(omega_ccl_execute_opcode(&vm, 0x18) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           (OMEGA_LK_ENEMY | 3));
    assert(vm.cooldown == OMEGA_CCL_CY_LOCK);
    /* And that very tank answers FALSE to IF SCANNER IS LOCKED, which does
       ask about the part -- so register 59 holds a lock the statement
       denies. */
    assert(!if_answer(&vm, 0x1a));
}

/*
 * LOCK HAS NO OPERAND: the switch at 0x2C1EC has bounds 1 and 2 and a
 * default that returns, so SK_OBJECT takes register 8 and SK_ENEMY register
 * 12 and every other mode -- SK_HQ and all three obstruction sweeps -- locks
 * nothing and charges nothing.  The fuel is still gone.
 */
static void test_lock_takes_the_slot_the_scan_mode_names(void)
{
    const uint8_t program[] = {0x33};
    OmegaCclVm vm;
    uint8_t mode;
    static const uint8_t locks_nothing[] = {0, OMEGA_SK_HQ, OMEGA_SK_OBSDIR,
                                            OMEGA_SK_OBSTANK, OMEGA_SK_OBSSCAN,
                                            7, 63};

    /* Mode 1 reads register 8 and tags it LK_OBJECT. */
    arm_locker(&vm, program, sizeof(program));
    vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] = OMEGA_SK_OBJECT;
    vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] = (uint8_t)(OMEGA_FT_TANK | 6);
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] = (uint8_t)(OMEGA_FT_TANK | 9);
    assert(omega_ccl_execute_opcode(&vm, 0x18) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           (OMEGA_LK_OBJECT | 6));

    /* Mode 2 reads register 12 and tags it LK_ENEMY -- the other register
       of the same pair, so a swap craters this. */
    arm_locker(&vm, program, sizeof(program));
    vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] = OMEGA_SK_ENEMY;
    vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] = (uint8_t)(OMEGA_FT_TANK | 6);
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] = (uint8_t)(OMEGA_FT_TANK | 9);
    assert(omega_ccl_execute_opcode(&vm, 0x18) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           (OMEGA_LK_ENEMY | 9));

    /* Every other mode arrives at the default and locks nothing, with both
       type registers full. */
    for (mode = 0; mode < sizeof(locks_nothing); ++mode) {
        int16_t clock_before;

        arm_locker(&vm, program, sizeof(program));
        vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] = locks_nothing[mode];
        vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] =
            (uint8_t)(OMEGA_FT_TANK | 6);
        vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] =
            (uint8_t)(OMEGA_FT_TANK | 9);
        clock_before = vm.fuel_clock;
        assert(omega_ccl_execute_opcode(&vm, 0x18) == OMEGA_CCL_OK);
        assert(vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] == 0);
        assert(vm.cooldown == 0);
        assert(vm.fuel_clock < clock_before);
    }
}

/*
 * What goes into register 59 is the type byte REQUALIFIED, and the two arms
 * of `btst #7' (0x2C210, 0x2C24A) are not interchangeable.  With FT_TANK set
 * the tank number survives in FT_WHO and the high nibble becomes LK_OBJECT
 * or LK_ENEMY; with it clear -- a terrain class, so what was found was NOT a
 * tank -- the whole value is tagged FT_TANK instead, which is the one lock
 * scnlock() refuses outright.  So locking a tree drops itself on the next
 * pass and charges CY_LOCK a second time through unlscn().
 *
 * An EMPTY slot locks nothing: `tstw %fp@(-2) / beq' returns before the
 * write, so the previous lock stands and no cycles are charged.
 */
static void test_lock_requalifies_the_type_and_an_empty_slot_locks_nothing(void)
{
    const uint8_t program[] = {0x33};
    OmegaCclVm vm;

    /* Terrain, bit 7 clear: the whole value, tagged FT_TANK. */
    arm_locker(&vm, program, sizeof(program));
    vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] = OMEGA_SK_OBJECT;
    vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] = 5;
    assert(omega_ccl_execute_opcode(&vm, 0x18) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           (OMEGA_FT_TANK | 5));
    assert(vm.cooldown == OMEGA_CCL_CY_LOCK);

    /* The same through the ENEMY arm, so neither arm can be the other. */
    arm_locker(&vm, program, sizeof(program));
    vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] = OMEGA_SK_ENEMY;
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] = 2;
    assert(omega_ccl_execute_opcode(&vm, 0x18) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           (OMEGA_FT_TANK | 2));

    /* A tank number above FT_WHO is masked away, so tank 0x8F keeps 15. */
    arm_locker(&vm, program, sizeof(program));
    vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] = OMEGA_SK_ENEMY;
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] = (uint8_t)(OMEGA_FT_TANK | 15);
    assert(omega_ccl_execute_opcode(&vm, 0x18) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           (OMEGA_LK_ENEMY | 15));

    /* An empty slot: the standing lock is left alone and nothing is charged,
       in both arms. */
    arm_locker(&vm, program, sizeof(program));
    vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = (uint8_t)(OMEGA_LK_ENEMY | 1);
    vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] = OMEGA_SK_ENEMY;
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] = 0;
    assert(omega_ccl_execute_opcode(&vm, 0x18) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           (OMEGA_LK_ENEMY | 1));
    assert(vm.cooldown == 0);
    vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] = OMEGA_SK_OBJECT;
    vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] = 0;
    assert(omega_ccl_execute_opcode(&vm, 0x18) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           (OMEGA_LK_ENEMY | 1));
    assert(vm.cooldown == 0);
}

/*
 * The four scanner-state IF statements over the same three bytes.  Slots 26
 * and 27 are each other's term-for-term negation and slots 28 and 29 are
 * their first two thirds, so the one state worth staging is the one that
 * separates them from a plain "is register 59 clear": A DEAD OR MISSING
 * SCANNER READS AS UNLOCKED while the lock word still stands -- and
 * scnlock() goes on tracking that lock, because it is a separate reader that
 * never asks about the scanner at all.
 */
static void test_the_four_scanner_if_forms_read_three_bytes(void)
{
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, if_program, sizeof(if_program));
    arm_tank(&vm, 1, 5);

    /* Fitted, alive, holding a lock. */
    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] = 0;
    vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = (uint8_t)(OMEGA_LK_ENEMY | 2);
    assert(if_answer(&vm, 0x1a));        /* IS LOCKED */
    assert(!if_answer(&vm, 0x1b));       /* IS UNLOCKED */
    assert(if_answer(&vm, 0x1c));        /* IS FUNCTIONAL */
    assert(!if_answer(&vm, 0x1d));       /* IS NOT FUNCTIONAL */

    /* Fitted and alive with no lock. */
    vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = 0;
    assert(!if_answer(&vm, 0x1a));
    assert(if_answer(&vm, 0x1b));
    assert(if_answer(&vm, 0x1c));
    assert(!if_answer(&vm, 0x1d));

    /* Wrecked, and the lock word left standing: UNLOCKED and NOT
       FUNCTIONAL, with 99 shown to be on the other side of the line. */
    vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = (uint8_t)(OMEGA_LK_ENEMY | 2);
    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] = OMEGA_CCL_DAMAGE_MAX;
    assert(!if_answer(&vm, 0x1a));
    assert(if_answer(&vm, 0x1b));
    assert(!if_answer(&vm, 0x1c));
    assert(if_answer(&vm, 0x1d));
    assert(vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           (OMEGA_LK_ENEMY | 2));
    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] =
        (uint8_t)(OMEGA_CCL_DAMAGE_MAX - 1);
    assert(if_answer(&vm, 0x1a));
    assert(if_answer(&vm, 0x1c));

    /* No scanner part at all, which is the term `>= 100' cannot reach. */
    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] = 0;
    vm.parts[OMEGA_CCL_PART_SCANNER] = 0;
    assert(!if_answer(&vm, 0x1a));
    assert(if_answer(&vm, 0x1b));
    assert(!if_answer(&vm, 0x1c));
    assert(if_answer(&vm, 0x1d));
}

/*
 * The two remote-scanner IF statements read ONE byte, register 38, and the
 * Launcher special item is not consulted by either -- only LAUNCH itself
 * asks about that.  So a tank built without a launcher but holding a count
 * answers AVAILABLE, and a tank with the launcher and an empty rack answers
 * UNAVAILABLE.
 */
static void test_the_two_remote_if_forms_read_only_the_count(void)
{
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, if_program, sizeof(if_program));
    arm_tank(&vm, 1, 5);

    vm.specials[OMEGA_CCL_SPECIAL_LAUNCHER] = 0;
    vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] = 2;
    assert(if_answer(&vm, 0x2d));        /* IS AVAILABLE */
    assert(!if_answer(&vm, 0x2e));       /* IS UNAVAILABLE */

    vm.specials[OMEGA_CCL_SPECIAL_LAUNCHER] = 1;
    vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] = 0;
    assert(!if_answer(&vm, 0x2d));
    assert(if_answer(&vm, 0x2e));

    vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] = 1;
    assert(if_answer(&vm, 0x2d));
    assert(!if_answer(&vm, 0x2e));
}

/*
 * SELF DESTRUCT (slot 4, 0x2C622) WRITES 1, NOT -1.  It is a REQUEST: the
 * guard only lets it write while register 61 is still clear, it costs no
 * fuel and no cycles, and simkill() is what turns DEAD_HIT into DEAD_GONE at
 * the end of the pass.  Twenty bytes, no frame and no call.
 */
static void test_self_destruct_writes_one_only_while_the_register_is_clear(void)
{
    const uint8_t program[] = {0x33};
    OmegaCclVm vm;
    int16_t clock_before;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    arm_tank(&vm, 1, 5);
    clock_before = vm.fuel_clock;

    assert(omega_ccl_execute_opcode(&vm, 0x04) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] == OMEGA_CCL_DEAD_HIT);
    assert(vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] == 1);
    /* No fuel, no cooldown: the whole statement is the guard and the store. */
    assert(vm.fuel_clock == clock_before);
    assert(vm.cooldown == 0);

    /* Already DEAD_HIT: the guard holds and nothing is rewritten. */
    vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] = 55;
    assert(omega_ccl_execute_opcode(&vm, 0x04) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] == 55);

    /* And a tank the sweep has already taken keeps DEAD_GONE. */
    vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] = (uint8_t)OMEGA_CCL_DEAD_GONE;
    assert(omega_ccl_execute_opcode(&vm, 0x04) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] ==
           (uint8_t)OMEGA_CCL_DEAD_GONE);
}

/*
 * The join to the death machinery, which was the one thing register 61 was
 * still waiting for.  A tank that asks finishes the pass it asked in -- the
 * statement is executed, the pc advances by one, and the tank is still
 * DEAD_HIT when the scheduler reaches the end of the pass -- and only then
 * does simkill() blow it up, crater its square and book it out.  On the next
 * pass the scheduler's non-zero test keeps it from running at all.
 */
static void test_a_self_destructing_tank_finishes_its_pass_and_is_swept(void)
{
    const uint8_t program[] = {0x04, 0x33};
    OmegaSimulation simulation;
    OmegaSimTank *doomed;
    size_t live_before;

    doomed = stage_roster(&simulation, program, sizeof(program), 2, 0);
    park(&simulation, doomed, 12, 9, 53);
    park(&simulation, &simulation.tanks[1], 40, 40, 53);
    /* The second tank is on the roster so that the sweep has somebody to
       pass over; it owes cycles, so it never reaches its own copy of the
       statement and only tank 0 asks. */
    simulation.tanks[1].vm.cooldown = 50;
    live_before = simulation.live_count;

    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);

    /* The statement ran and the pass finished it. */
    assert(doomed->vm.pc == 1);
    /* And the sweep at the end of that same pass granted the request. */
    assert(doomed->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] ==
           (uint8_t)OMEGA_CCL_DEAD_GONE);
    assert(simulation.field.cell[12][9] == OMEGA_TR_BLAST);
    assert(simulation.live_count == live_before - 1);
    /* killist[] takes a number at slot numtank - numlive, which with a full
       roster is slot 0: the first to die comes first in the roll. */
    assert(simulation.killist[0] == doomed->index);
    assert(doomed->booked_out);

    /* The next pass passes it over: the pc does not move again. */
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(doomed->vm.pc == 1);
}

/*
 * THE LISTENER GATES THE ANSWER, NOT THE LOCK.  Without tr_spcl[SI_LISTENER]
 * neither statement searches: slot 34 hands simthen the 0 it initialised and
 * slot 9 the 0 of its other arm, so a tank that cannot hear is told neither
 * that it is being scanned nor that it is not -- the two are NOT each other's
 * negation on such a tank.  recon/omega/simthen.c records that the IBM port
 * gets exactly this wrong on slot 9.
 */
static void test_the_listener_gates_both_scanned_answers(void)
{
    OmegaSimulation simulation;
    OmegaSimTank *subject = stage_roster(&simulation, if_program,
                                         sizeof(if_program), 2, 0);

    /* Tank 1 really is locked on tank 0. */
    simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 0);

    /* No Listener: BOTH answer FALSE, and the second is the port's bug. */
    subject->vm.specials[OMEGA_CCL_SPECIAL_LISTENER] = 0;
    subject->vm.pc = 0;
    assert(omega_scanned(&simulation, subject) == OMEGA_CCL_OK);
    assert(subject->vm.pc == 2);
    subject->vm.pc = 0;
    assert(omega_notscan(&simulation, subject) == OMEGA_CCL_OK);
    assert(subject->vm.pc == 2);

    /* With the Listener the search runs and the two disagree properly. */
    subject->vm.specials[OMEGA_CCL_SPECIAL_LISTENER] = 1;
    subject->vm.pc = 0;
    assert(omega_scanned(&simulation, subject) == OMEGA_CCL_OK);
    assert(subject->vm.pc == 4);
    subject->vm.pc = 0;
    assert(omega_notscan(&simulation, subject) == OMEGA_CCL_OK);
    assert(subject->vm.pc == 2);

    /* And with nobody watching, they swap over. */
    simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = 0;
    subject->vm.pc = 0;
    assert(omega_scanned(&simulation, subject) == OMEGA_CCL_OK);
    assert(subject->vm.pc == 2);
    subject->vm.pc = 0;
    assert(omega_notscan(&simulation, subject) == OMEGA_CCL_OK);
    assert(subject->vm.pc == 4);
}

/*
 * The search accepts ANY non-zero lock word whose FT_WHO nibble names us:
 * the high nibble is never looked at, so an object lock, an enemy lock and
 * the bare FT_TANK word a terrain lock leaves all count.  That last one is
 * worth saying out loud -- a tank that locked a TREE carries
 * `FT_TANK | terrain class', whose low nibble is the class, so it reports
 * itself as watching whichever tank happens to have that number.
 *
 * The watcher's own scanner is not asked about either, so a tank whose
 * scanner has since been wrecked is still watching as far as these two are
 * concerned.
 */
static void test_being_scanned_accepts_any_lock_mode_that_names_us(void)
{
    OmegaSimulation simulation;
    OmegaSimTank *subject = stage_roster(&simulation, if_program,
                                         sizeof(if_program), 4, 2);
    uint8_t k;
    /* Every one of these names tank 2 in its low nibble. */
    static const uint8_t names_tank_two[] = {
        (uint8_t)(OMEGA_LK_ENEMY | 2), (uint8_t)(OMEGA_LK_OBJECT | 2),
        (uint8_t)(OMEGA_FT_TANK | 2), 0x72, 0x02};

    subject->vm.specials[OMEGA_CCL_SPECIAL_LISTENER] = 1;
    for (k = 0; k < sizeof(names_tank_two); ++k) {
        simulation.tanks[0].vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = 0;
        simulation.tanks[3].vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
            names_tank_two[k];
        subject->vm.pc = 0;
        assert(omega_scanned(&simulation, subject) == OMEGA_CCL_OK);
        assert(subject->vm.pc == 4);
    }

    /* A lock naming somebody else does not count. */
    simulation.tanks[3].vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 1);
    subject->vm.pc = 0;
    assert(omega_scanned(&simulation, subject) == OMEGA_CCL_OK);
    assert(subject->vm.pc == 2);

    /* A tank locked on ITSELF counts: nothing excludes the watcher. */
    subject->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 2);
    subject->vm.pc = 0;
    assert(omega_scanned(&simulation, subject) == OMEGA_CCL_OK);
    assert(subject->vm.pc == 4);

    /* And the subject's own wrecked scanner changes nothing. */
    subject->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] =
        OMEGA_CCL_DAMAGE_MAX;
    subject->vm.parts[OMEGA_CCL_PART_SCANNER] = 0;
    subject->vm.pc = 0;
    assert(omega_scanned(&simulation, subject) == OMEGA_CCL_OK);
    assert(subject->vm.pc == 4);
}

/*
 * JAM SCANNER SIGNAL pays its fuel AHEAD of the Jammer test (the jsr at
 * 0x2BEE4 is the first instruction after the link, before the load of curtnk
 * at 0x2BEE8), so a tank with no Jammer burns it and gets nothing.
 */
static void test_jam_pays_fuel_before_the_jammer_test(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *jammer = stage_roster(&simulation, program, sizeof(program),
                                        2, 0);
    int16_t clock_before;

    simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 0);
    jammer->vm.specials[OMEGA_CCL_SPECIAL_JAMMER] = 0;
    clock_before = jammer->vm.fuel_clock;

    omega_jamscan(&simulation, jammer);
    assert(jammer->vm.fuel_clock < clock_before);
    assert(simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           (OMEGA_LK_ENEMY | 0));
    assert(jammer->vm.cooldown == 0);
}

/*
 * With the Jammer fitted it walks the whole roster and writes a ZERO over
 * every lock word whose FT_WHO nibble is our number -- any mode, so an
 * object lock goes with an enemy one -- then drops its OWN lock and charges
 * CY_JAM.  There is no jamming state: the clear is permanent until the other
 * tank locks again.
 *
 * The roster's locks go through INVSet and the jammer's own goes in
 * directly; both store 0, so no test can separate the two, and the
 * distinction is kept because the image draws it.
 */
static void test_jam_clears_every_lock_that_names_us_and_then_its_own(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *jammer = stage_roster(&simulation, program, sizeof(program),
                                        5, 3);

    jammer->vm.specials[OMEGA_CCL_SPECIAL_JAMMER] = 1;
    jammer->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 1);
    simulation.tanks[0].vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 3);     /* on us */
    simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_OBJECT | 3);    /* on us, other mode */
    simulation.tanks[2].vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_LK_ENEMY | 4);     /* on somebody else */
    simulation.tanks[4].vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] =
        (uint8_t)(OMEGA_FT_TANK | 3);      /* a terrain lock, nibble 3 */

    omega_jamscan(&simulation, jammer);

    assert(simulation.tanks[0].vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           0);
    assert(simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           0);
    assert(simulation.tanks[2].vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           (OMEGA_LK_ENEMY | 4));
    assert(simulation.tanks[4].vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           0);
    /* Its own lock goes too, and it is not one that named itself. */
    assert(jammer->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] == 0);
    assert(jammer->vm.cooldown == OMEGA_CCL_CY_JAM);
    assert(OMEGA_CCL_CY_JAM == 8);
}

/*
 * LAUNCH REMOTE SCANNER pays the fuel before every test and spends one
 * remote before it looks for anybody: `tstb %a0@(20)' is the Launcher and
 * `tstb %a0@(108)' register 38, and the decrement at 0x2BF6C is ahead of the
 * whole roster walk.  Failing either test still costs the fuel.
 */
static void test_launch_spends_fuel_and_a_remote_before_anything_else(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *launcher = stage_roster(&simulation, program,
                                          sizeof(program), 2, 0);
    int16_t clock_before;

    park(&simulation, launcher, 20, 20, 53);
    park(&simulation, &simulation.tanks[1], 20, 25, 53);

    /* No Launcher: the fuel goes, the rack does not. */
    launcher->vm.specials[OMEGA_CCL_SPECIAL_LAUNCHER] = 0;
    launcher->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] = 2;
    clock_before = launcher->vm.fuel_clock;
    omega_launscn(&simulation, launcher);
    assert(launcher->vm.fuel_clock < clock_before);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] == 2);
    assert(launcher->vm.cooldown == 0);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] == 0);

    /* The Launcher but an empty rack: the same. */
    launcher->vm.specials[OMEGA_CCL_SPECIAL_LAUNCHER] = 1;
    launcher->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] = 0;
    clock_before = launcher->vm.fuel_clock;
    omega_launscn(&simulation, launcher);
    assert(launcher->vm.fuel_clock < clock_before);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] == 0);
    assert(launcher->vm.cooldown == 0);

    /* Both, and one remote is spent and fifteen cycles charged. */
    launcher->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] = 2;
    omega_launscn(&simulation, launcher);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] == 1);
    assert(launcher->vm.cooldown == OMEGA_CCL_CY_REMOTE);
    assert(OMEGA_CCL_CY_REMOTE == 15);
}

/*
 * THE ONE PLACE THE MACINTOSH AND THE ST DISAGREE ON BEHAVIOUR.  The ST's
 * shipped launscn measures the distance to `tank', the incumbent, where
 * every other use in the loop is `i' -- `movew %fp@(-16),%sp@-' at 0x1aad8
 * and 0x1ab08 of OMEGA.PRG.  The MACINTOSH pushes `%fp@(-8)' at both sites
 * (0x2BFEA, 0x2C010), which is `i', in the same frame whose -16 is written
 * from -8 at 0x2C054 and read back for x and y at 0x2C064 and 0x2C076.  So
 * the Macintosh build measures each candidate to itself and the nearest
 * enemy wins, and this reconstruction follows the Macintosh.
 *
 * THE GEOMETRY IS CHOSEN SO THAT EVERY PART OF THE MEASUREMENT IS
 * LOAD-BEARING, because `best == 0' is an escape hatch that quietly rescues a
 * broken distance on a roster whose candidates all lie along one axis.  Four
 * enemies round a launcher at (30, 30):
 *
 *   tank 1  (30, 37)  seven EAST    -- the first incumbent, range 7
 *   tank 2  (33, 30)  three SOUTH   -- THE WINNER, range 3, found on the row
 *   tank 3  (18, 30)  twelve NORTH  -- a NEGATIVE row difference, range 12
 *   tank 4  (30, 20)  ten WEST      -- a NEGATIVE column difference, range 10
 *
 * Reading `tank' for the column, for the row, or for both lands on tank 3
 * with tank 3's square; dropping either abs() lets tank 3 or tank 4 in at a
 * fabricated range of 0, which also makes the reported type 0; min() for
 * max() ends on tank 4; dropping `dist < best' leaves tank 1 standing; and
 * dropping `best == 0' admits nobody at all.  All seven are checked by the
 * four answers below.
 */
static void test_launscn_measures_the_candidate_and_not_the_incumbent(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *launcher = stage_roster(&simulation, program,
                                          sizeof(program), 5, 0);

    park(&simulation, launcher, 30, 30, 53);
    park(&simulation, &simulation.tanks[1], 30, 37, 53);   /*  7 east  */
    park(&simulation, &simulation.tanks[2], 33, 30, 53);   /*  3 south */
    park(&simulation, &simulation.tanks[3], 18, 30, 53);   /* 12 north */
    park(&simulation, &simulation.tanks[4], 30, 20, 53);   /* 10 west  */
    launcher->vm.specials[OMEGA_CCL_SPECIAL_LAUNCHER] = 1;
    launcher->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] = 1;

    omega_launscn(&simulation, launcher);

    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] ==
           (OMEGA_FT_TANK | 2));
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_DIST] == 3);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_X] == 30);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_Y] == 33);
}

/*
 * The candidate test is comlink.c's transmit() loop read backwards: alive
 * (register 61 clear), not us, and NOT a team-mate -- either the tank has no
 * team at all or its team nibble differs from ours.  A dead tank, ourselves
 * and a team-mate are all passed over however close they are.
 *
 * LIMIT OF EVIDENCE, the same one doscan() carries: the original's first
 * half is the RAW tkteams[] byte and this reconstruction keeps only the team
 * nibble, so `tkteams[i] == 0' is written `team == 0'.  Nothing here can
 * separate them.
 */
static void test_launch_skips_the_dead_the_self_and_team_mates(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *launcher = stage_roster(&simulation, program,
                                          sizeof(program), 4, 0);

    park(&simulation, launcher, 20, 20, 53);
    park(&simulation, &simulation.tanks[1], 20, 21, 53);   /* 1 away, dead */
    park(&simulation, &simulation.tanks[2], 20, 22, 53);   /* 2 away, ally */
    park(&simulation, &simulation.tanks[3], 20, 25, 53);   /* 5 away, enemy */
    omega_simulation_set_tank_team(&simulation, launcher, OMEGA_SIM_TEAM_1);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[1],
                                   OMEGA_SIM_TEAM_2);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[2],
                                   OMEGA_SIM_TEAM_1);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[3],
                                   OMEGA_SIM_TEAM_2);
    simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] =
        OMEGA_CCL_DEAD_HIT;
    launcher->vm.specials[OMEGA_CCL_SPECIAL_LAUNCHER] = 1;
    launcher->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] = 1;

    omega_launscn(&simulation, launcher);

    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] ==
           (OMEGA_FT_TANK | 3));
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_DIST] == 5);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_X] == 25);

    /* An UNTEAMED tank is a candidate whatever our team is: the first half
       of the condition is what admits it. */
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[2],
                                   OMEGA_SIM_TEAM_NONE);
    launcher->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] = 1;
    omega_launscn(&simulation, launcher);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] ==
           (OMEGA_FT_TANK | 2));
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_DIST] == 2);

    /*
     * `i != simcur' needs the launcher to be the LAST tank on the roster
     * before it can be shown to matter: reached earlier, a launcher measures
     * itself at range 0, which makes `best' 0 again and lets the next
     * candidate straight back in, so the answer comes out the same by
     * accident.  Reached last, the self-measurement wins outright and the
     * reported type collapses to 0.
     */
    launcher = stage_roster(&simulation, program, sizeof(program), 4, 3);
    park(&simulation, &simulation.tanks[0], 34, 34, 53);   /*  4 away */
    park(&simulation, &simulation.tanks[1], 30, 37, 53);   /*  7 away */
    park(&simulation, &simulation.tanks[2], 18, 30, 53);   /* 12 away */
    park(&simulation, launcher, 30, 30, 53);
    launcher->vm.specials[OMEGA_CCL_SPECIAL_LAUNCHER] = 1;
    launcher->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] = 1;
    omega_launscn(&simulation, launcher);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] ==
           (OMEGA_FT_TANK | 0));
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_DIST] == 4);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_X] == 34);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_Y] == 34);
}

/*
 * `best == 0' is the only thing that admits the first candidate, and
 * R_ENEMYTYPE is `best ? (tank | FT_TANK) : 0'.  So an enemy standing on the
 * launching tank's OWN square is found, has its column and row written into
 * registers 9 and 10 and its range written as 0 -- and is then reported as
 * TYPE 0, which every reader takes to mean nothing was found.  Reproduced as
 * the original has it, on both platforms.
 */
static void test_a_launch_winner_at_distance_zero_reports_type_zero(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *launcher = stage_roster(&simulation, program,
                                          sizeof(program), 2, 0);

    park(&simulation, launcher, 31, 17, 53);
    park(&simulation, &simulation.tanks[1], 31, 17, 53);
    launcher->vm.specials[OMEGA_CCL_SPECIAL_LAUNCHER] = 1;
    launcher->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] = 1;
    launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] = 0xff;

    omega_launscn(&simulation, launcher);

    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_X] == 17);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_Y] == 31);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_DIST] == 0);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] == 0);
}

/*
 * LAUNCH sets R_SCANMODE to SK_ENEMY whether or not it found anybody, which
 * is the only way to reach that mode without a sweep -- so a LOCK SCANNER
 * straight after a LAUNCH locks the ENEMY slot, and that is how the two
 * statements join up.  It also writes delrow/delcol, and only for the tank
 * the display is following, with the ROW first (0x2C0DA before 0x2C0EE).
 */
static void test_launch_sets_enemy_mode_and_scrolls_only_for_the_watched_tank(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *launcher = stage_roster(&simulation, program,
                                          sizeof(program), 2, 0);

    park(&simulation, launcher, 20, 20, 53);
    park(&simulation, &simulation.tanks[1], 23, 25, 53);
    launcher->vm.specials[OMEGA_CCL_SPECIAL_LAUNCHER] = 1;
    launcher->vm.specials[OMEGA_CCL_SPECIAL_LOCK] = 1;
    launcher->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] = 2;
    launcher->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] = 0;
    launcher->vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] = 0;

    /* The launcher is tank 0 and curtank starts at 0, so it is watched. */
    assert(simulation.curtank == 0);
    omega_launscn(&simulation, launcher);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] ==
           OMEGA_SK_ENEMY);
    assert(simulation.del_row == 3 && simulation.del_col == 5);

    /* And a LOCK straight after it takes the ENEMY slot, not the OBJECT one,
       because of that mode. */
    launcher->vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] =
        (uint8_t)(OMEGA_FT_TANK | 7);
    assert(omega_ccl_execute_opcode(&launcher->vm, 0x18) == OMEGA_CCL_OK);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] ==
           (OMEGA_LK_ENEMY | 1));

    /* Follow somebody else and the view is left alone. */
    simulation.del_row = 0;
    simulation.del_col = 0;
    simulation.curtank = 1;
    omega_launscn(&simulation, launcher);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_SCAN_MODE] ==
           OMEGA_SK_ENEMY);
    assert(simulation.del_row == 0 && simulation.del_col == 0);
}

/*
 * All thirteen slots driven as opcode BYTES through the scheduler, which is
 * what catches a slot wired to the wrong number.  Every IF in the stream
 * carries a label pointing at the byte right after its own label, so the pass
 * advances the same way whichever branch it takes and the stream stays in
 * step; SELF DESTRUCT comes last, because it ends the tank.
 */
static void test_the_thirteen_lock_group_slots_run_from_the_opcode_stream(void)
{
    static const uint8_t program[] = {
        0x19,                   /*  0  slot 25  UNLOCK SCANNER            */
        0x18,                   /*  1  slot 24  LOCK SCANNER              */
        0x21,                   /*  2  slot 33  JAM SCANNER SIGNAL        */
        0x23,                   /*  3  slot 35  LAUNCH REMOTE SCANNER     */
        0x1a, 0x00, 0x07,       /*  4  slot 26  IF SCANNER IS LOCKED      */
        0x1b, 0x00, 0x0a,       /*  7  slot 27  IF SCANNER IS UNLOCKED    */
        0x1c, 0x00, 0x0d,       /* 10  slot 28  IF SCANNER FUNCTIONAL     */
        0x1d, 0x00, 0x10,       /* 13  slot 29  IF SCANNER NOT FUNCTIONAL */
        0x2d, 0x00, 0x13,       /* 16  slot 45  IF REMOTE AVAILABLE       */
        0x2e, 0x00, 0x16,       /* 19  slot 46  IF REMOTE UNAVAILABLE     */
        0x22, 0x00, 0x19,       /* 22  slot 34  IF TANK BEING SCANNED     */
        0x09, 0x00, 0x1c,       /* 25  slot  9  IF TANK NOT BEING SCANNED */
        0x04,                   /* 28  slot  4  SELF DESTRUCT             */
        0x33                    /* 29           RETURN                    */
    };
    OmegaSimulation simulation;
    OmegaSimTank *runner = stage_roster(&simulation, program, sizeof(program),
                                        2, 0);
    unsigned passes;

    park(&simulation, runner, 20, 20, 53);
    park(&simulation, &simulation.tanks[1], 20, 24, 53);
    runner->vm.specials[OMEGA_CCL_SPECIAL_LOCK] = 1;
    runner->vm.specials[OMEGA_CCL_SPECIAL_JAMMER] = 1;
    runner->vm.specials[OMEGA_CCL_SPECIAL_LAUNCHER] = 1;
    runner->vm.specials[OMEGA_CCL_SPECIAL_LISTENER] = 1;
    runner->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] = 3;
    runner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] = 0;
    runner->vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] = 0;

    /* Each statement charges cycles the scheduler then counts down, so a
       pass is not an opcode; 200 is far more than enough for thirteen. */
    for (passes = 0; passes < 200 && runner->vm.pc < 29; ++passes) {
        assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    }
    assert(runner->vm.pc == 29);
    /* The last of the thirteen really did run. */
    assert(runner->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] != 0);
}

/*
 * dirto() -- Macintosh 0x2EA20, jump-table entry 180, reached by the two
 * "face a square" helpers as `jsr %a5@(1474)'.  It is NOT calcdir(): all
 * nine answers are checked here by raw number, because two of them are
 * numbers no heading can be.
 *
 *   DUE NORTH IS 8, which is DIR_COUNT and not DIR_N -- `moveq #8,%d0' at
 *   0x2EA4E.
 *   THE SAME SQUARE IS -1 -- `moveq #-1,%d0' at 0x2EA9A.
 *
 * Both survive only because WORD is the return type; folding them inside
 * dirto() would be the obvious "fix" and would change play, so this test
 * asks for the raw values before any mask is applied.
 */
static void test_dirto_answers_eight_for_north_and_minus_one_for_here(void)
{
    /* (y, x) = (20, 20), one probe in each of the nine relations. */
    assert(omega_ccl_dirto(20, 20, 10, 20) == OMEGA_CCL_DIR_COUNT); /* N  */
    assert(omega_ccl_dirto(20, 20, 10, 30) == OMEGA_CCL_NORTHEAST);
    assert(omega_ccl_dirto(20, 20, 20, 30) == OMEGA_CCL_EAST);
    assert(omega_ccl_dirto(20, 20, 30, 30) == OMEGA_CCL_SOUTHEAST);
    assert(omega_ccl_dirto(20, 20, 30, 20) == OMEGA_CCL_SOUTH);
    assert(omega_ccl_dirto(20, 20, 30, 10) == OMEGA_CCL_SOUTHWEST);
    assert(omega_ccl_dirto(20, 20, 20, 10) == OMEGA_CCL_WEST);
    assert(omega_ccl_dirto(20, 20, 10, 10) == OMEGA_CCL_NORTHWEST);
    assert(omega_ccl_dirto(20, 20, 20, 20) == -1);

    /* It compares signs only -- no slope is measured -- so one square off
       the axis is as diagonal as twenty. */
    assert(omega_ccl_dirto(20, 20, 19, 40) == OMEGA_CCL_NORTHEAST);
    assert(omega_ccl_dirto(20, 20, 0, 21) == OMEGA_CCL_NORTHEAST);

    /* calcdir(), the OTHER heading test, answers differently for both of
       the two odd cases, which is the whole reason there are two. */
    assert(omega_ccl_direction_from_yx(20, 20, 10, 20) == OMEGA_CCL_NORTH);
    assert(omega_ccl_direction_from_yx(20, 20, 20, 20) == OMEGA_CCL_NORTH);
}

/*
 * THE TWO CONSEQUENCES OF THAT, both reachable from a tank's own program and
 * neither of them to be "corrected".  opturn (0x2AAAE) and oprot (0x2AA5A)
 * fold with `andiw #7,%fp@(8)' (0x2AADC, 0x2AA88):
 *
 *   8  & 7 == 0, so DUE NORTH comes out as DIR_N -- RIGHT, BY ACCIDENT.
 *   -1 & 7 == 7, so a tank ordered to turn to ITS OWN SQUARE faces
 *      NORTH-WEST.
 *
 * The second is the kind a reader would take for a bug in the
 * reconstruction.  It is the original's, on both platforms.
 */
static void test_turning_to_your_own_square_faces_north_west(void)
{
    const uint8_t program[] = {0x08, 20, 20, 0x08, 20, 10, 0x38, 20, 20};
    OmegaCclVm vm;
    uint8_t captured_direction = 0xff;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    arm_tank(&vm, 1, 5);
    omega_ccl_vm_set_turn_sink(&vm, capture_turn, &captured_direction);
    omega_ccl_vm_set_scanner_sink(&vm, capture_turn, &captured_direction);
    vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 20;
    vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 20;
    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_EAST;
    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] = OMEGA_CCL_EAST;

    /* TURN TANK TO 20 20 -- the tank's own square. */
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x08) == OMEGA_CCL_OK);
    assert(captured_direction == OMEGA_CCL_NORTHWEST);
    assert(vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] ==
           OMEGA_CCL_NORTHWEST);

    /* DUE NORTH, which is the 8 the mask folds to 0, from the same tank:
       operands are <x> <y>, so column 20 and row 10 is straight up. */
    vm.pc = 4;
    assert(omega_ccl_execute_opcode(&vm, 0x08) == OMEGA_CCL_OK);
    assert(captured_direction == OMEGA_CCL_NORTH);
    assert(vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] ==
           OMEGA_CCL_NORTH);

    /* The scanner half folds identically -- it is the same mask in oprot. */
    vm.pc = 7;
    assert(omega_ccl_execute_opcode(&vm, 0x38) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_NORTHWEST);
}

/*
 * THE OPERAND ORDER of slots 8 and 56, decoded from the Macintosh frame and
 * not assumed: trntoxy (0x2C972) and rottoxy (0x2C5D2) each park the FIRST
 * opval() in `%fp@(-2)' and push it SECOND, so the first operand is the
 * COLUMN and the second is the ROW.
 *
 * The trap this pins is the one getdist's version of it once hid behind:
 * exchanging the two operands AND the two position registers cancels out on
 * a symmetric fixture.  So the target is asymmetric -- six columns east and
 * one row north -- and the same statement is run from two tank squares
 * chosen so that every one of the four spellings gives a different answer.
 */
static void test_turn_and_rotate_to_xy_fetch_the_column_first(void)
{
    /* Operands are <x> <y> = column 30, row 19. */
    const uint8_t program[] = {0x08, 30, 19, 0x38, 30, 19};
    OmegaCclVm vm;
    uint8_t captured_direction = 0xff;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    arm_tank(&vm, 1, 5);
    omega_ccl_vm_set_turn_sink(&vm, capture_turn, &captured_direction);
    omega_ccl_vm_set_scanner_sink(&vm, capture_turn, &captured_direction);

    /*
     * FIRST SQUARE, (row 20, column 24): the target is NORTH-EAST.
     *   exchange the two OPERANDS        -> south-west   CAUGHT
     *   exchange the two REGISTERS       -> north-east   not caught
     *   exchange BOTH                    -> south-west   CAUGHT
     */
    vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 20;
    vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 24;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x08) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] ==
           OMEGA_CCL_NORTHEAST);
    vm.pc = 4;
    assert(omega_ccl_execute_opcode(&vm, 0x38) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_NORTHEAST);

    /*
     * SECOND SQUARE, (row 10, column 35): the target is SOUTH-WEST, and this
     * one catches what the first one cannot.
     *   exchange the two OPERANDS        -> south-west   not caught
     *   exchange the two REGISTERS       -> north-east   CAUGHT
     *   exchange BOTH                    -> north-east   CAUGHT
     * So between the two squares every one of the three mutations fails at
     * least one assertion, which is the point: the double swap is the one
     * that has hidden this bug class in this directory before.
     */
    vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 10;
    vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 35;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x08) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] ==
           OMEGA_CCL_SOUTHWEST);
    vm.pc = 4;
    assert(omega_ccl_execute_opcode(&vm, 0x38) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_SOUTHWEST);

    /*
     * And the operands really are consumed, both of them: two bytes of
     * program, not one and not three.
     */
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x08) == OMEGA_CCL_OK);
    assert(vm.pc == 3);
    vm.pc = 4;
    assert(omega_ccl_execute_opcode(&vm, 0x38) == OMEGA_CCL_OK);
    assert(vm.pc == 6);
}

/*
 * THE THREE STORED-PAIR FORMS -- slots 11 (trnehq 0x2C932), 12 (trnenm
 * 0x2C952) and 57 (rotenm 0x2C5B2).  Each reads one of tnkdist's triples
 * ROW first: trnehq offsets 113 and 112 = registers 43 and 42, the other two
 * offsets 80 and 79 = registers 10 and 9.
 *
 * The two pairs are written to MIRRORED squares by raw register index, so
 * that a form reading the other triple, or reading its pair the other way
 * round, lands on a different heading in every case.  And there is no fourth
 * form: the scanner half has rotenm and no "ROTATE SCANNER TO FACE ENEMY HQ"
 * -- nothing in the image reaches rotxy from an HQ pair.
 */
static void test_the_three_face_forms_read_their_stored_pair_row_first(void)
{
    const uint8_t program[] = {0x0b, 0x0c, 0x39};
    OmegaCclVm vm;
    uint8_t captured_direction = 0xff;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    arm_tank(&vm, 1, 5);
    omega_ccl_vm_set_turn_sink(&vm, capture_turn, &captured_direction);
    omega_ccl_vm_set_scanner_sink(&vm, capture_turn, &captured_direction);
    vm.system_variables[0x17] = 30;             /* register 23, TANKY */
    vm.system_variables[0x16] = 30;             /* register 22, TANKX */
    /* ENEMY HQ north-east: row 10, column 50. */
    vm.system_variables[0x2b] = 10;             /* register 43 */
    vm.system_variables[0x2a] = 50;             /* register 42 */
    /* ENEMY south-west, the mirror of it: row 50, column 10. */
    vm.system_variables[0x0a] = 50;             /* register 10 */
    vm.system_variables[0x09] = 10;             /* register  9 */

    assert(omega_ccl_execute_opcode(&vm, 0x0b) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] ==
           OMEGA_CCL_NORTHEAST);
    assert(vm.cooldown == OMEGA_CCL_CY_ROTATE);

    assert(omega_ccl_execute_opcode(&vm, 0x0c) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] ==
           OMEGA_CCL_SOUTHWEST);

    /* rotenm reads the same pair and swings the TURRET, leaving the hull
       where trnenm left it. */
    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] = OMEGA_CCL_NORTH;
    assert(omega_ccl_execute_opcode(&vm, 0x39) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_SOUTHWEST);
    assert(vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] ==
           OMEGA_CCL_SOUTHWEST);

    /* None of the three consumes an operand. */
    assert(vm.pc == 0);

    /*
     * The chassis forms go through opturn, so the TREADS gate them and a
     * wrecked weapon does not; the scanner form goes through oprot, so it is
     * the other way round.  That is what proves slot 57 is not slot 12's
     * twin with a different register.
     */
    vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] = OMEGA_CCL_DAMAGE_MAX;
    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_NORTH;
    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] = OMEGA_CCL_NORTH;
    assert(omega_ccl_execute_opcode(&vm, 0x0b) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] ==
           OMEGA_CCL_NORTHEAST);
    assert(omega_ccl_execute_opcode(&vm, 0x39) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_NORTH);
}

/*
 * R_DRAWDIR, register 62, AND EVERY ONE OF ITS THIRTEEN WRITERS FROM PLAY.
 *
 * opturn ends in tnkturn (0x5BF4) and oprot in tnkrot (0x5B42), and both
 * movers write register 62 OUTSIDE their visibility guard -- 0x5CD2 behind
 * nothing but the turret flag, and 0x5BDE the landing pad of both of
 * tnkrot's early exits.  So every TURN, every ROTATE and both ALIGN forms
 * move the drawn turret heading, and they move it even for a tank that is
 * nowhere near the screen.  Before this revision none of them did.
 *
 * It is NOT vetoable: the sink's `false' refuses the heading register the
 * statement is named for and register 62 goes in anyway, which is the same
 * division doscan()'s own tnkrot() call already records.
 */
static void test_both_movers_write_the_drawn_heading(void)
{
    const uint8_t program[] = {0x07, 3, 0x17, 5, 0x26, 0x50, 0x07, 1};
    OmegaCclVm vm;
    uint8_t captured_direction = 0xff;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    arm_tank(&vm, 1, 5);
    omega_ccl_vm_set_turn_sink(&vm, capture_turn, &captured_direction);
    omega_ccl_vm_set_scanner_sink(&vm, capture_turn, &captured_direction);
    assert(vm.system_variables[OMEGA_CCL_SYS_DRAW_DIR] == 0);

    /* TURN TANK TO 3 -- the hull mover. */
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x07) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] ==
           OMEGA_CCL_SOUTHEAST);
    assert(vm.system_variables[OMEGA_CCL_SYS_DRAW_DIR] ==
           OMEGA_CCL_SOUTHEAST);

    /* ROTATE SCANNER TO 5 -- the turret mover, which must move 62 too and
       must not be reading register 1 back out of it. */
    vm.pc = 3;
    assert(omega_ccl_execute_opcode(&vm, 0x17) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_SOUTHWEST);
    assert(vm.system_variables[OMEGA_CCL_SYS_DRAW_DIR] ==
           OMEGA_CCL_SOUTHWEST);

    /* Both ALIGN forms reach the same two movers, so both write it. */
    vm.system_variables[OMEGA_CCL_SYS_DRAW_DIR] = OMEGA_CCL_NORTH;
    assert(omega_ccl_execute_opcode(&vm, 0x26) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_DRAW_DIR] ==
           OMEGA_CCL_SOUTHWEST);
    vm.system_variables[OMEGA_CCL_SYS_DRAW_DIR] = OMEGA_CCL_NORTH;
    assert(omega_ccl_execute_opcode(&vm, 0x50) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_DRAW_DIR] ==
           OMEGA_CCL_SOUTHWEST);

    /* A REFUSED turn writes nothing: the guard is in front of the mover, so
       a wrecked drive leaves 62 alone and still charges the cycles. */
    vm.system_variables[OMEGA_CCL_SYS_DRAW_DIR] = OMEGA_CCL_EAST;
    vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = OMEGA_CCL_DAMAGE_MAX;
    vm.cooldown = 0;
    vm.pc = 7;
    assert(omega_ccl_execute_opcode(&vm, 0x07) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_DRAW_DIR] == OMEGA_CCL_EAST);
    assert(vm.cooldown == OMEGA_CCL_CY_ROTATE);

    /* A HOST VETO does not stop it: register 62 is not the sink's to refuse,
       and register 19 is.  Checked on BOTH movers -- the first draft of this
       fixture only vetoed the hull, and a reconstruction that put oprot's
       register-62 write inside the `applied' arm then passed. */
    vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = 0;
    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_EAST;
    omega_ccl_vm_set_turn_sink(&vm, reject_turn, &captured_direction);
    vm.pc = 7;
    assert(omega_ccl_execute_opcode(&vm, 0x07) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] ==
           OMEGA_CCL_EAST);
    assert(vm.system_variables[OMEGA_CCL_SYS_DRAW_DIR] ==
           OMEGA_CCL_NORTHEAST);

    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] = OMEGA_CCL_EAST;
    vm.system_variables[OMEGA_CCL_SYS_DRAW_DIR] = OMEGA_CCL_EAST;
    omega_ccl_vm_set_scanner_sink(&vm, reject_turn, &captured_direction);
    vm.pc = 3; /* ROTATE SCANNER TO 5 */
    assert(omega_ccl_execute_opcode(&vm, 0x17) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_EAST);
    assert(vm.system_variables[OMEGA_CCL_SYS_DRAW_DIR] ==
           OMEGA_CCL_SOUTHWEST);
}

/*
 * ALL THIRTEEN HEADING STATEMENTS DRIVEN AS OPCODE BYTES THROUGH THE
 * SCHEDULER, which is what catches a slot wired to the wrong number -- and,
 * this revision, what catches the missing sink.  Until omega_simulation_add_
 * tank() installed one, every one of these stopped the pass with
 * OMEGA_CCL_NO_TURN_SINK, so eight implemented statements could not run.
 *
 * Thirteen is the real count and it is exhaustive: opturn (0x2AAAE) and
 * oprot (0x2AA5A) are absent from the jump table, no absolute long in
 * OMEGA_flat.bin equals either address, and the fifteen pc-relative `jsr'
 * operands that do reach them are 0x2B1D6, 0x2C8CC, 0x2C8E6, 0x2C8F4 and
 * 0x2C928 (opturn, the last from turnxy), 0x2B1EA, 0x2C54C, 0x2C566,
 * 0x2C574 and 0x2C5A8 (oprot, the last from rotxy), plus the five that reach
 * the two helpers.  Seven chassis statements and six scanner ones.
 */
static void test_the_thirteen_heading_slots_run_from_the_opcode_stream(void)
{
    static const uint8_t program[] = {
        0x05, 1,                /*  0  slot  5  TURN TANK LEFT 1          */
        0x06, 2,                /*  2  slot  6  TURN TANK RIGHT 2         */
        0x07, 3,                /*  4  slot  7  TURN TANK TO 3            */
        0x08, 40, 10,           /*  6  slot  8  TURN TANK TO 40 10        */
        0x0b,                   /*  9  slot 11  TURN TANK TO FACE E HQ    */
        0x0c,                   /* 10  slot 12  TURN TANK TO FACE ENEMY   */
        0x15, 1,                /* 11  slot 21  ROTATE SCANNER LEFT 1     */
        0x16, 2,                /* 13  slot 22  ROTATE SCANNER RIGHT 2    */
        0x17, 4,                /* 15  slot 23  ROTATE SCANNER TO 4       */
        0x38, 10, 40,           /* 17  slot 56  ROTATE SCANNER TO 10 40   */
        0x39,                   /* 20  slot 57  ROTATE SCANNER TO FACE E  */
        0x26,                   /* 21  slot 38  ALIGN TANK WITH SCANNER   */
        0x50,                   /* 22  slot 80  ALIGN SCANNER WITH TANK   */
        0x33                    /* 23           RETURN                    */
    };
    OmegaSimulation simulation;
    OmegaSimTank *runner = stage_roster(&simulation, program, sizeof(program),
                                        2, 0);
    unsigned passes;

    park(&simulation, runner, 20, 20, 53);
    park(&simulation, &simulation.tanks[1], 30, 30, 53);
    /* The two stored pairs the FACE forms read, by raw register index. */
    runner->vm.system_variables[0x2b] = 5;      /* ENEMY HQ row  */
    runner->vm.system_variables[0x2a] = 60;     /* ENEMY HQ col  */
    runner->vm.system_variables[0x0a] = 30;     /* ENEMY row     */
    runner->vm.system_variables[0x09] = 30;     /* ENEMY col     */

    for (passes = 0; passes < 400 && runner->vm.pc < 23; ++passes) {
        assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    }
    assert(runner->vm.pc == 23);

    /*
     * The last two statements are the two ALIGN forms, and they settle both
     * headings on the same value, so the state at the end names which mover
     * ran last: ALIGN SCANNER WITH TANK took the turret to the hull's
     * heading, which slot 57 before it had set from the ENEMY pair at
     * (30, 30) -- south-east of (20, 20).
     */
    assert(runner->vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] ==
           OMEGA_CCL_SOUTHEAST);
    assert(runner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_SOUTHEAST);
    assert(runner->vm.system_variables[OMEGA_CCL_SYS_DRAW_DIR] ==
           OMEGA_CCL_SOUTHEAST);
}

/*
 * tnkfire() -- Macintosh 0x57C0, CODE 2, jump-table entry 88 = 858-byte
 * recon/omega/tnkfire.c (ST 0x20b44).  It is dofire()'s one remaining seam
 * and this revision establishes that the seam is CORRECT rather than
 * outstanding, from the Macintosh bytes:
 *
 *   0x57C4  movew #1,%sp@- / jsr %pc@(0x5060) / tstw %d0 / bnew 0x5ACA
 *           -- optchk(OPT_NOGRAPH), and the branch is to the `unlk' at the
 *           very end, so THE WHOLE ROUTINE is skipped when animation is off.
 *   0x5834  jsr %pc@(0x5B42) -- tnkrot(tank, dir), the ONLY call in the 782
 *           bytes that reaches INVSet at all, and the only register state
 *           the routine touches: R_DRAWDIR.
 *
 * So with the game's own "no animation" option set the original writes
 * nothing, and a headless reconstruction whose tnkfire does nothing is the
 * original with that option on.  The assertion below is what would break if
 * somebody later made the seam write register 62 anyway: the round is sent
 * due SOUTH while the drawn heading is EAST, so a seam that turned the
 * turret to the shot would be visible in register 62 and nowhere else.
 */
static void test_a_fire_leaves_the_drawn_heading_alone(void)
{
    static const uint8_t program[] = {
        0x17, 2,                /* 0  ROTATE SCANNER TO 2 -- east        */
        0x35, 20, 30,           /* 2  FIRE WEAPON AT <col 20> <row 30>   */
        0x33                    /* 5                                     */
    };
    OmegaSimulation simulation;
    OmegaSimTank *runner = stage_roster(&simulation, program, sizeof(program),
                                        1, 0);
    unsigned passes;

    park(&simulation, runner, 20, 20, 53);
    runner->vm.parts[OMEGA_CCL_PART_WEAPON] = 1;

    for (passes = 0; passes < 100 && runner->vm.pc < 5; ++passes) {
        assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    }
    assert(runner->vm.pc == 5);
    assert(runner->vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_EAST);
    /* The round really was fired, and it went SOUTH: dofire() walks four
       squares along the line, so (24, 20) is the crater. */
    assert(simulation.field.cell[24][20] == OMEGA_TR_CRATER);
    /* The ROTATE wrote register 62; the FIRE did not touch it. */
    assert(runner->vm.system_variables[OMEGA_CCL_SYS_DRAW_DIR] ==
           OMEGA_CCL_EAST);
}

/* ======================================================================
 * THE SERIES: batlset() (0x2D0BA), fldrnd() (0x6074), savesim() (0x80C8),
 * simval() (0x2D67A), rstbatl() (0x27902) and simidle()'s between-battle
 * half (0x26D72..0x26DEE).
 * ====================================================================== */

/*
 * A roster whose tanks are NOT placed and NOT armed: batlset() is what does
 * both, so a fixture that pre-armed them could not show it doing so.  The
 * grid is left all zero -- terrain code 0, open road -- so the random placer
 * can put a tank anywhere in the interior.
 */
static OmegaSimTank *stage_series(OmegaSimulation *simulation,
                                  const uint8_t *program, size_t size,
                                  size_t count, size_t which)
{
    OmegaSimTank *tank = NULL;
    size_t i;

    omega_simulation_init(simulation);
    for (i = 0; i < count; ++i) {
        OmegaSimTank *added;

        assert(omega_simulation_add_tank(simulation, program, size, &added) ==
               OMEGA_CCL_OK);
        added->vm.parts[OMEGA_CCL_PART_CLASS] = 1;
        added->vm.parts[OMEGA_CCL_PART_FUEL] = 5;
        added->vm.parts[OMEGA_CCL_PART_DRIVE] = 1;
        added->vm.parts[OMEGA_CCL_PART_WEAPON] = 1;
        added->vm.parts[OMEGA_CCL_PART_SCANNER] = 1;
        if (i == which) {
            tank = added;
        }
    }
    assert(tank != NULL);
    return tank;
}

/* A random source that always answers the same number, for fldrnd(). */
static uint8_t fixed_roll(void *context, uint16_t inclusive_max)
{
    (void)inclusive_max;
    return (uint8_t)(uintptr_t)context;
}

/*
 * And one that answers two DIFFERENT numbers in turn, so that fldrnd's two
 * axes can be told apart: the first roll is the row and the second the
 * column.  Without it every candidate would be on the diagonal and a
 * reconstruction that wrote the pair backwards would pass.
 */
static unsigned roll_turn;

static uint8_t alternating_roll(void *context, uint16_t inclusive_max)
{
    const uint8_t *pair = (const uint8_t *)context;

    (void)inclusive_max;
    return pair[roll_turn++ & 1u];
}

/* mnuqry()'s sink: what the Single Step menu line says. */
static int16_t menu_says(void *context, int16_t menu, int16_t item,
                         int16_t attribute)
{
    assert(menu == OMEGA_RS_MENU && item == OMEGA_DB_STEP &&
           attribute == OMEGA_MA_CHECK);
    return (int16_t)(intptr_t)context;
}

/* wrtsim()'s sink: count the `.SIM' writes. */
static int sim_writes;

static bool count_a_sim_write(void *context)
{
    (void)context;
    ++sim_writes;
    return true;
}

/* ldfld()'s sink: how many reloads, and whether they succeed. */
static int field_reloads;

static bool reload_succeeds(void *context, OmegaField *field)
{
    (void)context;
    ++field_reloads;
    omega_fldclr(field);
    return true;
}

static bool reload_fails(void *context, OmegaField *field)
{
    (void)context;
    (void)field;
    ++field_reloads;
    return false;
}

/*
 * FACT ONE, AND IT IS WHAT MAKES A SERIES POSSIBLE: R_WINS survives the
 * register wipe and NOTHING ELSE DOES.
 *
 * batlset reads register 40 into a local (`moveb %a0@(110),%d0' at 0x2D108),
 * memsets the WHOLE 98-byte register file to zero (0x2D112, Origin's
 * `memset(p, 98, 0)' -- entry 389 = 0x14C8E, length at %fp@(12) and value at
 * %fp@(15)) and writes register 40 back (0x2D12A).  NREG 98 covers the
 * sixty-six system registers AND the thirty-two user variables, which this
 * reconstruction keeps as two arrays, so the test checks both: a user
 * variable a tank's program set in the last battle is gone too.
 */
static void test_batlset_keeps_the_wins_and_wipes_everything_else(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank = stage_series(&simulation, program, sizeof(program),
                                      1, 0);
    int i;

    tank->vm.system_variables[OMEGA_CCL_SYS_WINS] = 7;
    tank->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] = 61;
    tank->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = 0x12;
    tank->vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] = 1;
    tank->vm.system_variables[OMEGA_CCL_SYS_ENEMY_X] = 44;
    tank->vm.system_variables[OMEGA_CCL_SYS_ALLY_CODE] = 99;
    for (i = 0; i < OMEGA_CCL_USER_VARIABLES; ++i) {
        tank->vm.user_variables[i] = (uint8_t)(i + 1);
    }
    tank->vm.pc = 17;
    tank->vm.cooldown = 42;
    tank->vm.return_depth = 3;

    assert(omega_batlset(&simulation));

    /* The one survivor. */
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_WINS] == 7);
    /* Everything the last battle left behind. */
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_INTERNAL_DAMAGE] == 0);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_SCAN_LOCK] == 0);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] == 0);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_ENEMY_X] == 0);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_ALLY_CODE] == 0);
    /* The wipe is 98 long, so the user variables go with them. */
    for (i = 0; i < OMEGA_CCL_USER_VARIABLES; ++i) {
        assert(tank->vm.user_variables[i] == 0);
    }
    /* tr_pc = tr_mem, tr_wait = 0, tr_depth = 0. */
    assert(tank->vm.pc == 0);
    assert(tank->vm.cooldown == 0);
    assert(tank->vm.return_depth == 0);
}

/*
 * FACT THREE: the scanner's angle and range are DERIVED from tr_part[4] and
 * stored nowhere.  Angle 4 for part 10 (`cmpiw #10 / bnes' at 0x2D1BC and
 * `moveq #4' at 0x2D1C8) and `(n - 1) % 3 + 1' otherwise (0x2D1D0..0x2D1DE);
 * range 20 below part 4, 35 below part 7 and 50 from there (0x2D1E8..0x2D200).
 *
 * The scanning revision derived exactly this pair from this same routine and
 * this one corroborates it rather than inheriting it -- the two readings are
 * independent and they agree.
 */
static void test_batlset_derives_the_scanner_angle_and_range_from_the_part(void)
{
    static const uint8_t angle[11] = {0, 1, 2, 3, 1, 2, 3, 1, 2, 3, 4};
    static const uint8_t range[11] = {20, 20, 20, 20, 35, 35, 35, 50, 50, 50,
                                      50};
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    int part;

    for (part = 1; part <= 10; ++part) {
        OmegaSimTank *tank = stage_series(&simulation, program,
                                          sizeof(program), 1, 0);

        tank->vm.parts[OMEGA_CCL_PART_SCANNER] = (uint8_t)part;
        assert(omega_batlset(&simulation));
        assert(tank->vm.system_variables[OMEGA_CCL_SYS_SCAN_ANGLE] ==
               angle[part]);
        assert(tank->vm.system_variables[OMEGA_CCL_SYS_SCAN_RANGE] ==
               range[part]);
    }
}

/*
 * The saved square, and the one place fldocc() has an original caller.
 * `simstat.posrow[i] < MAPSIZE' (`cmpib #64,%a0@ / bges' at 0x2D138) picks
 * the arm: below, the pair goes in through INVSet (0x2D154, 0x2D170) and the
 * cell is marked with fldocc(row, col) (0x2D192, entry 101); POS_NONE sends
 * the tank to the random placer instead.
 *
 * The other half of the same test is that clrdest() ran: registers 21 and 20
 * take 23 and 22, so the tank's destination is the square it is standing on.
 */
static void test_batlset_places_a_saved_square_and_marks_it(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank = stage_series(&simulation, program, sizeof(program),
                                      2, 0);

    omega_simulation_set_tank_position(&simulation, 0, 20, 41);
    /* Tank 1 keeps POS_NONE and so goes to the placer. */

    assert(omega_batlset(&simulation));

    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] == 20);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 41);
    assert((simulation.field.cell[20][41] & OMEGA_FM_TANK) != 0);
    /* clrdest(): the destination is the square it stands on. */
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_Y] == 20);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] == 41);
    assert(tank->at_destination);
    /* The placed tank is somewhere in the interior, and marked. */
    assert(simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_TANK_Y] >= 1);
    assert(simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_TANK_Y] <= 62);
    assert((simulation.field
                .cell[simulation.tanks[1].vm.system_variables
                          [OMEGA_CCL_SYS_TANK_Y]]
                     [simulation.tanks[1].vm.system_variables
                          [OMEGA_CCL_SYS_TANK_X]] &
            OMEGA_FM_TANK) != 0);
}

/*
 * FACT FIVE: A FAILED PLACEMENT ABORTS SETUP MID-ROSTER, and the original is
 * reproduced rather than tidied into an all-or-nothing.  `tstb %d0 / bnes /
 * moveq #0 / braw 0x2D338' at 0x2D1A4 returns FALSE the moment fldrnd fails,
 * so the roster is left in three states at once: the tanks already placed are
 * set up, the tank that failed has been WIPED but not derived, and the tanks
 * behind it have not been touched at all.
 */
static void test_a_failed_placement_aborts_setup_mid_roster(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank = stage_series(&simulation, program, sizeof(program),
                                      3, 0);
    int row;
    int col;

    /* Terrain '=' is noenter[0], so no square of the interior will do. */
    for (row = 0; row < OMEGA_MAP_SIZE; ++row) {
        for (col = 0; col < OMEGA_MAP_SIZE; ++col) {
            simulation.field.cell[row][col] = '=';
        }
    }
    /* Tank 0 has a saved square, so it is placed without asking fldok(). */
    omega_simulation_set_tank_position(&simulation, 0, 20, 41);
    simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_WINS] = 5;
    simulation.tanks[1].vm.user_variables[0] = 77;
    simulation.tanks[2].vm.user_variables[0] = 88;
    simulation.tanks[2].vm.pc = 23;

    assert(!omega_batlset(&simulation));

    /* Tank 0 was placed and set up in full, and it STAYS placed. */
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] == 20);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_SCAN_RANGE] == 20);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 50);
    /* Tank 1 was wiped -- that happens BEFORE the placement -- and then the
       routine left, so it has no scanner, no fuel and no square. */
    assert(simulation.tanks[1].vm.user_variables[0] == 0);
    assert(simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_WINS] == 5);
    assert(simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_SCAN_RANGE] ==
           0);
    assert(simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] ==
           0);
    /* Tank 2 was never reached at all: not even its register file. */
    assert(simulation.tanks[2].vm.user_variables[0] == 88);
    assert(simulation.tanks[2].vm.pc == 23);
    /* And the tail never ran, so numlive and the counters are untouched. */
    assert(simulation.stall_time == 0);
}

/*
 * FACT SIX: four kits and four remotes, each gated on its own special item,
 * and R_COMMLINK only for a tank on a team.  `tstb %a0@(16) / beqs' is
 * tr_spcl[SI_REPAIR] at 0x2D274 and `tstb %a0@(20)' tr_spcl[SI_LAUNCHER] at
 * 0x2D288, each followed by `moveq #4'.
 *
 * The team half is the same test from the other side: a tank whose RAW
 * roster byte is zero is counted into tmlive[TEAM_NONE], gets NO ally
 * headquarters and NO Comm-Link, where a tank on a team gets all three.
 */
static void test_batlset_gives_four_kits_and_four_remotes_with_the_item(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *fitted = stage_series(&simulation, program, sizeof(program),
                                        2, 0);
    OmegaSimTank *bare = &simulation.tanks[1];

    fitted->vm.specials[OMEGA_CCL_SPECIAL_REPAIR] = 1;
    fitted->vm.specials[OMEGA_CCL_SPECIAL_LAUNCHER] = 1;
    fitted->vm.parts[OMEGA_CCL_PART_WEAPON] = 6;
    omega_simulation_set_start_square(&simulation, 0, 9, 11);
    omega_simulation_set_start_square(&simulation, 1, 54, 52);
    omega_simulation_set_tank_team(&simulation, fitted, OMEGA_SIM_TEAM_2);

    assert(omega_batlset(&simulation));

    assert(fitted->vm.system_variables[OMEGA_CCL_SYS_KITS_LEFT] == 4);
    assert(fitted->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] == 4);
    assert(bare->vm.system_variables[OMEGA_CCL_SYS_KITS_LEFT] == 0);
    assert(bare->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] == 0);
    /* The weapon part lands in register 27 whatever the item flags say. */
    assert(fitted->vm.system_variables[OMEGA_CCL_SYS_TANK_WEAPON] == 6);
    assert(bare->vm.system_variables[OMEGA_CCL_SYS_TANK_WEAPON] == 1);
    /* Team two's own headquarters, out of strty[1]/strtx[1]. */
    assert(fitted->vm.system_variables[OMEGA_CCL_SYS_ALLY_HQ_Y] == 54);
    assert(fitted->vm.system_variables[OMEGA_CCL_SYS_ALLY_HQ_X] == 52);
    assert(fitted->vm.system_variables[OMEGA_CCL_SYS_COMMLINK] == 1);
    /* The unteamed tank gets none of it. */
    assert(bare->vm.system_variables[OMEGA_CCL_SYS_ALLY_HQ_Y] == 0);
    assert(bare->vm.system_variables[OMEGA_CCL_SYS_ALLY_HQ_X] == 0);
    assert(bare->vm.system_variables[OMEGA_CCL_SYS_COMMLINK] == 0);
    /* One in tmlive[TEAM_2] and one in tmlive[TEAM_NONE]. */
    assert(simulation.team_live[OMEGA_SIM_TEAM_NONE] == 1);
    assert(simulation.team_live[OMEGA_SIM_TEAM_1] == 0);
    assert(simulation.team_live[OMEGA_SIM_TEAM_2] == 1);
}

/*
 * The tail (0x2D30E..0x2D336): simkey = 0, seltank(0, 0) -- of which
 * `curtank = tank' is the one line a battle can observe -- numlive = numtank,
 * stalltm = 0, delcol = delrow = 0, simflip = 0.  The counters are rebuilt
 * from scratch, so a roster whose bookkeeping has drifted is put right.
 */
static void test_batlset_rebuilds_the_counters_and_follows_tank_zero(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank = stage_series(&simulation, program, sizeof(program),
                                      4, 0);

    (void)tank;
    simulation.curtank = 3;
    simulation.live_count = 1;
    simulation.stall_time = 900;
    simulation.del_row = 4;
    simulation.del_col = -5;
    simulation.alternate_pass = true;
    simulation.team_live[OMEGA_SIM_TEAM_NONE] = 99;
    simulation.team_live[OMEGA_SIM_TEAM_1] = 99;

    assert(omega_batlset(&simulation));

    assert(simulation.curtank == 0);
    assert(simulation.live_count == 4);
    assert(simulation.stall_time == 0);
    assert(simulation.del_row == 0 && simulation.del_col == 0);
    assert(!simulation.alternate_pass);
    assert(simulation.team_live[OMEGA_SIM_TEAM_NONE] == 4);
    assert(simulation.team_live[OMEGA_SIM_TEAM_1] == 0);
}

/*
 * batlset's fuel write is a DIRECT `moveb' (0x2D21C) and is therefore NOT
 * clamped to 0..100: the WORD product is truncated to a byte.  A legal
 * design's fuel part is 1..10, which gives 10..100 and cannot show the
 * difference, so this drives an illegal one -- part 26 gives 260, and 260 is
 * 4 in a byte where a clamp would give 100.
 */
static void test_the_battle_start_fuel_is_truncated_and_not_clamped(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank = stage_series(&simulation, program, sizeof(program),
                                      1, 0);

    tank->vm.parts[OMEGA_CCL_PART_FUEL] = 26;
    assert(omega_batlset(&simulation));
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 4);
    /* And a legal one is the plain product. */
    tank->vm.parts[OMEGA_CCL_PART_FUEL] = 10;
    assert(omega_batlset(&simulation));
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 100);
}

/*
 * FACT FOUR, first half: fldrnd() sets the occupancy bit BY HAND -- `bset
 * #7,%a0@' at 0x617E on `fldmap[row] + col' -- and not through fldocc(),
 * which its own caller uses four instructions earlier.  The square goes into
 * the tank's own registers 23 and 22 through INVSet.
 *
 * `rand(62) + 1' is pinned at both ends by forcing the generator: 0 gives row
 * 1 and column 1, and 61 -- rand()'s top answer for 62 -- gives 62 and 62.
 * So neither axis can ever be 0 or MAPLAST, which is the wall border.
 */
static void test_fldrnd_marks_the_square_by_hand(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank = stage_series(&simulation, program, sizeof(program),
                                      1, 0);

    static const uint8_t bottom[2] = {0, 61};
    static const uint8_t top[2] = {61, 0};
    int probe;

    (void)tank;
    /* The FIRST roll is the row and the second the column, so an exchange of
       the pair lands somewhere else in both halves below. */
    roll_turn = 0;
    omega_simulation_set_random_source(&simulation, alternating_roll,
                                       (void *)(uintptr_t)bottom);
    assert(omega_fldrnd(&simulation, 0) != 0);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_TANK_Y) == 1);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_TANK_X) == 62);
    assert((simulation.field.cell[1][62] & OMEGA_FM_TANK) != 0);

    omega_fldclr(&simulation.field);
    roll_turn = 0;
    omega_simulation_set_random_source(&simulation, alternating_roll,
                                       (void *)(uintptr_t)top);
    assert(omega_fldrnd(&simulation, 0) != 0);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_TANK_Y) == 62);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_TANK_X) == 1);
    assert((simulation.field.cell[62][1] & OMEGA_FM_TANK) != 0);

    /*
     * And the LIMIT is 62, not MAPSIZE: three hundred candidates off the real
     * generator never leave the interior, because `rand(62) + 1' is 1..62 and
     * rows and columns 0 and MAPLAST are the wall border.  A blank grid is
     * terrain code 0, which fldok() accepts, so a limit of 63 would put a
     * tank on the border rather than being refused there.
     */
    omega_simulation_set_random_source(&simulation, NULL, NULL);
    for (probe = 0; probe < 300; ++probe) {
        omega_fldclr(&simulation.field);
        assert(omega_fldrnd(&simulation, 0) != 0);
        assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_TANK_Y) >= 1);
        assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_TANK_Y) <= 62);
        assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_TANK_X) >= 1);
        assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_TANK_X) <= 62);
    }
}

/*
 * FACT FOUR, second half: a NEGATIVE argument writes a TEAM's start square
 * instead of a tank's registers, at index `-1 - n' (`moveq #-1,%d0 / subw
 * %fp@(8),%d0' at 0x6126 and 0x6136).  So fldrnd(-1) is team one's and
 * fldrnd(-2) team two's -- and NO occupancy bit is set, because a start
 * square is terrain and not a tank.
 */
static void test_a_negative_fldrnd_writes_a_start_square_and_no_tank_bit(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;

    static const uint8_t square[2] = {9, 40};

    (void)stage_series(&simulation, program, sizeof(program), 1, 0);
    roll_turn = 0;
    omega_simulation_set_random_source(&simulation, alternating_roll,
                                       (void *)(uintptr_t)square);

    assert(omega_fldrnd(&simulation, -1) != 0);
    assert(simulation.start_y[0] == 10 && simulation.start_x[0] == 41);
    assert(simulation.start_y[1] == 0 && simulation.start_x[1] == 0);
    /* No tank bit, and the tank's own registers were not touched. */
    assert((simulation.field.cell[10][41] & OMEGA_FM_TANK) == 0);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_TANK_Y) == 0);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_TANK_X) == 0);

    /* Team two goes in the other slot -- and (10, 41) is now refused by
       fldok(), because a start square is never a start square twice, so the
       next free candidate is wherever the sweep finds one. */
    roll_turn = 0;
    assert(omega_fldrnd(&simulation, -2) != 0);
    assert(simulation.start_y[0] == 10 && simulation.start_x[0] == 41);
    assert(simulation.start_y[1] != 0);
    assert(!(simulation.start_y[1] == 10 && simulation.start_x[1] == 41));
}

/*
 * The five hundred darts and the sweep behind them.  With the generator
 * forced onto one square that fldok() refuses, all 500 candidates miss and
 * the routine falls back to a straight scan of the interior, row 1..62 by
 * column 1..62, taking the FIRST square that passes -- which is why the
 * answer here is (1, 1) and not anything nearer the forced candidate.
 *
 * And when the whole interior is refused as well it answers 0, which is the
 * only way batlset() can fail.
 */
static void test_fldrnd_falls_back_to_a_sweep_and_then_gives_up(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    int row;
    int col;

    (void)stage_series(&simulation, program, sizeof(program), 1, 0);
    omega_simulation_set_random_source(&simulation, fixed_roll,
                                       (void *)(uintptr_t)29u);
    /*
     * (30, 30) is the forced candidate, and ',' is nostart[0] -- terrain a
     * tank may cross but may not START on.  Only the PLACER's question
     * refuses it, so this also pins the literal -1 fldrnd hands fldok():
     * asking with `n' instead would accept the square and never sweep.
     */
    simulation.field.cell[30][30] = ',';

    assert(omega_fldrnd(&simulation, 0) != 0);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_TANK_Y) == 1);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_TANK_X) == 1);

    /*
     * Now refuse everything, including the sweep's own squares -- and refuse
     * it with nostart[] terrain again, so that the literal -1 the SWEEP hands
     * fldok() is load-bearing too: asking with `n' would accept (1, 1) and
     * answer success where the original gives up.
     */
    for (row = 0; row < OMEGA_MAP_SIZE; ++row) {
        for (col = 0; col < OMEGA_MAP_SIZE; ++col) {
            simulation.field.cell[row][col] = ',';
        }
    }
    omega_invset(&simulation, 0, OMEGA_CCL_SYS_TANK_Y, 0);
    assert(omega_fldrnd(&simulation, 0) == 0);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_TANK_Y) == 0);
}

/*
 * FACT SEVEN AND FACT EIGHT: savesim()'s renumbering, and the only reset of
 * the scoreboard in the whole game.
 *
 * Two counters from 1 run INDEPENDENTLY over the same array in roster order,
 * `tkteams[i] |= b << TM_PLACE' and `|= c << TM_PLACE' (0x80F6, 0x8116), so
 * the first TEAM_1 tank is place 1 and so is the first TEAM_2 tank.  Then
 * `memset(tkranks, 105, 0)' (0x8136, Origin's (p, LENGTH, value) on its
 * second call site this revision confirms) and `numbatl = 0' (0x8140).
 *
 * A tank with no team keeps a place of 0, which is what makes batlset's
 * `if (simcpu.tkteams[i])' a team test at all.
 */
static void test_savesim_numbers_the_teams_and_wipes_the_scoreboard(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank = stage_series(&simulation, program, sizeof(program),
                                      5, 0);
    int i;
    int place;

    (void)tank;
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[0],
                                   OMEGA_SIM_TEAM_1);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[1],
                                   OMEGA_SIM_TEAM_2);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[2],
                                   OMEGA_SIM_TEAM_1);
    /* Tank 3 has no team at all. */
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[4],
                                   OMEGA_SIM_TEAM_2);
    for (i = 0; i < OMEGA_SIMULATION_MAX_TANKS; ++i) {
        for (place = 0; place < OMEGA_SIM_PLACES; ++place) {
            simulation.tkranks[i][place] = (uint8_t)(i + place + 1);
        }
    }
    simulation.numbatl = 12;
    sim_writes = 0;
    omega_simulation_set_write_sim(&simulation, count_a_sim_write, NULL);

    assert(omega_savesim(&simulation));

    /* Team one: places 1 and 2.  Team two: places 1 and 2 as well. */
    assert(simulation.tkteams[0] == (uint8_t)((1 << OMEGA_TM_PLACE) |
                                              OMEGA_SIM_TEAM_1));
    assert(simulation.tkteams[1] == (uint8_t)((1 << OMEGA_TM_PLACE) |
                                              OMEGA_SIM_TEAM_2));
    assert(simulation.tkteams[2] == (uint8_t)((2 << OMEGA_TM_PLACE) |
                                              OMEGA_SIM_TEAM_1));
    assert(simulation.tkteams[3] == 0);
    assert(simulation.tkteams[4] == (uint8_t)((2 << OMEGA_TM_PLACE) |
                                              OMEGA_SIM_TEAM_2));
    /* All 105 cells, not just the five tanks on the roster. */
    for (i = 0; i < OMEGA_SIMULATION_MAX_TANKS; ++i) {
        for (place = 0; place < OMEGA_SIM_PLACES; ++place) {
            assert(simulation.tkranks[i][place] == 0);
        }
    }
    assert(simulation.numbatl == 0);
    assert(sim_writes == 1);
}

/*
 * The place nibble reaches play, and it reaches it through batlset: register
 * 26 is `PLACEOF(i) & TM_TEAM', the high nibble of the raw roster byte
 * (`asrw #4 / andiw #15' at 0x2D254).  So a tank's program can read which
 * number it is within its own team, and the number only exists once the
 * simulation has been saved.
 */
static void test_the_place_nibble_reaches_register_twenty_six(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;

    (void)stage_series(&simulation, program, sizeof(program), 3, 0);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[0],
                                   OMEGA_SIM_TEAM_1);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[1],
                                   OMEGA_SIM_TEAM_1);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[2],
                                   OMEGA_SIM_TEAM_1);

    /* Before the save nobody has a place. */
    assert(omega_batlset(&simulation));
    assert(simulation.tanks[0].vm.system_variables[OMEGA_CCL_SYS_TANK_NUM] ==
           0);

    assert(omega_savesim(&simulation));
    assert(omega_batlset(&simulation));

    assert(simulation.tanks[0].vm.system_variables[OMEGA_CCL_SYS_TANK_NUM] ==
           1);
    assert(simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_TANK_NUM] ==
           2);
    assert(simulation.tanks[2].vm.system_variables[OMEGA_CCL_SYS_TANK_NUM] ==
           3);
}

/*
 * THE RAW ROSTER BYTE AND THE TEAM NIBBLE REALLY CAN DIFFER, which closes the
 * limit of evidence the scanning and lock revisions both recorded.
 * savesim() writes a place; clearing the team afterwards leaves a byte whose
 * high nibble is set and whose low nibble is 0.  Three places in the game read
 * the WHOLE byte, and this drives two of them:
 *
 *   batlset  `if (simcpu.tkteams[i])' (0x2D2A0) takes the TEAM arm, so the
 *            tank gets a Comm-Link it has no team to use
 *   launscn  `tkteams[i] == 0 || TEAMOF(i) != TEAMOF(simcur)' (0x2BFB4)
 *            refuses a candidate that the nibble alone would accept
 */
static void test_a_place_without_a_team_is_still_a_team_to_the_raw_byte(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *launcher = stage_series(&simulation, program,
                                          sizeof(program), 2, 0);

    omega_simulation_set_tank_team(&simulation, &simulation.tanks[0],
                                   OMEGA_SIM_TEAM_1);
    omega_simulation_set_tank_team(&simulation, &simulation.tanks[1],
                                   OMEGA_SIM_TEAM_1);
    assert(omega_savesim(&simulation));
    /* Back to no team, but the places stay: 0x10 and 0x20. */
    simulation.tanks[0].team = OMEGA_SIM_TEAM_NONE;
    simulation.tanks[1].team = OMEGA_SIM_TEAM_NONE;
    simulation.tkteams[0] = (uint8_t)(1 << OMEGA_TM_PLACE);
    simulation.tkteams[1] = (uint8_t)(2 << OMEGA_TM_PLACE);

    assert(omega_batlset(&simulation));
    /* The raw byte is non-zero, so batlset took the TEAM arm. */
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_COMMLINK] == 1);
    assert(simulation.team_live[OMEGA_SIM_TEAM_NONE] == 2);

    /* And launscn refuses the other tank, where `team == 0' would admit it. */
    park(&simulation, launcher, 30, 30, 53);
    park(&simulation, &simulation.tanks[1], 30, 34, 53);
    launcher->vm.specials[OMEGA_CCL_SPECIAL_LAUNCHER] = 1;
    launcher->vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] = 1;
    omega_launscn(&simulation, launcher);
    assert(launcher->vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] == 0);
}

/*
 * simval() (0x2D67A): read display value n, over the dense switch helper
 * whose inline table at 0x2D686 is bounds 0 and 3.  Case 3 is the RESET the
 * panel does when it starts over, and it is why simidle() calls simval(3)
 * after a battle -- it answers 0 and clears the pair, delcol first.
 */
static void test_simval_reads_three_values_and_case_three_resets_the_pair(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;

    (void)stage_series(&simulation, program, sizeof(program), 3, 0);
    simulation.live_count = 2;
    simulation.del_row = 5;
    simulation.del_col = -7;

    assert(omega_simval(&simulation, 0) == 2);
    assert(omega_simval(&simulation, 1) == 5);
    assert(omega_simval(&simulation, 2) == -7);
    /* Outside 0..3 the default displacement answers 0 and changes nothing. */
    assert(omega_simval(&simulation, 4) == 0);
    assert(simulation.del_row == 5 && simulation.del_col == -7);

    assert(omega_simval(&simulation, 3) == 0);
    assert(simulation.del_row == 0 && simulation.del_col == 0);
    /* numlive is a read and case 3 does not touch it. */
    assert(omega_simval(&simulation, 0) == 2);
}

/*
 * rstbatl() (0x27902): the simulation half.  The two headquarters are stamped
 * back onto the reloaded grid -- each behind `if (simcpu.strty[i])', so a
 * team with no square is not stamped -- then batlset(), simrun = -1, simstep
 * from the menu, and simval(3).
 *
 * fldset()'s own exception for code 83 is what keeps FM_TANK off a start
 * square, which is why the two stamped cells are TR_HQ and nothing else.
 */
static void test_rstbatl_stamps_both_headquarters_and_sets_the_run_flags(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank = stage_series(&simulation, program, sizeof(program),
                                      1, 0);

    omega_simulation_set_start_square(&simulation, 0, 9, 11);
    omega_simulation_set_start_square(&simulation, 1, 54, 52);
    omega_simulation_set_menu_query(&simulation, menu_says,
                                    (void *)(intptr_t)-1);
    simulation.simrun = 0;
    simulation.simstep = 0;
    simulation.del_row = 3;
    simulation.del_col = 4;
    tank->vm.pc = 9;
    tank->vm.system_variables[OMEGA_CCL_SYS_WINS] = 2;

    omega_rstbatl(&simulation);

    assert(simulation.field.cell[9][11] == OMEGA_TR_HQ);
    assert(simulation.field.cell[54][52] == OMEGA_TR_HQ);
    /* batlset() ran: the register file was wiped and the tank was placed. */
    assert(tank->vm.pc == 0);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_WINS] == 2);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 50);
    assert(simulation.live_count == 1);
    /* The three flags. */
    assert(simulation.simrun == -1);
    assert(simulation.simstep == -1);
    assert(simulation.del_row == 0 && simulation.del_col == 0);

    /* A team with no start row is not stamped. */
    omega_simulation_init(&simulation);
    assert(omega_simulation_add_tank(&simulation, program, sizeof(program),
                                     NULL) == OMEGA_CCL_OK);
    omega_simulation_set_start_square(&simulation, 1, 54, 52);
    omega_rstbatl(&simulation);
    assert(simulation.field.cell[54][52] == OMEGA_TR_HQ);
    assert(simulation.field.cell[0][0] == 0);
}

/*
 * ldfld()'s answer guards THE WHOLE of rstbatl's second half (`if
 * (ldfld(...))' at 0x27988): a battlefield that cannot be read leaves the
 * battle standing exactly as it was -- no stamps, no batlset(), no flags.
 */
static void test_rstbatl_does_nothing_when_the_battlefield_cannot_be_read(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank = stage_series(&simulation, program, sizeof(program),
                                      1, 0);

    omega_simulation_set_start_square(&simulation, 0, 9, 11);
    field_reloads = 0;
    omega_simulation_set_load_field(&simulation, reload_fails, NULL);
    tank->vm.pc = 9;
    tank->vm.user_variables[0] = 44;

    omega_rstbatl(&simulation);

    assert(field_reloads == 1);
    assert(simulation.field.cell[9][11] == 0);
    assert(tank->vm.pc == 9);
    assert(tank->vm.user_variables[0] == 44);
    assert(simulation.simrun == 0);
}

/*
 * THE SERIES.  simidle()'s `if (batlcur < batltot)' (0x26DAA) is what turns
 * one battle into a run of them: the counter has already been stepped, so a
 * run of n battles plays 0..n - 1 and ends when batlcur reaches n.  On the
 * other arm the two endings differ by SCREEN -- the clearance evaluation goes
 * to the promotion board (`nxtscr = SCR_PROMO', 0x26DBC) and a simulation
 * stops with a message box and clears simrun and simstep (0x26DE0).
 */
static void test_the_series_runs_to_batltot_and_then_ends(void)
{
    /* Four opcodes, because the last probe below restarts a finished run
       without rstbatl() to put the program counter back. */
    const uint8_t program[] = {0x33, 0x33, 0x33, 0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank = stage_series(&simulation, program, sizeof(program),
                                      1, 0);
    bool over;
    bool promotion;
    bool completed;

    (void)tank;
    assert(omega_batlset(&simulation));
    omega_simulation_set_battle_count(&simulation, 2);
    field_reloads = 0;
    omega_simulation_set_load_field(&simulation, reload_succeeds, NULL);
    simulation.simrun = -1;
    simulation.simstep = -1;

    /* Battle 0: one tank, so simover() is true at once.  Another follows. */
    assert(omega_simidle_series(&simulation, &over, &promotion, &completed) ==
           OMEGA_CCL_OK);
    assert(over && !promotion && !completed);
    assert(simulation.batlcur == 1);
    assert(field_reloads == 1);
    assert(simulation.simrun == -1);

    /* Battle 1 is the last: batlcur reaches batltot and the run ends. */
    assert(omega_simidle_series(&simulation, &over, &promotion, &completed) ==
           OMEGA_CCL_OK);
    assert(over && !promotion && completed);
    assert(simulation.batlcur == 2);
    assert(field_reloads == 1);
    assert(simulation.simrun == 0 && simulation.simstep == 0);

    /* The same ending on the evaluation screen goes to the promotion board
       instead, and leaves the two flags alone. */
    simulation.batlcur = 2;
    simulation.simmode = OMEGA_SM_EVAL;
    simulation.simrun = -1;
    simulation.simstep = -1;
    simulation.del_row = 6;
    simulation.del_col = 7;
    assert(omega_simidle_series(&simulation, &over, &promotion, &completed) ==
           OMEGA_CCL_OK);
    assert(over && promotion && !completed);
    assert(simulation.simrun == -1 && simulation.simstep == -1);
    /* simidle's OWN simval(3) (0x26D72), on an arm that does not reach
       rstbatl() and so cannot be borrowing rstbatl's. */
    assert(simulation.del_row == 0 && simulation.del_col == 0);
}

/*
 * THE HEADLINE OF THE WHOLE STAGE: R_WINS accumulates across the battles of a
 * series and nothing else does.  Three battles, three register wipes, and the
 * victory count comes out at three while a user variable written during a
 * battle does not survive the next setup.
 *
 * numbatl counts the battles and tkranks[] records the places, and NOTHING
 * clears either between battles -- only savesim() does, which is what the last
 * two assertions show.
 */
static void test_wins_accumulate_across_the_battles_of_a_series(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank = stage_series(&simulation, program, sizeof(program),
                                      1, 0);
    bool completed = false;
    int battle;

    assert(omega_batlset(&simulation));
    omega_simulation_set_battle_count(&simulation, 3);
    omega_simulation_set_load_field(&simulation, reload_succeeds, NULL);

    for (battle = 0; battle < 3; ++battle) {
        tank->vm.user_variables[0] = (uint8_t)(battle + 1);
        assert(omega_simidle_series(&simulation, NULL, NULL, &completed) ==
               OMEGA_CCL_OK);
        /* rstbatl() wiped it, except after the LAST battle, where the run
           ends instead of setting another one up. */
        assert(tank->vm.user_variables[0] ==
               (battle == 2 ? (uint8_t)(battle + 1) : 0));
        assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_WINS) ==
               (int16_t)(battle + 1));
    }
    assert(completed);
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_WINS) == 3);
    assert(simulation.numbatl == 3);
    assert(simulation.tkranks[0][0] == 3);

    /* savesim() is the only thing that clears either. */
    assert(omega_savesim(&simulation));
    assert(simulation.numbatl == 0);
    assert(simulation.tkranks[0][0] == 0);
    /* And it does NOT clear R_WINS, which is setbatl's job and not its. */
    assert(omega_invget(&simulation, 0, OMEGA_CCL_SYS_WINS) == 3);
}

/*
 * The `.SIM' is rewritten BETWEEN battles, and only for an open `.SIM' off
 * the test screen: `if (prtkind == PK_SIM && simmode != SM_TEST)' at 0x26D80
 * and 0x26D88.  Note what it calls -- wrtsim DIRECTLY, not savesim() -- so
 * the place renumbering and the two wipes do NOT happen between battles, and
 * the rankings on disc are cumulative.
 */
static void test_the_sim_is_rewritten_only_for_an_open_sim_off_the_test_screen(void)
{
    static const struct {
        int16_t prtkind;
        int16_t simmode;
        int writes;
    } cases[] = {
        {OMEGA_PK_SIM, OMEGA_SM_SIM, 1},
        {OMEGA_PK_SIM, OMEGA_SM_EVAL, 1},
        {OMEGA_PK_SIM, OMEGA_SM_TEST, 0},
        {0, OMEGA_SM_SIM, 0},
        {3, OMEGA_SM_SIM, 0}
    };
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    size_t which;

    for (which = 0; which < sizeof(cases) / sizeof(cases[0]); ++which) {
        OmegaSimTank *tank = stage_series(&simulation, program,
                                          sizeof(program), 1, 0);

        (void)tank;
        assert(omega_batlset(&simulation));
        omega_simulation_set_battle_count(&simulation, 4);
        omega_simulation_set_load_field(&simulation, reload_succeeds, NULL);
        simulation.prtkind = cases[which].prtkind;
        simulation.simmode = cases[which].simmode;
        simulation.tkteams[0] = OMEGA_SIM_TEAM_1;
        simulation.tanks[0].team = OMEGA_SIM_TEAM_1;
        sim_writes = 0;
        omega_simulation_set_write_sim(&simulation, count_a_sim_write, NULL);

        assert(omega_simidle_series(&simulation, NULL, NULL, NULL) ==
               OMEGA_CCL_OK);

        assert(sim_writes == cases[which].writes);
        /* It is wrtsim and not savesim: no renumbering, no wipe. */
        assert(simulation.tkteams[0] == OMEGA_SIM_TEAM_1);
        assert(simulation.numbatl == 1);
    }
}

/* ------------------------------------------------------------------ */
/* THE FORTY PREDICATE IF STATEMENTS.                                   */
/* ------------------------------------------------------------------ */

/*
 * The eight predicates that need the simulation take (simulation, tank)
 * rather than a bare VM, so they get their own answer helper over the same
 * `if_program': one IF over a two-byte label whose target is the byte right
 * after it, so a taken branch lands on 4 and an untaken one on 2.
 */
typedef OmegaCclResult (*SimIf)(OmegaSimulation *, OmegaSimTank *);

static bool sim_if_answer(SimIf fn, OmegaSimulation *simulation,
                          OmegaSimTank *tank)
{
    tank->vm.pc = 0;
    assert(fn(simulation, tank) == OMEGA_CCL_OK);
    assert(tank->vm.pc == 4 || tank->vm.pc == 2);
    return tank->vm.pc == 4;
}

/*
 * IF TANK TREADS ARE FUNCTIONAL (slot 14, 0x2BDDC) and ARE NOT FUNCTIONAL
 * (slot 15, 0x2B9E4) are ONE register and nothing else -- `cmpib #100,
 * %a0@(94)' with `slt' against `sge'.  The pair is COMPLEMENTARY over every
 * value, and 99 against 100 is where the line is.
 *
 * What the pair does NOT read is the part.  Every other member of the
 * FUNCTIONAL family asks `tr_reg[d] < 100 && tr_part[p]' -- the scanner forms
 * do, and so do the two broken weapon ones -- but there is no `tstb %a0@(n)'
 * anywhere in these two handlers' 24 and 26 bytes, so a tank built with no
 * treads at all still answers FUNCTIONAL.
 */
static void test_the_treads_pair_is_one_register_with_no_part(void)
{
    OmegaCclVm vm;
    int value;

    omega_ccl_vm_init(&vm, if_program, sizeof(if_program));
    arm_tank(&vm, 1, 5);

    for (value = 0; value <= 100; ++value) {
        vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = (uint8_t)value;
        assert(if_answer(&vm, 0x0e) == (value < 100));
        assert(if_answer(&vm, 0x0f) == (value >= 100));
        /* Complementary, asserted as such rather than inferred. */
        assert(if_answer(&vm, 0x0e) != if_answer(&vm, 0x0f));
    }

    /* 99 is still functional and 100 is not: the boundary, both ways. */
    vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = 99;
    assert(if_answer(&vm, 0x0e) && !if_answer(&vm, 0x0f));
    vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = 100;
    assert(!if_answer(&vm, 0x0e) && if_answer(&vm, 0x0f));

    /* No chassis, no drive, no weapon and no scanner, and the answer does
       not move: the part is not consulted. */
    vm.system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] = 0;
    memset(vm.parts, 0, sizeof(vm.parts));
    assert(if_answer(&vm, 0x0e) && !if_answer(&vm, 0x0f));
}

/*
 * IF SHIELD IS UP (slot 18, 0x2BD68) and IS DOWN (slot 19, 0x2BD50): one
 * byte, register 60, read as a value against read as `== 0'.  Complementary,
 * and the Shield special item is NOT consulted by either -- which matters,
 * because RAISE SHIELD and LOWER SHIELD both test it, so a tank with no
 * shield can never raise one and these two will say so for ever.
 */
static void test_the_shield_pair_ignores_the_shield_item(void)
{
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, if_program, sizeof(if_program));
    arm_tank(&vm, 1, 5);

    vm.specials[OMEGA_CCL_SPECIAL_SHIELD] = 0;
    vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] = 0;
    assert(!if_answer(&vm, 0x12) && if_answer(&vm, 0x13));

    /* A register set without the item: UP, and the item still absent. */
    vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] = 1;
    assert(if_answer(&vm, 0x12) && !if_answer(&vm, 0x13));
    assert(vm.specials[OMEGA_CCL_SPECIAL_SHIELD] == 0);

    /* The item without the register: DOWN. */
    vm.specials[OMEGA_CCL_SPECIAL_SHIELD] = 1;
    vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] = 0;
    assert(!if_answer(&vm, 0x12) && if_answer(&vm, 0x13));

    /* Any non-zero value is UP, not just 1. */
    vm.system_variables[OMEGA_CCL_SYS_SHIELD_UP] = 200;
    assert(if_answer(&vm, 0x12) && !if_answer(&vm, 0x13));
}

/*
 * IF MOVEMENT IS OBSTRUCTED (slot 39, 0x2BC38) and IS NOT OBSTRUCTED
 * (slot 40, 0x2B90A) ask `register 15 == 1', not `!= 0'.  So the pair is
 * complementary, and BOTH answer about the very next square only: an
 * obstruction two squares off is not obstructing movement, and a range of
 * zero -- nothing ever detected -- is NOT OBSTRUCTED.
 *
 * Slot 40's number is the one recon/omega/ifobstr.c's header once had wrong;
 * it is read here out of the Macintosh optab (entry 545).
 */
static void test_the_obstruction_pair_asks_about_the_next_square_only(void)
{
    OmegaCclVm vm;
    int d;

    omega_ccl_vm_init(&vm, if_program, sizeof(if_program));
    arm_tank(&vm, 1, 5);

    for (d = 0; d <= 8; ++d) {
        vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_DIST] = (uint8_t)d;
        assert(if_answer(&vm, 0x27) == (d == 1));
        assert(if_answer(&vm, 0x28) == (d != 1));
    }

    /* Nothing sensed reads as clear, which is the trap in the statement. */
    vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_DIST] = 0;
    assert(!if_answer(&vm, 0x27) && if_answer(&vm, 0x28));
    /* And the TYPE register is not what either reads. */
    vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_TYPE] = 7;
    assert(!if_answer(&vm, 0x27) && if_answer(&vm, 0x28));
}

/*
 * IF TANK IS ALIGNED WITH SCANNER (slot 41, 0x2B622) and IS NOT ALIGNED
 * (slot 42, 0x2B868) are register 1 against register 19 -- the scanner head
 * against the hull -- with no mask, no part and no damage register.
 *
 * The pair is complementary, and it is checked here against a REFUSED ALIGN:
 * ALIGN SCANNER WITH TANK (slot 80) is gated on the weapon, so a tank with a
 * wrecked gun cannot bring the two headings together, and this pair reports
 * exactly that rather than the heading the statement asked for.
 */
static void test_the_align_pair_compares_the_two_heading_registers(void)
{
    OmegaCclVm vm;
    uint8_t turned = 0xff;
    int a;

    omega_ccl_vm_init(&vm, if_program, sizeof(if_program));
    arm_tank(&vm, 1, 5);
    omega_ccl_vm_set_turn_sink(&vm, capture_turn, &turned);
    omega_ccl_vm_set_scanner_sink(&vm, capture_turn, &turned);

    for (a = 0; a < 8; ++a) {
        vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] = (uint8_t)a;
        vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = (uint8_t)a;
        assert(if_answer(&vm, 0x29) && !if_answer(&vm, 0x2a));
        vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] =
            (uint8_t)((a + 1) & 7);
        assert(!if_answer(&vm, 0x29) && if_answer(&vm, 0x2a));
    }

    /* A wrecked weapon: ALIGN SCANNER WITH TANK is refused, the two headings
       stay apart, and the pair says NOT ALIGNED. */
    vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] = OMEGA_CCL_NORTH;
    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_SOUTH;
    vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] = OMEGA_CCL_DAMAGE_MAX;
    vm.pc = 0;
    assert(omega_ccl_execute_opcode(&vm, 0x50) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
           OMEGA_CCL_NORTH);
    assert(!if_answer(&vm, 0x29) && if_answer(&vm, 0x2a));
}

/*
 * THE FOUR STORED-PAIR FACING FORMS -- slots 43 and 44 over the ENEMY triple
 * (offsets 79, 80 = registers 9, 10) and 47 and 48 over ENEMYHQ (112, 113 =
 * 42, 43).  Each pushes the X register FIRST, which makes it the helper's
 * SECOND argument, the column.
 *
 * The squares are MIRRORED about the tank so that a pair read backwards, or
 * the other triple read instead, points somewhere else in every case: the
 * enemy tank is due EAST and the enemy HQ due SOUTH, and (row, col) read the
 * wrong way round turns each into the other's heading.
 */
static void test_the_four_stored_pair_facing_forms_read_row_first(void)
{
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, if_program, sizeof(if_program));
    arm_tank(&vm, 1, 5);
    vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 20;
    vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 20;
    /* The enemy TANK is due east: same row, bigger column. */
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_Y] = 20;
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_X] = 30;
    /* The enemy HQ is due south: bigger row, same column. */
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_HQ_Y] = 30;
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X] = 20;

    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_EAST;
    assert(if_answer(&vm, 0x2b) && !if_answer(&vm, 0x2c));   /* FACING TANK */
    assert(!if_answer(&vm, 0x2f) && if_answer(&vm, 0x30));   /* FACING HQ   */

    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_SOUTH;
    assert(!if_answer(&vm, 0x2b) && if_answer(&vm, 0x2c));
    assert(if_answer(&vm, 0x2f) && !if_answer(&vm, 0x30));

    /* Reading the pair backwards would make the tank SOUTH and the HQ EAST,
       which the two assertions above have already refused.  Reading the
       OTHER triple would answer the other statement's question, which the
       cross-pairing above refuses too. */

    /* Neither form checks that anything was scanned: a triple still at
       (0, 0) from a tank at (20, 20) is the board's top-left corner, which
       is north-west of it. */
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_Y] = 0;
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_X] = 0;
    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_NORTHWEST;
    assert(if_answer(&vm, 0x2b) && !if_answer(&vm, 0x2c));
}

/*
 * THE FACING FAMILY FOLDS dirto()'s ANSWER ITSELF, at 0x2B5B4 and 0x2B600,
 * and so inherits both of dirto()'s odd answers:
 *
 *   DUE NORTH comes back as 8, and `andiw #7' makes it DIR_N -- so a tank
 *   pointing north and asked whether it faces a square due north answers YES
 *   BY ACCIDENT, and one pointing north-west answers no.
 *   THE SAME SQUARE comes back as -1, and the mask makes it 7 -- so a tank
 *   asked whether it faces the square it is standing on answers YES only
 *   while its hull is pointing NORTH-WEST.
 *
 * Both are checked on the POSITIVE and the NEGATIVE helper, because a
 * "corrected" dirto would move them together.
 */
static void test_the_facing_family_inherits_dirtos_two_odd_answers(void)
{
    /* Operands are (column, row); the label at 3..4 points at 6, so a taken
       branch lands on 6 and an untaken one on 5. */
    static const uint8_t north[] = {0x45, 20, 10, 0x00, 0x06, 0xff, 0x33};
    static const uint8_t here[] = {0x45, 20, 20, 0x00, 0x06, 0xff, 0x33};
    static const uint8_t nnorth[] = {0x4f, 20, 10, 0x00, 0x06, 0xff, 0x33};
    static const uint8_t nhere[] = {0x4f, 20, 20, 0x00, 0x06, 0xff, 0x33};
    static const struct {
        const uint8_t *program;
        uint8_t opcode;
        uint8_t dir;
        uint16_t pc;
    } cases[] = {
        /* DUE NORTH: dirto answers 8, the mask makes it DIR_N, so a tank
           pointing north says YES -- by accident -- and one pointing
           north-west says no. */
        {north, 0x45, OMEGA_CCL_NORTH, 6},
        {north, 0x45, OMEGA_CCL_NORTHWEST, 5},
        {nnorth, 0x4f, OMEGA_CCL_NORTH, 5},
        {nnorth, 0x4f, OMEGA_CCL_NORTHWEST, 6},
        /* THE SAME SQUARE: dirto answers -1, the mask makes it 7, so only a
           hull pointing north-west says YES. */
        {here, 0x45, OMEGA_CCL_NORTHWEST, 6},
        {here, 0x45, OMEGA_CCL_NORTH, 5},
        {nhere, 0x4f, OMEGA_CCL_NORTHWEST, 5},
        {nhere, 0x4f, OMEGA_CCL_NORTH, 6}
    };
    OmegaCclVm vm;
    size_t i;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        omega_ccl_vm_init(&vm, cases[i].program, 7);
        arm_tank(&vm, 1, 5);
        vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 20;
        vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 20;
        vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = cases[i].dir;
        vm.pc = 1;
        assert(omega_ccl_execute_opcode(&vm, cases[i].opcode) == OMEGA_CCL_OK);
        assert(vm.pc == cases[i].pc);
    }
}

/*
 * IF TANK FACING <x> <y> (slot 69, 0x2B82A) and IF TANK NOT FACING <x> <y>
 * (slot 79, 0x2B8C8) FETCH THE COLUMN FIRST, which the two-byte frame is the
 * whole of the evidence for.
 *
 * The target is ASYMMETRIC and the question is asked from TWO tank squares,
 * so the double swap that has hidden this bug class in this directory before
 * -- exchanging the operands AND the two position registers, which cancels
 * out from one square -- cannot pass either.  The program counter is checked
 * as well, so a handler that consumed one operand or three would fail.
 */
static void test_if_facing_xy_fetches_the_column_first(void)
{
    /* FACING (column 30, row 10), then the label; a taken branch lands on 6
       and an untaken one on 5. */
    static const uint8_t program[] = {0x45, 30, 10, 0x00, 0x06, 0xff, 0x33};
    static const uint8_t nprogram[] = {0x4f, 30, 10, 0x00, 0x06, 0xff, 0x33};
    OmegaCclVm vm;

    /* From (20, 20), (row 10, column 30) is NORTH-EAST.  Swapping the
       operands would make it (row 30, column 10), SOUTH-WEST. */
    omega_ccl_vm_init(&vm, program, sizeof(program));
    arm_tank(&vm, 1, 5);
    vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 20;
    vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 20;
    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_NORTHEAST;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x45) == OMEGA_CCL_OK);
    assert(vm.pc == 6);

    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_SOUTHWEST;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x45) == OMEGA_CCL_OK);
    assert(vm.pc == 5);

    /* The SECOND square, which is what catches the register swap: from
       (20, 40) the same target is NORTH-WEST, where exchanging the two
       position registers would answer about (40, 20) and give SOUTH-EAST. */
    vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 20;
    vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 40;
    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_NORTHWEST;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x45) == OMEGA_CCL_OK);
    assert(vm.pc == 6);
    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_SOUTHEAST;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x45) == OMEGA_CCL_OK);
    assert(vm.pc == 5);

    /* The negative twin, from both squares, over the same two operands. */
    omega_ccl_vm_init(&vm, nprogram, sizeof(nprogram));
    arm_tank(&vm, 1, 5);
    vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 20;
    vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 20;
    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_NORTHEAST;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x4f) == OMEGA_CCL_OK);
    assert(vm.pc == 5);
    vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 40;
    vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = OMEGA_CCL_NORTHWEST;
    vm.pc = 1;
    assert(omega_ccl_execute_opcode(&vm, 0x4f) == OMEGA_CCL_OK);
    assert(vm.pc == 5);

    /* A variable reference as the operand, to show both go through opval()
       -- which is what separates these two from slot 94, whose operand does
       not.  User variable 0 holds the column. */
    {
        static const uint8_t var[] = {0x45, 0x80, 10, 0x00, 0x06, 0xff, 0x33};

        omega_ccl_vm_init(&vm, var, sizeof(var));
        arm_tank(&vm, 1, 5);
        vm.user_variables[0] = 30;
        vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 20;
        vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 20;
        vm.system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] =
            OMEGA_CCL_NORTHEAST;
        vm.pc = 1;
        assert(omega_ccl_execute_opcode(&vm, 0x45) == OMEGA_CCL_OK);
        assert(vm.pc == 6);
    }
}

/*
 * THE THREE "WAS FOUND" PAIRS, and the one of them that has no latch to read.
 *
 * OBJ 5/6/7 has its found latch at register 8 and ENEMY 9/10/11 has one at
 * 12, so slots 59/60 and 63/70 are those bytes read as a value against read
 * as `== 0'.  The ENEMYHQ triple 42/43/44 has NOTHING above it -- 45 is
 * RANDOMNUM -- so slots 65 and 68 read REGISTER 42, the COLUMN, and a
 * headquarters standing in column zero reads as never found.
 *
 * All three pairs are complementary; what differs is which byte they are
 * complementary over, and the test drives the ENEMYHQ pair with register 44
 * and register 45 both loaded, so a handler reading either would fail.
 */
static void test_the_three_found_pairs_and_the_headquarters_column(void)
{
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, if_program, sizeof(if_program));
    arm_tank(&vm, 1, 5);

    /* ENEMY: the latch at 12, with the pair at 9/10 left clear. */
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] = 0;
    assert(!if_answer(&vm, 0x3b) && if_answer(&vm, 0x3c));
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] = (uint8_t)(OMEGA_FT_TANK | 3);
    assert(if_answer(&vm, 0x3b) && !if_answer(&vm, 0x3c));
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_X] = 0;
    assert(if_answer(&vm, 0x3b));

    /* OBJ: the latch at 8. */
    vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] = 0;
    assert(!if_answer(&vm, 0x3f) && if_answer(&vm, 0x46));
    vm.system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] = 4;
    assert(if_answer(&vm, 0x3f) && !if_answer(&vm, 0x46));

    /* ENEMYHQ: register 42, and 44 and 45 loaded so that a handler reading
       either of them would answer FOUND when the column says otherwise. */
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X] = 0;
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_HQ_Y] = 17;
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_HQ_DIST] = 9;
    vm.system_variables[OMEGA_CCL_SYS_RANDOM_NUMBER] = 77;
    assert(!if_answer(&vm, 0x41) && if_answer(&vm, 0x44));
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X] = 1;
    assert(if_answer(&vm, 0x41) && !if_answer(&vm, 0x44));
    /* And the row alone is not enough -- column zero, row set, NOT found. */
    vm.system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X] = 0;
    assert(!if_answer(&vm, 0x41) && if_answer(&vm, 0x44));
}

/*
 * THE SIX WEAPON-RANGE STATEMENTS, and what "nothing sighted" counts as.
 *
 * Each pair is `dist && dist <= 4' against `dist == 0 || dist > 4', so a
 * distance of ZERO answers FALSE to WITHIN and TRUE to BEYOND: a tank that
 * has never scanned is told the enemy is out of range, not that the question
 * has no answer.  The pairs ARE complementary; what they are not is a
 * reading of anything but the DIST register.
 *
 * Four is the number, and it is dofire()'s own walk cap: a FIRE at five
 * squares is not refused, it lands four along the line.  So the boundary is
 * checked at 4 and at 5 for all three registers, and each pair is shown to
 * read ITS OWN register with the other two loaded the other way.
 */
static void test_nothing_sighted_counts_as_beyond_weapon_range(void)
{
    static const struct {
        uint8_t reg;
        uint8_t within;
        uint8_t beyond;
    } family[] = {
        {OMEGA_CCL_SYS_ENEMY_DIST, 0x47, 0x48},
        {OMEGA_CCL_SYS_OBJECT_DIST, 0x49, 0x4a},
        {OMEGA_CCL_SYS_ENEMY_HQ_DIST, 0x64, 0x65}
    };
    OmegaCclVm vm;
    size_t f;
    int d;

    omega_ccl_vm_init(&vm, if_program, sizeof(if_program));
    arm_tank(&vm, 1, 5);

    for (f = 0; f < sizeof(family) / sizeof(family[0]); ++f) {
        /* The other two registers hold a distance that is WITHIN range, so a
           handler reading the wrong one answers WITHIN throughout. */
        size_t g;

        for (g = 0; g < sizeof(family) / sizeof(family[0]); ++g) {
            vm.system_variables[family[g].reg] = 2;
        }
        for (d = 0; d <= 10; ++d) {
            bool within = d != 0 && d <= OMEGA_CCL_FIRE_RANGE;

            vm.system_variables[family[f].reg] = (uint8_t)d;
            assert(if_answer(&vm, family[f].within) == within);
            assert(if_answer(&vm, family[f].beyond) == !within);
        }
        /* The boundary, named: 4 is within and 5 is beyond. */
        vm.system_variables[family[f].reg] = OMEGA_CCL_FIRE_RANGE;
        assert(if_answer(&vm, family[f].within));
        vm.system_variables[family[f].reg] =
            (uint8_t)(OMEGA_CCL_FIRE_RANGE + 1);
        assert(if_answer(&vm, family[f].beyond));
        /* And zero is BEYOND, which is the finding. */
        vm.system_variables[family[f].reg] = 0;
        assert(!if_answer(&vm, family[f].within));
        assert(if_answer(&vm, family[f].beyond));
    }
}

/*
 * IF REPAIR KIT IS AVAILABLE (slot 75, 0x2B854) and IS UNAVAILABLE (slot 76,
 * 0x2B8F2) read register 37 and nothing else.  Complementary, and the Repair
 * Kit special item -- which is what batlset() gates the starting four on --
 * is not consulted, exactly as the two remote-scanner forms do not consult
 * the Launcher.
 */
static void test_the_repair_kit_pair_reads_only_the_count(void)
{
    OmegaCclVm vm;

    omega_ccl_vm_init(&vm, if_program, sizeof(if_program));
    arm_tank(&vm, 1, 5);

    vm.specials[OMEGA_CCL_SPECIAL_REPAIR] = 1;
    vm.system_variables[OMEGA_CCL_SYS_KITS_LEFT] = 0;
    assert(!if_answer(&vm, 0x4b) && if_answer(&vm, 0x4c));

    vm.specials[OMEGA_CCL_SPECIAL_REPAIR] = 0;
    vm.system_variables[OMEGA_CCL_SYS_KITS_LEFT] = 4;
    assert(if_answer(&vm, 0x4b) && !if_answer(&vm, 0x4c));

    vm.system_variables[OMEGA_CCL_SYS_KITS_LEFT] = 1;
    assert(if_answer(&vm, 0x4b) && !if_answer(&vm, 0x4c));
    /* The REMOTES count next door is a different register. */
    vm.system_variables[OMEGA_CCL_SYS_KITS_LEFT] = 0;
    vm.system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] = 4;
    assert(!if_answer(&vm, 0x4b) && if_answer(&vm, 0x4c));
}

/*
 * THE FOUR SLOTS THAT NEVER STEP THE LABEL -- 16 (0x2B84A), 17 (0x2B8E8), 31
 * (0x2BECA) and 32 (0x2B9FE).  None of the four calls ccl_if_then, so the
 * program counter comes out exactly where the opcode fetch left it, two bytes
 * short of where every other IF statement in the table leaves it, and the
 * interpreter then eats the high byte of the branch target as an opcode.
 *
 * Each is driven over BOTH states of the register its predicate would have
 * read -- a full tank and an empty one, a live weapon and a wrecked one,
 * and a weapon part present and absent -- because the defect is that the
 * answer makes no difference, and a handler that started answering would
 * move the pc in one of those states.
 */
static void test_the_four_defective_slots_never_step_the_label(void)
{
    OmegaCclVm vm;
    int which;

    for (which = 0; which < 2; ++which) {
        omega_ccl_vm_init(&vm, if_program, sizeof(if_program));
        arm_tank(&vm, 1, 5);
        vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] =
            (uint8_t)(which ? 0 : 50);
        vm.system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] =
            (uint8_t)(which ? OMEGA_CCL_DAMAGE_MAX : 0);
        vm.parts[OMEGA_CCL_PART_WEAPON] = (uint8_t)(which ? 0 : 1);

        vm.pc = 0;
        assert(omega_ccl_execute_opcode(&vm, 0x10) == OMEGA_CCL_OK);
        assert(vm.pc == 0);
        vm.pc = 0;
        assert(omega_ccl_execute_opcode(&vm, 0x11) == OMEGA_CCL_OK);
        assert(vm.pc == 0);
        vm.pc = 0;
        assert(omega_ccl_execute_opcode(&vm, 0x1f) == OMEGA_CCL_OK);
        assert(vm.pc == 0);
        vm.pc = 0;
        assert(omega_ccl_execute_opcode(&vm, 0x20) == OMEGA_CCL_OK);
        assert(vm.pc == 0);
    }

    /* Nor do they cost anything: no fuel, no cycles. */
    {
        int16_t clock_before = vm.fuel_clock;
        uint8_t fuel_before =
            vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL];

        vm.cooldown = 0;
        vm.pc = 0;
        assert(omega_ccl_execute_opcode(&vm, 0x10) == OMEGA_CCL_OK);
        assert(vm.cooldown == 0 && vm.fuel_clock == clock_before &&
               vm.system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == fuel_before);
    }
}

/*
 * THE FOUR HEADQUARTERS FORMS -- slots 95, 96, 97 and 98 -- pair the Y
 * register with strty[] and the X register with strtx[], and pick the slot
 * with `TEAMOF - 1' for the ALLY forms and `2 - TEAMOF' for the ENEMY ones.
 *
 * The two start squares are ASYMMETRIC and are not each other's transpose, so
 * exchanging the two tables, exchanging the two registers, or taking the
 * other team's slot all answer differently.  The OBJECT and OBSTACLE triples
 * hold DIFFERENT squares at the same time, so a handler reading the wrong
 * pair fails too.
 */
static void test_the_headquarters_forms_pair_the_row_with_the_rows(void)
{
    OmegaSimulation simulation;
    OmegaSimTank *runner = stage_roster(&simulation, if_program,
                                        sizeof(if_program), 2, 0);

    /* Team one at (7, 12), team two at (41, 9): no transpose, no shared
       coordinate. */
    omega_simulation_set_start_square(&simulation, 0, 7, 12);
    omega_simulation_set_start_square(&simulation, 1, 41, 9);
    omega_simulation_set_tank_team(&simulation, runner, OMEGA_SIM_TEAM_1);

    /* The OBJECT pair on our own HQ, the OBSTACLE pair on theirs. */
    runner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_Y] = 7;
    runner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_X] = 12;
    runner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_Y] = 41;
    runner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_X] = 9;

    assert(sim_if_answer(omega_objally, &simulation, runner));
    assert(!sim_if_answer(omega_objehq, &simulation, runner));
    assert(sim_if_answer(omega_obsenhq, &simulation, runner));
    assert(!sim_if_answer(omega_obsally, &simulation, runner));

    /* From team two the same two squares swap roles, which is the `2 - n'
       against `n - 1' arithmetic and nothing else. */
    omega_simulation_set_tank_team(&simulation, runner, OMEGA_SIM_TEAM_2);
    assert(!sim_if_answer(omega_objally, &simulation, runner));
    assert(sim_if_answer(omega_objehq, &simulation, runner));
    assert(!sim_if_answer(omega_obsenhq, &simulation, runner));
    assert(sim_if_answer(omega_obsally, &simulation, runner));

    /* The transpose of a start square is not a start square: (12, 7) and
       (9, 41) answer FALSE to all four, which is what catches an exchange of
       the two registers or of the two tables. */
    runner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_Y] = 12;
    runner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_X] = 7;
    runner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_Y] = 9;
    runner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_X] = 41;
    assert(!sim_if_answer(omega_objally, &simulation, runner));
    assert(!sim_if_answer(omega_objehq, &simulation, runner));
    assert(!sim_if_answer(omega_obsenhq, &simulation, runner));
    assert(!sim_if_answer(omega_obsally, &simulation, runner));

    /* Half a match is no match: the right row with the wrong column. */
    runner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_Y] = 41;
    runner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_X] = 12;
    assert(!sim_if_answer(omega_objally, &simulation, runner));
    assert(!sim_if_answer(omega_objehq, &simulation, runner));
}

/*
 * A TANK ON NO TEAM ANSWERS FALSE TO ALL FOUR, and the guard is the RAW
 * roster byte -- `tstb %a0@' with no mask -- so a tank carrying a PLACE in
 * the high nibble and no team in the low one passes it and then computes an
 * index of -1 or 2, neither of which is a slot.  savesim() is what writes a
 * place, so the combination is reachable; the original reads off the end of
 * the two-element arrays and this answers what slot 0 would, which is the
 * adaptation batlset()'s own out-of-range arm makes.
 */
static void test_a_tank_with_a_place_and_no_team_still_asks(void)
{
    OmegaSimulation simulation;
    OmegaSimTank *runner = stage_roster(&simulation, if_program,
                                        sizeof(if_program), 1, 0);

    omega_simulation_set_start_square(&simulation, 0, 7, 12);
    omega_simulation_set_start_square(&simulation, 1, 41, 9);
    runner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_Y] = 7;
    runner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_X] = 12;
    runner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_Y] = 7;
    runner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_X] = 12;

    /* A clean zero byte: the else arm, simthen(0), whatever is stored. */
    simulation.tkteams[0] = 0;
    assert(!sim_if_answer(omega_objally, &simulation, runner));
    assert(!sim_if_answer(omega_objehq, &simulation, runner));
    assert(!sim_if_answer(omega_obsally, &simulation, runner));
    assert(!sim_if_answer(omega_obsenhq, &simulation, runner));

    /* A place with no team: the byte is non-zero, so the guard lets it
       through and the index falls off the array. */
    simulation.tkteams[0] = (uint8_t)(1 << OMEGA_TM_PLACE);
    assert(sim_if_answer(omega_objally, &simulation, runner));
    assert(sim_if_answer(omega_objehq, &simulation, runner));
    assert(sim_if_answer(omega_obsally, &simulation, runner));
    assert(sim_if_answer(omega_obsenhq, &simulation, runner));
}

/*
 * THE ALLY GUARD LETS EVERY OPERAND THROUGH.  `n != 0 || n < 8 || team' is
 * true for every n, so there is no operand and no team for which the roster
 * walk is skipped -- which is what the author's intended `&&' would have
 * given.  Checked over the whole operand byte, on a tank with NO team, where
 * an `&&' would refuse all 256.
 *
 * On no team the walk then matches every other teamless tank whose PLACE
 * nibble is the operand, so ALLY TANK 0 IS ACTIVE is a question every
 * unteamed tank answers about every other unteamed tank.
 */
static void test_the_ally_guard_lets_every_operand_through(void)
{
    /* operand at 1, label at 2..3 -> 4; a match branches to 4 and the
       unconditional `+= 2' then lands on 6, while no match at all leaves the
       pc on 2 + 2 = 4.  The two outcomes are two bytes apart, which is what
       makes the overshoot visible as well. */
    static const uint8_t program[] = {0x66, 0, 0x00, 0x04, 0xff, 0xff, 0x33};
    OmegaSimulation simulation;
    OmegaSimTank *runner = stage_roster(&simulation, program,
                                        sizeof(program), 1, 0);
    int n;

    /* NO TEAM and OPERAND ZERO -- the one combination the `&&' the author
       meant would have refused, and the walk runs anyway and finds the
       asking tank itself at place 0. */
    simulation.tkteams[0] = 0;
    simulation.tanks[0].team = 0;
    runner->vm.pc = 1;
    assert(omega_alyact(&simulation, runner) == OMEGA_CCL_OK);
    assert(runner->vm.pc == 6);

    /* And for every operand 0..7 the loop runs: give the tank that place and
       the branch is taken, which an `&&' guard would refuse for n == 0 and a
       bounds test for none of them. */
    for (n = 0; n < 8; ++n) {
        uint8_t prog[] = {0x66, 0, 0x00, 0x04, 0xff, 0xff, 0x33};

        prog[1] = (uint8_t)n;
        simulation.tkteams[0] = (uint8_t)(n << OMEGA_TM_PLACE);
        omega_ccl_vm_init(&runner->vm, prog, sizeof(prog));
        arm_tank(&runner->vm, 1, 5);
        runner->vm.pc = 1;
        assert(omega_alyact(&simulation, runner) == OMEGA_CCL_OK);
        assert(runner->vm.pc == 6);
    }

    /* From place 8 up the roster byte is negative and `asrw #4' shifts ONES
       in, so PLACEOF(i) can never equal an operand of 8..15 -- the walk runs
       and matches nothing. */
    for (n = 8; n < 16; ++n) {
        uint8_t prog[] = {0x66, 0, 0x00, 0x04, 0xff, 0xff, 0x33};

        prog[1] = (uint8_t)n;
        simulation.tkteams[0] = (uint8_t)(n << OMEGA_TM_PLACE);
        omega_ccl_vm_init(&runner->vm, prog, sizeof(prog));
        arm_tank(&runner->vm, 1, 5);
        runner->vm.pc = 1;
        assert(omega_alyact(&simulation, runner) == OMEGA_CCL_OK);
        assert(runner->vm.pc == 4);
    }
}

/*
 * TWO MATCHING ALLIES BRANCH TWICE, AND A TAKEN BRANCH OVERSHOOTS BY TWO --
 * the two halves of the ally pair's defect, driven together because they
 * compound.
 *
 * branch() is called from inside the roster loop with no `break', and
 * branch() READS THE LABEL AT THE PC before it moves it, so the second call
 * reads two bytes AT THE FIRST TARGET and jumps wherever those say.  Then
 * `simpc += 2' runs unconditionally after the loop, on top of whatever
 * branch() stored.
 *
 * The program below puts a SECOND two-byte label at the first target,
 * pointing somewhere a correct implementation could never reach, so the test
 * tells "branched once and overshot" from "branched twice".
 */
static void test_two_matching_allies_branch_twice_and_overshoot(void)
{
    /*
     *  0  IF ALLY TANK <n> IS ACTIVE
     *  1    operand
     *  2    label -> 6
     *  4  filler
     *  6    a second two-byte label -> 10, which only a SECOND branch reads
     *  8  filler
     * 10  RETURN
     */
    static const uint8_t program[] = {0x66, 1, 0x00, 0x06, 0xff, 0xff,
                                      0x00, 0x0a, 0xff, 0xff, 0x33, 0xff};
    OmegaSimulation simulation;
    OmegaSimTank *runner;

    /* ONE matching ally: one branch to 6, then the unconditional `+= 2', so
       the pc lands on the target PLUS TWO -- in the middle of whatever
       statement the label named. */
    runner = stage_roster(&simulation, program, sizeof(program), 2, 0);
    simulation.tkteams[0] = (uint8_t)(OMEGA_SIM_TEAM_1 | (3 << OMEGA_TM_PLACE));
    simulation.tkteams[1] = (uint8_t)(OMEGA_SIM_TEAM_1 | (1 << OMEGA_TM_PLACE));
    runner->vm.pc = 1;
    assert(omega_alyact(&simulation, runner) == OMEGA_CCL_OK);
    assert(runner->vm.pc == 8);

    /* TWO matching allies: the second branch reads the label AT 6 and jumps
       to 10 -- a target the statement never named -- and the `+= 2' then puts
       the pc past the RETURN at 10 and on the end of the program. */
    runner = stage_roster(&simulation, program, sizeof(program), 3, 0);
    simulation.tkteams[0] = (uint8_t)(OMEGA_SIM_TEAM_1 | (3 << OMEGA_TM_PLACE));
    simulation.tkteams[1] = (uint8_t)(OMEGA_SIM_TEAM_1 | (1 << OMEGA_TM_PLACE));
    simulation.tkteams[2] = (uint8_t)(OMEGA_SIM_TEAM_1 | (1 << OMEGA_TM_PLACE));
    runner->vm.pc = 1;
    assert(omega_alyact(&simulation, runner) == OMEGA_CCL_OK);
    assert(runner->vm.pc == 12);
}

/*
 * THE ALLY PAIR COUNTS THE ASKING TANK ITSELF, because there is no
 * `i != simcur' in either function -- unlike LAUNCH, which has one.  So a
 * tank asking about its own place in its own team answers about itself.
 *
 * Per tank the two really are complements: ACTIVE branches when register 61
 * is zero and INACTIVE when it is not, over the same walk, so the only
 * difference between the two 150-byte functions is `bnes' against `beqs'.
 * A taken branch lands on 6 (target 4 plus the unconditional two) and an
 * untaken one on 4.
 */
static void test_the_ally_pair_counts_the_asking_tank_itself(void)
{
    static const uint8_t act[] = {0x66, 2, 0x00, 0x04, 0xff, 0xff, 0x33};
    static const uint8_t inac[] = {0x67, 2, 0x00, 0x04, 0xff, 0xff, 0x33};
    OmegaSimulation simulation;
    OmegaSimTank *runner = stage_roster(&simulation, act, sizeof(act), 1, 0);
    static const struct {
        const uint8_t *program;
        bool inactive;
        uint8_t dead;
        uint16_t pc;
    } cases[] = {
        {act, false, 0, 6},
        {inac, true, 0, 4},
        {inac, true, OMEGA_CCL_DEAD_HIT, 6},
        {act, false, OMEGA_CCL_DEAD_HIT, 4}
    };
    size_t i;

    simulation.tkteams[0] = (uint8_t)(OMEGA_SIM_TEAM_1 | (2 << OMEGA_TM_PLACE));
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        omega_ccl_vm_init(&runner->vm, cases[i].program, 7);
        arm_tank(&runner->vm, 1, 5);
        runner->vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] = cases[i].dead;
        runner->vm.pc = 1;
        assert((cases[i].inactive ? omega_alyinac : omega_alyact)(
                   &simulation, runner) == OMEGA_CCL_OK);
        assert(runner->vm.pc == cases[i].pc);
    }

    /* A tank on the OTHER team with the same place is not an ally, which is
       the team nibble doing its work. */
    {
        OmegaSimulation other;
        OmegaSimTank *mine = stage_roster(&other, act, sizeof(act), 2, 0);

        other.tkteams[0] =
            (uint8_t)(OMEGA_SIM_TEAM_1 | (5 << OMEGA_TM_PLACE));
        other.tkteams[1] =
            (uint8_t)(OMEGA_SIM_TEAM_2 | (2 << OMEGA_TM_PLACE));
        mine->vm.pc = 1;
        assert(omega_alyact(&other, mine) == OMEGA_CCL_OK);
        assert(mine->vm.pc == 4);

        /* Put the second tank on OUR team and the same statement finds it. */
        other.tkteams[1] =
            (uint8_t)(OMEGA_SIM_TEAM_1 | (2 << OMEGA_TM_PLACE));
        mine->vm.pc = 1;
        assert(omega_alyact(&other, mine) == OMEGA_CCL_OK);
        assert(mine->vm.pc == 6);
    }
}

/*
 * IF LAST KEY PRESSED (slot 93, 0x2C3B2) is the BARE byte of simstat.simkey,
 * and it does NOT clear it: the same key answers TRUE on every pass until
 * something overwrites it.  IF LAST KEY PRESSED = <n> (slot 94, 0x2C3C2)
 * CLEARS IT ON A MATCH and leaves it alone on a mismatch, so one statement
 * can take a keystroke off the queue for the whole roster.
 *
 * That is why 93 and 94 are not a positive/negative pair: they ask different
 * questions and only one of them consumes.
 */
static void test_a_key_is_read_and_only_a_match_consumes_it(void)
{
    /* operand at 0, label at 1..2 -> 5; taken 5, untaken 3. */
    static const uint8_t eq[] = {65, 0x00, 0x05, 0xff, 0xff, 0x33};
    OmegaSimulation simulation;
    OmegaSimTank *runner = stage_roster(&simulation, if_program,
                                        sizeof(if_program), 2, 0);

    /* No key: FALSE, and asking does not invent one. */
    simulation.sim_key = 0;
    assert(!sim_if_answer(omega_keypres, &simulation, runner));
    assert(simulation.sim_key == 0);

    /* A key: TRUE, and still there afterwards -- twice over. */
    omega_simulation_set_key(&simulation, 65);
    assert(sim_if_answer(omega_keypres, &simulation, runner));
    assert(sim_if_answer(omega_keypres, &simulation, runner));
    assert(simulation.sim_key == 65);

    /* A MISMATCH leaves it standing. */
    omega_ccl_vm_init(&runner->vm, eq, sizeof(eq));
    arm_tank(&runner->vm, 1, 5);
    omega_simulation_set_key(&simulation, 66);
    runner->vm.pc = 0;
    assert(omega_keyeq(&simulation, runner) == OMEGA_CCL_OK);
    assert(runner->vm.pc == 3);
    assert(simulation.sim_key == 66);

    /* A MATCH takes it, and the next tank to ask sees nothing. */
    omega_simulation_set_key(&simulation, 65);
    runner->vm.pc = 0;
    assert(omega_keyeq(&simulation, runner) == OMEGA_CCL_OK);
    assert(runner->vm.pc == 5);
    assert(simulation.sim_key == 0);
    assert(!sim_if_answer(omega_keypres, &simulation, &simulation.tanks[1]));

    /* And a second match against a consumed key fails. */
    runner->vm.pc = 0;
    assert(omega_keyeq(&simulation, runner) == OMEGA_CCL_OK);
    assert(runner->vm.pc == 3);
}

/*
 * SLOT 94's OPERAND IS A RAW BYTE, NOT AN OPERAND, and the comparison is
 * case-insensitive.
 *
 *   `*simpc++ & 127' -- one byte straight off the stream with no opval(), so
 *   the high bit is not a variable reference here, it is simply STRIPPED: a
 *   byte written as 0x80 | v compares as the character whose code is v.  This
 *   is the only statement in the table that reads an undecoded byte.
 *   toupper() on BOTH sides (jump-table entry 383 = 0x1586C), which is
 *   `islower(c) ? c - 32 : c' over a SIGNED 97..122 test, so the two cases of
 *   a letter match either way round.
 *   simkey is SIGN-EXTENDED where the operand has been masked to 0..127, so a
 *   key byte from 0x80 up can never match any operand -- while slot 93 still
 *   answers TRUE for it.
 *
 * Key codes are numbers here, deliberately.
 */
static void test_the_key_operand_is_a_raw_masked_byte(void)
{
    static const uint8_t low[] = {97, 0x00, 0x05, 0xff, 0xff, 0x33};
    static const uint8_t high[] = {0x80 | 65, 0x00, 0x05, 0xff, 0xff, 0x33};
    static const uint8_t digit[] = {57, 0x00, 0x05, 0xff, 0xff, 0x33};
    OmegaSimulation simulation;
    OmegaSimTank *runner = stage_roster(&simulation, low, sizeof(low), 1, 0);

    /* Operand 97, key 65: lower against upper, and they match. */
    omega_simulation_set_key(&simulation, 65);
    runner->vm.pc = 0;
    assert(omega_keyeq(&simulation, runner) == OMEGA_CCL_OK);
    assert(runner->vm.pc == 5);

    /* Operand 97, key 97: the same letter again. */
    omega_simulation_set_key(&simulation, 97);
    runner->vm.pc = 0;
    assert(omega_keyeq(&simulation, runner) == OMEGA_CCL_OK);
    assert(runner->vm.pc == 5);

    /* 0x80 | 65 is masked to 65, so it matches key 65 -- which is what shows
       the byte is NOT decoded as a variable reference.  User variable 0 holds
       a value that would answer differently if it were. */
    omega_ccl_vm_init(&runner->vm, high, sizeof(high));
    arm_tank(&runner->vm, 1, 5);
    runner->vm.user_variables[0] = 90;
    omega_simulation_set_key(&simulation, 65);
    runner->vm.pc = 0;
    assert(omega_keyeq(&simulation, runner) == OMEGA_CCL_OK);
    assert(runner->vm.pc == 5);

    /* A key from 0x80 up: slot 93 says a key was pressed, slot 94 can never
       match it, because the key is sign-extended and the operand is not. */
    omega_simulation_set_key(&simulation, 0x80 | 65);
    runner->vm.pc = 0;
    assert(omega_keyeq(&simulation, runner) == OMEGA_CCL_OK);
    assert(runner->vm.pc == 3);
    {
        OmegaSimTank *probe = stage_roster(&simulation, if_program,
                                           sizeof(if_program), 1, 0);

        omega_simulation_set_key(&simulation, 0x80 | 65);
        assert(sim_if_answer(omega_keypres, &simulation, probe));
    }

    /* Not a letter, so toupper leaves it alone and only the exact code
       matches: 57 against 57 yes, 57 against 25 (57 - 32) no. */
    runner = stage_roster(&simulation, digit, sizeof(digit), 1, 0);
    omega_simulation_set_key(&simulation, 57);
    runner->vm.pc = 0;
    assert(omega_keyeq(&simulation, runner) == OMEGA_CCL_OK);
    assert(runner->vm.pc == 5);
    omega_simulation_set_key(&simulation, 25);
    runner->vm.pc = 0;
    assert(omega_keyeq(&simulation, runner) == OMEGA_CCL_OK);
    assert(runner->vm.pc == 3);
}

/*
 * batlset() CLEARS THE LAST KEY (`clrb %a5@(-832)' at 0x2D30E), which is the
 * first line of its tail and the reason the two key statements are testable
 * end to end: a keystroke from the screen before the battle cannot be read by
 * the first pass of it.
 */
static void test_battle_setup_clears_the_last_key(void)
{
    OmegaSimulation simulation;
    OmegaSimTank *runner = stage_roster(&simulation, if_program,
                                        sizeof(if_program), 1, 0);

    omega_simulation_set_key(&simulation, 65);
    assert(simulation.sim_key == 65);
    assert(sim_if_answer(omega_keypres, &simulation, runner));
    assert(omega_batlset(&simulation));
    assert(simulation.sim_key == 0);
    assert(!sim_if_answer(omega_keypres, &simulation, runner));
}

/*
 * THE EIGHT SIMULATION-LAYER SLOTS DRIVEN BY OPCODE BYTE, each with state
 * that tells it from the slot it could be confused with.  The forty-slot
 * walk below shows every number is wired to something; this shows each is
 * wired to the RIGHT thing, which a walk whose labels all point at the next
 * byte cannot.
 *
 * The OBJECT pair is parked on the ENEMY headquarters and the OBSTACLE pair
 * on the ALLY one, so the four HQ forms answer TRUE, FALSE, FALSE, TRUE --
 * no two of them alike in a way an exchange survives.  The asking tank is
 * ALIVE and at place 2 in team one, so ALLY TANK 2 IS ACTIVE branches and IS
 * INACTIVE does not.  And the two key statements differ in how many bytes
 * they eat, so dispatching either as the other misreads the label and the
 * step reports a bad target instead of an answer.
 */
static void test_the_eight_simulation_slots_answer_by_opcode_byte(void)
{
    static const uint8_t objehq[] = {0x5f, 0x00, 0x05, 0xff, 0xff, 0x33};
    static const uint8_t objally[] = {0x60, 0x00, 0x05, 0xff, 0xff, 0x33};
    static const uint8_t obsenhq[] = {0x61, 0x00, 0x05, 0xff, 0xff, 0x33};
    static const uint8_t obsally[] = {0x62, 0x00, 0x05, 0xff, 0xff, 0x33};
    static const uint8_t alyact[] = {0x66, 2, 0x00, 0x05, 0xff, 0xff, 0x33};
    static const uint8_t alyinac[] = {0x67, 2, 0x00, 0x05, 0xff, 0xff, 0x33};
    static const uint8_t keypres[] = {0x5d, 0x00, 0x05, 0xff, 0xff, 0x33};
    static const uint8_t keyeq[] = {0x5e, 65, 0x00, 0x05, 0xff, 0xff, 0x33};
    static const struct {
        const uint8_t *program;
        size_t size;
        uint16_t pc;
    } cases[] = {
        /* The HQ forms: label at 1..2 -> 5, so TRUE lands on 5 and FALSE on
           3. */
        {objehq, sizeof(objehq), 5},
        {objally, sizeof(objally), 3},
        {obsenhq, sizeof(obsenhq), 3},
        {obsally, sizeof(obsally), 5},
        /* The ally pair: operand at 1, label at 2..3 -> 5, and the
           unconditional `+= 2' puts a taken branch on 7 and an untaken one
           on 4. */
        {alyact, sizeof(alyact), 7},
        {alyinac, sizeof(alyinac), 4},
        /* The key pair: slot 93 has NO operand and slot 94 has one, so each
           dispatched as the other reads its label two bytes out of step. */
        {keypres, sizeof(keypres), 5},
        {keyeq, sizeof(keyeq), 5}
    };
    size_t i;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        OmegaSimulation simulation;
        OmegaSimTank *runner = stage_roster(&simulation, cases[i].program,
                                            cases[i].size, 1, 0);

        park(&simulation, runner, 20, 20, 53);
        omega_simulation_set_start_square(&simulation, 0, 7, 12);
        omega_simulation_set_start_square(&simulation, 1, 41, 9);
        simulation.tkteams[0] =
            (uint8_t)(OMEGA_SIM_TEAM_1 | (2 << OMEGA_TM_PLACE));
        runner->team = OMEGA_SIM_TEAM_1;
        /* The OBJECT pair on the ENEMY headquarters, the OBSTACLE pair on
           our own. */
        runner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_Y] = 41;
        runner->vm.system_variables[OMEGA_CCL_SYS_OBJECT_X] = 9;
        runner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_Y] = 7;
        runner->vm.system_variables[OMEGA_CCL_SYS_OBSTACLE_X] = 12;
        omega_simulation_set_key(&simulation, 65);

        assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
        assert(runner->vm.pc == cases[i].pc);
    }
}

/*
 * All FORTY slots driven as opcode BYTES through omega_simulation_step(),
 * which is what catches a slot wired to the wrong number -- the thirty-two
 * the VM layer serves and the eight the scheduler does, in one program.
 *
 * Every label points at the byte after itself, so nothing branches anywhere
 * and the program walks straight through; the four defective slots step
 * NOTHING, so their two label bytes are deliberately absent, exactly as a
 * real program's would not be.  The ally pair's unconditional `+= 2' is what
 * carries the pc over its own label.
 */
static void test_the_forty_predicate_slots_run_from_the_opcode_stream(void)
{
#define IFOP(code, here) code, 0x00, (uint8_t)((here) + 3)
    static const uint8_t program[] = {
        IFOP(0x0e, 0),    /*   0  slot  14  TREADS FUNCTIONAL        */
        IFOP(0x0f, 3),    /*   3  slot  15  TREADS NOT FUNCTIONAL    */
        0x10,             /*   6  slot  16  FUEL REMAINING  (no label) */
        0x11,             /*   7  slot  17  FUEL EMPTY      (no label) */
        IFOP(0x12, 8),    /*   8  slot  18  SHIELD IS UP            */
        IFOP(0x13, 11),   /*  11  slot  19  SHIELD IS DOWN          */
        0x1f,             /*  14  slot  31  WEAPON FUNCTIONAL       */
        0x20,             /*  15  slot  32  WEAPON NOT FUNCTIONAL   */
        IFOP(0x27, 16),   /*  16  slot  39  MOVEMENT OBSTRUCTED     */
        IFOP(0x28, 19),   /*  19  slot  40  NOT OBSTRUCTED          */
        IFOP(0x29, 22),   /*  22  slot  41  ALIGNED WITH SCANNER    */
        IFOP(0x2a, 25),   /*  25  slot  42  NOT ALIGNED             */
        IFOP(0x2b, 28),   /*  28  slot  43  FACING ENEMY TANK       */
        IFOP(0x2c, 31),   /*  31  slot  44  NOT FACING ENEMY TANK   */
        IFOP(0x2f, 34),   /*  34  slot  47  FACING ENEMY HQ         */
        IFOP(0x30, 37),   /*  37  slot  48  NOT FACING ENEMY HQ     */
        IFOP(0x3b, 40),   /*  40  slot  59  ENEMY TANK FOUND        */
        IFOP(0x3c, 43),   /*  43  slot  60  ENEMY TANK NOT FOUND    */
        IFOP(0x3f, 46),   /*  46  slot  63  CLOSEST OBJECT FOUND    */
        IFOP(0x41, 49),   /*  49  slot  65  ENEMY HQ FOUND          */
        IFOP(0x44, 52),   /*  52  slot  68  ENEMY HQ NOT FOUND      */
        0x45, 20, 20, 0x00, 60,
                          /*  55  slot  69  TANK FACING <x> <y>     */
        IFOP(0x46, 60),   /*  60  slot  70  OBJECT NOT FOUND        */
        IFOP(0x47, 63),   /*  63  slot  71  ENEMY WITHIN RANGE      */
        IFOP(0x48, 66),   /*  66  slot  72  ENEMY BEYOND RANGE      */
        IFOP(0x49, 69),   /*  69  slot  73  OBJECT WITHIN RANGE     */
        IFOP(0x4a, 72),   /*  72  slot  74  OBJECT BEYOND RANGE     */
        IFOP(0x4b, 75),   /*  75  slot  75  REPAIR KIT AVAILABLE    */
        IFOP(0x4c, 78),   /*  78  slot  76  REPAIR KIT UNAVAILABLE  */
        0x4f, 20, 20, 0x00, 86,
                          /*  81  slot  79  TANK NOT FACING <x> <y> */
        IFOP(0x5d, 86),   /*  86  slot  93  LAST KEY PRESSED        */
        0x5e, 65, 0x00, 93,
                          /*  89  slot  94  LAST KEY PRESSED = <n>  */
        IFOP(0x5f, 93),   /*  93  slot  95  OBJECT IS ENEMY HQ      */
        IFOP(0x60, 96),   /*  96  slot  96  OBJECT IS ALLY HQ       */
        IFOP(0x61, 99),   /*  99  slot  97  OBSTRUCTION IS ENEMY HQ */
        IFOP(0x62, 102),  /* 102  slot  98  OBSTRUCTION IS ALLY HQ  */
        IFOP(0x64, 105),  /* 105  slot 100  ENEMY HQ WITHIN RANGE   */
        IFOP(0x65, 108),  /* 108  slot 101  ENEMY HQ BEYOND RANGE   */
        /* The ally pair steps its own label with `simpc += 2', so the label
           bytes are never read as a target here -- the pc walks over them. */
        0x66, 9, 0xff, 0xff,
                          /* 111  slot 102  ALLY TANK <n> ACTIVE    */
        0x67, 9, 0xff, 0xff,
                          /* 115  slot 103  ALLY TANK <n> INACTIVE  */
        0x33              /* 119           RETURN                   */
    };
#undef IFOP
    OmegaSimulation simulation;
    OmegaSimTank *runner = stage_roster(&simulation, program, sizeof(program),
                                        2, 0);
    unsigned passes;

    park(&simulation, runner, 20, 20, 53);
    park(&simulation, &simulation.tanks[1], 24, 20, 53);
    omega_simulation_set_start_square(&simulation, 0, 7, 12);
    omega_simulation_set_start_square(&simulation, 1, 41, 9);
    omega_simulation_set_tank_team(&simulation, runner, OMEGA_SIM_TEAM_1);
    omega_simulation_set_key(&simulation, 90);

    for (passes = 0; passes < 400 && runner->vm.pc < 119; ++passes) {
        assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    }
    assert(runner->vm.pc == 119);
}

/* ------------------------------------------------------------------ */
/* The last nine statements: RESUME, the five REPAIRs, the Comm-Link.   */
/* ------------------------------------------------------------------ */

/*
 * A REPAIR on an INTACT part spends a kit and does nothing else -- no fuel,
 * no cooldown, no register change.  repair() (0x2C41C) stores the decremented
 * kit count at 0x2C434, twenty-six bytes AHEAD of the load of the damage
 * register at 0x2C44A, so the kit is gone before the part is ever asked
 * about.  Both platforms agree instruction for instruction
 * (recon/omega/repair.c), so it is the original's order and not an artefact.
 *
 * This is the one a reader "corrects" by moving the decrement inside.
 */
static void test_a_repair_on_an_intact_part_still_burns_a_kit(void)
{
    static const uint8_t program[] = {0x52};
    OmegaCclVm vm;
    int16_t clock_before;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    arm_tank(&vm, 1, 5);
    omega_ccl_vm_set_random_source(&vm, max_random, NULL);
    vm.system_variables[OMEGA_CCL_SYS_KITS_LEFT] = 4;
    vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] = 0;
    clock_before = vm.fuel_clock;

    assert(omega_ccl_execute_opcode(&vm, 0x52) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_KITS_LEFT] == 3);
    assert(vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 0);
    assert(vm.cooldown == 0);
    assert(vm.fuel_clock == clock_before);

    /* And with no kit at all, nothing moves -- not even the count. */
    vm.system_variables[OMEGA_CCL_SYS_KITS_LEFT] = 0;
    vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] = 40;
    assert(omega_ccl_execute_opcode(&vm, 0x52) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_KITS_LEFT] == 0);
    assert(vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 40);
    assert(vm.cooldown == 0);
    assert(vm.fuel_clock == clock_before);
}

/*
 * What one kit is worth, and what a DAMAGED part costs.  `n - rand(16) -
 * rand(16) - 5', floored by max(): with the generator at its ceiling a kit
 * takes 15 + 15 + 5 = 35 off and at its floor 0 + 0 + 5 = 5, so the range is
 * 5..35.  CY_REPAIR 60 goes into the cooldown (0x2C4A0) and usefuel() is
 * called TWICE (0x2C4A6, 0x2C4AA), the same pair tnkmove() pays for a square.
 *
 * The FLOOR is the part worth pinning: 3 - 5 is -2, and max(0, -2) is 0, not
 * 253.  max()'s tie rule is INERT here -- the two arguments are equal only
 * when both are zero -- and so is the missing INVSet clamp on the store at
 * 0x2C494, because a damage register cannot exceed 100 and the result is
 * never larger than what went in.  Both are named rather than claimed.
 */
static void test_a_repair_takes_five_to_thirty_five_off_and_floors_at_zero(void)
{
    static const uint8_t program[] = {0x52};
    OmegaCclVm vm;
    int16_t clock_before;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    arm_tank(&vm, 1, 5);
    omega_ccl_vm_set_random_source(&vm, max_random, NULL);
    vm.system_variables[OMEGA_CCL_SYS_KITS_LEFT] = 4;
    vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] = 90;
    clock_before = vm.fuel_clock;

    assert(omega_ccl_execute_opcode(&vm, 0x52) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 90 - 35);
    assert(vm.system_variables[OMEGA_CCL_SYS_KITS_LEFT] == 3);
    assert(vm.cooldown == OMEGA_CCL_CY_REPAIR);
    assert(vm.cooldown == 60);
    assert(vm.fuel_clock == (int16_t)(clock_before - 2 * OMEGA_CCL_CLK_STEP));

    /* The cheapest kit: KIT_BASE and nothing else. */
    omega_ccl_vm_set_random_source(&vm, zero_random, NULL);
    vm.cooldown = 0;
    vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] = 90;
    assert(omega_ccl_execute_opcode(&vm, 0x52) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 90 - 5);
    assert(vm.cooldown == OMEGA_CCL_CY_REPAIR);

    /* The floor, where a byte would have wrapped. */
    vm.system_variables[OMEGA_CCL_SYS_KITS_LEFT] = 4;
    vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] = 3;
    assert(omega_ccl_execute_opcode(&vm, 0x52) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_ARMOR_DAMAGE] == 0);
}

/*
 * THE FIVE SLOTS NAME FIVE DIFFERENT REGISTERS, by RAW index, so a pair of
 * forwarders wired the wrong way round fails here rather than passing.  The
 * five constants are read off the Macintosh forwarders -- `movew #17' at
 * 0x2C4BE, `#25' at 0x2C4B2, `#24' at 0x2C4D6, `#4' at 0x2C4CA and `#28' at
 * 0x2C4E2 -- and they are the five registers tnkhurt() drives and the five
 * rows of hitdmg[], no more and no fewer.
 */
static void test_the_five_repair_slots_name_five_different_registers(void)
{
    static const uint8_t program[] = {0x51};
    static const struct {
        uint8_t opcode;
        unsigned reg;
    } cases[] = {
        {0x51, 17},  /* slot 81  REPAIR INTERNAL */
        {0x52, 25},  /* slot 82  REPAIR ARMOR    */
        {0x53, 24},  /* slot 83  REPAIR TREADS   */
        {0x54, 4},   /* slot 84  REPAIR SCANNER  */
        {0x55, 28}   /* slot 85  REPAIR WEAPON   */
    };
    static const unsigned all[] = {4, 17, 24, 25, 28};
    size_t i;
    size_t j;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        OmegaCclVm vm;

        omega_ccl_vm_init(&vm, program, sizeof(program));
        arm_tank(&vm, 1, 5);
        omega_ccl_vm_set_random_source(&vm, zero_random, NULL);
        vm.system_variables[OMEGA_CCL_SYS_KITS_LEFT] = 1;
        for (j = 0; j < sizeof(all) / sizeof(all[0]); ++j) {
            vm.system_variables[all[j]] = (uint8_t)(10 * (j + 1));
        }
        assert(omega_ccl_execute_opcode(&vm, cases[i].opcode) ==
               OMEGA_CCL_OK);
        for (j = 0; j < sizeof(all) / sizeof(all[0]); ++j) {
            unsigned expect = (unsigned)(10 * (j + 1));

            if (all[j] == cases[i].reg) {
                expect -= OMEGA_CCL_KIT_BASE;
            }
            assert(vm.system_variables[all[j]] == expect);
        }
    }
}

/*
 * THE TWO RESUME SLOTS ARE TWO DIFFERENT ROUTINES, and this is what tells
 * them apart.  Slot 51 (`opret', 0x2C4EE) pops the DO stack and at depth zero
 * DOES NOTHING AT ALL; slot 0 (`opresum', 0x2C51C) pops the same stack when
 * there is something on it and otherwise points the pc at tr_mem -- the
 * program's first byte, which batlset() also puts in tr_pc at battle start.
 *
 * Both statements render from the single cmdtab byte 82, so the editor emits
 * slot 51 for a RESUME inside a DO body and slot 0 for the one that ends the
 * main program; the difference lives entirely in the DEPTH-ZERO arm.
 */
static void test_the_two_resume_slots_are_not_the_same_routine(void)
{
    static const uint8_t program[] = {0x34, 0x00, 5, 0x00, 0x33, 0xff, 0xff};
    OmegaCclVm vm;

    /* With a frame outstanding the two agree: both pop it. */
    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.return_depth = 1;
    vm.return_pc[0] = 5;
    vm.pc = 3;
    assert(omega_ccl_execute_opcode(&vm, 0x00) == OMEGA_CCL_OK);
    assert(vm.pc == 5 && vm.return_depth == 0);

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.return_depth = 1;
    vm.return_pc[0] = 5;
    vm.pc = 3;
    assert(omega_ccl_execute_opcode(&vm, 0x33) == OMEGA_CCL_OK);
    assert(vm.pc == 5 && vm.return_depth == 0);

    /* At depth ZERO they part: slot 51 stands still, slot 0 restarts. */
    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.pc = 3;
    assert(omega_ccl_execute_opcode(&vm, 0x33) == OMEGA_CCL_OK);
    assert(vm.pc == 3 && vm.return_depth == 0);

    omega_ccl_vm_init(&vm, program, sizeof(program));
    vm.pc = 3;
    assert(omega_ccl_execute_opcode(&vm, 0x00) == OMEGA_CCL_OK);
    assert(vm.pc == 0 && vm.return_depth == 0);
}

/*
 * AND THE SAME THING AS A BYTE IN A RUNNING PROGRAM, which is what the ten
 * `moretanks' tanks carrying an opcode 0 mid-program actually do: the
 * statement is not padding and not an end marker, it sends the tank back to
 * the top and the program runs again.
 */
static void test_a_mid_program_zero_byte_restarts_the_program(void)
{
    static const uint8_t program[] = {0x34, 0x00, 5, 0x00};
    OmegaSimulation simulation;
    OmegaSimTank *runner = stage_roster(&simulation, program, sizeof(program),
                                        1, 0);

    park(&simulation, runner, 20, 20, 53);
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(runner->vm.pc == 3);
    assert(runner->vm.user_variables[0] == 5);

    runner->vm.user_variables[0] = 0;
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(runner->vm.pc == 0);
    assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    assert(runner->vm.pc == 3);
    assert(runner->vm.user_variables[0] == 5);
}

/*
 * SWITCH COMMLINK OFF (slot 61, 0x2C638) and ON (slot 87, 0x2C64C): one
 * register, one item gate, and NOTHING ELSE -- no fuel and no cooldown, which
 * was read off the Macintosh and not inherited.  There is no `jsr
 * %pc@(0x2a3c6)' and no write to tank + 68 in either routine's eighteen and
 * twenty bytes.
 *
 * Note which way the item gate falls: without the Comm-Link the register is
 * left exactly as it was, so a register put there by other means survives
 * both statements.
 */
static void test_switching_the_commlink_needs_the_item_and_costs_nothing(void)
{
    static const uint8_t program[] = {0x3d, 0x57};
    OmegaCclVm vm;
    int16_t clock_before;

    omega_ccl_vm_init(&vm, program, sizeof(program));
    arm_tank(&vm, 1, 5);
    vm.specials[OMEGA_CCL_SPECIAL_COMMLINK] = 1;
    vm.system_variables[OMEGA_CCL_SYS_COMMLINK] = 1;
    clock_before = vm.fuel_clock;

    assert(omega_ccl_execute_opcode(&vm, 0x3d) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_COMMLINK] == 0);
    assert(vm.cooldown == 0 && vm.fuel_clock == clock_before);

    assert(omega_ccl_execute_opcode(&vm, 0x57) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_COMMLINK] == 1);
    assert(vm.cooldown == 0 && vm.fuel_clock == clock_before);

    /* No item, no statement -- and the register is NOT cleared either. */
    vm.specials[OMEGA_CCL_SPECIAL_COMMLINK] = 0;
    assert(omega_ccl_execute_opcode(&vm, 0x3d) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_COMMLINK] == 1);
    vm.system_variables[OMEGA_CCL_SYS_COMMLINK] = 0;
    assert(omega_ccl_execute_opcode(&vm, 0x57) == OMEGA_CCL_OK);
    assert(vm.system_variables[OMEGA_CCL_SYS_COMMLINK] == 0);
    /* Neither arm spends anything. */
    assert(vm.cooldown == 0 && vm.fuel_clock == clock_before);
}

/*
 * TRANSMIT FETCHES ITS OPERAND BEFORE EVERY GUARD.  `code = opval()' is the
 * first statement of the function (0x2C666), ahead of the Comm-Link item test
 * (0x2C66E), the switch test (0x2C67A) and the roster-byte test (0x2C686).
 * So all three refusals still CONSUME the operand byte and leave the pc one
 * further on -- which is the only thing a refused TRANSMIT does, and the only
 * thing that keeps the program in step.  A guard moved in front of the fetch
 * would desynchronise every program that uses the statement.
 *
 * A PERFECTLY FIT TEAM-MATE STANDS BESIDE THE SENDER IN EVERY TRIAL, which
 * is what makes each refusal mean something: with only the sender on the
 * roster the loop has nobody to reach and a guard taken out would change
 * nothing.  The first draft of this fixture did exactly that and three
 * mutations walked through it.  Only the fourth trial, with the item, the
 * switch and the team all in place, delivers.
 *
 * Trial two makes BOTH tanks teamless rather than only the sender, because
 * `TEAMOF(i) == TEAMOF(simcur)' would otherwise refuse a teamless sender on
 * its own and the roster-byte guard would again be untested.
 */
static void test_transmit_fetches_its_operand_before_every_guard(void)
{
    static const uint8_t program[] = {0x56, 77};
    size_t trial;

    for (trial = 0; trial < 4; ++trial) {
        OmegaSimulation simulation;
        OmegaSimTank *sender = stage_roster(&simulation, program,
                                            sizeof(program), 2, 0);
        int16_t clock_before;

        simulation.tanks[1].vm.specials[OMEGA_CCL_SPECIAL_COMMLINK] = 1;
        simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_COMMLINK] = 1;
        simulation.tkteams[0] = OMEGA_SIM_TEAM_1;
        simulation.tkteams[1] = OMEGA_SIM_TEAM_1;

        sender->vm.specials[OMEGA_CCL_SPECIAL_COMMLINK] =
            (uint8_t)(trial != 0);
        sender->vm.system_variables[OMEGA_CCL_SYS_COMMLINK] =
            (uint8_t)(trial != 1);
        if (trial == 2) {
            simulation.tkteams[0] = 0;
            simulation.tkteams[1] = 0;
        }
        sender->vm.pc = 1;
        clock_before = sender->vm.fuel_clock;

        assert(omega_transmit(&simulation, sender) == OMEGA_CCL_OK);
        /* The operand is gone whatever the guards answered. */
        assert(sender->vm.pc == 2);
        /* No fuel and no cooldown anywhere in the 340 bytes. */
        assert(sender->vm.cooldown == 0);
        assert(sender->vm.fuel_clock == clock_before);
        /* And only the fully qualified sender was heard. */
        assert(omega_invget(&simulation, 1, 39) == (trial == 3 ? 77 : 0));
    }
}

/*
 * THE ALLY'S MAILBOX, FIELD BY FIELD AND BY RAW REGISTER INDEX, and the five
 * reasons a team-mate is passed over.  The recipient's record is written
 * through INVSet (jump-table entry 128) with the register number as a literal
 * each time -- 29, 30, 32, 33, 34, 36, 39 and 47 -- so a field put in the
 * wrong slot lands somewhere this test reads.
 *
 * WHO IS SKIPPED: the sender itself (`i != simcur'), a tank on another team
 * (TEAMOF against TEAMOF), one whose own Comm-Link register is zero, one that
 * is dead, and one that does not carry the Comm-Link ITEM.  The last three
 * are three separate tests in the image -- INVGet(i, 64), INVGet(i, 61) and
 * tnkptr[i]->tr_spcl[SI_COMMLINK] -- and all five are checked here.
 *
 * Note the asymmetry the shape produces: the SENDER's switch and item are
 * tested, and so are the RECIPIENT's, but the recipient's team byte is only
 * compared, never required to be non-zero on its own.
 */
static void test_transmit_fills_the_allys_mailbox_and_skips_the_unfit(void)
{
    static const uint8_t program[] = {0x56, 77};
    OmegaSimulation simulation;
    OmegaSimTank *sender = stage_roster(&simulation, program,
                                        sizeof(program), 6, 0);
    size_t i;

    /* Everybody on team one but tank 2, and the sender in place two. */
    simulation.tkteams[0] =
        (uint8_t)(OMEGA_SIM_TEAM_1 | (2 << OMEGA_TM_PLACE));
    simulation.tkteams[1] = OMEGA_SIM_TEAM_1;
    simulation.tkteams[2] = OMEGA_SIM_TEAM_2;
    simulation.tkteams[3] = OMEGA_SIM_TEAM_1;
    simulation.tkteams[4] = OMEGA_SIM_TEAM_1;
    simulation.tkteams[5] = OMEGA_SIM_TEAM_1;
    for (i = 0; i < 6; ++i) {
        simulation.tanks[i].vm.specials[OMEGA_CCL_SPECIAL_COMMLINK] = 1;
        simulation.tanks[i].vm.system_variables[OMEGA_CCL_SYS_COMMLINK] = 1;
        simulation.tanks[i].vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 25;
        simulation.tanks[i].vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 35;
    }
    /* Tank 3 has switched its Comm-Link off, tank 4 never had the item,
       tank 5 is dead. */
    simulation.tanks[3].vm.system_variables[OMEGA_CCL_SYS_COMMLINK] = 0;
    simulation.tanks[4].vm.specials[OMEGA_CCL_SPECIAL_COMMLINK] = 0;
    simulation.tanks[5].vm.system_variables[OMEGA_CCL_SYS_IS_DEAD] = 1;

    sender->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 20;
    sender->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 30;
    /*
     * The enemy square is chosen so that the ally heading, the enemy heading
     * AND the enemy heading measured from the SENDER are three different
     * answers: from the recipient (25, 35) the sender lies north-west and the
     * enemy south-west, while from the sender (20, 30) the enemy lies
     * south-east.  An earlier fixture put the enemy where both origins agreed
     * and a swapped calcdir origin walked through it.
     */
    sender->vm.system_variables[OMEGA_CCL_SYS_ENEMY_X] = 32;
    sender->vm.system_variables[OMEGA_CCL_SYS_ENEMY_Y] = 28;
    sender->vm.system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X] = 11;
    sender->vm.system_variables[OMEGA_CCL_SYS_ENEMY_HQ_Y] = 12;
    sender->vm.pc = 1;

    assert(omega_transmit(&simulation, sender) == OMEGA_CCL_OK);
    assert(sender->vm.pc == 2);

    /* Tank 1 is the only fit recipient, and every field by raw index. */
    assert(omega_invget(&simulation, 1, 29) == 30);  /* R_ALLYX  = TANKX  */
    assert(omega_invget(&simulation, 1, 30) == 20);  /* R_ALLYY  = TANKY  */
    assert(omega_invget(&simulation, 1, 32) == OMEGA_CCL_NORTHWEST);
    assert(omega_invget(&simulation, 1, 33) == 32);  /* R_ALLYENEMYX      */
    assert(omega_invget(&simulation, 1, 34) == 28);  /* R_ALLYENEMYY      */
    assert(omega_invget(&simulation, 1, 36) == OMEGA_CCL_SOUTHWEST);
    assert(omega_invget(&simulation, 1, 42) == 11);  /* R_ENEMYHQX        */
    assert(omega_invget(&simulation, 1, 43) == 12);  /* R_ENEMYHQY        */
    assert(omega_invget(&simulation, 1, 39) == 77);  /* R_ALLYCODE        */
    assert(omega_invget(&simulation, 1, 47) == 2);   /* R_ALLYNUM = place */

    /* And nobody else heard anything, the sender included. */
    for (i = 0; i < 6; ++i) {
        if (i == 1) {
            continue;
        }
        assert(omega_invget(&simulation, (int16_t)i, 39) == 0);
        assert(omega_invget(&simulation, (int16_t)i, 29) == 0);
        assert(omega_invget(&simulation, (int16_t)i, 47) == 0);
    }
}

/*
 * THE ENEMY HEADQUARTERS IS THE ONLY CONDITIONAL FIELD.  `if
 * (curtnk->tr_reg[R_ENEMYHQX])' at 0x2C82C guards registers 42 and 43 and
 * nothing else does: an ENEMY TANK pair of (0, 0) that was never scanned goes
 * out regardless, and so does a code of zero.
 *
 * That hangs together with the predicate revision's finding that IF ENEMY HQ
 * WAS FOUND (slot 65) tests register 42 -- the HQ's COLUMN -- because the
 * ENEMYHQ triple has no found latch.  The same register answers both
 * questions, so a sender whose IF says NOT FOUND is exactly a sender that
 * transmits no headquarters, and a recipient's standing report survives.
 */
static void test_transmit_sends_the_headquarters_only_when_the_column_is_set(void)
{
    static const uint8_t program[] = {0x56, 0};
    OmegaSimulation simulation;
    OmegaSimTank *sender = stage_roster(&simulation, program,
                                        sizeof(program), 2, 0);
    size_t i;

    simulation.tkteams[0] = OMEGA_SIM_TEAM_1;
    simulation.tkteams[1] = OMEGA_SIM_TEAM_1;
    for (i = 0; i < 2; ++i) {
        simulation.tanks[i].vm.specials[OMEGA_CCL_SPECIAL_COMMLINK] = 1;
        simulation.tanks[i].vm.system_variables[OMEGA_CCL_SYS_COMMLINK] = 1;
    }
    /* The recipient already knows where a headquarters is. */
    omega_invset(&simulation, 1, OMEGA_CCL_SYS_ENEMY_HQ_X, 60);
    omega_invset(&simulation, 1, OMEGA_CCL_SYS_ENEMY_HQ_Y, 61);
    /* The sender's column is zero but its ROW is not, which is the pair a
       reader would send anyway. */
    sender->vm.system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X] = 0;
    sender->vm.system_variables[OMEGA_CCL_SYS_ENEMY_HQ_Y] = 44;
    sender->vm.pc = 1;

    assert(omega_transmit(&simulation, sender) == OMEGA_CCL_OK);
    /* Nothing was sent, so the recipient's own report stands. */
    assert(omega_invget(&simulation, 1, 42) == 60);
    assert(omega_invget(&simulation, 1, 43) == 61);
    /* But the unconditional fields went out, code zero included. */
    assert(omega_invget(&simulation, 1, 29) == 0);
    assert(omega_invget(&simulation, 1, 39) == 0);

    /* With a column, both halves go. */
    sender->vm.system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X] = 7;
    sender->vm.pc = 1;
    assert(omega_transmit(&simulation, sender) == OMEGA_CCL_OK);
    assert(omega_invget(&simulation, 1, 42) == 7);
    assert(omega_invget(&simulation, 1, 43) == 44);
}

/*
 * tnkdist(I), NOT tnkdist(simcur): the ranges the recipient reads are measured
 * from the RECIPIENT's own square, which is what makes the message usable.
 * `movew %fp@(-4),%sp@- / jsr %pc@(0x2cfa8)' at 0x2C89A pushes the loop
 * variable; tnkdist() then reads INVGet(i, R_TANKX) and INVGet(i, R_TANKY) as
 * the origin.
 *
 * Two recipients standing different distances away get DIFFERENT answers out
 * of one call, which is what a sender-measured version cannot produce: it
 * would leave both recipients' register 31 at zero and move the sender's
 * instead.
 */
static void test_transmit_measures_the_distance_from_the_recipient(void)
{
    static const uint8_t program[] = {0x56, 5};
    OmegaSimulation simulation;
    OmegaSimTank *sender = stage_roster(&simulation, program,
                                        sizeof(program), 3, 0);
    size_t i;

    for (i = 0; i < 3; ++i) {
        simulation.tkteams[i] = OMEGA_SIM_TEAM_1;
        simulation.tanks[i].vm.specials[OMEGA_CCL_SPECIAL_COMMLINK] = 1;
        simulation.tanks[i].vm.system_variables[OMEGA_CCL_SYS_COMMLINK] = 1;
    }
    sender->vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 20;
    sender->vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 30;
    sender->vm.system_variables[OMEGA_CCL_SYS_ENEMY_X] = 40;
    sender->vm.system_variables[OMEGA_CCL_SYS_ENEMY_Y] = 50;
    /* Recipient one five squares off on both axes, recipient two eight rows
       off and none across. */
    simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 25;
    simulation.tanks[1].vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 35;
    simulation.tanks[2].vm.system_variables[OMEGA_CCL_SYS_TANK_Y] = 28;
    simulation.tanks[2].vm.system_variables[OMEGA_CCL_SYS_TANK_X] = 30;
    sender->vm.pc = 1;

    assert(omega_transmit(&simulation, sender) == OMEGA_CCL_OK);

    /* R_ALLYDIST 31, over the pair at 29 and 30 that has just been written. */
    assert(omega_invget(&simulation, 1, 31) == 5);
    assert(omega_invget(&simulation, 2, 31) == 8);
    /* R_ALLYENEMYDIST 35, over the pair at 33 and 34. */
    assert(omega_invget(&simulation, 1, 35) == 25);
    assert(omega_invget(&simulation, 2, 35) == 22);
    /* The sender measured nothing of its own. */
    assert(omega_invget(&simulation, 0, 31) == 0);
    assert(omega_invget(&simulation, 0, 35) == 0);
}

/*
 * ALL NINE OF THIS REVISION'S SLOTS DRIVEN AS OPCODE BYTES through
 * omega_simulation_step(), one per pass, with the pc and the five damage
 * registers checked after EVERY pass.  That is what catches a slot wired to
 * the wrong number: the per-pass register trace separates the five REPAIR
 * forwarders from one another, which an end-state check cannot, and the pc
 * trace catches TRANSMIT's operand.
 *
 * The program is also the chain the statements are meant to form: OFF, then
 * ON, then five repairs, then a TRANSMIT that only works because the switch
 * is back on, and finally the fall-off-the-end RESUME, which sends the pc to
 * zero instead of leaving it where opcode 0x33 would.
 */
static void test_the_nine_remaining_slots_run_from_the_opcode_stream(void)
{
    static const uint8_t program[] = {
        0x3d,       /* 0  slot 61  SWITCH COMMLINK OFF   */
        0x57,       /* 1  slot 87  SWITCH COMMLINK ON    */
        0x51,       /* 2  slot 81  REPAIR INTERNAL       */
        0x52,       /* 3  slot 82  REPAIR ARMOR          */
        0x53,       /* 4  slot 83  REPAIR TREADS         */
        0x54,       /* 5  slot 84  REPAIR SCANNER        */
        0x55,       /* 6  slot 85  REPAIR WEAPON         */
        0x56, 9,    /* 7  slot 86  TRANSMIT CODE 9       */
        0x00        /* 9  slot  0  RESUME, the restart   */
    };
    /* register 4, 17, 24, 25, 28 after each of the nine passes. */
    static const uint8_t expect[9][5] = {
        {10, 20, 30, 40, 50},   /* COMMLINK OFF  */
        {10, 20, 30, 40, 50},   /* COMMLINK ON   */
        {10, 15, 30, 40, 50},   /* INTERNAL 17   */
        {10, 15, 30, 35, 50},   /* ARMOR    25   */
        {10, 15, 25, 35, 50},   /* TREADS   24   */
        { 5, 15, 25, 35, 50},   /* SCANNER   4   */
        { 5, 15, 25, 35, 45},   /* WEAPON   28   */
        { 5, 15, 25, 35, 45},   /* TRANSMIT      */
        { 5, 15, 25, 35, 45}    /* RESUME        */
    };
    static const uint8_t regs[5] = {4, 17, 24, 25, 28};
    static const uint16_t pcs[9] = {1, 2, 3, 4, 5, 6, 7, 9, 0};
    /*
     * The team-mate's whole program is one fall-off-the-end RESUME, which
     * restarts it every pass, so it stays a listener and never moves a
     * register of its own while the runner works through the nine.  (Slot
     * 51's RESUME would not do: at depth zero it leaves the pc past the end
     * of a one-byte program, which is the difference this revision pins.)
     */
    static const uint8_t listener[] = {0x00};
    OmegaSimulation simulation;
    OmegaSimTank *runner = stage_roster(&simulation, program, sizeof(program),
                                        1, 0);
    OmegaSimTank *mate = NULL;
    size_t pass;
    size_t i;

    assert(omega_simulation_add_tank(&simulation, listener, sizeof(listener),
                                     &mate) == OMEGA_CCL_OK);
    arm_tank(&mate->vm, 1, 5);
    omega_simulation_set_random_source(&simulation, zero_random, NULL);
    park(&simulation, runner, 20, 20, 53);
    park(&simulation, mate, 25, 25, 53);
    simulation.tkteams[0] =
        (uint8_t)(OMEGA_SIM_TEAM_1 | (3 << OMEGA_TM_PLACE));
    simulation.tkteams[1] = OMEGA_SIM_TEAM_1;
    for (i = 0; i < 2; ++i) {
        simulation.tanks[i].vm.specials[OMEGA_CCL_SPECIAL_COMMLINK] = 1;
        simulation.tanks[i].vm.system_variables[OMEGA_CCL_SYS_COMMLINK] = 1;
        simulation.tanks[i].vm.system_variables[OMEGA_CCL_SYS_KITS_LEFT] = 5;
    }
    for (i = 0; i < 5; ++i) {
        runner->vm.system_variables[regs[i]] = expect[0][i];
    }

    for (pass = 0; pass < 9; ++pass) {
        uint16_t before = runner->vm.pc;
        unsigned guard = 0;

        /*
         * A REPAIR charges sixty cycles, so the runner sits out most passes
         * while its team-mate keeps going; step until the runner itself has
         * moved.  What is being measured is the opcode, not the scheduler,
         * which test_simulation_scheduler already pins.
         */
        do {
            assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
        } while (runner->vm.pc == before && ++guard < 500u);
        assert(runner->vm.pc == pcs[pass]);
        for (i = 0; i < 5; ++i) {
            assert(runner->vm.system_variables[regs[i]] == expect[pass][i]);
        }
    }
    /* The RESUME really restarted it rather than running off the end. */
    assert(runner->vm.pc == 0);
    assert(runner->vm.return_depth == 0);
    /* The TRANSMIT on pass eight reached the team-mate. */
    assert(omega_invget(&simulation, 1, 39) == 9);
    assert(omega_invget(&simulation, 1, 47) == 3);
    /* And the switch really went off and back on. */
    assert(runner->vm.system_variables[OMEGA_CCL_SYS_COMMLINK] == 1);
}

/*
 * The last two slots driven as OPCODE BYTES through the scheduler, which is
 * the only way to prove that 0x42 and 0x43 are wired to the right handlers:
 * a test that calls a handler directly cannot tell one of a pair from the
 * other.  The two statements are deliberately given targets that an
 * exchanged pair would MISS -- each false arm falls onto a 0xFF the
 * scheduler refuses -- so a swap of the two optab cases, or an exchange of
 * ifsub's two operands, stops the run instead of passing quietly.
 *
 * Neither statement charges a cooldown or burns fuel (no `jsr %pc@(0x2A3C6)'
 * and no write to tank + 68 anywhere in either routine -- 74 bytes for ifadd
 * and 76 for ifsub, up to wpnok at 0x2BECA), so the
 * tank runs one statement on every pass.
 */
static void test_the_last_two_slots_run_from_the_opcode_stream(void)
{
    static const uint8_t program[] = {
        /*  0 */ 0x42, 0x82, 0x00, 4, 6, 0x00, 9,
                      /* slot 66  IF var2 = 4 + 6 THEN 9  -- 10, so taken */
        /*  7 */ 0xff, 0xff,          /* the sum's false arm: refused */
        /*  9 */ 0x43, 0x83, 0x00, 4, 6, 0x00, 18,
                      /* slot 67  IF var3 = 4 - 6 THEN 18 -- 254, so taken */
        /* 16 */ 0xff, 0xff,          /* the difference's false arm */
        /* 18 */ 0x33                 /* RETURN at depth zero: stands still */
    };
    OmegaSimulation simulation;
    OmegaSimTank *runner = stage_roster(&simulation, program, sizeof(program),
                                        1, 0);
    unsigned passes;

    park(&simulation, runner, 20, 20, 53);
    runner->vm.user_variables[2] = 10;  /* 4 + 6, not 4 - 6 */
    runner->vm.user_variables[3] = 254; /* 4 - 6 masked, not 4 + 6 */

    for (passes = 0; passes < 50 && runner->vm.pc < 18; ++passes) {
        assert(omega_simulation_step(&simulation) == OMEGA_CCL_OK);
    }
    assert(runner->vm.pc == 18);
    assert(runner->vm.cooldown == 0);
}

/* ------------------------------------------------------------------ */
/* The tactical viewport's geometry, and sndfx()'s return contract.     */
/* ------------------------------------------------------------------ */

/*
 * vwtop (0x51F6) and vwleft (0x51E0): max(centre - MAPVIEW / 2, -3), and
 * NOTHING ELSE.  Both halves of that are checked here, and the second half is
 * the one a reader would "correct":
 *
 *   - the NEAR clamp is -3 and not 0, so a tank in the top-left corner puts
 *     the window three squares off the board;
 *   - there is NO FAR CLAMP AT ALL, so a tank at row 63 puts the window's
 *     last four rows past the map's edge.  The assertion says so in the form
 *     a far clamp would break: vwtop() + MAPVIEW is allowed to exceed
 *     MAPLAST.
 *
 * The centre is asymmetric (row 20, column 40) so that reading the row off
 * curcol, or the column off currow, cannot pass.
 */
static void test_the_viewport_clamps_only_at_the_near_edge(void)
{
    OmegaSimulation simulation;

    omega_simulation_init(&simulation);
    simulation.cur_row = 20;
    simulation.cur_col = 40;
    assert(omega_vwtop(&simulation) == 16);
    assert(omega_vwleft(&simulation) == 36);

    /* The near clamp, from both sides of it and on the tie. */
    simulation.cur_row = 2;
    simulation.cur_col = 2;
    assert(omega_vwtop(&simulation) == -2);
    simulation.cur_row = 1;                   /* 1 - 4 == -3: max's tie */
    assert(omega_vwtop(&simulation) == -3);
    simulation.cur_row = 0;
    simulation.cur_col = 0;
    assert(omega_vwtop(&simulation) == -3);
    assert(omega_vwleft(&simulation) == -3);

    /* And no far clamp: the window runs off the bottom and the right. */
    simulation.cur_row = OMEGA_MAP_LAST;
    simulation.cur_col = OMEGA_MAP_LAST;
    assert(omega_vwtop(&simulation) == OMEGA_MAP_LAST - OMEGA_MAPVIEW / 2);
    assert(omega_vwleft(&simulation) == OMEGA_MAP_LAST - OMEGA_MAPVIEW / 2);
    assert(omega_vwtop(&simulation) + OMEGA_MAPVIEW > OMEGA_MAP_LAST);
    assert(omega_vwleft(&simulation) + OMEGA_MAPVIEW > OMEGA_MAP_LAST);
}

/*
 * inview (0x5134): the four-sided range test over the cached origins, with
 * the ROW as argument one.  The window is deliberately not square on the two
 * axes -- rows 16..24 against columns 36..44 -- so that (16, 44) is inside
 * and (44, 16) is not, which is what fails if the two arguments are
 * exchanged, and each of the four bounds is probed from both sides of
 * itself.
 */
static void test_inview_is_a_nine_square_window_and_takes_the_row_first(void)
{
    OmegaSimulation simulation;

    omega_simulation_init(&simulation);
    simulation.cur_row = 20;
    simulation.cur_col = 40;

    assert(omega_inview(&simulation, 16, 36));   /* the first square */
    assert(omega_inview(&simulation, 24, 44));   /* the ninth */
    assert(!omega_inview(&simulation, 15, 40));  /* one above */
    assert(!omega_inview(&simulation, 25, 40));  /* one below */
    assert(!omega_inview(&simulation, 20, 35));  /* one left */
    assert(!omega_inview(&simulation, 20, 45));  /* one right */

    assert(omega_inview(&simulation, 16, 44));
    assert(!omega_inview(&simulation, 44, 16));
}

/*
 * optchk (0x5060) answers whether EVERY bit of the mask is set, not whether
 * any is: `(optword & mask) == mask'.
 *
 * Note what this test does and does not prove.  No caller in either image
 * passes more than one bit, so the rule is INERT FROM PLAY; the two-bit mask
 * below reaches it only because omega_optchk() is a routine a host can call.
 * It is pinned anyway, because it is what the four instructions do.
 */
static void test_optchk_demands_every_bit_of_the_mask(void)
{
    OmegaSimulation simulation;

    omega_simulation_init(&simulation);
    simulation.optword = OMEGA_OPT_NOGRAPH;
    assert(omega_optchk(&simulation, OMEGA_OPT_NOGRAPH) == 1);
    assert(omega_optchk(&simulation, OMEGA_OPT_SATVIEW) == 0);
    assert(omega_optchk(&simulation,
                        OMEGA_OPT_NOGRAPH | OMEGA_OPT_SATVIEW) == 0);

    simulation.optword = OMEGA_OPT_NOGRAPH | OMEGA_OPT_SATVIEW;
    assert(omega_optchk(&simulation,
                        OMEGA_OPT_NOGRAPH | OMEGA_OPT_SATVIEW) == 1);

    omega_optset(&simulation, OMEGA_OPT_SATVIEW, 0);
    assert(simulation.optword == OMEGA_OPT_NOGRAPH);
    omega_optset(&simulation, OMEGA_OPT_SATVIEW, 1);
    assert(simulation.optword == (OMEGA_OPT_NOGRAPH | OMEGA_OPT_SATVIEW));
}

/*
 * optinit (0x5034): the display options at BATTLE START.  It clears the word
 * outright, turns OPT_B5 and OPT_B6 back on -- which nothing in the game ever
 * reads -- and puts the display back on tank 0.
 *
 * THE POINT OF THE TEST IS THE BIT THAT IS NOT SET: the game's own battle
 * start leaves OPT_NOGRAPH CLEAR, so animation is ON.  A headless host is the
 * original with the player's option turned on, not with the option a battle
 * starts in.
 */
static void test_option_init_leaves_animation_on_and_follows_tank_zero(void)
{
    OmegaSimulation simulation;

    omega_simulation_init(&simulation);
    simulation.optword = (int16_t)0x00ff;
    simulation.curtank = 7;
    omega_optinit(&simulation);
    assert(simulation.optword == (OMEGA_OPT_B5 | OMEGA_OPT_B6));
    assert(omega_optchk(&simulation, OMEGA_OPT_NOGRAPH) == 0);
    assert(omega_optchk(&simulation, OMEGA_OPT_SATVIEW) == 0);
    assert(simulation.curtank == 0);
}

/*
 * fldvis (0x542E): `!optchk(OPT_NOGRAPH) && inview(y, x)'.
 *
 * WITH THE GRAPHICS OPTION SET NOTHING IS EVER VISIBLE -- every square of the
 * window included, which is checked square by square.  That is the whole
 * reason a headless reconstruction matches the original rather than reducing
 * it: the same bit is what makes tnkfire() return at once and what makes both
 * movers skip their animation.
 *
 * The window is asymmetric again so that fldvis(16, 44) and fldvis(44, 16)
 * cannot both pass.
 */
static void test_nothing_is_visible_while_the_graphics_option_is_set(void)
{
    OmegaSimulation simulation;
    int16_t row;
    int16_t col;

    omega_simulation_init(&simulation);
    simulation.cur_row = 20;
    simulation.cur_col = 40;

    assert(omega_fldvis(&simulation, 20, 40));
    assert(omega_fldvis(&simulation, 16, 44));
    assert(!omega_fldvis(&simulation, 44, 16));
    assert(!omega_fldvis(&simulation, 15, 40));

    /* The satellite view is a different bit and must not gate this one. */
    omega_optset(&simulation, OMEGA_OPT_SATVIEW, 1);
    assert(omega_fldvis(&simulation, 20, 40));

    omega_optset(&simulation, OMEGA_OPT_NOGRAPH, 1);
    for (row = 16; row <= 24; ++row) {
        for (col = 36; col <= 44; ++col) {
            assert(!omega_fldvis(&simulation, row, col));
        }
    }

    omega_optset(&simulation, OMEGA_OPT_NOGRAPH, 0);
    assert(omega_fldvis(&simulation, 20, 40));
}

/*
 * fldxy (0x5250): a square's pixel origin, and THE ROW GETS A +1 WHERE THE
 * COLUMN DOES NOT.
 *
 * For the window's top-left square the column answer is the pane's left edge
 * EXACTLY, while the row answer is one whole square BELOW the pane's top --
 * so the y is the square's lower edge and the x its left edge.  Putting the
 * +1 on the column, on both, or on neither all fail here, and so does
 * exchanging the two bases (8013 and 8008) or the two output pointers.
 */
static void test_fldxy_answers_the_lower_edge_of_a_row_and_the_left_of_a_column(void)
{
    OmegaSimulation simulation;
    int16_t py;
    int16_t px;

    omega_simulation_init(&simulation);
    simulation.cur_row = 20;
    simulation.cur_col = 40;                  /* window 16..24 by 36..44 */

    omega_fldxy(&simulation, 16, 36, &py, &px);
    assert(px == OMEGA_VIEW_LEFT);
    assert(py == OMEGA_VIEW_TOP + OMEGA_VIEW_CELL);
    assert(py - OMEGA_VIEW_CELL == OMEGA_VIEW_TOP);

    omega_fldxy(&simulation, 24, 44, &py, &px);
    assert(px == OMEGA_VIEW_LEFT + 8 * OMEGA_VIEW_CELL);
    assert(py == OMEGA_VIEW_BOTTOM);          /* the ninth row's lower edge */

    /* One square along each axis, so the two scalings cannot be exchanged. */
    omega_fldxy(&simulation, 17, 36, &py, &px);
    assert(py == OMEGA_VIEW_TOP + 2 * OMEGA_VIEW_CELL);
    assert(px == OMEGA_VIEW_LEFT);
    omega_fldxy(&simulation, 16, 37, &py, &px);
    assert(py == OMEGA_VIEW_TOP + OMEGA_VIEW_CELL);
    assert(px == OMEGA_VIEW_LEFT + OMEGA_VIEW_CELL);

    /*
     * And the centre a caller has to build for itself, which is what
     * recon/omega/tnkfire.c's header is about: (y - 4, x + 4).
     */
    omega_fldxy(&simulation, 20, 40, &py, &px);
    assert(py - 4 == OMEGA_VIEW_TOP + 5 * OMEGA_VIEW_CELL - 4);
    assert(px + 4 == OMEGA_VIEW_LEFT + 4 * OMEGA_VIEW_CELL + 4);
}

/*
 * fldin (0x5636): is a SCREEN POINT inside the map pane?  Each of the four
 * bounds is probed from both sides, both upper bounds are exclusive, and
 * (8084, 8008) is inside while (8008, 8084) is not -- which is what fails if
 * the two arguments are exchanged.
 */
static void test_fldin_bounds_the_map_pane_and_excludes_its_far_edges(void)
{
    assert(omega_fldin(OMEGA_VIEW_TOP, OMEGA_VIEW_LEFT));
    assert(!omega_fldin(OMEGA_VIEW_TOP - 1, OMEGA_VIEW_LEFT));
    assert(!omega_fldin(OMEGA_VIEW_TOP, OMEGA_VIEW_LEFT - 1));

    assert(omega_fldin(OMEGA_VIEW_BOTTOM - 1, OMEGA_VIEW_RIGHT - 1));
    assert(!omega_fldin(OMEGA_VIEW_BOTTOM, OMEGA_VIEW_RIGHT - 1));
    assert(!omega_fldin(OMEGA_VIEW_BOTTOM - 1, OMEGA_VIEW_RIGHT));

    assert(omega_fldin(OMEGA_VIEW_BOTTOM - 1, OMEGA_VIEW_LEFT));
    assert(!omega_fldin(OMEGA_VIEW_LEFT, OMEGA_VIEW_BOTTOM - 1));
}

/*
 * setclip's three seams, standing in for the scaler and the display size.
 * The scaler is the IDENTITY here, which is exactly what makes the clamping
 * visible: a real scalexy() would fold coords.h's anchors away first.
 */
static void identity_scalexy(void *context, int16_t y, int16_t x, int16_t *py,
                             int16_t *px)
{
    (void)context;
    *py = y;
    *px = x;
}

static int16_t fake_scrhigh(void *context)
{
    (void)context;
    return 300;                               /* 0x9B50's tall answer */
}

static int16_t fake_scrwide(void *context)
{
    (void)context;
    return 480;                               /* 0x9B62's wide answer */
}

static const OmegaScreenSeams fake_screen = {identity_scalexy, fake_scrhigh,
                                             fake_scrwide, NULL};

/*
 * setclip (0xA930): the NEAR corner is pulled up to zero and the FAR corner
 * down to the screen, and neither is clamped the other way.
 *
 * scrhigh and scrwide answer different numbers (300 and 480) so that handing
 * the height to the right edge cannot pass, and the two corners are given
 * different offsets so that the argument-to-corner mapping is pinned as well.
 */
static void test_setclip_clamps_the_near_corner_low_and_the_far_corner_high(void)
{
    OmegaClipRect clip;

    clip.top = clip.left = clip.bottom = clip.right = 99;
    omega_setclip(&fake_screen, &clip, -10, -20, 100, 200);
    assert(clip.top == 0 && clip.left == 0);
    assert(clip.bottom == 100 && clip.right == 200);

    omega_setclip(&fake_screen, &clip, 10, 20, 400, 600);
    assert(clip.top == 10 && clip.left == 20);
    assert(clip.bottom == 300 && clip.right == 480);

    /* Inside the screen on every side: nothing is touched at all. */
    omega_setclip(&fake_screen, &clip, 11, 22, 33, 44);
    assert(clip.top == 11 && clip.left == 22);
    assert(clip.bottom == 33 && clip.right == 44);
}

/*
 * setclip's degenerate rule: `cliptop >= clipbot || cliplft >= cliprgt' empties
 * ALL FOUR words rather than leaving the rectangle inverted, so the blitter's
 * own test can be a plain compare.
 *
 * The comparison is `>=' and not `>', which is what the one-unit rectangle
 * below separates: one unit survives and zero units is emptied.  Each of the
 * four words is checked, because the original assigns the chain right to left
 * and a partial store would leave one of them standing.
 */
static void test_a_degenerate_clip_rectangle_becomes_four_zeroes(void)
{
    OmegaClipRect clip;

    /* One unit each way survives. */
    omega_setclip(&fake_screen, &clip, 50, 60, 51, 61);
    assert(clip.top == 50 && clip.left == 60);
    assert(clip.bottom == 51 && clip.right == 61);

    /* Zero height. */
    omega_setclip(&fake_screen, &clip, 50, 60, 50, 61);
    assert(clip.top == 0 && clip.left == 0);
    assert(clip.bottom == 0 && clip.right == 0);

    /* Zero width. */
    omega_setclip(&fake_screen, &clip, 50, 60, 51, 60);
    assert(clip.top == 0 && clip.left == 0);
    assert(clip.bottom == 0 && clip.right == 0);

    /* And inverted, which is the case the rule exists for. */
    omega_setclip(&fake_screen, &clip, 50, 60, 49, 61);
    assert(clip.top == 0 && clip.left == 0);
    assert(clip.bottom == 0 && clip.right == 0);

    /*
     * A rectangle wholly below the screen: the TOP is not clamped down, so
     * only the bottom moves, and the degenerate rule is what empties it.
     */
    omega_setclip(&fake_screen, &clip, 1000, 20, 1100, 200);
    assert(clip.top == 0 && clip.left == 0);
    assert(clip.bottom == 0 && clip.right == 0);
}

/* sndfx's two seams: the menu it asks and the player it hands the number. */
typedef struct SoundProbe {
    int16_t menu;
    int16_t item;
    int16_t attribute;
    int16_t answer;
    int queries;
    int plays;
    int16_t played;
} SoundProbe;

static int16_t probe_menu_query(void *context, int16_t menu, int16_t item,
                                int16_t attribute)
{
    SoundProbe *probe = (SoundProbe *)context;

    probe->menu = menu;
    probe->item = item;
    probe->attribute = attribute;
    probe->queries++;
    return probe->answer;
}

static void probe_sound_fx(void *context, int16_t n)
{
    SoundProbe *probe = (SoundProbe *)context;

    probe->plays++;
    probe->played = n;
}

static void stage_sound(OmegaSimulation *simulation, SoundProbe *probe)
{
    memset(probe, 0, sizeof(*probe));
    probe->played = -99;
    probe->answer = 1;
    omega_simulation_init(simulation);
    omega_simulation_set_menu_query(simulation, probe_menu_query, probe);
    omega_simulation_set_sound_fx(simulation, probe_sound_fx, probe);
}

/*
 * sndfx (0x4EA4): the gate and the answer.
 *
 *   - the menu asked is RS_MENU and the attribute MA_CHECK;
 *   - the ITEM depends on simmode: SN_SOUND (7) while a simulation runs,
 *     EV_SOUND (3) otherwise -- and `otherwise' really is everything else,
 *     the clearance evaluation and the test run included, because EV_SOUND
 *     and DB_SOUND are the same item;
 *   - a menu that says no answers 0 AND PLAYS NOTHING;
 *   - a menu that says yes answers (BYTE) -1.
 */
static void test_sndfx_asks_the_simulation_item_and_answers_minus_one(void)
{
    OmegaSimulation simulation;
    SoundProbe probe;

    stage_sound(&simulation, &probe);
    simulation.simmode = OMEGA_SM_SIM;
    assert(omega_sndfx(&simulation, OMEGA_SFX_BLAST) == (int8_t)-1);
    assert(probe.menu == OMEGA_RS_MENU);
    assert(probe.attribute == OMEGA_MA_CHECK);
    assert(probe.item == OMEGA_SN_SOUND);
    assert(probe.plays == 1 && probe.played == OMEGA_SFX_BLAST);

    simulation.simmode = OMEGA_SM_EVAL;
    assert(omega_sndfx(&simulation, OMEGA_SFX_TURN) == (int8_t)-1);
    assert(probe.item == OMEGA_EV_SOUND);
    assert(probe.played == OMEGA_SFX_TURN);

    simulation.simmode = OMEGA_SM_TEST;
    assert(omega_sndfx(&simulation, OMEGA_SFX_MOVE) == (int8_t)-1);
    assert(probe.item == OMEGA_EV_SOUND);

    /* Sound off: zero, and the player is never reached. */
    probe.answer = 0;
    probe.plays = 0;
    simulation.simmode = OMEGA_SM_SIM;
    assert(omega_sndfx(&simulation, OMEGA_SFX_BLAST) == 0);
    assert(probe.plays == 0);
    assert(probe.item == OMEGA_SN_SOUND);     /* and it still asked */
}

/*
 * The dense switch's bounds are 0 and 8, and the default arm is NOT a
 * refusal: it reports an error -- a seam here -- and falls into the same
 * `moveq #-1' as the nine that played.
 *
 * SO AN UNRECOGNISED EFFECT NUMBER ANSWERS "IT PLAYED" WHILE PLAYING
 * NOTHING, and the one caller that reads the answer would therefore skip its
 * stand-in delay.  A reader would make the default answer 0; this is what
 * fails then.  Both ends of the bound are probed, and every one of the nine
 * recognised numbers is driven through with its own number arriving at the
 * player, so two arms cannot be exchanged.
 */
static void test_an_unknown_sound_effect_still_answers_that_it_played(void)
{
    OmegaSimulation simulation;
    SoundProbe probe;
    int16_t n;

    stage_sound(&simulation, &probe);
    simulation.simmode = OMEGA_SM_SIM;

    for (n = OMEGA_SFX_FIRST; n <= OMEGA_SFX_LAST; ++n) {
        probe.plays = 0;
        probe.played = -99;
        assert(omega_sndfx(&simulation, n) == (int8_t)-1);
        assert(probe.plays == 1 && probe.played == n);
    }

    /* One past each end, and two numbers no arm could ever mean. */
    probe.plays = 0;
    assert(omega_sndfx(&simulation, OMEGA_SFX_LAST + 1) == (int8_t)-1);
    assert(omega_sndfx(&simulation, OMEGA_SFX_FIRST - 1) == (int8_t)-1);
    assert(omega_sndfx(&simulation, 255) == (int8_t)-1);
    assert(omega_sndfx(&simulation, -1) == (int8_t)-1);
    assert(probe.plays == 0);
}

/*
 * tnkmov (0x5DF0), the middle arm of its three-way repaint: the window
 * follows the tank THE DISPLAY IS FOLLOWING, and nobody else.
 *
 * The square is asymmetric (row 30, column 41) so that the two stores cannot
 * be exchanged, and all three arms are exercised: a tank that is not curtank
 * moves nothing, the satellite view stops even curtank from moving it, and
 * with the view down curtank moves both.
 */
static void test_the_window_follows_the_followed_tank_and_only_that_one(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;

    (void)stage_roster(&simulation, program, sizeof(program), 2, 0);
    simulation.cur_row = 7;
    simulation.cur_col = 9;
    simulation.curtank = 0;

    /* Tank 1 is not the followed one: the grid moves and the window does not. */
    omega_invset(&simulation, 1, OMEGA_CCL_SYS_TANK_Y, 30);
    omega_invset(&simulation, 1, OMEGA_CCL_SYS_TANK_X, 30);
    omega_tnkmov(&simulation, 1, 30, 41);
    assert(simulation.field.cell[30][41] & OMEGA_FM_TANK);
    assert(simulation.cur_row == 7 && simulation.cur_col == 9);

    /* Under the satellite view not even the followed tank moves it. */
    omega_optset(&simulation, OMEGA_OPT_SATVIEW, 1);
    omega_invset(&simulation, 0, OMEGA_CCL_SYS_TANK_Y, 10);
    omega_invset(&simulation, 0, OMEGA_CCL_SYS_TANK_X, 10);
    omega_tnkmov(&simulation, 0, 11, 12);
    assert(simulation.cur_row == 7 && simulation.cur_col == 9);

    /* With the view down it does, and the row and the column keep their axes. */
    omega_optset(&simulation, OMEGA_OPT_SATVIEW, 0);
    omega_tnkmov(&simulation, 0, 30, 41);
    assert(simulation.cur_row == 30 && simulation.cur_col == 41);
    assert(omega_vwtop(&simulation) == 26);
    assert(omega_vwleft(&simulation) == 37);
}

/*
 * And the same thing driven through THE REAL CALLER: tnkmove() reaches
 * tnkmov() on every surviving step (`jsr %a5@(786)' at 0x2CF88, inside the
 * battle mover), so the window follows the running tank through an ordinary
 * move without anything else being asked to.
 *
 * stage_mover puts the tank at (20, 20) heading for (20, 24), so one step
 * takes it to (20, 21) -- the row and the column differ, which is what fails
 * if the two stores are exchanged.  The tank is then taken off curtank and
 * moved again to show that the arm, and not the move, is what writes.
 */
static void test_a_battle_pass_recentres_the_window_on_the_running_tank(void)
{
    const uint8_t program[] = {0x33};
    OmegaSimulation simulation;
    OmegaSimTank *tank;

    omega_simulation_init(&simulation);
    tank = stage_mover(&simulation, program, sizeof(program), 1, 53);
    simulation.curtank = 0;
    simulation.cur_row = 0;
    simulation.cur_col = 0;

    assert(omega_simulation_advance_tank(&simulation, tank) == (int8_t)-1);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 21);
    assert(simulation.cur_row == 20 && simulation.cur_col == 21);
    assert(omega_fldvis(&simulation, 20, 21));

    /* Follow somebody else, and the next step leaves the window alone. */
    simulation.curtank = 3;
    tank->vm.system_variables[OMEGA_CCL_SYS_DESTINATION_X] = 24;
    simulation.field.cell[20][22] = 53;
    (void)omega_simulation_advance_tank(&simulation, tank);
    assert(tank->vm.system_variables[OMEGA_CCL_SYS_TANK_X] == 22);
    assert(simulation.cur_row == 20 && simulation.cur_col == 21);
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
    test_an_unknown_relation_is_false_and_still_steps_the_label();
    test_if_add_and_if_sub_compare_against_a_sum();
    test_if_sub_subtracts_the_second_operand_from_the_first();
    test_the_sum_and_the_difference_wrap_before_the_comparison();
    test_the_relation_byte_is_raw_neither_an_operand_nor_masked();
    test_distance_and_random();
    test_getdist_fetches_the_column_first();
    test_get_random_tops_out_at_99();
    test_get_random_to_zero_and_one_answer_one();
    test_direction_from_yx();
    test_move_destination();
    test_turn_opcodes();
    test_scanner_rotation_opcodes();
    test_align_tank_with_scanner_drives_the_chassis();
    test_align_scanner_with_tank_drives_the_turret();
    test_the_scanner_mover_is_gated_on_the_weapon();
    test_comcpy_moves_eight_plus_two();
    test_comclr_clears_ten_registers_and_that_is_the_bug();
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
    test_terrain_class_table();
    test_onmap_bounds();
    test_occupancy_bit_set_and_cleared_in_bulk();
    test_tnkat_and_tnkhere();
    test_fldset_rewrites_the_cell_and_restores_occupancy();
    test_fldok_mover_and_placer();
    test_real_battlefield_loads();
    test_invget_and_invset_clamp_and_reach();
    test_fetch_gate_reads_the_registers();
    test_rand_is_the_original_generator();
    test_part_tables();
    test_tnkhurt_shifts_randomises_and_caps();
    test_tnkhurt_marks_dead_only_for_internals_or_armour();
    test_move_recharges_tr_wait_from_both_tables();
    test_tank_collision_damages_both_and_stops();
    test_water_damages_only_a_non_amphibious_hull();
    test_debris_costs_nothing();
    test_trees_crush_one_time_in_four();
    test_crushed_hq_becomes_a_plain_crater();
    test_wall_stops_the_tank_and_hits_five_registers();
    test_wall_damage_eventually_immobilises_the_tank();
    test_simkill_wrecks_the_square_and_books_the_tank_out();
    test_simkill_leaves_water_alone();
    test_simkill_restores_the_bit_for_a_second_live_tank();
    test_simkill_books_out_only_an_operational_tank();
    test_simkill_ignores_dead_no_and_dead_gone();
    test_dead_hit_stops_the_program_but_still_blocks_the_square();
    test_doomed_tank_dies_at_the_end_of_its_own_pass();
    test_stall_counter_counts_passes_and_a_move_clears_it();
    test_simover_ends_the_battle();
    test_stpline_walks_in_from_the_destination();
    test_cansee_blocks_on_sight_blockers_only();
    test_cansee_never_tests_the_square_it_starts_on();
    test_cansee_is_not_symmetric();
    test_scnlock_with_no_lock_costs_nothing();
    test_scnlock_follows_the_locked_tank();
    test_scnlock_points_the_scanner_with_calcdir();
    test_scnlock_reads_the_tank_out_of_the_low_nibble();
    test_scnlock_drops_a_broken_lock();
    test_scnlock_asks_whether_the_watcher_can_see_the_target();
    test_unlscn_needs_the_scanner_lock_item();
    test_scnlock_scrolls_the_view_only_for_the_followed_tank();
    test_distreg_table();
    test_tnkdist_recomputes_the_eight_ranges();
    test_the_mover_answers_the_byte_the_scheduler_ors();
    test_the_pass_tracks_the_lock_and_then_refreshes_the_ranges();
    test_the_scanner_gate_keeps_a_dead_scanner_out_of_scnlock();
    test_chg_ors_the_scanner_and_the_mover();
    test_nothing_changed_means_no_distance_refresh();
    test_chg_is_read_before_it_is_written_on_purpose();
    test_a_wall_can_cancel_the_distance_refresh();
    test_hit_tables();
    test_fldclip_clamps_both_axes();
    test_dofire_lands_four_squares_along_the_line();
    test_dofire_clips_the_target_onto_the_board();
    test_dofire_stops_at_the_first_blocker();
    test_dofire_burns_two_charges_and_then_refuses();
    test_dofire_fires_with_a_nearly_wrecked_weapon();
    test_dofire_clears_the_stall_counter();
    test_dofire_charges_tr_wait_by_weapon_class();
    test_hittnk_applies_five_rows_in_order();
    test_hittnk_shifts_every_row_by_the_targets_shield();
    test_hittnk_on_an_empty_square_still_runs_its_five_rows();
    test_firing_at_your_own_square_hits_yourself();
    test_dofire_hits_the_tank_in_the_way();
    test_hitfld_leaves_wall_and_water_alone();
    test_hitfld_shells_the_headquarters_down();
    test_hitfld_codes_90_and_91_leave_water();
    test_a_round_that_caps_the_internals_dooms_the_tank();
    test_simdrow_and_simdcol_tables();
    test_the_four_stored_square_fire_forms();
    test_a_fire_form_with_nothing_scanned_aims_at_the_corner();
    test_firexy_fetches_the_column_first();
    test_the_two_direction_fire_forms_reach_four_squares_out();
    test_fire_along_a_heading_from_the_edge_is_not_refused();
    test_the_seven_fire_slots_run_from_the_opcode_stream();
    test_scantbl_dat_is_the_file_the_st_ships();
    test_a_detect_charges_four_and_a_scan_eight();
    test_the_hq_scan_is_the_only_one_that_keeps_its_top_register();
    test_a_scan_refuses_a_wrecked_or_missing_scanner_or_no_fuel();
    test_a_detect_works_with_no_scanner_and_no_fuel();
    test_the_three_detect_forms_take_three_different_headings();
    test_the_angle_picks_the_fan_and_the_range_counts_the_rays();
    test_the_shield_halves_the_rays_and_a_diagonal_doubles_them();
    test_the_three_kinds_have_three_different_terrain_thresholds();
    test_a_scan_names_the_tank_and_a_detect_just_says_tank();
    test_a_scan_skips_a_team_mate_and_a_detect_does_not();
    test_only_the_two_enemy_scans_ask_for_a_sight_line();
    test_the_hq_scan_wants_the_enemy_square_and_a_sight_line();
    test_the_nearest_answer_wins_and_only_a_scan_scrolls_the_view();
    test_the_sweep_stops_when_both_ends_leave_the_map();
    test_the_ray_stream_restarts_four_bytes_in();
    test_the_six_scan_slots_run_from_the_opcode_stream();
    test_memchr_answers_an_index_and_not_a_pointer();
    test_a_win_needs_standing_fuelled_and_a_side_still_alive();
    test_a_stalemate_pays_nobody_but_is_still_ranked();
    test_the_kill_roll_becomes_finishing_places();
    test_the_seventh_place_catches_everybody_past_it();
    test_r_wins_is_register_forty_and_invset_clamps_it();
    test_the_driver_scores_the_battle_simover_calls_over();
    test_only_the_watched_tank_beeps();
    test_break_only_stops_a_watched_test_run();
    test_beep_and_break_are_optab_slots_106_and_107();
    test_get_random_runs_inside_a_battle();
    test_lock_burns_fuel_first_and_unlock_burns_none();
    test_lock_is_gated_on_the_weapon_and_not_on_the_scanner_part();
    test_lock_takes_the_slot_the_scan_mode_names();
    test_lock_requalifies_the_type_and_an_empty_slot_locks_nothing();
    test_the_four_scanner_if_forms_read_three_bytes();
    test_the_two_remote_if_forms_read_only_the_count();
    test_self_destruct_writes_one_only_while_the_register_is_clear();
    test_a_self_destructing_tank_finishes_its_pass_and_is_swept();
    test_the_listener_gates_both_scanned_answers();
    test_being_scanned_accepts_any_lock_mode_that_names_us();
    test_jam_pays_fuel_before_the_jammer_test();
    test_jam_clears_every_lock_that_names_us_and_then_its_own();
    test_launch_spends_fuel_and_a_remote_before_anything_else();
    test_launscn_measures_the_candidate_and_not_the_incumbent();
    test_launch_skips_the_dead_the_self_and_team_mates();
    test_a_launch_winner_at_distance_zero_reports_type_zero();
    test_launch_sets_enemy_mode_and_scrolls_only_for_the_watched_tank();
    test_the_thirteen_lock_group_slots_run_from_the_opcode_stream();
    test_dirto_answers_eight_for_north_and_minus_one_for_here();
    test_turning_to_your_own_square_faces_north_west();
    test_turn_and_rotate_to_xy_fetch_the_column_first();
    test_the_three_face_forms_read_their_stored_pair_row_first();
    test_both_movers_write_the_drawn_heading();
    test_the_thirteen_heading_slots_run_from_the_opcode_stream();
    test_a_fire_leaves_the_drawn_heading_alone();
    test_batlset_keeps_the_wins_and_wipes_everything_else();
    test_batlset_derives_the_scanner_angle_and_range_from_the_part();
    test_batlset_places_a_saved_square_and_marks_it();
    test_a_failed_placement_aborts_setup_mid_roster();
    test_batlset_gives_four_kits_and_four_remotes_with_the_item();
    test_batlset_rebuilds_the_counters_and_follows_tank_zero();
    test_the_battle_start_fuel_is_truncated_and_not_clamped();
    test_fldrnd_marks_the_square_by_hand();
    test_a_negative_fldrnd_writes_a_start_square_and_no_tank_bit();
    test_fldrnd_falls_back_to_a_sweep_and_then_gives_up();
    test_savesim_numbers_the_teams_and_wipes_the_scoreboard();
    test_the_place_nibble_reaches_register_twenty_six();
    test_a_place_without_a_team_is_still_a_team_to_the_raw_byte();
    test_simval_reads_three_values_and_case_three_resets_the_pair();
    test_rstbatl_stamps_both_headquarters_and_sets_the_run_flags();
    test_rstbatl_does_nothing_when_the_battlefield_cannot_be_read();
    test_the_series_runs_to_batltot_and_then_ends();
    test_wins_accumulate_across_the_battles_of_a_series();
    test_the_sim_is_rewritten_only_for_an_open_sim_off_the_test_screen();
    test_the_treads_pair_is_one_register_with_no_part();
    test_the_shield_pair_ignores_the_shield_item();
    test_the_obstruction_pair_asks_about_the_next_square_only();
    test_the_align_pair_compares_the_two_heading_registers();
    test_the_four_stored_pair_facing_forms_read_row_first();
    test_the_facing_family_inherits_dirtos_two_odd_answers();
    test_if_facing_xy_fetches_the_column_first();
    test_the_three_found_pairs_and_the_headquarters_column();
    test_nothing_sighted_counts_as_beyond_weapon_range();
    test_the_repair_kit_pair_reads_only_the_count();
    test_the_four_defective_slots_never_step_the_label();
    test_the_headquarters_forms_pair_the_row_with_the_rows();
    test_a_tank_with_a_place_and_no_team_still_asks();
    test_the_ally_guard_lets_every_operand_through();
    test_two_matching_allies_branch_twice_and_overshoot();
    test_the_ally_pair_counts_the_asking_tank_itself();
    test_a_key_is_read_and_only_a_match_consumes_it();
    test_the_key_operand_is_a_raw_masked_byte();
    test_battle_setup_clears_the_last_key();
    test_the_eight_simulation_slots_answer_by_opcode_byte();
    test_the_forty_predicate_slots_run_from_the_opcode_stream();
    test_a_repair_on_an_intact_part_still_burns_a_kit();
    test_a_repair_takes_five_to_thirty_five_off_and_floors_at_zero();
    test_the_five_repair_slots_name_five_different_registers();
    test_the_two_resume_slots_are_not_the_same_routine();
    test_a_mid_program_zero_byte_restarts_the_program();
    test_switching_the_commlink_needs_the_item_and_costs_nothing();
    test_transmit_fetches_its_operand_before_every_guard();
    test_transmit_fills_the_allys_mailbox_and_skips_the_unfit();
    test_transmit_sends_the_headquarters_only_when_the_column_is_set();
    test_transmit_measures_the_distance_from_the_recipient();
    test_the_nine_remaining_slots_run_from_the_opcode_stream();
    test_the_last_two_slots_run_from_the_opcode_stream();
    test_the_viewport_clamps_only_at_the_near_edge();
    test_inview_is_a_nine_square_window_and_takes_the_row_first();
    test_optchk_demands_every_bit_of_the_mask();
    test_option_init_leaves_animation_on_and_follows_tank_zero();
    test_nothing_is_visible_while_the_graphics_option_is_set();
    test_fldxy_answers_the_lower_edge_of_a_row_and_the_left_of_a_column();
    test_fldin_bounds_the_map_pane_and_excludes_its_far_edges();
    test_setclip_clamps_the_near_corner_low_and_the_far_corner_high();
    test_a_degenerate_clip_rectangle_becomes_four_zeroes();
    test_sndfx_asks_the_simulation_item_and_answers_minus_one();
    test_an_unknown_sound_effect_still_answers_that_it_played();
    test_the_window_follows_the_followed_tank_and_only_that_one();
    test_a_battle_pass_recentres_the_window_on_the_running_tank();
    puts("CCL VM control-flow, fuel, movement, battlefield, damage, death, "
         "scanning, firing, scoring, lock and viewport tests passed");
    return 0;
}
