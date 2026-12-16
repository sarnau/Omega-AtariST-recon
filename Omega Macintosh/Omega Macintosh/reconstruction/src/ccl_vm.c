#include "omega_ccl_vm.h"

#include <string.h>

static OmegaCclResult read_byte(OmegaCclVm *vm, uint8_t *value)
{
    if (vm->pc >= vm->program_size) {
        return OMEGA_CCL_PROGRAM_OVERRUN;
    }
    *value = vm->program[vm->pc++];
    return OMEGA_CCL_OK;
}

static OmegaCclResult set_target(OmegaCclVm *vm, uint16_t target)
{
    if (target >= vm->program_size) {
        return OMEGA_CCL_BAD_TARGET;
    }
    vm->pc = target;
    return OMEGA_CCL_OK;
}

/* Macintosh ccl_assign_variable, 0x0002A24C. */
static void assign_variable(OmegaCclVm *vm, uint8_t raw_index, uint16_t value)
{
    int16_t signed_value = (int16_t)value;
    uint8_t index = (uint8_t)(raw_index & 0x1fu);

    /* The native helper stores only 0..100; subtraction underflow is zero. */
    if (signed_value < 0) {
        value = 0;
    } else if (signed_value > 100) {
        value = 100;
    }
    vm->user_variables[index] = (uint8_t)value;
}

void omega_ccl_vm_init(OmegaCclVm *vm, const uint8_t *program,
                       size_t program_size)
{
    memset(vm, 0, sizeof(*vm));
    vm->program = program;
    vm->program_size = program_size;
}

void omega_ccl_vm_set_random_source(OmegaCclVm *vm,
                                    OmegaCclRandomBounded random_bounded,
                                    void *context)
{
    vm->random_bounded = random_bounded;
    vm->random_context = context;
}

void omega_ccl_vm_set_turn_sink(OmegaCclVm *vm, OmegaCclTurnTank turn_tank,
                                void *context)
{
    vm->turn_tank = turn_tank;
    vm->turn_context = context;
}

void omega_ccl_vm_set_scanner_sink(OmegaCclVm *vm,
                                   OmegaCclTurnScanner turn_scanner,
                                   void *context)
{
    vm->turn_scanner = turn_scanner;
    vm->scanner_context = context;
}

void omega_ccl_vm_set_ran_dry_sink(OmegaCclVm *vm, OmegaCclRanDry ran_dry,
                                   void *context)
{
    vm->ran_dry = ran_dry;
    vm->ran_dry_context = context;
}

/*
 * cpuspd[] -- recon/omega/operand.c, eleven words at 0x32EDA on the ST.  The
 * Macintosh reads the same table through A5 -644 at 0x2A408.
 */
uint16_t omega_ccl_drive_speed(uint8_t drive_part)
{
    static const uint16_t cpu_speed[OMEGA_CCL_DRIVE_PART_COUNT] = {
        0, 159, 116, 95, 116, 159, 95, 116, 159, 116, 159
    };

    if (drive_part >= OMEGA_CCL_DRIVE_PART_COUNT) {
        return 0;
    }
    return cpu_speed[drive_part];
}

/*
 * mvcost[], cpuadj[], amphib[] and clsred[] -- recon/omega/operand.c, at
 * 0x32CF2, 0x32CFE, 0x32D14 and 0x32D0A on the ST.  The Macintosh reads
 * mvcost and cpuadj at A5 -92 / -81 inside tnkmove (0x2CC96, 0x2CCAA),
 * amphib at A5 -70 (0x2CDAE) and clsred at A5 -584 inside tnkhurt
 * (0x2A4D2, with the -1 folded into the load as moveb %a0@(-1),%d1).
 */
uint8_t omega_ccl_move_cost(uint8_t chassis_part)
{
    static const uint8_t move_cost[OMEGA_CCL_CHASSIS_PART_COUNT] = {
        0, 5, 10, 0, 5, 5, 0, 10, 5, 5, 0
    };

    if (chassis_part >= OMEGA_CCL_CHASSIS_PART_COUNT) {
        return 0;
    }
    return move_cost[chassis_part];
}

int8_t omega_ccl_cpu_adjust(uint8_t drive_part)
{
    static const int8_t cpu_adjust[OMEGA_CCL_CHASSIS_PART_COUNT] = {
        0, 8, 4, 0, -3, -6, -7, -10, -13, -17, -20
    };

    if (drive_part >= OMEGA_CCL_CHASSIS_PART_COUNT) {
        return 0;
    }
    return cpu_adjust[drive_part];
}

int omega_ccl_amphibious(uint8_t chassis_part)
{
    static const uint8_t amphibious[OMEGA_CCL_CHASSIS_PART_COUNT] = {
        0, 0, 1, 0, 0, 1, 0, 0, 1, 1, 1
    };

    if (chassis_part >= OMEGA_CCL_CHASSIS_PART_COUNT) {
        return 0;
    }
    return amphibious[chassis_part] != 0;
}

/*
 * simdrow[] and simdcol[] -- recon/omega/operand.c, declared by branch.c and
 * read by movshld.c's setdest and by fireops.c's two direction FIRE forms.
 * See omega_ccl_vm.h for the Macintosh A5 offsets and for the run in the
 * game's own DATA resource that confirms the thirty-two bytes.
 */
int16_t omega_ccl_simdrow(int16_t direction)
{
    static const int16_t row_step[8] = {-1, -1, 0, 1, 1, 1, 0, -1};

    if (direction < 0 || direction > 7) {
        return 0;
    }
    return row_step[direction];
}

int16_t omega_ccl_simdcol(int16_t direction)
{
    static const int16_t col_step[8] = {0, 1, 1, 1, 0, -1, -1, -1};

    if (direction < 0 || direction > 7) {
        return 0;
    }
    return col_step[direction];
}

uint8_t omega_ccl_class_damage_shift(uint8_t chassis_part)
{
    static const uint8_t class_reduction[OMEGA_CCL_CHASSIS_CLASS_COUNT] = {
        0, 0, 0, 2, 0, 2, 1, 2, 1, 1
    };

    /* clsred[tr_part[PART_CLASS] - 1]: class 0 reads in front of the
       table in the original.  See the header. */
    if (chassis_part == 0 || chassis_part > OMEGA_CCL_CHASSIS_CLASS_COUNT) {
        return 0;
    }
    return class_reduction[chassis_part - 1];
}

/*
 * hitdmg[][8], hitreg[] and shldsft[] -- recon/omega/operand.c, declared by
 * usefuel.c, which is the only reader of all three.  See omega_ccl_vm.h for
 * the Macintosh A5 offsets and for how the values were confirmed against the
 * game's own DATA resource rather than taken from the ST on trust.
 *
 * The rows are the five registers hitreg[] names, in order: internals,
 * armour, treads, the weapon and the scanner.  Reading the table the other
 * way round -- eight rows of five -- is the mistake the stride at 0x2A5E4
 * (`asll #3') rules out.
 */
uint8_t omega_ccl_hit_damage(unsigned row, int16_t wpn)
{
    static const uint8_t hit_damage[OMEGA_CCL_HIT_ROWS][OMEGA_CCL_WEAPON_COUNT] = {
        { 10, 15, 18, 23, 28, 15, 40, 61 },
        {  8, 10, 23, 28, 40, 56, 23, 61 },
        {  4, 10, 15, 18, 35, 15, 45, 45 },
        {  4, 10, 15, 10, 15, 15, 61, 45 },
        {  4, 10, 15, 10, 15, 61, 61, 45 }
    };

    if (row >= OMEGA_CCL_HIT_ROWS || wpn < 0 ||
        wpn >= OMEGA_CCL_WEAPON_COUNT) {
        return 0;
    }
    return hit_damage[row][wpn];
}

uint8_t omega_ccl_hit_register(unsigned row)
{
    static const uint8_t hit_register[OMEGA_CCL_HIT_ROWS] = {
        OMEGA_CCL_SYS_INTERNAL_DAMAGE, OMEGA_CCL_SYS_ARMOR_DAMAGE,
        OMEGA_CCL_SYS_TREAD_DAMAGE, OMEGA_CCL_SYS_WEAPON_DAMAGE,
        OMEGA_CCL_SYS_SCANNER_DAMAGE
    };

    if (row >= OMEGA_CCL_HIT_ROWS) {
        return 0;
    }
    return hit_register[row];
}

uint8_t omega_ccl_shield_shift(int16_t wpn)
{
    static const uint8_t shield_shift[OMEGA_CCL_WEAPON_COUNT] = {
        3, 3, 3, 2, 2, 1, 1, 1
    };

    if (wpn < 0 || wpn >= OMEGA_CCL_WEAPON_COUNT) {
        return 0;
    }
    return shield_shift[wpn];
}

/*
 * recon/omega/batlset.c: the per-tank fuel half of the battle setup,
 * Macintosh 0x2D20A..0x2D242.
 *
 * The store into register 18 is a DIRECT `moveb %d0,%a0@(88)' (0x2D21C), not
 * an INVSet, so the 0..100 clamp does NOT apply and the WORD product is
 * truncated to a byte.  Until this revision the reconstruction clamped it,
 * which is a divergence a legal design cannot show -- a fuel part is 1..10,
 * so the product is 10..100 -- but which a hand-made `.TNK' can.
 */
void omega_ccl_vm_load_fuel(OmegaCclVm *vm)
{
    int16_t level = (int16_t)((int16_t)(int8_t)vm->parts[OMEGA_CCL_PART_FUEL] *
                              (int16_t)10);

    vm->system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] = (uint8_t)level;
    vm->fuel_clock = (int16_t)omega_ccl_drive_speed(vm->parts[OMEGA_CCL_PART_DRIVE]);
}

/*
 * Macintosh usefuel, 0x2A3C6 = recon/omega/usefuel.c `usefuel'.  The
 * disassembly is the C line for line: `subqw #3' on tkclock[simcur] through
 * A5 -622, `tstw / bgt' past the whole body, the refill from A5 -644 by
 * tank + 11, `addw %d0,%d0' for the Miser at tank + 14, then tank + 88
 * (register 18) minus one; on the charge that empties it `clrb' tank + 130
 * (register 60, the shield) and the three booking lines, and finally
 * INVSet(simcur, 18, fuel) through A5 1058.
 */
void omega_ccl_use_fuel(OmegaCclVm *vm)
{
    int16_t fuel;
    uint8_t level;

    vm->fuel_clock = (int16_t)(vm->fuel_clock - OMEGA_CCL_CLK_STEP);
    if (vm->fuel_clock > 0) {
        return;
    }
    vm->fuel_clock = (int16_t)omega_ccl_drive_speed(vm->parts[OMEGA_CCL_PART_DRIVE]);
    if (vm->specials[OMEGA_CCL_SPECIAL_MISER]) {
        vm->fuel_clock = (int16_t)(vm->fuel_clock * 2);
    }
    level = vm->system_variables[OMEGA_CCL_SYS_FUEL_LEVEL];
    fuel = (int16_t)(level - 1);
    if (fuel <= 0 && level != 0) {
        vm->system_variables[OMEGA_CCL_SYS_SHIELD_UP] = 0;
        if (vm->ran_dry != NULL) {
            vm->ran_dry(vm->ran_dry_context);
        }
        fuel = 0;
    }
    /* INVSet stores max(0, min(v, 100)) (invget.c): an empty tank's -1
       stores 0, which is why a dry tank never goes negative. */
    if (fuel < 0) {
        fuel = 0;
    } else if (fuel > 100) {
        fuel = 100;
    }
    vm->system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] = (uint8_t)fuel;
}

/* Macintosh ccl_calc_direction_from_yx, 0x0002A9D6. */
OmegaCclDirection omega_ccl_direction_from_yx(int16_t from_y, int16_t from_x,
                                               int16_t to_y, int16_t to_x)
{
    if (from_x == to_x) {
        return from_y < to_y ? OMEGA_CCL_SOUTH : OMEGA_CCL_NORTH;
    }
    if (from_x < to_x) {
        if (from_y < to_y) {
            return OMEGA_CCL_SOUTHEAST;
        }
        if (to_y < from_y) {
            return OMEGA_CCL_NORTHEAST;
        }
        return OMEGA_CCL_EAST;
    }
    if (from_y < to_y) {
        return OMEGA_CCL_SOUTHWEST;
    }
    if (to_y < from_y) {
        return OMEGA_CCL_NORTHWEST;
    }
    return OMEGA_CCL_WEST;
}

/*
 * dirto() -- Macintosh 0x2EA20 (jump-table entry 180, reached as
 * `jsr %a5@(1474)') = recon/omega/rand.c `dirto' (ST 0x158ca).  It is NOT
 * calcdir() above: it answers a DIFFERENT set of numbers, and both of the
 * odd ones are reachable from play.
 *
 * The Macintosh frame is (y, x, ty, tx) at %fp@(8), @(10), @(12) and @(14),
 * and the body is nine `cmpw' pairs with no slope measured at all:
 *
 *   0x2EA28  ty - y, bge -> 0x2EA54        the row decides the band first
 *   0x2EA36  tx - x, bge -> 0x2EA3E        north-west is moveq #7
 *   0x2EA46  tx - x, ble -> 0x2EA4E        north-east is moveq #1
 *   0x2EA4E  moveq #8                      DUE NORTH IS 8, NOT 0
 *   0x2EA5C  ty - y, ble -> 0x2EA7E
 *   0x2EA66/74                             #5 south-west, #3 south-east
 *   0x2EA7A  moveq #4                      due south
 *   0x2EA86/94                             #6 west, #2 east
 *   0x2EA9A  moveq #-1                     THE SAME SQUARE IS -1
 *
 * So the answer is 1..8 clockwise from north-east with DIR_COUNT for due
 * north and -1 for "nowhere", where calcdir() answers 0..7 clockwise from
 * north with DIR_N for the same square.  The two callers reconstructed here
 * -- turnxy() and rotxy() -- hand the answer straight to opturn()/oprot(),
 * whose
 * `andiw #7,%fp@(8)' (0x2AADC, 0x2AA88) folds 8 to DIR_N, so north comes out
 * right BY ACCIDENT; and it folds -1 to 7, so a tank ordered to face its own
 * square faces NORTH-WEST.  Neither is a misreading and neither may be
 * "corrected": test_dirto_answers_eight_for_north_and_minus_one_for_here and
 * test_turning_to_your_own_square_faces_north_west pin both.
 *
 * The return type is WORD because -1 has to survive it; the fold to a
 * heading is the caller's, exactly as it is in the original.
 */
int16_t omega_ccl_dirto(int16_t from_y, int16_t from_x, int16_t to_y,
                        int16_t to_x)
{
    if (to_y < from_y) {
        if (to_x < from_x) {
            return OMEGA_CCL_NORTHWEST;
        }
        if (to_x > from_x) {
            return OMEGA_CCL_NORTHEAST;
        }
        return OMEGA_CCL_DIR_COUNT;
    }
    if (to_y > from_y) {
        if (to_x < from_x) {
            return OMEGA_CCL_SOUTHWEST;
        }
        if (to_x > from_x) {
            return OMEGA_CCL_SOUTHEAST;
        }
        return OMEGA_CCL_SOUTH;
    }
    if (to_x < from_x) {
        return OMEGA_CCL_WEST;
    }
    if (to_x > from_x) {
        return OMEGA_CCL_EAST;
    }
    return -1;
}

/* Macintosh ccl_read_operand, 0x0002A1E8. */
OmegaCclResult omega_ccl_read_operand(OmegaCclVm *vm, uint16_t *value)
{
    uint8_t encoded;
    OmegaCclResult result = read_byte(vm, &encoded);
    uint8_t index;

    if (result != OMEGA_CCL_OK || (encoded & 0x80u) == 0) {
        if (result == OMEGA_CCL_OK) {
            *value = encoded;
        }
        return result;
    }

    index = (uint8_t)(encoded & 0x7fu);
    if (index < 0x30u) {
        if (index >= OMEGA_CCL_USER_VARIABLES) {
            return OMEGA_CCL_BAD_VARIABLE;
        }
        *value = vm->user_variables[index];
        return OMEGA_CCL_OK;
    }

    index = (uint8_t)(index - 0x30u);
    if (index >= OMEGA_CCL_SYSTEM_VARIABLES) {
        return OMEGA_CCL_BAD_VARIABLE;
    }
    *value = vm->system_variables[index];
    return OMEGA_CCL_OK;
}

/* Macintosh ccl_read_address, 0x0002A28A. */
OmegaCclResult omega_ccl_read_label(OmegaCclVm *vm, uint16_t *label)
{
    uint8_t hi;
    uint8_t lo;
    OmegaCclResult result = read_byte(vm, &hi);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    result = read_byte(vm, &lo);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    *label = (uint16_t)(((uint16_t)hi << 8) | lo);
    return OMEGA_CCL_OK;
}

/* Macintosh ccl_if_then, 0x0002B572. */
OmegaCclResult omega_ccl_if_then(OmegaCclVm *vm, bool condition)
{
    if (condition) {
        return omega_ccl_branch_or_gosub(vm);
    }
    if ((size_t)vm->pc + 2u > vm->program_size) {
        return OMEGA_CCL_PROGRAM_OVERRUN;
    }
    vm->pc = (uint16_t)(vm->pc + 2u);
    return OMEGA_CCL_OK;
}

static OmegaCclResult gosub_to(OmegaCclVm *vm, uint16_t encoded_target)
{
    uint16_t target = (uint16_t)(encoded_target & 0x7fffu);
    if (vm->return_depth >= OMEGA_CCL_RETURN_DEPTH) {
        /* Native ccl_do_gosub (0x0002B4BE) discards the oldest frame. */
        memmove(&vm->return_pc[0], &vm->return_pc[1],
                (OMEGA_CCL_RETURN_DEPTH - 1u) * sizeof(vm->return_pc[0]));
        vm->return_depth = OMEGA_CCL_RETURN_DEPTH - 1u;
    }
    if (target >= vm->program_size) {
        return OMEGA_CCL_BAD_TARGET;
    }
    vm->return_pc[vm->return_depth++] = vm->pc;
    vm->pc = target;
    return OMEGA_CCL_OK;
}

/* Macintosh ccl_branch_or_gosub, 0x0002B53E. */
OmegaCclResult omega_ccl_branch_or_gosub(OmegaCclVm *vm)
{
    uint16_t target;
    OmegaCclResult result = omega_ccl_read_label(vm, &target);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    if ((target & 0x8000u) != 0) {
        return gosub_to(vm, target);
    }
    return set_target(vm, target);
}

/* Macintosh opcode 0x32 handler, 0x0002B530. */
OmegaCclResult omega_ccl_do(OmegaCclVm *vm)
{
    uint16_t target;
    OmegaCclResult result = omega_ccl_read_label(vm, &target);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    return gosub_to(vm, target);
}

/* Macintosh opcode 0x33 handler, 0x0002C4EE. */
OmegaCclResult omega_ccl_return(OmegaCclVm *vm)
{
    if (vm->return_depth != 0) {
        vm->pc = vm->return_pc[--vm->return_depth];
    }
    return OMEGA_CCL_OK;
}

/* Macintosh opcode 0x34 handler, 0x0002C120. */
static OmegaCclResult execute_assign(OmegaCclVm *vm)
{
    uint8_t destination;
    uint16_t value;
    OmegaCclResult result = read_byte(vm, &destination);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    result = omega_ccl_read_operand(vm, &value);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    assign_variable(vm, destination, value);
    return OMEGA_CCL_OK;
}

/* Macintosh opcode 0x36 / 0x37 handlers, 0x0002C148 / 0x0002C17C. */
static OmegaCclResult execute_add_or_subtract(OmegaCclVm *vm, bool subtract)
{
    uint8_t destination;
    uint16_t lhs;
    uint16_t rhs;
    OmegaCclResult result = read_byte(vm, &destination);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    result = omega_ccl_read_operand(vm, &lhs);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    result = omega_ccl_read_operand(vm, &rhs);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    assign_variable(vm, destination,
                    subtract ? (uint16_t)(lhs - rhs) : (uint16_t)(lhs + rhs));
    return OMEGA_CCL_OK;
}

/*
 * Macintosh ccl_compare, 0x0002A336 = recon/omega/operand.c `oprel' (ST
 * 0x18504).  This comment used to say the body was "an A5-relative switch
 * thunk" whose operator encodings had to be inferred from compiled .TNK
 * streams.  It is nothing of the kind -- GHIDRA_TRUTH_AUDIT.md has said so
 * since the 2026-09-15 re-audit, and this function went on ignoring it, which
 * is where the two defects below came from.  Read instruction by instruction:
 *
 *   0x2A336  linkw %fp,#0
 *   0x2A33A  andiw #255,%fp@(8)     THE LEFT OPERAND, MASKED IN PLACE
 *   0x2A340  andiw #255,%fp@(12)    THE RIGHT OPERAND, MASKED IN PLACE
 *   0x2A346  movew %fp@(10),%d0     the relation -- NOT masked
 *   0x2A34A  jsr %a5@(58)           jump-table entry 3, the dense switch
 *            0000 0005              bounds 0..5
 *            006e                   default displacement -> 0x2A3C0
 *            000c 001a 0028 0036 0044 0052   cases 0..5, each relative to
 *                                   the word that follows its own
 *   0x2A360  seq  0x2A370  sne  0x2A380  slt
 *   0x2A390  sgt  0x2A3A0  sge  0x2A3B0  sle
 *   0x2A3C0  moveq #0,%d0           ANY OTHER RELATION IS FALSE, NOT AN ERROR
 *
 * so the six encodings are read out of the table rather than correlated, in
 * the order == != < > >= <=, which is also the order recon/omega/operand.c's
 * header gives them.  Each case is `cmpw / Scc / negb / extw', so the answer
 * is 0 or 1 and the comparisons are SIGNED WORD compares -- inert, because
 * both sides have just been masked to 0..255 and the host's registers are
 * uint8_t, so neither can be negative here.
 *
 * TWO DEFECTS IN THIS DIRECTORY'S OWN SLOT-64 CODE came out of that read and
 * are fixed here.  (1) The mask was missing altogether: the original folds
 * BOTH sides to a byte before comparing, which is what makes slots 66 and 67
 * wrap.  (2) An unknown relation answered OMEGA_CCL_BAD_COMPARISON and
 * stopped the pass, where the original answers FALSE and still steps the pc
 * past the label -- the default arm above.  The result code is gone with it,
 * so the check cannot be put back by accident.
 * test_an_unknown_relation_is_false_and_still_steps_the_label pins the
 * second and test_the_sum_and_the_difference_wrap_before_the_comparison the
 * first.
 *
 * HALF OF THE MASK IS INERT BY CONSTRUCTION and is named rather than
 * claimed.  Only the RIGHT side can arrive outside 0..255, and only from
 * slots 66 and 67, whose WORD sum or difference is what wraps.  The LEFT
 * side is always ccl_read_operand's answer -- a literal 0..127 or a uint8_t
 * register -- so no program can tell `lhs & 255' from `lhs'.  The original
 * needs both halves because its opval() SIGN-extends a register byte, which
 * this host does not; the mask is kept on both sides because the image has
 * it on both.
 */
static bool compare(uint16_t lhs, uint8_t op, uint16_t rhs)
{
    /* oprel masks both operands, and only the operands, to 0..255. */
    lhs = (uint16_t)(lhs & 0xffu);
    rhs = (uint16_t)(rhs & 0xffu);

    switch (op) {
    case 0: /* =  */
        return lhs == rhs;
    case 1: /* <> */
        return lhs != rhs;
    case 2: /* <  */
        return lhs < rhs;
    case 3: /* >  */
        return lhs > rhs;
    case 4: /* >= */
        return lhs >= rhs;
    case 5: /* <= */
        return lhs <= rhs;
    default:
        return false;
    }
}

/* Macintosh opcode 0x40 handler, 0x0002BDF6. */
static OmegaCclResult execute_if_compare(OmegaCclVm *vm)
{
    uint16_t lhs;
    uint16_t rhs;
    uint8_t op;
    OmegaCclResult result = omega_ccl_read_operand(vm, &lhs);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    result = read_byte(vm, &op);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    result = omega_ccl_read_operand(vm, &rhs);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    return omega_ccl_if_then(vm, compare(lhs, op, rhs));
}

/*
 * IF <value> <rel> <value> + <value> THEN   -- optab slot 66, Macintosh
 *   ifadd 0x0002BE34 = recon/omega/ifops.c `ifadd' (ST 0x1A8A2)
 * IF <value> <rel> <value> - <value> THEN   -- optab slot 67, Macintosh
 *   ifsub 0x0002BE7E = recon/omega/ifops.c `ifsub' (ST 0x1A8FA)
 *
 * The last two slots of the 108.  Both are the slot-64 handler above with a
 * second right-hand operand folded in, and both end in the same
 * ccl_compare (0x2A336) and ccl_if_then (0x2B572).  Addresses were read out
 * of optab -- DATA_0.bin + 0x106A holds 0x11FA and 0x1202 for slots 66 and
 * 67, which under (d - 34) / 8 are jump-table entries 571 and 572, and
 * omega_symbols.txt resolves those to 0x2BE34 and 0x2BE7E.
 *
 * THE RELATION IS A RAW BYTE, not an operand.  Both read it the way slot 64
 * does -- `moveal %a5@(-776),%a0 / addql #1,%a5@(-776) / moveb %a0@,%d0 /
 * extw %d0' at 0x2BE40 and 0x2BE8A -- with no opval() and, unlike slot 94's
 * key, no `andiw #127'.  So a relation can never be a variable and never a
 * 16-bit value.  The idiom occurs at exactly ten places in OMEGA_flat.bin
 * (0x2A1EC is opval itself and 0x2A28E/0x2A2A4 are oplab's two label bytes),
 * which makes SEVEN optab handlers that read a raw byte: slots 52, 54 and 55
 * read a destination (0x2C124, 0x2C14C, 0x2C180), slots 64, 66 and 67 read a
 * relation (0x2BE02, 0x2BE40, 0x2BE8A) and slot 94 reads a key (0x2C3C6).
 * Slot 93 reads nothing at all, so the LAST KEY pair is one raw reader and
 * not two.
 *
 * THE OPERAND ORDER, settled from each image's own instruction stream.
 * recon/omega/ifops.c writes the two bodies deliberately differently --
 * ifadd as one expression `oprel(v, rel, opval() + opval())', ifsub with a
 * named temporary `w = opval(); ... oprel(v, rel, w - opval())' -- because C
 * does not order the evaluation of two arguments and a subtraction does not
 * commute.  What each compiler then did:
 *
 *   ifadd, Macintosh 0x2BE34, linkw %fp,#-6
 *     jsr 0x2A1E8 / movew %d0,%fp@(-6)   the FIRST operand, parked
 *     jsr 0x2A1E8 / addw %fp@(-6),%d0    the SECOND, added to it
 *   ifadd, ST 0x1A8A2, linkw %fp,#-4
 *     jsr 0x18392 / movel %d0,%sp@-      the FIRST operand, pushed long
 *     jsr 0x18392 / movel %d0,%d1 / movel %sp@+,%d0 / addw %d1,%d0
 *   ifsub, Macintosh 0x2BE7E, linkw %fp,#-6
 *     jsr 0x2A1E8 / movew %d0,%fp@(-6)   the FIRST operand = the MINUEND
 *     jsr 0x2A1E8 / movew %fp@(-6),%d1 / subw %d0,%d1
 *   ifsub, ST 0x1A8FA, linkw %fp,#-6
 *     jsr 0x18392 / movew %d0,%fp@(-6)   the FIRST operand = the MINUEND
 *     jsr 0x18392 / movel %d0,%d1 / movew %fp@(-6),%d0 / subw %d1,%d0
 *
 * BOTH RELEASES EVALUATE LEFT TO RIGHT in both statements, so the two agree
 * and there is no divergence here.  The C-source asymmetry is visible only
 * on the ST, where it costs ifadd two bytes of frame (-4 against ifsub's
 * -6); the Macintosh compiler spilled the parked operand to a real frame
 * slot in both, so its two frames are the same size.  That is code
 * generation, not behaviour.
 *
 * For ifadd the order is INERT and is named rather than claimed: addition
 * commutes and both operands are consumed either way, so no program can tell
 * the two orders apart and no test asserts one.  For ifsub it is observable
 * and is pinned -- test_if_sub_subtracts_the_second_operand_from_the_first.
 *
 * THE SUM AND THE DIFFERENCE WRAP, because ccl_compare masks both sides to a
 * byte after the arithmetic is done in a WORD: 5 - 10 is 0xFFFB and compares
 * as 251, and 0xFF + 1 compares as 0.  Both directions are pinned by
 * test_the_sum_and_the_difference_wrap_before_the_comparison.
 *
 * NO KNOWN DEFECT OF THEIR OWN.  Earlier revisions of the three documents in
 * this directory said these two carried one; that came of reading the defect
 * row's HEXADECIMAL 66 and 67 -- the ALLY TANK pair at decimal 102 and 103 --
 * as decimal, and is withdrawn.  These two slots match their ST counterparts
 * statement for statement.
 */
static OmegaCclResult execute_if_compare_sum(OmegaCclVm *vm, bool subtract)
{
    uint16_t lhs;
    uint16_t first;
    uint16_t second;
    uint8_t op;
    OmegaCclResult result = omega_ccl_read_operand(vm, &lhs);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    result = read_byte(vm, &op);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    result = omega_ccl_read_operand(vm, &first);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    result = omega_ccl_read_operand(vm, &second);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    /* The operand fetched FIRST is the minuend; ccl_compare masks the rest. */
    return omega_ccl_if_then(
        vm, compare(lhs, op,
                    subtract ? (uint16_t)(first - second)
                             : (uint16_t)(first + second)));
}

/*
 * GET DISTANCE TO <n> <n> -- optab slot 89, Macintosh getdist 0x2B434 =
 * recon/omega/fireops.c `getdist'.
 *
 * THE OPERAND ORDER, settled from the Macintosh instruction stream and not
 * from the ST source.  Which of the two fetches is parked in the frame is
 * the whole of the evidence:
 *
 *   0x2B434  linkw %fp,#-4         two words: `d' and max()'s first argument
 *   0x2B438  jsr %pc@(0x2A1E8)     opval() -- the FIRST operand
 *   0x2B43C  movew %d0,%fp@(-2)    PARKED in the frame
 *   0x2B440  jsr %pc@(0x2A1E8)     opval() -- the SECOND operand, left in d0
 *   0x2B448  moveb %a0@(93),%d1    register 23, TANKY -- the ROW
 *   0x2B44E  subw %d0,%d1          TANKY minus the SECOND operand
 *   0x2B452  jsr %a5@(2954)        abs()
 *   0x2B45C  moveb %a0@(92),%d1    register 22, TANKX -- the COLUMN
 *   0x2B462  subw %fp@(-2),%d1     TANKX minus the FIRST, out of the frame
 *   0x2B46C  jsr %a5@(2954)        abs() again
 *   0x2B474  movew %fp@(-4),%sp@-  the ROW difference pushed LAST
 *   0x2B478  jsr %a5@(3122)        max()
 *   0x2B486  moveb %fp@(-1),%a0@(111)   register 41, XYDIST
 *
 * So the FIRST operand fetched is the COLUMN and the second the ROW -- the
 * statement reads AT <x> <y> -- which is the same convention firexy
 * (0x2B414) was settled on next door, off its own stream.  The frame temp is
 * the tell in both: C does not order the evaluation of two arguments, so the
 * original has to sequence the two fetches by hand.
 *
 * test_getdist_fetches_the_column_first fails if the two are exchanged.  The
 * pair is worth pinning on its own because exchanging them CANCELS OUT
 * against a reconstruction that also swaps TANKX and TANKY, which is exactly
 * how this bug class once hid itself in this directory.
 *
 * abs() AND max() ARE ORIGIN'S, read before they were relied on.  abs is
 * jump-table entry 365, 0x14DE4: one WORD argument at fp@(8), `tstw / bge',
 * `negw %d0' -- a 16-bit absolute value, not the standard library's `int'
 * one.  max is entry 386, 0x14DC2: two WORDs at fp@(8) and fp@(10),
 * `cmpw %d6,%d7 / blt', so the FIRST argument wins a tie.  Both are signed
 * WORD throughout, which is why the subtraction below is done in int16_t.
 * Neither detail is observable here -- the differences are at most 100 and
 * the tie answers the same number either way -- and both are named as inert.
 */
static OmegaCclResult execute_get_distance_to_xy(OmegaCclVm *vm)
{
    uint16_t x;
    uint16_t y;
    int16_t dx;
    int16_t dy;
    /* The first operand is the column, the second the row (getdist). */
    OmegaCclResult result = omega_ccl_read_operand(vm, &x);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    result = omega_ccl_read_operand(vm, &y);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    /* `moveb / extw' on both register reads: SIGNED, as everywhere else in
       this layer, and inert -- a tank's own square is 0..63. */
    dx = (int16_t)((int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_TANK_X] -
                   (int16_t)x);
    dy = (int16_t)((int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_TANK_Y] -
                   (int16_t)y);
    if (dx < 0) {
        dx = (int16_t)-dx;
    }
    if (dy < 0) {
        dy = (int16_t)-dy;
    }
    /* max(abs(row), abs(column)), the row first, and the answer stored as a
       BYTE straight into register 41 -- `moveb %fp@(-1)', NOT an INVSet, so
       no 0..100 clamp applies.  `dx > dy ? dx : dy' is max's own tie rule
       (the first argument, here the row, wins), which is inert. */
    vm->system_variables[OMEGA_CCL_SYS_XY_DISTANCE] =
        (uint8_t)(dx > dy ? dx : dy);
    return OMEGA_CCL_OK;
}

/*
 * GET RANDOM -- optab slot 104, Macintosh getrand 0x2B490; GET RANDOM TO
 * <value> -- slot 105, getrndt 0x2B4A6.  recon/omega/fireops.c `getrand' and
 * `getrndt'.  Both are four instructions over the same tail:
 *
 *   0x2B490  movew #99,%sp@-        getrand's literal; getrndt pushes
 *   0x2B4A6  jsr %pc@(0x2A1E8)      opval() instead, and nothing else differs
 *            jsr %a5@(1522)         rand(), jump-table entry 186 = 0x2EAAC
 *            addqw #1,%d0           + 1
 *            moveb %d0,%a0@(115)    register 45, RANDOMNUM, stored as a BYTE
 *
 * The store is DIRECT -- no INVGet/INVSet -- so nothing clamps it, and the
 * `addqw' is done on a WORD before the byte is taken.
 *
 * rand() IS ORIGIN'S AND IT ANSWERS 0..n-1, read at 0x2EAAC before this was
 * written rather than assumed from the name: `cmpiw #1,%fp@(8) / bgt' and
 * `moveq #0,%d0' is the n <= 1 shortcut, then lim = (0x3FFFFFFF + n) / n,
 * seed = seed * 27941 + 1 (the literal 0x6D25 at 0x2EADC) and
 * (seed & 0x3FFFFFFF) / lim.  So the TOP of GET RANDOM is 99, not 100:
 * rand(99) is 0..98.
 *
 * THAT OFF-BY-ONE WAS WRONG HERE until this revision.  The handler passed
 * its limit straight to OmegaCclRandomBounded, whose contract is 0..limit
 * INCLUSIVE, so GET RANDOM could answer 100 and GET RANDOM TO <v> could
 * answer v + 1.  test_get_random_tops_out_at_99 pins the ceiling and
 * test_get_random_to_zero_and_one_answer_one pins the shortcut.
 *
 * A NON-POSITIVE OPERAND IS THE CALLER'S PROBLEM, and the original handles
 * it inside rand(): GET RANDOM TO 0 and GET RANDOM TO 1 both store 1.  A
 * .TNK operand cannot be negative -- a literal is 0..127 and a variable read
 * is a byte -- so only 0 and 1 reach the shortcut, but it is reproduced as
 * the signed test the image has.
 */
static OmegaCclResult execute_get_random(OmegaCclVm *vm, bool with_limit)
{
    uint16_t limit = 99;
    int16_t value;
    OmegaCclResult result;

    if (with_limit) {
        result = omega_ccl_read_operand(vm, &limit);
        if (result != OMEGA_CCL_OK) {
            return result;
        }
    }
    if ((int16_t)limit <= 1) {
        /* rand()'s own shortcut (0x2EAB0): 0, and the generator is not
           consulted, so the seed does not move either. */
        value = 0;
    } else {
        if (vm->random_bounded == NULL) {
            return OMEGA_CCL_NO_RANDOM_SOURCE;
        }
        value = (int16_t)vm->random_bounded(vm->random_context,
                                           (uint16_t)(limit - 1u));
    }
    vm->system_variables[OMEGA_CCL_SYS_RANDOM_NUMBER] =
        (uint8_t)((int16_t)(value + 1));
    return OMEGA_CCL_OK;
}

/*
 * CLEAR COMMLINK DATA -- optab slot 88, Macintosh comclr 0x2B236 =
 * recon/omega/fireops.c `comclr'.
 *
 *   0x2B23A  moveal %a5@(-780),%a0 / tstb %a0@(15) / beqs
 *            -- tr_spcl[SI_COMMLINK]: the special-item array is at tank + 14
 *            and Comm-Link is item 1, so offset 15.  No item, no statement,
 *            and NO cycle charge either -- there is no write to tank + 68
 *            anywhere in these 47 bytes.
 *   0x2B24A  moveaw %fp@(-2),%a0 / addal %a5@(-780),%a0 / clrb %a0@(99)
 *            -- tr_reg[29 + i] = 0, the pointer stepped by i rather than
 *            indexed
 *   0x2B25A  cmpiw #10,%fp@(-2) / blts
 *
 * A DEFECT OF THE SHIPPED GAME, REPRODUCED AND NOT FIXED.  The mailbox is
 * eight coordinates plus the code and the number -- registers 29..36, 39 and
 * 47 -- and COPY COMMLINK DATA next door moves exactly those.  CLEAR runs
 * over TEN CONSECUTIVE registers from 29, so it reaches 37 and 38, which are
 * KITSLEFT and REMOTESLEFT: clearing the mailbox also throws away the tank's
 * repair kits and its remote scanners, and leaves registers 39 and 47 -- the
 * code and the number it was meant to clear -- standing.  The evidence is
 * the two literals, `cmpiw #10' here against `cmpiw #8' at 0x2B294, which is
 * the same pair recon/omega/fireops.c reads off the ST at 0x19760 and
 * 0x197B6.  test_comclr_clears_ten_registers_and_that_is_the_bug names it.
 */
static OmegaCclResult execute_clear_commlink(OmegaCclVm *vm)
{
    int16_t i;

    if (vm->specials[OMEGA_CCL_SPECIAL_COMMLINK]) {
        for (i = 0; i < OMEGA_CCL_COMMLINK_CLEAR; ++i) {
            vm->system_variables[OMEGA_CCL_SYS_ALLY_X + i] = 0;
        }
    }
    return OMEGA_CCL_OK;
}

/*
 * COPY COMMLINK DATA -- optab slot 62, Macintosh comcpy 0x2B266 =
 * recon/omega/fireops.c `comcpy'.  The same Comm-Link gate, then the eight
 * coordinates and the two odd registers:
 *
 *   0x2B28A  moveb %a1@(99),%a0@(118)   -- both pointers already stepped by
 *            i, so register 48 + i takes register 29 + i, eight times
 *            (`cmpiw #8,%fp@(-2)' at 0x2B294)
 *   0x2B2A4  moveb %a0@(109),%a1@(126)  -- register 39 into 56
 *   0x2B2B2  moveb %a0@(117),%a1@(116)  -- register 47 into 46
 *
 * The two tails are separate statements, not part of the loop, which is what
 * makes the mailbox eight-plus-two rather than a run of ten.  Nothing here
 * charges a cycle either.
 *
 * EIGHT VERSUS NINE IS INERT and is named as such: a ninth step would store
 * register 37 into register 56 and the code's own line immediately overwrites
 * 56 with register 39, so no state separates the two spellings.  Only the
 * TENTH step is observable -- it would reach register 57, R_ALLYHQX, which is
 * not part of the copy block -- and that is what the test checks.  The
 * literal in the image is 8.
 */
static OmegaCclResult execute_copy_commlink(OmegaCclVm *vm)
{
    int16_t i;

    if (vm->specials[OMEGA_CCL_SPECIAL_COMMLINK]) {
        for (i = 0; i < OMEGA_CCL_COMMLINK_COPY; ++i) {
            vm->system_variables[OMEGA_CCL_SYS_COPY_X + i] =
                vm->system_variables[OMEGA_CCL_SYS_ALLY_X + i];
        }
        vm->system_variables[OMEGA_CCL_SYS_COPY_CODE] =
            vm->system_variables[OMEGA_CCL_SYS_ALLY_CODE];
        vm->system_variables[OMEGA_CCL_SYS_COPY_NUM] =
            vm->system_variables[OMEGA_CCL_SYS_ALLY_NUM];
    }
    return OMEGA_CCL_OK;
}

/*
 * Macintosh setdest, 0x0002C2A8 = recon/omega/movshld.c `setdest'.  The two
 * delta tables are simdcol[]/simdrow[], the same pair the direction FIRE
 * statements read -- A5 -756 and A5 -772 here as there.
 */
static void set_move_destination(OmegaCclVm *vm, uint16_t distance,
                                 OmegaCclDirection direction)
{
    int32_t destination_x;
    int32_t destination_y;

    direction = (OmegaCclDirection)((uint16_t)direction & 7u);
    vm->cooldown = OMEGA_CCL_CY_MOVE;
    destination_x = (int32_t)vm->system_variables[OMEGA_CCL_SYS_TANK_X] +
                    (int32_t)omega_ccl_simdcol((int16_t)direction) * distance;
    destination_y = (int32_t)vm->system_variables[OMEGA_CCL_SYS_TANK_Y] +
                    (int32_t)omega_ccl_simdrow((int16_t)direction) * distance;
    if (destination_x < 0) {
        destination_x = 0;
    } else if (destination_x > 0x3f) {
        destination_x = 0x3f;
    }
    if (destination_y < 0) {
        destination_y = 0;
    } else if (destination_y > 0x3f) {
        destination_y = 0x3f;
    }
    vm->system_variables[OMEGA_CCL_SYS_DESTINATION_X] = (uint8_t)destination_x;
    vm->system_variables[OMEGA_CCL_SYS_DESTINATION_Y] = (uint8_t)destination_y;
}

/* Macintosh opcode 0x01 / 0x02 handlers, 0x0002C36A / 0x0002C34A. */
static OmegaCclResult execute_move(OmegaCclVm *vm, bool backward)
{
    uint16_t distance;
    OmegaCclDirection direction =
        (OmegaCclDirection)vm->system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION];
    OmegaCclResult result = omega_ccl_read_operand(vm, &distance);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    if (backward) {
        direction = (OmegaCclDirection)(((uint16_t)direction + 4u) & 7u);
    }
    set_move_destination(vm, distance, direction);
    return OMEGA_CCL_OK;
}

/*
 * Macintosh opturn, 0x0002AAAE = recon/omega/oprot.c `opturn'.  The sixteen
 * cycles are charged unconditionally; the turn itself needs the treads
 * intact, a drive part and fuel, and only then does it spend a charge --
 * usefuel() is inside the guard, not in front of it.
 *
 * THE MOVER WRITES TWO REGISTERS, AND ONLY THE ANIMATION IS A SEAM.
 * opturn's last instruction is `moveb %fp@(9),%a0@(89)' (0x2AAFC), register
 * 19; but before it comes `jsr %a5@(770)' (0x2AAF2), jump-table entry 92 =
 * tnkturn (0x5BF4, CODE 2), with `#-1' pushed as its third argument
 * (0x2AAE6) so `turret' is always non-zero from an opcode.  tnkturn
 * (= recon/omega/tnkturn.c) is
 *
 *     tnkcur(tank);
 *     if (fldvis(tnkrow, tnkcol)) { if (turret) tnkrot(tank, tnkhul); ... }
 *     INVSet(tank, R_TANKDIR, dir);
 *     if (turret) INVSet(tank, R_DRAWDIR, dir);
 *
 * and the Macintosh bytes put both INVSets OUTSIDE the visibility guard:
 * the `beqw 0x5CB6' at 0x5C12 and the `beqw 0x5CB6' at 0x5C32 both land on
 * the `movew #19 / jsr %pc@(0x8410)' at 0x5CB6, and the second INVSet --
 * `movew #62' at 0x5CD2, guarded only by `tstb %fp@(13)' at 0x5CC8, the
 * turret flag -- follows it.  So an OFF-SCREEN tank updates both registers
 * and only the drawing is skipped, which is why this reconstruction writes
 * both and leaves the sink as the animation.
 *
 * The nested `tnkrot(tank, tnkhul)' at 0x5C24 writes R_DRAWDIR too, with the
 * OLD hull heading, and is INSIDE the guard -- but tnkturn's own closing
 * write overwrites it with `dir' on the way out, so the nested write is
 * unobservable in register state and is deliberately not reconstructed.
 *
 * INVSet's 0..100 clamp (0x8410) is INERT on both writes: `andiw #7' has
 * already folded dir to 0..7.
 */
static OmegaCclResult turn_tank(OmegaCclVm *vm, uint16_t requested_direction)
{
    uint8_t direction = (uint8_t)(requested_direction & OMEGA_CCL_DIR_MASK);

    vm->cooldown = OMEGA_CCL_CY_ROTATE;
    if (vm->system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] >= OMEGA_CCL_DAMAGE_MAX ||
        vm->parts[OMEGA_CCL_PART_DRIVE] == 0 ||
        vm->system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 0) {
        return OMEGA_CCL_OK;
    }
    omega_ccl_use_fuel(vm);
    if (vm->turn_tank == NULL) {
        return OMEGA_CCL_NO_TURN_SINK;
    }
    if (vm->turn_tank(vm->turn_context, direction)) {
        vm->system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION] = direction;
    }
    /*
     * tnkturn's `if (turret) INVSet(tank, R_DRAWDIR, dir)', and `turret' is
     * always non-zero from an opcode.  It is NOT subject to the sink's veto:
     * that contract covers the heading register the statement is named for
     * (see OmegaCclTurnTank), exactly as doscan()'s own tnkrot() call in
     * src/simulation.c records for the same write.
     */
    vm->system_variables[OMEGA_CCL_SYS_DRAW_DIR] = direction;
    return OMEGA_CCL_OK;
}

/* Macintosh opcode 0x05 / 0x06 / 0x07 handlers, 0x0002C8BA..0x0002C8EE. */
static OmegaCclResult execute_turn(OmegaCclVm *vm, uint8_t opcode)
{
    uint16_t amount;
    uint16_t current = vm->system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION];
    OmegaCclResult result = omega_ccl_read_operand(vm, &amount);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    switch (opcode) {
    case 0x05:
        return turn_tank(vm, (uint16_t)(current - amount));
    case 0x06:
        return turn_tank(vm, (uint16_t)(current + amount));
    default: /* 0x07 */
        return turn_tank(vm, amount);
    }
}

/*
 * Macintosh oprot, 0x0002AA5A = recon/omega/oprot.c `oprot'.
 *
 * THE SCANNER MOVER IS GATED ON THE WEAPON, and this revision read the two
 * routines side by side rather than taking the ST's word for it.  They are
 * near-twins, 84 and 88 bytes, and differ in exactly four things:
 *
 *                       oprot (0x2AA5A)        opturn (0x2AAAE)
 *   the charge          moveq #16 / moveb %d0,%a0@(68) -- BOTH, and both
 *                       before the guard, so a refused swing still costs
 *                       CY_ROTATE
 *   the damage test     cmpib #100,%a0@(98)    cmpib #100,%a0@(94)
 *                       register 28, WEAPON    register 24, TREADS
 *   the part test       tstb %a0@(12)          tstb %a0@(11)
 *                       tr_part[3], the weapon tr_part[2], the drive
 *   the fuel test       tstb %a0@(88)          -- BOTH, register 18
 *   the mask            andiw #7,%fp@(8)       -- BOTH, in place on the
 *                       parameter and BEFORE usefuel()
 *   the charge spent    jsr %pc@(0x2A3C6)      -- BOTH, INSIDE the guard
 *   the mover           tnkrot(simcur, dir)    tnkturn(simcur, dir, -1)
 *                       entry 102              entry 92
 *   the register        moveb %fp@(9),%a0@(71) moveb %fp@(9),%a0@(89)
 *                       register 1, SCANDIR    register 19, TANKDIR
 *
 * So the asymmetry recon/omega/oprot.c records HOLDS on the Macintosh: a
 * tank whose weapon is wrecked cannot turn its scanner, and a tank whose
 * scanner is wrecked can.  That is not a slip -- what 0x2AA5A swings is the
 * turret, which carries the gun, and the FIRE statements aim along register
 * 1, the very register it writes -- but it is surprising enough that a
 * reader would "fix" it, so test_the_scanner_mover_is_gated_on_the_weapon
 * names it and fails either way round.
 *
 * Both damage tests are `cmpib #100 / bge', a SIGNED byte compare, so the
 * guard is `< DMG_MAX'; both part and fuel tests are bare `tstb' with no
 * `extw', so they are byte truth values.
 *
 * AND IT WRITES R_DRAWDIR TOO.  `jsr %a5@(850)' at 0x2AA9A is jump-table
 * entry 102 = tnkrot (0x5B42, CODE 2) = recon/omega/tnkrot.c, which is
 *
 *     tnkcur(tank);
 *     if (fldvis(tnkrow, tnkcol) && dir != tnkdir) { ...animate... }
 *     INVSet(tank, R_DRAWDIR, dir);
 *
 * and the Macintosh puts that INVSet outside the guard beyond argument: the
 * `beqw 0x5BDE' at 0x5B60 (not visible) and the `beqw 0x5BDE' at 0x5B6C
 * (already facing that way) BOTH land on the `movew #62 / jsr %pc@(0x8410)'
 * at 0x5BDE, which is also where the animation loop falls through to.  So
 * the drawn turret heading is updated whatever the screen is doing, and the
 * sink below stays what it was -- the drawing.
 *
 * `tnkdir', the heading the animation guard compares against, is itself
 * register 62: tnkcur (0x50BA) caches INVGet(tank, 23), (tank, 22),
 * (tank, 19) and (tank, 62) into tnkrow, tnkcol, tnkhul and tnkdir.
 */
static OmegaCclResult turn_scanner(OmegaCclVm *vm, uint16_t requested_direction)
{
    uint8_t direction = (uint8_t)(requested_direction & OMEGA_CCL_DIR_MASK);
    bool applied;

    vm->cooldown = OMEGA_CCL_CY_ROTATE;
    if (vm->system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] >= OMEGA_CCL_DAMAGE_MAX ||
        vm->parts[OMEGA_CCL_PART_WEAPON] == 0 ||
        vm->system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] == 0) {
        return OMEGA_CCL_OK;
    }
    omega_ccl_use_fuel(vm);
    if (vm->turn_scanner == NULL) {
        return OMEGA_CCL_NO_TURN_SINK;
    }
    applied = vm->turn_scanner(vm->scanner_context, direction);
    /*
     * tnkrot's closing INVSet comes FIRST: the call at 0x2AA9A is ahead of
     * oprot's own store at 0x2AAA4.  It is not subject to the sink's veto --
     * that contract covers register 1, the heading the statement is named
     * for (see OmegaCclTurnScanner), and this is register 62.
     */
    vm->system_variables[OMEGA_CCL_SYS_DRAW_DIR] = direction;
    if (applied) {
        /* oprot's own `moveb %fp@(9),%a0@(71)' at 0x2AAA4, register 1. */
        vm->system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] = direction;
    }
    return OMEGA_CCL_OK;
}

/* Macintosh opcode 0x15 / 0x16 / 0x17, 0x0002C53A..0x0002C56E. */
static OmegaCclResult execute_rotate_scanner(OmegaCclVm *vm, uint8_t opcode)
{
    uint16_t amount;
    uint16_t current = vm->system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION];
    OmegaCclResult result = omega_ccl_read_operand(vm, &amount);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    switch (opcode) {
    case 0x15:
        return turn_scanner(vm, (uint16_t)(current - amount));
    case 0x16:
        return turn_scanner(vm, (uint16_t)(current + amount));
    default: /* 0x17 */
        return turn_scanner(vm, amount);
    }
}

/*
 * THE FIVE "TURN TO FACE A SQUARE" STATEMENTS, and the two private helpers
 * all five funnel through -- Macintosh turnxy 0x2C8FC and rotxy 0x2C57C,
 * = recon/omega/turntnk.c `turnxy' (ST 0x1b708) and recon/omega/rotface.c
 * `rotxy' (ST 0x1b256).  Neither helper is in optab[]: no absolute long
 * anywhere in OMEGA_flat.bin equals either address and the only references
 * to them are the five pc-relative `jsr' operands at 0x2C94A, 0x2C96A,
 * 0x2C988, 0x2C5CA and 0x2C5E8, all inside their own two modules.
 *
 * The two are instruction-for-instruction twins and differ only in the mover
 * they end on.  turnxy (0x2C8FC):
 *
 *   0x2C900  movew %fp@(10),%sp@-   -- parameter 2
 *   0x2C904  movew %fp@(8),%sp@-    -- parameter 1
 *   0x2C90C  moveb %a0@(92),%d0 / extw / movew %d0,%sp@-   register 22
 *   0x2C918  moveb %a0@(93),%d0 / extw / movew %d0,%sp@-   register 23
 *   0x2C920  jsr %a5@(1474)         -- dirto, jump-table entry 180
 *   0x2C928  jsr %pc@(0x2AAAE)      -- opturn   (rotxy: 0x2AA5A, oprot)
 *
 * Reading the pushes back off the stack -- last pushed is argument one --
 * the call is dirto(reg 23, reg 22, parameter 1, parameter 2), so the
 * helper's OWN order is (row, column) and the tank's own square goes in
 * ROW FIRST.  That is the same way round flddir() and tnkfire() read 23 and
 * 22, and recon/omega says so too.
 *
 * The `extw' on each of the two register reads is reproduced and is INERT:
 * a square is 0..63, so neither byte can reach the sign bit.
 *
 * WHAT dirto() ANSWERS IS NOT A HEADING.  See omega_ccl_dirto() above: due
 * north is 8 and the same square is -1, and the fold is opturn/oprot's
 * `andiw #7'.  Passing the answer through as a uint16_t is what carries -1
 * into that mask as 0xFFFF, which is what makes it come out NORTH-WEST.
 */
static OmegaCclResult turn_xy(OmegaCclVm *vm, int16_t row, int16_t col)
{
    return turn_tank(
        vm, (uint16_t)omega_ccl_dirto(
                (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_TANK_Y],
                (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_TANK_X],
                row, col));
}

static OmegaCclResult rot_xy(OmegaCclVm *vm, int16_t row, int16_t col)
{
    return turn_scanner(
        vm, (uint16_t)omega_ccl_dirto(
                (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_TANK_Y],
                (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_TANK_X],
                row, col));
}

/*
 * TURN <the> TANK TO <x> <y> -- optab slot 8, Macintosh trntoxy 0x2C972 =
 * recon/omega/trnface.c `trntoxy' (ST 0x1b7b6), and ROTATE <the> SCANNER TO
 * <x> <y> -- optab slot 56, Macintosh rottoxy 0x2C5D2 =
 * recon/omega/rotface.c `rottoxy' (ST 0x1b2d0).  Byte-for-byte the same
 * shape over the other helper:
 *
 *   linkw %fp,#-2
 *   jsr %pc@(0x2A1E8)      -- opval(), the FIRST operand
 *   movew %d0,%fp@(-2)     -- PARKED, and the whole of the frame
 *   jsr %pc@(0x2A1E8)      -- opval(), the SECOND operand, left in %d0
 *   movew %fp@(-2),%sp@-   -- the parked one pushed FIRST  = parameter 2
 *   movew %d0,%sp@-        -- the second one pushed LAST   = parameter 1
 *   jsr <helper>
 *
 * THE COLUMN IS FETCHED FIRST.  The helper's parameter one is the ROW and
 * it is the SECOND operand off the stream, so the statement reads
 * `TURN TANK TO <x> <y>' -- which is how the Macintosh bytecode reference
 * renders slots 8 and 56 as well.  The two-byte frame is the tell and is the
 * only reason it can be read at all: C does not order the evaluation of two
 * arguments, so `turnxy(opval(), opval())' would be a different program.
 * This is the same trap firexy (0x2B414) and getdist (0x2B434) set, and
 * getdist's version once hid here by cancelling out against swapped position
 * registers, so test_turn_and_rotate_to_xy_fetch_the_column_first checks the
 * answer from two different tank squares against an asymmetric target.
 */
static OmegaCclResult execute_turn_to_xy(OmegaCclVm *vm)
{
    uint16_t x;
    uint16_t y;
    OmegaCclResult result = omega_ccl_read_operand(vm, &x);

    if (result != OMEGA_CCL_OK) {
        return result;
    }
    result = omega_ccl_read_operand(vm, &y);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    return turn_xy(vm, (int16_t)y, (int16_t)x);
}

static OmegaCclResult execute_rotate_to_xy(OmegaCclVm *vm)
{
    uint16_t x;
    uint16_t y;
    OmegaCclResult result = omega_ccl_read_operand(vm, &x);

    if (result != OMEGA_CCL_OK) {
        return result;
    }
    result = omega_ccl_read_operand(vm, &y);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    return rot_xy(vm, (int16_t)y, (int16_t)x);
}

/*
 * The three stored-square forms, each four instructions and no frame, each
 * reading one of tnkdist's (X, Y, DIST) triples and handing the pair over
 * ROW FIRST -- the X register is loaded and pushed first, which makes it the
 * helper's SECOND argument, the column.  Exactly the convention the four
 * stored-square FIRE forms have.
 *
 *   slot 11  TURN <the> TANK TO FACE ENEMY HQ     trnehq  0x2C932
 *            offsets 112 and 113 = registers 42 and 43, ENEMYHQ
 *   slot 12  TURN <the> TANK TO FACE <the> ENEMY TANK
 *                                                 trnenm  0x2C952
 *            offsets 79 and 80 = registers 9 and 10, ENEMY
 *   slot 57  ROTATE <the> SCANNER TO FACE <the> ENEMY TANK
 *                                                 rotenm  0x2C5B2
 *            the same two offsets, over rotxy
 *
 * There is NO "ROTATE SCANNER TO FACE ENEMY HQ": the scanner half of
 * recon/omega has two statements where the chassis half has three, and the
 * Macintosh optab agrees -- entries 516, 517 and 562 are the only three
 * handlers in the image that reach either helper from a stored pair.
 *
 * Nothing here checks that anything was ever scanned.  A triple still at
 * (0, 0) is a legitimate square, so an unscanned ENEMY pair turns the tank
 * towards the board's top-left corner -- or, from the corner itself, lands
 * on dirto()'s -1 and faces it north-west.  The FIRE forms have the same
 * shape and the same absence of a test.
 *
 * The `extw' on each of the six register reads is reproduced and is INERT:
 * every one of them is a square, written only through INVSet, whose clamp
 * is 0..100, so no byte here can reach the sign bit.
 */
static OmegaCclResult execute_turn_to_enemy_hq(OmegaCclVm *vm)
{
    return turn_xy(
        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_Y],
        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X]);
}

static OmegaCclResult execute_turn_to_enemy_tank(OmegaCclVm *vm)
{
    return turn_xy(
        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y],
        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X]);
}

static OmegaCclResult execute_rotate_to_enemy_tank(OmegaCclVm *vm)
{
    return rot_xy(
        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y],
        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X]);
}

/*
 * THE TWO ALIGN FORMS -- optab slots 38 and 80, Macintosh algntnk 0x2B1CA
 * and algnscn 0x2B1DE = recon/omega/fireops.c `algntnk' and `algnscn'.  Each
 * is six instructions and crosses the two movers over: the one named for the
 * TANK drives the chassis from the SCANNER's heading, and the one named for
 * the SCANNER drives the turret from the HULL's.
 *
 *   0x2B1CA  moveal %a5@(-780),%a0 / moveb %a0@(71),%d0 / extw
 *            movew %d0,%sp@- / jsr %pc@(0x2AAAE)
 *            -- register 1, SCANDIR, into opturn
 *   0x2B1DE  the same with offset 89 -- register 19, TANKDIR -- into
 *            jsr %pc@(0x2AA5A), oprot
 *
 * So each is the committed <mover> DIRECTION opcode with opval() replaced by
 * a register read, which is what makes them handlers of three lines and no
 * frame rather than statements of their own: every test, every charge and
 * every register write belongs to oprot()/opturn() below.
 *
 * test_align_tank_with_scanner_drives_the_chassis and
 * test_align_scanner_with_tank_drives_the_turret fail if the two register
 * reads are exchanged -- which is the mistake the names invite, because
 * ALIGN TANK reads the SCANNER and ALIGN SCANNER reads the TANK.
 *
 * The `extw' on each read is reproduced and is INERT: every writer of either
 * heading masks it with DIR_MASK first, so neither register can hold a value
 * with its sign bit set, and oprot()/opturn() mask again on the way in.
 */
static OmegaCclResult execute_align_tank(OmegaCclVm *vm)
{
    return turn_tank(vm, (uint16_t)(int16_t)(int8_t)
                             vm->system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION]);
}

static OmegaCclResult execute_align_scanner(OmegaCclVm *vm)
{
    return turn_scanner(vm, (uint16_t)(int16_t)(int8_t)
                                vm->system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION]);
}

/*
 * Macintosh raishld, 0x0002C384 = recon/omega/movshld.c `raishld'
 * (OP_RAISESHIELD, 78 decimal is LOWER; this is optab slot 77).  The charge
 * comes FIRST, before either test, so a tank with no shield still pays it.
 * Raising needs the Shield item (tank + 21) and fuel (tank + 88); lowering
 * does not test fuel, which is why the two are not the same shape.
 */
static OmegaCclResult execute_raise_shield(OmegaCclVm *vm)
{
    omega_ccl_use_fuel(vm);
    if (vm->specials[OMEGA_CCL_SPECIAL_SHIELD] != 0 &&
        vm->system_variables[OMEGA_CCL_SYS_FUEL_LEVEL] != 0) {
        vm->system_variables[OMEGA_CCL_SYS_SHIELD_UP] = 1;
        vm->cooldown = OMEGA_CCL_CY_RAISE;
    }
    return OMEGA_CCL_OK;
}

/* Macintosh lowshld, 0x0002C286 = movshld.c `lowshld' (optab slot 78). */
static OmegaCclResult execute_lower_shield(OmegaCclVm *vm)
{
    omega_ccl_use_fuel(vm);
    if (vm->specials[OMEGA_CCL_SPECIAL_SHIELD] != 0) {
        vm->system_variables[OMEGA_CCL_SYS_SHIELD_UP] = 0;
        vm->cooldown = OMEGA_CCL_CY_LOWER;
    }
    return OMEGA_CCL_OK;
}

/*
 * lokscan() -- LOCK <the> SCANNER, optab slot 24, Macintosh 0x2C1B2..0x2C284
 * (212 bytes, one `linkw %fp,#-2' frame) = recon/omega/lokscan.c `lokscan'
 * (ST 0x1ad14).  Instruction for instruction:
 *
 *   0x2C1B6  jsr %pc@(0x2A3C6) -- usefuel(), the FIRST thing, before any
 *            test at all, exactly as lowshld and raishld do it.  A tank with
 *            no Scanner Lock item, a wrecked scanner or a wrecked WEAPON
 *            still pays for the statement.
 *   0x2C1BE  tstb %a0@(17)  / beqw -- tr_spcl[SI_LOCK], the Scanner Lock
 *   0x2C1CA  cmpib #100,%a0@(74) / beqw -- tr_reg[R_SCANDAMAGE] != DMG_MAX
 *   0x2C1D8  cmpib #100,%a0@(98) / beqw -- tr_reg[R_WEAPDAMAGE] != DMG_MAX
 *   0x2C1E6  moveb %a0@(133),%d0 / extw -- tr_reg[R_SCANMODE], then the
 *            switch helper jsr %a5@(58) (jump-table entry 3) over the inline
 *            table at 0x2C1F0: bounds 1 and 2, a default displacement of
 *            0x8E (to the exit at 0x2C282) and two cases, 0x2C1FA and
 *            0x2C236.
 *   0x2C272  moveb %fp@(-1),%a0@(129) -- tr_reg[R_SCANLOCK], a DIRECT store
 *   0x2C27E  moveb #5,%a0@(68) -- tr_wait = CY_LOCK
 *
 * THE WEAPON GATES THE SCANNER, and it is the same asymmetry oprot()
 * (0x2AA5A) has: `cmpib #100,%a0@(98)' is register 28, the WEAPON's damage,
 * and nothing in these 212 bytes reads tr_part[PART_SCANNER] at all.  So a
 * tank whose weapon is wrecked cannot take a lock, and one whose scanner was
 * never fitted can -- provided register 4 is still under 100, which on a
 * tank with no scanner it is.  recon/omega/lokscan.c says in so many words
 * that this is not a misread; the Macintosh agrees from its own bytes.
 *
 * LOCK HAS NO OPERAND.  It locks whatever the last sweep left: R_SCANMODE
 * of SK_OBJECT takes the closest-object type (register 8), SK_ENEMY the
 * enemy-tank type (register 12), and every other mode -- all three
 * obstruction sweeps, SK_HQ, and a tank that has never scanned -- lands on
 * the switch default and locks NOTHING, paying the fuel and no cycles.  An
 * empty slot is the same: `tstw %fp@(-2) / beq' returns before the write.
 *
 * What goes into register 59 is the type byte requalified.  With FT_TANK set
 * -- scnlock.c's "a tank, with its number in the low nibble" -- the number
 * is kept and tagged LK_OBJECT or LK_ENEMY, which is the high nibble
 * scnlock() switches on.  With FT_TANK clear, what was found was terrain,
 * and the whole value is tagged FT_TANK instead: that is the one lock
 * scnlock() refuses outright, so locking a tree drops itself on the next
 * pass and charges CY_LOCK again through unlscn().
 *
 * The `extw' on the mode read and on each type read is reproduced and is
 * INERT: the mode is 0..6 and a type byte is tested for zero and for bit 7
 * and then masked with FT_WHO, so no answer here can see the sign.
 */
static OmegaCclResult execute_lock_scanner(OmegaCclVm *vm)
{
    int16_t lock;

    omega_ccl_use_fuel(vm);
    if (vm->specials[OMEGA_CCL_SPECIAL_LOCK] != 0 &&
        vm->system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] !=
            OMEGA_CCL_DAMAGE_MAX &&
        vm->system_variables[OMEGA_CCL_SYS_WEAPON_DAMAGE] !=
            OMEGA_CCL_DAMAGE_MAX) {
        switch ((int16_t)(int8_t)
                    vm->system_variables[OMEGA_CCL_SYS_SCAN_MODE]) {
        case OMEGA_SK_OBJECT:
            lock = (int16_t)(int8_t)
                vm->system_variables[OMEGA_CCL_SYS_OBJECT_TYPE];
            if (lock == 0) {
                return OMEGA_CCL_OK;
            } else if (lock & OMEGA_FT_TANK) {
                lock = (int16_t)((lock & OMEGA_FT_WHO) | OMEGA_LK_OBJECT);
            } else {
                lock = (int16_t)(lock | OMEGA_FT_TANK);
            }
            break;
        case OMEGA_SK_ENEMY:
            lock = (int16_t)(int8_t)
                vm->system_variables[OMEGA_CCL_SYS_ENEMY_TYPE];
            if (lock == 0) {
                return OMEGA_CCL_OK;
            } else if (lock & OMEGA_FT_TANK) {
                lock = (int16_t)((lock & OMEGA_FT_WHO) | OMEGA_LK_ENEMY);
            } else {
                lock = (int16_t)(lock | OMEGA_FT_TANK);
            }
            break;
        default:
            return OMEGA_CCL_OK;
        }
        vm->system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = (uint8_t)lock;
        vm->cooldown = OMEGA_CCL_CY_LOCK;
    }
    return OMEGA_CCL_OK;
}

/*
 * unlscn() -- UNLOCK <the> SCANNER, optab slot 25, Macintosh
 * 0x2C992..0x2C9AE = recon/omega/trnface.c `unlscn' (ST 0x1b7dc).  All nine
 * instructions of it, and NO FRAME:
 *
 *   0x2C996  tstb %a0@(17)     -- tr_spcl[SI_LOCK], the Scanner Lock item
 *   0x2C9A0  clrb %a0@(129)    -- tr_reg[R_SCANLOCK] = 0
 *   0x2C9AA  moveb #5,%a0@(68) -- tr_wait = CY_LOCK
 *
 * There is NO usefuel() here, and that is the asymmetry worth naming: LOCK
 * burns a unit of fuel before it tests anything (0x2C1B6) and UNLOCK burns
 * none, because 0x2C992 is a `moveal' and not a `jsr' -- the function has no
 * link, no frame and no call in it.  So dropping a lock is free and taking
 * one is not, while both charge the same five cycles.
 *
 * Without the item NOTHING happens -- not the clear and not the charge --
 * which is the same gate LOCK opens with.  A tank that somehow holds a lock
 * without the item keeps it forever and pays nothing, and scnlock() returns
 * 0 for it on every pass.
 *
 * It has two callers: this optab slot and scnlock(), which drops a broken
 * lock through it at 0x2CB54, 0x2CB5C and 0x2CB64.  One function serves
 * both, as in the original.
 */
void omega_ccl_unlscn(OmegaCclVm *vm)
{
    if (vm->specials[OMEGA_CCL_SPECIAL_LOCK] != 0) {
        vm->system_variables[OMEGA_CCL_SYS_SCAN_LOCK] = 0;
        vm->cooldown = OMEGA_CCL_CY_LOCK;
    }
}

/*
 * The four scanner-state IF statements, and the two remote-scanner ones.
 * Every one is a single omega_ccl_if_then() -- the Macintosh `jsr
 * %pc@(0x2B572)' -- over a predicate built from the same three bytes:
 * tr_reg[R_SCANDAMAGE] (tank + 74), tr_part[PART_SCANNER] (tank + 13) and
 * tr_reg[R_SCANLOCK] (tank + 129), or tr_reg[R_REMOTESLEFT] (tank + 108).
 *
 *   slot 26  0x2BC66  scnlckd  IF <the> SCANNER <the> IS LOCKED
 *   slot 27  0x2BD20  scnunlk  IF <the> SCANNER <the> IS UNLOCKED
 *   slot 28  0x2BCFA  scnfunc  IF SCANNER <the> IS FUNCTIONAL
 *   slot 29  0x2B9A6  nscnfnc  IF SCANNER <the> IS NOT FUNCTIONAL
 *   slot 45  0x2BC52  remavl   IF REMOTE <the> SCANNER <the> IS AVAILABLE
 *   slot 46  0x2B924  remunav  IF REMOTE <the> SCANNER <the> IS UNAVAILABLE
 *
 * = recon/omega/ifobstr.c (`scnlckd', `remavl'), ifscan.c (`scnunlk',
 * `scnfunc') and simthen.c (`remunav'); slot 29's `nscnfnc' is ifnot.c's.
 *
 * THE OPERATORS ARE SPELLED OUT, not De Morgan'd, and the bytes say so.
 * scnlckd is `< 100 && tr_part[4] && tr_reg[59]' -- `bges' at 0x2BC70 and
 * two `beqs' past it -- and scnunlk is `>= 100 || !tr_part[4] ||
 * !tr_reg[59]' with the same three bytes read in the same order and the
 * branches the other way up (0x2BD2A, 0x2BD34, 0x2BD3E).  scnfunc is the
 * first two thirds of scnlckd and nscnfnc the first two thirds of scnunlk.
 * Written as `!(...)' each pair would compile to the other's branches, which
 * is how recon/omega measured the spellings on the ST; here the two halves
 * are written out so that neither can be "simplified" into the other.
 *
 * A DEAD OR MISSING SCANNER READS AS UNLOCKED, and that is not the same as
 * "has no lock": a tank holding a lock whose scanner is then shot to 100
 * answers TRUE to IS UNLOCKED and FALSE to IS LOCKED while register 59 still
 * carries the lock -- and scnlock() is a separate reader that does not ask
 * about the scanner at all, so the lock goes on being tracked.
 *
 * IF REMOTE SCANNER IS AVAILABLE is the BARE register, sign-extended and
 * handed over as a value (0x2BC56 `moveb / extw' and no scc at all), where
 * its negative twin materialises `== 0' with `seq / negb' (0x2B92C).  Both
 * read nothing but tr_reg[R_REMOTESLEFT]: the Launcher special item is NOT
 * consulted, so a tank that was built without one but somehow holds a count
 * answers AVAILABLE -- the item is only tested by LAUNCH itself.
 */
static OmegaCclResult execute_if_scanner_locked(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] <
                    OMEGA_CCL_DAMAGE_MAX &&
                vm->parts[OMEGA_CCL_PART_SCANNER] != 0 &&
                vm->system_variables[OMEGA_CCL_SYS_SCAN_LOCK] != 0);
}

static OmegaCclResult execute_if_scanner_unlocked(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] >=
                    OMEGA_CCL_DAMAGE_MAX ||
                vm->parts[OMEGA_CCL_PART_SCANNER] == 0 ||
                vm->system_variables[OMEGA_CCL_SYS_SCAN_LOCK] == 0);
}

static OmegaCclResult execute_if_scanner_functional(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] <
                    OMEGA_CCL_DAMAGE_MAX &&
                vm->parts[OMEGA_CCL_PART_SCANNER] != 0);
}

static OmegaCclResult execute_if_scanner_not_functional(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_SCANNER_DAMAGE] >=
                    OMEGA_CCL_DAMAGE_MAX ||
                vm->parts[OMEGA_CCL_PART_SCANNER] == 0);
}

static OmegaCclResult execute_if_remote_available(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, (int16_t)(int8_t)
                vm->system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] != 0);
}

static OmegaCclResult execute_if_remote_unavailable(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_REMOTES_LEFT] == 0);
}

/*
 * selfdst() -- SELF DESTRUCT, optab slot 4, Macintosh 0x2C622..0x2C636
 * (20 bytes, no frame) = recon/omega/scnfor.c `selfdst' (ST 0x1b33e):
 *
 *   0x2C626  tstb %a0@(131) / bnes -- tr_reg[R_ISDEAD], and the test is on
 *            the MOVE, so it is `if (!...)' and not `== 0'
 *   0x2C630  moveq #1 / moveb %d0,%a0@(131) -- DEAD_HIT, written DIRECTLY
 *
 * IT WRITES 1, NOT -1, and it is a REQUEST rather than a death.  DEAD_HIT is
 * what tnkhurt() writes when it caps the armour or the internals, and
 * simkill() is what turns it into DEAD_GONE at the END of the pass -- so the
 * tank's own program finishes its turn, the scheduler's non-zero test stops
 * it running on the NEXT pass, and tnkat()/tnkhere()'s negative test keeps it
 * blocking its square until the sweep.  This is register 61's third writer
 * and the last one; the other two are tnkhurt() and simkill().
 *
 * It costs NOTHING: no usefuel(), no tr_wait, no item and no part.  The
 * guard is the only thing in it, and it is there so a tank cannot ask twice
 * -- though the scheduler would not let it anyway, since it skips a tank
 * whose register 61 is non-zero.
 */
static OmegaCclResult execute_self_destruct(OmegaCclVm *vm)
{
    if (!vm->system_variables[OMEGA_CCL_SYS_IS_DEAD]) {
        vm->system_variables[OMEGA_CCL_SYS_IS_DEAD] = OMEGA_CCL_DEAD_HIT;
    }
    return OMEGA_CCL_OK;
}

/* ------------------------------------------------------------------ */
/* THE PREDICATE IF STATEMENTS, VM half -- thirty-two of the forty.     */
/* ------------------------------------------------------------------ */

/*
 * Every one of these is ONE call to ccl_if_then (0x2B572, = recon/omega's
 * `simthen') over a predicate built out of the running tank's own register
 * file, its parts or its position, and nothing else.  None of them costs
 * fuel, charges a cooldown, writes a register or asks the roster; that is
 * what keeps them in this layer rather than in src/simulation.c, where the
 * eight that DO need the roster, the start squares or the keyboard live.
 *
 * THE `extw' ON A BARE REGISTER IS DOUBLY INERT and is not reproduced here.
 * The value forms -- slots 18, 59, 63, 65 and 75 -- are `moveb %a0@(r),%d0 /
 * extw %d0 / movew %d0,%sp@-', but ccl_if_then's own first instruction is
 * `tstb %fp@(9)', the LOW byte of the word it was handed, so the widening
 * cannot change the answer: the condition is the byte being non-zero.  The
 * negative twins materialise `== 0' with `seq / negb' instead, which is the
 * same question the other way up.
 *
 * WHERE THE BYTE COMPARES ARE SIGNED.  `cmpib #100' with `sge'/`slt' and
 * `cmpib #4' with `sle'/`sgt' are signed byte compares in the image.  Every
 * register they are applied to here is written only through INVSet (clamped
 * 0..100) or, for register 11, by LAUNCH with a board distance of at most 63,
 * so no reachable value reaches the sign bit and the plain comparisons below
 * are the same function.  See the note on OMEGA_CCL_SYS_OBJECT_DIST.
 */

/*
 * IF <the> TANK TREADS <are> ARE FUNCTIONAL -- slot 14, Macintosh 0x2BDDC =
 * recon/omega/ifrange.c `trdfunc' (ST 0x1a82c), and its negative twin
 * IF TANK TREADS ARE NOT FUNCTIONAL -- slot 15, 0x2B9E4 =
 * recon/omega/ifnot.c `ntrdfnc' (ST 0x1a20e).
 *
 *   0x2BDE0  cmpib #100,%a0@(94) / slt   -- register 24 < DMG_MAX
 *   0x2B9E8  cmpib #100,%a0@(94) / sge   -- the same byte, `sge'
 *
 * THIS PAIR REALLY IS COMPLEMENTARY.  Both read register 24 and nothing
 * else -- no part, unlike the SCANNER and WEAPON members of the FUNCTIONAL
 * family -- so `< 100' and `>= 100' partition every byte between them.  A
 * tank built with no treads at all still answers FUNCTIONAL, because there is
 * no `tr_part' test in either of the 24-byte and 26-byte handlers.
 */
static OmegaCclResult execute_if_treads_functional(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] <
                OMEGA_CCL_DAMAGE_MAX);
}

static OmegaCclResult execute_if_treads_not_functional(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_TREAD_DAMAGE] >=
                OMEGA_CCL_DAMAGE_MAX);
}

/*
 * IF <the> SHIELD <the> IS UP -- slot 18, Macintosh 0x2BD68 =
 * recon/omega/shlddwn.c `shldup' (ST 0x1a766), and IF <the> SHIELD <the> IS
 * DOWN -- slot 19, 0x2BD50 = the same module's `shlddwn' (ST 0x1a740).
 *
 *   0x2BD6C  moveb %a0@(130),%d0 / extw   -- register 60, the bare value
 *   0x2BD54  tstb  %a0@(130) / seq        -- the same byte, `== 0'
 *
 * COMPLEMENTARY, and over one byte: neither asks whether the tank carries a
 * shield at all (tr_spcl[SI_SHIELD], which RAISE and LOWER both test), so a
 * tank with no shield item answers DOWN -- which is true of it -- and a tank
 * whose register 60 was somehow set answers UP whether or not it has one.
 */
static OmegaCclResult execute_if_shield_up(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_SHIELD_UP] != 0);
}

static OmegaCclResult execute_if_shield_down(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_SHIELD_UP] == 0);
}

/*
 * IF <the> MOVEMENT <the> IS OBSTRUCTED -- slot 39, Macintosh 0x2BC38 =
 * recon/omega/ifobstr.c `obstrct' (ST 0x1a592), and IF MOVEMENT IS NOT
 * OBSTRUCTED -- slot 40, 0x2B90A = recon/omega/simthen.c `notobst'
 * (ST 0x1a0da).
 *
 *   0x2BC3C  cmpib #1,%a0@(85) / seq   -- register 15 == 1
 *   0x2B90E  cmpib #1,%a0@(85) / sne   -- the same byte, `!= 1'
 *
 * COMPLEMENTARY, and the test is `== 1' and not `!= 0': an obstruction is
 * reported as obstructing MOVEMENT only when the last DETECT put it in the
 * very next square.  A range of 0 is "nothing sensed", so a tank that has
 * never detected answers NOT OBSTRUCTED, and so does one whose obstruction is
 * two squares off -- which is the whole point of the statement.
 *
 * `0x2B90A is slot 40' is read out of the Macintosh optab (entry 545) and
 * not out of recon/omega/ifobstr.c's header, which once gave this handler's
 * twin the wrong number; see RECONSTRUCTION_STATUS.md.
 */
static OmegaCclResult execute_if_obstructed(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_OBSTACLE_DIST] == 1);
}

static OmegaCclResult execute_if_not_obstructed(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_OBSTACLE_DIST] != 1);
}

/*
 * IF TANK IS ALIGNED WITH SCANNER -- slot 41, Macintosh 0x2B622 =
 * recon/omega/simthen.c `alignsc' (ST 0x19cac), and IF TANK IS NOT ALIGNED
 * WITH SCANNER -- slot 42, 0x2B868 = the same module's `nalign'
 * (ST 0x19fd6).
 *
 *   0x2B622  moveal %a5@(-780),%a0 / moveal %a5@(-780),%a1  -- curtnk TWICE
 *   0x2B62A  moveb %a1@(71),%d0 / cmpb %a0@(89),%d0 / seq   -- 1 against 19
 *   0x2B878  the same two loads and the same compare, with `sne'
 *
 * COMPLEMENTARY.  It is literally one heading byte against the other -- the
 * scanner head (register 1) against the hull (register 19) -- with no mask,
 * no part and no damage register, which is why this pair can disagree with
 * the two ALIGN statements that are supposed to establish it: ALIGN TANK WITH
 * SCANNER is gated on the TREADS and the drive part and ALIGN SCANNER WITH
 * TANK on the WEAPON, so a refused ALIGN leaves the two headings apart and
 * this statement says so.
 *
 * The double load of curtnk is the original's (recon/omega/simthen.c wants
 * c168 -@memarra for exactly this shape) and is reproduced only in the sense
 * that both sides are read from the same register file; it carries no
 * behaviour.
 */
static OmegaCclResult execute_if_aligned_with_scanner(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] ==
                vm->system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION]);
}

static OmegaCclResult execute_if_not_aligned_with_scanner(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_SCANNER_DIRECTION] !=
                vm->system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION]);
}

/*
 * THE SIX FACING STATEMENTS AND THEIR TWO PRIVATE HELPERS -- Macintosh
 * facing 0x2B58A and nfacing 0x2B5D6 = recon/omega/simthen.c `facing' (ST
 * 0x19be8) and `nfacing' (ST 0x19c4a).  Neither helper is in optab[]; the
 * heading revision found them from the other end, as two of dirto()'s five
 * call sites, and used them as independent corroboration of turnxy's
 * argument order.  They are instruction-for-instruction twins:
 *
 *   0x2B58E  movew %fp@(10),%sp@-    -- parameter 2, the COLUMN
 *   0x2B592  movew %fp@(8),%sp@-     -- parameter 1, the ROW
 *   0x2B59A  moveb %a0@(92),%d0 / extw / movew %d0,%sp@-   register 22
 *   0x2B5A6  moveb %a0@(93),%d0 / extw / movew %d0,%sp@-   register 23
 *   0x2B5AE  jsr %a5@(1474)          -- dirto, jump-table entry 180
 *   0x2B5B4  andiw #7,%d0            -- DIR_MASK, the helper's OWN fold
 *   0x2B5BC  moveb %a0@(89),%d1 / extw / cmpw %d1,%d0 / seq  -- register 19
 *
 * Reading the pushes back -- last pushed is argument one -- dirto is called
 * as dirto(reg 23, reg 22, row, col), the same order turnxy (0x2C8FC) uses,
 * so the helpers' own order is (row, column) and the tank's own square goes
 * in ROW FIRST.  nfacing (0x2B5D6) is the identical sequence with `sne'.
 *
 * THE FOLD IS THE HELPER'S, NOT THE MOVER'S, and that is what carries
 * dirto()'s two odd answers into this family: due north comes back as 8 and
 * `andiw #7' makes it DIR_N, so north is right BY ACCIDENT, and the tank's
 * own square comes back as -1 and the mask makes it 7, so a tank asked
 * whether it faces the square it is standing on answers yes only when its
 * hull is pointing NORTH-WEST.  Both are reproduced.
 *
 * `extw' on the two position reads and on register 19 is reproduced as a
 * signed widening and is INERT: all three are squares or a 0..7 heading.
 */
static OmegaCclResult facing(OmegaCclVm *vm, int16_t row, int16_t col)
{
    int16_t dir = (int16_t)(omega_ccl_dirto(
                                (int16_t)(int8_t)
                                    vm->system_variables[OMEGA_CCL_SYS_TANK_Y],
                                (int16_t)(int8_t)
                                    vm->system_variables[OMEGA_CCL_SYS_TANK_X],
                                row, col) &
                            OMEGA_CCL_DIR_MASK);

    return omega_ccl_if_then(
        vm, dir == (int16_t)(int8_t)
                       vm->system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION]);
}

static OmegaCclResult nfacing(OmegaCclVm *vm, int16_t row, int16_t col)
{
    int16_t dir = (int16_t)(omega_ccl_dirto(
                                (int16_t)(int8_t)
                                    vm->system_variables[OMEGA_CCL_SYS_TANK_Y],
                                (int16_t)(int8_t)
                                    vm->system_variables[OMEGA_CCL_SYS_TANK_X],
                                row, col) &
                            OMEGA_CCL_DIR_MASK);

    return omega_ccl_if_then(
        vm, dir != (int16_t)(int8_t)
                       vm->system_variables[OMEGA_CCL_SYS_MOVE_DIRECTION]);
}

/*
 * The four stored-pair facing forms.  Each is four instructions and no
 * frame, and each pushes the X register FIRST, which makes it the helper's
 * SECOND argument -- the column -- exactly the convention the four
 * stored-square FIRE forms and the three stored-pair TURN forms have:
 *
 *   slot 43  0x2B80A  facenm   offsets 79, 80   = registers 9, 10  ENEMY
 *   slot 44  0x2B8A8  nfacenm  the same two, over nfacing
 *   slot 47  0x2B7EA  facehq   offsets 112, 113 = registers 42, 43 ENEMYHQ
 *   slot 48  0x2B888  nfacehq  the same two, over nfacing
 *
 * = recon/omega/simthen.c `facenm' (ST 0x19f3e), `nfacenm' (0x1a03e),
 * `facehq' (0x19f0a) and `nfacehq' (0x1a00a).  Both pairs are complementary:
 * each twin differs from its positive only in the helper it calls, and the
 * two helpers differ only in `seq' against `sne' over the same compare.
 *
 * Nothing checks that anything was ever scanned, so a triple still at (0, 0)
 * asks whether the tank faces the board's top-left corner -- and from that
 * corner the question is asked of the tank's own square and lands on
 * dirto()'s -1.
 */
static OmegaCclResult execute_if_facing_enemy_tank(OmegaCclVm *vm)
{
    return facing(
        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y],
        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X]);
}

static OmegaCclResult execute_if_not_facing_enemy_tank(OmegaCclVm *vm)
{
    return nfacing(
        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_Y],
        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_X]);
}

static OmegaCclResult execute_if_facing_enemy_hq(OmegaCclVm *vm)
{
    return facing(
        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_Y],
        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X]);
}

static OmegaCclResult execute_if_not_facing_enemy_hq(OmegaCclVm *vm)
{
    return nfacing(
        vm, (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_Y],
        (int16_t)(int8_t)vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X]);
}

/*
 * IF TANK FACING <x> <y> -- slot 69, Macintosh 0x2B82A =
 * recon/omega/simthen.c `facexy' (ST 0x19f72), and IF TANK NOT FACING
 * <x> <y> -- slot 79, 0x2B8C8 = the same module's `nfacexy' (ST 0x1a072).
 * The only two members of this family that take operands, and the two frames
 * are the whole of the evidence for which operand is which:
 *
 *   linkw %fp,#-2
 *   jsr %pc@(0x2A1E8)      -- opval(), the FIRST operand
 *   movew %d0,%fp@(-2)     -- PARKED, and the whole of the frame
 *   jsr %pc@(0x2A1E8)      -- opval(), the SECOND operand, left in %d0
 *   movew %fp@(-2),%sp@-   -- the parked one pushed FIRST = parameter 2
 *   movew %d0,%sp@-        -- the second one pushed LAST  = parameter 1
 *   jsr %pc@(0x2B58A)      -- facing   (0x2B8DE: nfacing, 0x2B5D6)
 *
 * THE COLUMN IS FETCHED FIRST, because the helper's parameter one is the ROW
 * and it is the SECOND operand off the stream.  The two-byte frame is the
 * tell and the only reason it can be read at all: C does not order the
 * evaluation of two arguments, so `facing(opval(), opval())' would be a
 * different program.  Same trap as firexy (0x2B414), getdist (0x2B434) and
 * trntoxy/rottoxy (0x2C972, 0x2C5D2), and getdist's version once hid here
 * behind a double swap -- so the test asks from two tank squares.
 *
 * Both consume exactly two operands and then the two label bytes.
 */
static OmegaCclResult execute_if_facing_xy(OmegaCclVm *vm)
{
    uint16_t x;
    uint16_t y;
    OmegaCclResult result = omega_ccl_read_operand(vm, &x);

    if (result != OMEGA_CCL_OK) {
        return result;
    }
    result = omega_ccl_read_operand(vm, &y);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    return facing(vm, (int16_t)y, (int16_t)x);
}

static OmegaCclResult execute_if_not_facing_xy(OmegaCclVm *vm)
{
    uint16_t x;
    uint16_t y;
    OmegaCclResult result = omega_ccl_read_operand(vm, &x);

    if (result != OMEGA_CCL_OK) {
        return result;
    }
    result = omega_ccl_read_operand(vm, &y);
    if (result != OMEGA_CCL_OK) {
        return result;
    }
    return nfacing(vm, (int16_t)y, (int16_t)x);
}

/*
 * THE THREE "WAS FOUND" PAIRS, and what each of them actually reads.
 *
 *   slot 59  0x2BD7C  enmfnd   moveb %a0@(82)  -- register 12, ENEMY's latch
 *   slot 60  0x2B9CC  nenmfnd  tstb  %a0@(82) / seq
 *   slot 63  0x2BA80  objfnd   moveb %a0@(78)  -- register 8, OBJ's latch
 *   slot 70  0x2BB24  objnfnd  tstb  %a0@(78) / seq
 *   slot 65  0x2B772  ehqfnd   moveb %a0@(112) -- register 42, ENEMYHQ's X
 *   slot 68  0x2B7AC  ehqnfnd  tstb  %a0@(112) / seq
 *
 * = recon/omega/shlddwn.c `enmfnd' (ST 0x1a788), ifnot.c `nenmfnd'
 * (0x1a1e8), ifobj.c `objfnd' (0x1a302) and `objnfnd' (0x1a3fa), and
 * simthen.c `ehqfnd' (0x19e40) and `ehqnfnd' (0x19ea2).  All three pairs are
 * complementary: one byte, read as a value against read as `== 0'.
 *
 * THE ENEMY HQ PAIR HAS NO FOUND LATCH AND READS THE COLUMN INSTEAD.  The
 * OBJ triple 5/6/7 has its latch at 8 and the ENEMY triple 9/10/11 has one at
 * 12, but 45 is RANDOMNUM: the ENEMYHQ triple 42/43/44 has nothing above it,
 * so "was found" for the headquarters is REGISTER 42 -- the X coordinate --
 * being non-zero.  The Macintosh offset settles it: 112 is 70 + 42, and no
 * byte at 70 + 45 is read anywhere in either handler.  So a headquarters
 * standing in COLUMN ZERO reads as never found however many times it has
 * been scanned, and clearing the column is how a sighting is forgotten --
 * which is exactly the invariant tnkdist() keeps from the other end by
 * storing zero into the DIST register whenever the X register is zero.
 */
static OmegaCclResult execute_if_enemy_found(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] != 0);
}

static OmegaCclResult execute_if_enemy_not_found(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_ENEMY_TYPE] == 0);
}

static OmegaCclResult execute_if_object_found(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] != 0);
}

static OmegaCclResult execute_if_object_not_found(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_OBJECT_TYPE] == 0);
}

static OmegaCclResult execute_if_enemy_hq_found(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X] != 0);
}

static OmegaCclResult execute_if_enemy_hq_not_found(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_ENEMY_HQ_X] == 0);
}

/*
 * THE SIX WEAPON-RANGE STATEMENTS -- three WITHIN/BEYOND pairs over the
 * three DIST registers, and the one family in this stage where the positive
 * and the negative are NOT each other's complement over the whole byte.
 *
 *   slot 71  0x2BD90  enmnear  tstb %a0@(81) / beq FALSE; cmpib #4 / ble TRUE
 *   slot 72  0x2BDB6  enmbeyd  tstb %a0@(81) / beq TRUE;  cmpib #4 / bgt TRUE
 *   slot 73  0x2BAFE  objnear  the same shape over %a0@(77), register 7
 *   slot 74  0x2BB3C  objbeyd  the same, the other way up
 *   slot 100 0x2B786  ehqnear  the same shape over %a0@(114), register 44
 *   slot 101 0x2B7C4  ehqbeyd  the same, the other way up
 *
 * = recon/omega/shlddwn.c `enmnear' (ST 0x1a7aa), ifrange.c `enmbeyd'
 * (0x1a7ea), ifobj.c `objnear' (0x1a3ba) and `objbeyd' (0x1a420), and
 * simthen.c `ehqnear' (0x19e62) and `ehqbeyd' (0x19ec8).
 *
 * A RANGE OF ZERO ANSWERS FALSE TO WITHIN AND **TRUE** TO BEYOND, because 0
 * is not a distance at all -- it is "nothing is recorded there".  So the two
 * really do partition the byte, and they do it in the way a reader would not
 * guess: a tank that has never scanned answers that the enemy is BEYOND
 * weapon range, which is the safe answer, rather than answering neither.  The
 * pairs are complementary; what they are not is a comparison against range.
 *
 * FOUR IS THE NUMBER, AND IT IS THE ONLY RANGE TEST THE GAME HAS.  dofire()'s
 * walk runs at most four squares (`cmpiw #4,%fp@(-10)' at 0x2B182) and has no
 * distance test anywhere in it, so a FIRE at a square ten away lands four
 * along the line at full cost.  These six statements are what a program is
 * meant to ask INSTEAD, and the 4 they compare against is the same
 * OMEGA_CCL_FIRE_RANGE the walk enforces -- which is why they are written
 * against that constant and not against a literal of their own.
 *
 * WHICH REGISTER each asks about is the other half of the answer, and none of
 * the three is the weapon's own: they are the DIST members of tnkdist()'s
 * triples, so a WITHIN/BEYOND answer is only ever as fresh as the last sweep
 * that wrote the pair the distance was computed from.
 */
static OmegaCclResult execute_if_within_range(OmegaCclVm *vm, uint8_t reg)
{
    return omega_ccl_if_then(vm, vm->system_variables[reg] != 0 &&
                                     vm->system_variables[reg] <=
                                         OMEGA_CCL_FIRE_RANGE);
}

static OmegaCclResult execute_if_beyond_range(OmegaCclVm *vm, uint8_t reg)
{
    return omega_ccl_if_then(vm, vm->system_variables[reg] == 0 ||
                                     vm->system_variables[reg] >
                                         OMEGA_CCL_FIRE_RANGE);
}

/*
 * IF <the> REPAIR KIT <the> IS AVAILABLE -- slot 75, Macintosh 0x2B854 =
 * recon/omega/simthen.c `haskit' (ST 0x19fb4), and IS UNAVAILABLE -- slot
 * 76, 0x2B8F2 = the same module's `nokit' (ST 0x1a0b4).
 *
 *   0x2B858  moveb %a0@(107),%d0 / extw  -- register 37, the bare count
 *   0x2B8F6  tstb  %a0@(107) / seq       -- the same byte, `== 0'
 *
 * COMPLEMENTARY, and the same shape as the two remote-scanner forms one
 * register along: the count and nothing else.  tr_spcl[SI_REPAIR], the
 * Repair Kit item batlset() gates the starting four on, is NOT consulted, so
 * a tank built without the item but holding a count answers AVAILABLE.  The
 * five REPAIR statements are what spend it, and they do not consult the item
 * either -- see repair() below, which is also why a REPAIR on an intact part
 * can turn an AVAILABLE into an UNAVAILABLE without repairing anything.
 */
static OmegaCclResult execute_if_kit_available(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_KITS_LEFT] != 0);
}

static OmegaCclResult execute_if_kit_unavailable(OmegaCclVm *vm)
{
    return omega_ccl_if_then(
        vm, vm->system_variables[OMEGA_CCL_SYS_KITS_LEFT] == 0);
}

/*
 * THE FOUR STATEMENTS THAT NEVER REACH ccl_if_then AT ALL, and this is the
 * one family in the table whose DEFECT is the whole of its behaviour.
 *
 *   slot 16  0x2B84A  hasfuel  moveal curtnk / tstb %a0@(88)  / rts  (10 by)
 *   slot 17  0x2B8E8  nofuel   moveal curtnk / tstb %a0@(88)  / rts  (10 by)
 *   slot 31  0x2BECA  wpnok    cmpib #100,%a0@(98) / bge / tstb %a0@(12) / rts
 *   slot 32  0x2B9FE  nwpnok   the same twenty-two bytes
 *
 * = recon/omega/simthen.c `hasfuel' (ST 0x19f98) and `nofuel' (0x1a098),
 * ifops.c `wpnok' (0x1a956) and ifnot.c `nwpnok' (0x1a23a).
 *
 * NONE OF THE FOUR CALLS ccl_if_then, so the two label bytes are never
 * stepped over and the interpreter fetches the high byte of the branch
 * target as its NEXT OPCODE.  The fuel pair is ten bytes that load curtnk,
 * test register 18 and return -- an `if' with an empty statement, whose
 * inverted branch targeted the very next label and was deleted -- and the
 * two are byte-for-byte identical on BOTH platforms, which is what proves
 * the diagnosis: once the branch is gone the relational's polarity leaves no
 * trace, so the bytes cannot say which spelling was written.  The weapon
 * pair is a char-returning function that hands back tr_part[PART_WEAPON]
 * when register 28 is under 100 and returns nothing otherwise, and the two
 * halves of it are likewise identical.
 *
 * So all four are reproduced as handlers that evaluate NOTHING and consume
 * NOTHING.  The predicates are deliberately not written out: they have no
 * VM-level effect, and writing them would invite someone to hand the answer
 * to ccl_if_then.  What the test pins is the pc: these four leave it exactly
 * where the opcode fetch left it, two bytes short of where every other IF
 * statement in the table leaves it.
 *
 * They were already dispatched as four shared no-op cases before this
 * revision; they are named handlers now so that each is one optab entry of
 * its own, as it is in the image.
 */
static OmegaCclResult execute_if_fuel_remaining(OmegaCclVm *vm)
{
    (void)vm;
    return OMEGA_CCL_OK;
}

static OmegaCclResult execute_if_fuel_empty(OmegaCclVm *vm)
{
    (void)vm;
    return OMEGA_CCL_OK;
}

static OmegaCclResult execute_if_weapon_functional(OmegaCclVm *vm)
{
    (void)vm;
    return OMEGA_CCL_OK;
}

static OmegaCclResult execute_if_weapon_not_functional(OmegaCclVm *vm)
{
    (void)vm;
    return OMEGA_CCL_OK;
}

/*
 * repair() -- Macintosh 0x2C41C = recon/omega/repair.c `repair' (ST
 * 0x1b06a), the private helper all five REPAIR statements forward to.  It is
 * in neither optab[] nor the jump table: on the Macintosh its only callers
 * are the five `jsr %pc@(0x2c41c)' at 0x2C4B6, 0x2C4C2, 0x2C4CE, 0x2C4DA and
 * 0x2C4E6, exactly as the ST has five and no more at 0x1b120..0x1b170.
 *
 *   0x2C420  moveal %a5@(-780),%a0 / moveb %a0@(107),%d0 / extw
 *            movew %d0,%fp@(-2) / tstw %d0 / beqw 0x2C4AE
 *            -- `if (n = tr_reg[R_KITSLEFT])', register 37 at tank + 70 + 37,
 *               tested on the flags the move into the frame left
 *   0x2C434  movew %fp@(-2),%d0 / subqw #1,%d0 / moveb %d0,%a0@(107)
 *            -- THE KIT IS SPENT HERE, before anything asks about the part
 *   0x2C442  moveaw %fp@(8),%a0 / addal %a5@(-780),%a0 / moveb %a0@(70),%d0
 *            extw / movew %d0,%fp@(-2) / tstw %d0 / beqs 0x2C4AE
 *            -- `if (n = tr_reg[reg])', the pointer stepped by the parameter
 *   0x2C460  movew #16,%sp@- / jsr %a5@(1522) -- rand(KIT_ROLL), entry 186
 *   0x2C474  the same again, both subtracted from n
 *   0x2C488  subqw #5,%d1 -- KIT_BASE
 *   0x2C48A  movew %d1,%sp@- / clrw %sp@- / jsr %a5@(3122) -- max(), entry
 *            386 (0x14DC2), with ZERO pushed LAST and so max's FIRST
 *            argument, which is the one that wins a tie
 *   0x2C494  moveb %d0,%a0@(70) -- a DIRECT store, no INVSet and no clamp
 *   0x2C4A0  moveq #60 / moveb %d0,%a0@(68) -- CY_REPAIR
 *   0x2C4A6  jsr %pc@(0x2a3c6) twice -- usefuel(), the same pair tnkmove()
 *            pays for one square of movement
 *
 * A KIT IS SPENT ON AN UNDAMAGED PART, AND THAT IS THE ORIGINAL'S ORDER.
 * The decrement at 0x2C434 is OUTSIDE the second test -- the store into
 * register 37 is 26 bytes ahead of the load of register `reg' -- so REPAIR on
 * an intact part burns one of the tank's four kits, charges NO cooldown and
 * spends NO fuel, and reports nothing.  Both platforms agree instruction for
 * instruction, so this is not a code-generation artefact; a reader "fixing"
 * it would move the decrement inside, and
 * test_a_repair_on_an_intact_part_still_burns_a_kit is what fails then.
 *
 * NOTHING GATES IT ON THE REPAIR KIT ITEM.  tr_spcl[SI_REPAIR] is what
 * batlset() hands the starting four kits out on; the statement itself never
 * looks at it, exactly as IF REPAIR KIT IS AVAILABLE never does.  A tank
 * without the item has a count of zero and so does nothing -- but a count
 * put there by other means is spent.
 */
static OmegaCclResult repair(OmegaCclVm *vm, int16_t reg)
{
    int16_t n;

    if ((n = (int16_t)vm->system_variables[OMEGA_CCL_SYS_KITS_LEFT]) != 0) {
        vm->system_variables[OMEGA_CCL_SYS_KITS_LEFT] = (uint8_t)(n - 1);
        if ((n = (int16_t)vm->system_variables[reg]) != 0) {
            int16_t left;

            if (vm->random_bounded == NULL) {
                return OMEGA_CCL_NO_RANDOM_SOURCE;
            }
            n = (int16_t)(n - (int16_t)vm->random_bounded(
                                  vm->random_context,
                                  (uint16_t)(OMEGA_CCL_KIT_ROLL - 1)));
            n = (int16_t)(n - (int16_t)vm->random_bounded(
                                  vm->random_context,
                                  (uint16_t)(OMEGA_CCL_KIT_ROLL - 1)));
            n = (int16_t)(n - OMEGA_CCL_KIT_BASE);
            /* max(0, n): the FIRST argument wins a tie, so a tie answers 0. */
            left = 0 >= n ? 0 : n;
            vm->system_variables[reg] = (uint8_t)left;
            vm->cooldown = OMEGA_CCL_CY_REPAIR;
            omega_ccl_use_fuel(vm);
            omega_ccl_use_fuel(vm);
        }
    }
    return OMEGA_CCL_OK;
}

/*
 * THE FIVE REPAIR STATEMENTS -- five twenty-byte forwarders, each pushing one
 * damage register and calling repair().  Read out of optab[] and then
 * disassembled: optab slots 81..85 are jump-table entries 586..590, which
 * ../omega_symbols.txt resolves to 0x2C4BE, 0x2C4B2, 0x2C4D6, 0x2C4CA and
 * 0x2C4E2, and each of the five is `movew #k,%sp@- / jsr %pc@(0x2c41c) /
 * addql #2,%sp / rts' with k = 17, 25, 24, 4 and 28.
 *
 *   slot 81  0x2C4BE  REPAIR INTERNAL  movew #17  R_INTDAMAGE
 *   slot 82  0x2C4B2  REPAIR ARMOR     movew #25  R_ARMORDAMAGE
 *   slot 83  0x2C4D6  REPAIR TREADS    movew #24  R_TREADDAMAGE
 *   slot 84  0x2C4CA  REPAIR SCANNER   movew #4   R_SCANDAMAGE
 *   slot 85  0x2C4E2  REPAIR WEAPON    movew #28  R_WEAPDAMAGE
 *
 * = recon/omega/repops.c `repintl', `reparmr', `reptred', `repscan' and
 * `repweap' (ST 0x1b12c, 0x1b118, 0x1b154, 0x1b140 and 0x1b168).  The
 * Macintosh keeps them in the SAME text order as the ST -- ARMOR, INTERNAL,
 * SCANNER, TREADS, WEAPON, alphabetical by the word after REPAIR and not by
 * opcode number -- which is independent confirmation that the slot-to-register
 * pairing above is right and not a transcription of the ST's.
 *
 * These are the five registers tnkhurt() drives and the five rows of
 * hitdmg[], no more and no fewer; there is no REPAIR FUEL and no REPAIR
 * CHASSIS, because neither is a damage register.
 */
static OmegaCclResult execute_repair_internal(OmegaCclVm *vm)
{
    return repair(vm, OMEGA_CCL_SYS_INTERNAL_DAMAGE);
}

static OmegaCclResult execute_repair_armor(OmegaCclVm *vm)
{
    return repair(vm, OMEGA_CCL_SYS_ARMOR_DAMAGE);
}

static OmegaCclResult execute_repair_treads(OmegaCclVm *vm)
{
    return repair(vm, OMEGA_CCL_SYS_TREAD_DAMAGE);
}

static OmegaCclResult execute_repair_scanner(OmegaCclVm *vm)
{
    return repair(vm, OMEGA_CCL_SYS_SCANNER_DAMAGE);
}

static OmegaCclResult execute_repair_weapon(OmegaCclVm *vm)
{
    return repair(vm, OMEGA_CCL_SYS_WEAPON_DAMAGE);
}

/*
 * SWITCH * COMMLINK OFF -- slot 61, Macintosh 0x2C638, and SWITCH * COMMLINK
 * ON -- slot 87, 0x2C64C = recon/omega/comlink.c `comoff' (ST 0x1b366) and
 * `comon' (0x1b38c).  Resolved from optab[]: slots 61 and 87 are jump-table
 * entries 566 and 592.
 *
 *   0x2C638  moveal %a5@(-780),%a0 / tstb %a0@(15) / beqs 0x2C64A
 *            moveal %a5@(-780),%a0 / clrb %a0@(134) / rts
 *   0x2C64C  the same gate, then moveq #1 / moveb %d0,%a0@(134) / rts
 *
 * Offset 15 is tr_spcl[SI_COMMLINK] -- the item array is at tank + 14 and the
 * Comm-Link is item 1 -- and offset 134 is register 64, R_COMMLINK, at
 * tank + 70 + 64.  Eighteen and twenty bytes respectively.
 *
 * NO FUEL AND NO COOLDOWN, confirmed on the Macintosh and not inherited:
 * there is no `jsr %pc@(0x2a3c6)' and no write to tank + 68 anywhere in
 * either routine, which is why they are the two cheapest statements in the
 * table that do anything at all.  CLEAR and COPY COMMLINK DATA are gated on
 * the same item and are likewise free.  The register is the ONE thing a
 * program can switch: batlset() writes 1 into it for every teamed tank, so a
 * Comm-Link tank starts listening and OFF is what silences it.
 */
static OmegaCclResult execute_commlink_off(OmegaCclVm *vm)
{
    if (vm->specials[OMEGA_CCL_SPECIAL_COMMLINK]) {
        vm->system_variables[OMEGA_CCL_SYS_COMMLINK] = 0;
    }
    return OMEGA_CCL_OK;
}

static OmegaCclResult execute_commlink_on(OmegaCclVm *vm)
{
    if (vm->specials[OMEGA_CCL_SPECIAL_COMMLINK]) {
        vm->system_variables[OMEGA_CCL_SYS_COMMLINK] = 1;
    }
    return OMEGA_CCL_OK;
}

/*
 * RESUME -- optab SLOT 0, Macintosh 0x2C51C = recon/omega/rotscn.c `opresum'
 * (ST 0x1b1ba).  Slot 0 is jump-table entry 505.
 *
 * THERE ARE TWO RESUME SLOTS AND THEY ARE TWO DIFFERENT ROUTINES.  Slot 51
 * (`opret', 0x2C4EE, entry 556) is already in as omega_ccl_return(); the two
 * sit 46 bytes apart and the image settles the difference instruction by
 * instruction:
 *
 *   0x2C4EE  opret, slot 51, 46 bytes
 *            moveal curtnk / tstb %a0@(69) / beqs 0x2C51A   -- tr_depth
 *            subqb #1,%a0@(69)                              -- in memory
 *            moveb %a0@(69),%d0 / extw / extl / asll #2
 *            addl curtnk,%d0 / moveal %d0,%a0
 *            movel %a0@(36),%a5@(-776)  -- simpc = tr_seg[tr_depth], LONGs
 *            rts                        -- and at depth 0, NOTHING
 *
 *   0x2C51C  opresum, slot 0, 30 bytes
 *            moveal curtnk / tstb %a0@(69) / beqs 0x2C52C   -- the same byte
 *            jsr %pc@(0x2c4ee) / bras 0x2C538               -- CALLS opret
 *            moveal curtnk / lea %a0@(168),%a0
 *            movel %a0,%a5@(-776)       -- simpc = tr_mem, THE PROGRAM START
 *            rts
 *
 * So slot 0 is the FALL-OFF-THE-END handler: with a DO frame outstanding it
 * is slot 51, and with none it RESTARTS THE PROGRAM rather than doing
 * nothing.  tr_mem is tank + 168, the same address batlset() puts in tr_pc at
 * battle start (`curtnk->tr_pc = curtnk->tr_mem'), which is why the restart
 * is `pc = 0' here.  The editor emits slot 51 for a RESUME written inside a
 * DO body and slot 0 for the one that ends the main program; both statements
 * render from the single cmdtab byte 82, which is why one statement has two
 * opcodes.
 *
 * THE DEPTH IS TESTED TWICE AND THAT IS THE IMAGE'S SHAPE.  opresum tests
 * tr_depth and then calls opret, which tests it again -- `if (tr_depth)
 * opret(); else ...' and not a merged body.  Reproduced as the call it is.
 *
 * WHY IT MATTERS BEYOND CONTROL FLOW: opcode byte 0 appears MID-PROGRAM in
 * ten of the shipped `moretanks' tanks, which this project's compiler could
 * not round-trip -- and this is what those bytes do when the interpreter
 * reaches them with an empty DO stack.  They are not padding and they are not
 * an end marker: they jump to the top of the program and the tank starts
 * over.
 */
static OmegaCclResult execute_resume(OmegaCclVm *vm)
{
    if (vm->return_depth != 0) {
        return omega_ccl_return(vm);
    }
    if (vm->program_size == 0) {
        return OMEGA_CCL_PROGRAM_OVERRUN;
    }
    vm->pc = 0;
    return OMEGA_CCL_OK;
}

OmegaCclResult omega_ccl_execute_opcode(OmegaCclVm *vm, uint8_t opcode)
{
    switch (opcode) {
    case 0x01:
        return execute_move(vm, false);
    case 0x02:
        return execute_move(vm, true);
    case 0x05:
    case 0x06:
    case 0x07:
        return execute_turn(vm, opcode);
    case 0x15:
    case 0x16:
    case 0x17:
        return execute_rotate_scanner(vm, opcode);
    case 0x08: /* slot   8, trntoxy (0x2C972) */
        return execute_turn_to_xy(vm);
    case 0x0b: /* slot  11, trnehq  (0x2C932) */
        return execute_turn_to_enemy_hq(vm);
    case 0x0c: /* slot  12, trnenm  (0x2C952) */
        return execute_turn_to_enemy_tank(vm);
    case 0x38: /* slot  56, rottoxy (0x2C5D2) */
        return execute_rotate_to_xy(vm);
    case 0x39: /* slot  57, rotenm  (0x2C5B2) */
        return execute_rotate_to_enemy_tank(vm);
    case 0x04: /* slot   4, selfdst (0x2C622) */
        return execute_self_destruct(vm);
    case 0x18: /* slot  24, lokscan (0x2C1B2) */
        return execute_lock_scanner(vm);
    case 0x19: /* slot  25, unlscn  (0x2C992) */
        omega_ccl_unlscn(vm);
        return OMEGA_CCL_OK;
    case 0x1a: /* slot  26, scnlckd (0x2BC66) */
        return execute_if_scanner_locked(vm);
    case 0x1b: /* slot  27, scnunlk (0x2BD20) */
        return execute_if_scanner_unlocked(vm);
    case 0x1c: /* slot  28, scnfunc (0x2BCFA) */
        return execute_if_scanner_functional(vm);
    case 0x1d: /* slot  29, nscnfnc (0x2B9A6) */
        return execute_if_scanner_not_functional(vm);
    case 0x2d: /* slot  45, remavl  (0x2BC52) */
        return execute_if_remote_available(vm);
    case 0x2e: /* slot  46, remunav (0x2B924) */
        return execute_if_remote_unavailable(vm);
    case 0x26: /* slot  38, algntnk (0x2B1CA) */
        return execute_align_tank(vm);
    case 0x50: /* slot  80, algnscn (0x2B1DE) */
        return execute_align_scanner(vm);
    case 0x3e: /* slot  62, comcpy  (0x2B266) */
        return execute_copy_commlink(vm);
    case 0x58: /* slot  88, comclr  (0x2B236) */
        return execute_clear_commlink(vm);
    case 0x31:
        return omega_ccl_branch_or_gosub(vm);
    case 0x32:
        return omega_ccl_do(vm);
    case 0x33:
        return omega_ccl_return(vm);
    case 0x34:
        return execute_assign(vm);
    case 0x36:
        return execute_add_or_subtract(vm, false);
    case 0x37:
        return execute_add_or_subtract(vm, true);
    case 0x40: /* slot  64, ifrel   (0x2BDF6) */
        return execute_if_compare(vm);
    case 0x42: /* slot  66, ifadd   (0x2BE34) */
        return execute_if_compare_sum(vm, false);
    case 0x43: /* slot  67, ifsub   (0x2BE7E) */
        return execute_if_compare_sum(vm, true);
    case 0x4d:
        return execute_raise_shield(vm);
    case 0x4e:
        return execute_lower_shield(vm);
    case 0x59:
        return execute_get_distance_to_xy(vm);
    case 0x68:
        return execute_get_random(vm, false);
    case 0x69:
        return execute_get_random(vm, true);
    case 0x00: /* slot   0, opresum (0x2C51C) */
        return execute_resume(vm);
    case 0x3d: /* slot  61, comoff  (0x2C638) */
        return execute_commlink_off(vm);
    case 0x57: /* slot  87, comon   (0x2C64C) */
        return execute_commlink_on(vm);
    case 0x51: /* slot  81, repintl (0x2C4BE) */
        return execute_repair_internal(vm);
    case 0x52: /* slot  82, reparmr (0x2C4B2) */
        return execute_repair_armor(vm);
    case 0x53: /* slot  83, reptred (0x2C4D6) */
        return execute_repair_treads(vm);
    case 0x54: /* slot  84, repscan (0x2C4CA) */
        return execute_repair_scanner(vm);
    case 0x55: /* slot  85, repweap (0x2C4E2) */
        return execute_repair_weapon(vm);

    /* The thirty-two predicate IF statements this layer serves. */
    case 0x0e: /* slot  14, trdfunc (0x2BDDC) */
        return execute_if_treads_functional(vm);
    case 0x0f: /* slot  15, ntrdfnc (0x2B9E4) */
        return execute_if_treads_not_functional(vm);
    case 0x12: /* slot  18, shldup  (0x2BD68) */
        return execute_if_shield_up(vm);
    case 0x13: /* slot  19, shlddwn (0x2BD50) */
        return execute_if_shield_down(vm);
    case 0x27: /* slot  39, obstrct (0x2BC38) */
        return execute_if_obstructed(vm);
    case 0x28: /* slot  40, notobst (0x2B90A) */
        return execute_if_not_obstructed(vm);
    case 0x29: /* slot  41, alignsc (0x2B622) */
        return execute_if_aligned_with_scanner(vm);
    case 0x2a: /* slot  42, nalign  (0x2B868) */
        return execute_if_not_aligned_with_scanner(vm);
    case 0x2b: /* slot  43, facenm  (0x2B80A) */
        return execute_if_facing_enemy_tank(vm);
    case 0x2c: /* slot  44, nfacenm (0x2B8A8) */
        return execute_if_not_facing_enemy_tank(vm);
    case 0x2f: /* slot  47, facehq  (0x2B7EA) */
        return execute_if_facing_enemy_hq(vm);
    case 0x30: /* slot  48, nfacehq (0x2B888) */
        return execute_if_not_facing_enemy_hq(vm);
    case 0x3b: /* slot  59, enmfnd  (0x2BD7C) */
        return execute_if_enemy_found(vm);
    case 0x3c: /* slot  60, nenmfnd (0x2B9CC) */
        return execute_if_enemy_not_found(vm);
    case 0x3f: /* slot  63, objfnd  (0x2BA80) */
        return execute_if_object_found(vm);
    case 0x41: /* slot  65, ehqfnd  (0x2B772) */
        return execute_if_enemy_hq_found(vm);
    case 0x44: /* slot  68, ehqnfnd (0x2B7AC) */
        return execute_if_enemy_hq_not_found(vm);
    case 0x45: /* slot  69, facexy  (0x2B82A) */
        return execute_if_facing_xy(vm);
    case 0x46: /* slot  70, objnfnd (0x2BB24) */
        return execute_if_object_not_found(vm);
    case 0x47: /* slot  71, enmnear (0x2BD90) */
        return execute_if_within_range(vm, OMEGA_CCL_SYS_ENEMY_DIST);
    case 0x48: /* slot  72, enmbeyd (0x2BDB6) */
        return execute_if_beyond_range(vm, OMEGA_CCL_SYS_ENEMY_DIST);
    case 0x49: /* slot  73, objnear (0x2BAFE) */
        return execute_if_within_range(vm, OMEGA_CCL_SYS_OBJECT_DIST);
    case 0x4a: /* slot  74, objbeyd (0x2BB3C) */
        return execute_if_beyond_range(vm, OMEGA_CCL_SYS_OBJECT_DIST);
    case 0x4b: /* slot  75, haskit  (0x2B854) */
        return execute_if_kit_available(vm);
    case 0x4c: /* slot  76, nokit   (0x2B8F2) */
        return execute_if_kit_unavailable(vm);
    case 0x4f: /* slot  79, nfacexy (0x2B8C8) */
        return execute_if_not_facing_xy(vm);
    case 0x64: /* slot 100, ehqnear (0x2B786) */
        return execute_if_within_range(vm, OMEGA_CCL_SYS_ENEMY_HQ_DIST);
    case 0x65: /* slot 101, ehqbeyd (0x2B7C4) */
        return execute_if_beyond_range(vm, OMEGA_CCL_SYS_ENEMY_HQ_DIST);

    /*
     * Directly verified Macintosh defects, and four optab entries of their
     * own: each handler evaluates its predicate and returns without
     * ccl_if_then(), leaving both label bytes to be fetched as future
     * opcodes.  See the four handlers above for why the predicates
     * themselves are deliberately not written out.
     */
    case 0x10: /* slot  16, hasfuel (0x2B84A) */
        return execute_if_fuel_remaining(vm);
    case 0x11: /* slot  17, nofuel  (0x2B8E8) */
        return execute_if_fuel_empty(vm);
    case 0x1f: /* slot  31, wpnok   (0x2BECA) */
        return execute_if_weapon_functional(vm);
    case 0x20: /* slot  32, nwpnok  (0x2B9FE) */
        return execute_if_weapon_not_functional(vm);
    default:
        return OMEGA_CCL_UNIMPLEMENTED_OPCODE;
    }
}
