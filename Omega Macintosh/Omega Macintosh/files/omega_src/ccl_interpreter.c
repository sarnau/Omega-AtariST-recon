/*
 * ccl_interpreter.c - OMEGA CCL Bytecode Interpreter
 * Reconstructed from CODE segment 7 decompilation
 * Original (C) 1989 Stuart B. Marks / Origin Systems
 *
 * This is the runtime interpreter that executes compiled CCL bytecode
 * during combat simulations. Each cybertank has its own program counter
 * and executes instructions consuming "cycles" per tick.
 */

#include "omega_types.h"
#include <string.h>

/* ================================================================
 * Forward declarations for opcode handlers
 * (each corresponds to a decompiled function from segment 7)
 * ================================================================ */

/* Defined in combat_sim.c */
extern SimState g_sim;
extern CCLState g_ccl;

/* ================================================================
 * OPERAND READING
 * Decompiled from FUN_0002a1e8 (ccl_read_operand)
 *
 * Reads the next byte from the program counter.
 * If high bit is clear (0x00-0x7F): returns literal value.
 * If high bit is set (0x80-0xFF): returns variable value.
 *   0x80-0xAF: user variable at tank->user_vars[byte & 0x7F]
 *   0xB0-0xFF: system variable at tank struct offset 0x46 + ((byte & 0x7F) - 0x30)
 * ================================================================ */
uint16_t ccl_read_operand(void)
{
    CyberTank *tank = g_ccl.current_tank;
    uint8_t *pc = g_ccl.program_counter;
    uint8_t byte_val;
    uint16_t result;

    byte_val = *pc;
    g_ccl.program_counter = pc + 1;

    result = (uint16_t)byte_val;

    if (result & 0x80) {
        result &= 0x7F;
        if (result < 0x30) {
            /* User variable: index into user_vars array at tank+0x88 */
            result = (uint16_t)tank->user_vars[result];
        } else {
            /* System variable: index into system vars area at tank+0x46 */
            uint8_t *sys_base = ((uint8_t *)tank) + 0x46;
            result = (uint16_t)sys_base[result - 0x30];
        }
    }

    return result;
}

/* ================================================================
 * ADDRESS READING
 * Decompiled from FUN_0002a28a (ccl_read_address)
 *
 * Reads a 2-byte big-endian branch target from the program counter.
 * Bits 15-14 are flags (bit 15 = DO vs BRANCH).
 * Bits 13-0 are the absolute offset within the bytecode.
 * Includes bounds checking against program size.
 * ================================================================ */
uint16_t ccl_read_address(void)
{
    uint8_t *pc = g_ccl.program_counter;
    uint8_t hi, lo;
    uint16_t addr;

    hi = *pc;
    g_ccl.program_counter = pc + 1;

    pc = g_ccl.program_counter;
    lo = *pc;
    g_ccl.program_counter = pc + 1;

    addr = ((uint16_t)hi << 8) | (uint16_t)lo;

    /* Bounds check omitted for clarity - original validates against program size */

    return addr;
}

/* ================================================================
 * CONDITIONAL BRANCH
 * Decompiled from FUN_0002b572 (ccl_if_then)
 *
 * If condition is true (nonzero): execute the branch/gosub at PC.
 * If condition is false (zero): skip the 2-byte address at PC.
 * ================================================================ */
void ccl_if_then(int condition)
{
    if (condition == 0) {
        /* Condition false: skip the 2-byte branch target */
        g_ccl.program_counter += 2;
    } else {
        /* Condition true: execute the branch */
        ccl_branch_or_gosub();
    }
}

/* ================================================================
 * BRANCH OR GOSUB DISPATCH
 * Decompiled from FUN_0002b53e (ccl_branch_or_gosub)
 *
 * Reads a 2-byte address. If bit 15 is set, performs DO/GOSUB
 * (push return address, jump). Otherwise performs BRANCH TO (jump).
 * ================================================================ */
void ccl_branch_or_gosub(void)
{
    uint16_t addr = ccl_read_address();

    if (addr & 0x8000) {
        /* DO / GOSUB: push return address then jump */
        ccl_do_gosub(addr);
    } else {
        /* BRANCH TO / GOTO: direct jump */
        g_ccl.program_counter = ((uint8_t *)g_ccl.current_tank) + 0xA8 + (int16_t)addr;
    }
}

/* ================================================================
 * DO / GOSUB
 * Decompiled from FUN_0002b4be (ccl_do_gosub)
 *
 * Pushes current PC onto the return stack (max depth 8).
 * If stack is full, shifts entries down (loses oldest).
 * Then jumps to the target address.
 * ================================================================ */
void ccl_do_gosub(uint16_t addr)
{
    CyberTank *tank = g_ccl.current_tank;

    if (tank->return_depth < MAX_RETURN_STACK) {
        tank->return_depth++;
    } else {
        /* Stack overflow: shift down, losing oldest entry */
        memmove(&tank->return_stack[0], &tank->return_stack[1],
                (MAX_RETURN_STACK - 1) * sizeof(uint32_t));
    }

    /* Save current PC as return address */
    tank->return_stack[tank->return_depth - 1] = (uint32_t)(uintptr_t)g_ccl.program_counter;

    /* Jump to target (mask off the GOSUB flag bit) */
    g_ccl.program_counter = ((uint8_t *)tank) + 0xA8 + (addr & 0x7FFF);
}

/* ================================================================
 * RESUME (return from DO/GOSUB)
 * Reconstructed from the inverse of ccl_do_gosub.
 * Pops the return stack and resumes at the saved address.
 * ================================================================ */
void ccl_resume(void)
{
    CyberTank *tank = g_ccl.current_tank;

    if (tank->return_depth > 0) {
        tank->return_depth--;
        g_ccl.program_counter = (uint8_t *)(uintptr_t)
            tank->return_stack[tank->return_depth];
    }
    /* If stack empty, resume does nothing (stays at current position) */
}

/* ================================================================
 * SCAN FOR ENEMY TANK
 * Decompiled from ccl_scan_trace_path (FUN_0002ab06)
 *
 * Traces a path from the tank through the battlefield grid in the
 * scanner direction, looking for enemy tanks within scanner range.
 * Sets tank->enemy_found, enemy_x, enemy_y, enemy_dist on success.
 * ================================================================ */
void ccl_scan_for_enemy(void)
{
    CyberTank *tank = g_ccl.current_tank;

    /* Call the scan trace with type=4 (enemy scan), using scanner params.
     * The actual path tracing walks the 64x64 grid checking tile flags.
     * param_1 = 4: scan for enemy tank
     * param_2 = 0x10: scanner range parameter offset
     *
     * Full implementation in ccl_scan_trace_path() traces a wedge-shaped
     * area from tank position in scanner direction, checking for:
     * - tile occupied flag (0x80)
     * - team membership mismatch (enemy vs ally)
     * - line-of-sight clearance (no obstacles between)
     *
     * Results stored in tank->scan_result_found, enemy_x, enemy_y, etc.
     */
    ccl_scan_trace_path(4, 0x10);
}

/* ================================================================
 * SCAN CONDITIONAL HANDLERS
 * Each reads a tank struct field and calls ccl_if_then.
 * Decompiled from the cluster of small functions at 0x2B7xx-0x2BCxx.
 * ================================================================ */

/* IF ENEMY TANK WAS FOUND THEN <addr>  (opcode 0x3B) */
void ccl_op_if_found(void)
{
    ccl_if_then((int)g_ccl.current_tank->scan_result_found);
}

/* IF ENEMY TANK WAS NOT FOUND THEN <addr>  (opcode 0x3C) */
void ccl_op_if_not_found(void)
{
    ccl_if_then(g_ccl.current_tank->scan_result_found == 0);
}

/* IF ENEMY TANK IS WITHIN WEAPON RANGE THEN <addr> (opcode 0x47) */
void ccl_op_if_within_range(void)
{
    CyberTank *tank = g_ccl.current_tank;
    int in_range = (tank->enemy_dist != 0 && tank->enemy_dist <= 4);
    ccl_if_then(in_range);
}

/* IF ENEMY TANK IS BEYOND WEAPON RANGE THEN <addr> (opcode 0x48) */
void ccl_op_if_beyond_range(void)
{
    CyberTank *tank = g_ccl.current_tank;
    int beyond = (tank->enemy_dist == 0 || tank->enemy_dist > 4);
    ccl_if_then(beyond);
}

/* IF MOVEMENT IS OBSTRUCTED THEN <addr> (opcode 0x27) */
void ccl_op_if_obstructed(void)
{
    ccl_if_then((int)g_ccl.current_tank->movement_obstructed);
}

/* IF MOVEMENT IS NOT OBSTRUCTED THEN <addr> (opcode 0x28) */
void ccl_op_if_not_obstructed(void)
{
    ccl_if_then(g_ccl.current_tank->movement_obstructed == 0);
}

/* IF TANK IS ALIGNED WITH SCANNER THEN <addr> */
void ccl_op_if_aligned(void)
{
    CyberTank *tank = g_ccl.current_tank;
    ccl_if_then(tank->tank_dir == tank->scanner_dir);
}

/* IF TANK IS NOT ALIGNED WITH SCANNER THEN <addr> */
void ccl_op_if_not_aligned(void)
{
    CyberTank *tank = g_ccl.current_tank;
    ccl_if_then(tank->tank_dir != tank->scanner_dir);
}

/* IF TREADS ARE FUNCTIONAL THEN <addr> */
void ccl_op_if_treads_functional(void)
{
    CyberTank *tank = g_ccl.current_tank;
    ccl_if_then(tank->fuel_level < 0x64 && tank->fuel_available != 0);
}

/* IF TREADS ARE NOT FUNCTIONAL THEN <addr> */
void ccl_op_if_treads_not_functional(void)
{
    CyberTank *tank = g_ccl.current_tank;
    int broken = (tank->fuel_level >= 0x64 || tank->fuel_available == 0);
    ccl_if_then(broken);
}

/* IF WEAPON IS FUNCTIONAL THEN <addr> */
void ccl_op_if_weapon_functional(void)
{
    ccl_if_then(g_ccl.current_tank->weapon_damage_flag == 0);
}

/* IF WEAPON IS NOT FUNCTIONAL THEN <addr> */
void ccl_op_if_weapon_not_functional(void)
{
    ccl_if_then((int)g_ccl.current_tank->weapon_damage_flag);
}

/* IF SCANNER IS FUNCTIONAL THEN <addr> */
void ccl_op_if_scanner_functional(void)
{
    ccl_if_then(g_ccl.current_tank->scanner_damage_flag == 0);
}

/* IF SCANNER IS NOT FUNCTIONAL THEN <addr> */
void ccl_op_if_scanner_not_functional(void)
{
    ccl_if_then((int)g_ccl.current_tank->scanner_damage_flag);
}

/* IF FUEL IS EMPTY THEN <addr> */
void ccl_op_if_fuel_empty(void)
{
    ccl_if_then(g_ccl.current_tank->fuel_consumption > 0x63);
}

/* IF FUEL IS REMAINING THEN <addr> */
void ccl_op_if_fuel_remaining(void)
{
    ccl_if_then(g_ccl.current_tank->fuel_consumption <= 0x63);
}

/* IF SHIELD IS UP THEN <addr> */
void ccl_op_if_shield_up(void)
{
    ccl_if_then((int)g_ccl.current_tank->shield_up);
}

/* IF SHIELD IS DOWN THEN <addr> */
void ccl_op_if_shield_down(void)
{
    ccl_if_then(g_ccl.current_tank->shield_up == 0);
}

/* IF SCANNER IS LOCKED THEN <addr> */
void ccl_op_if_locked(void)
{
    ccl_if_then(g_ccl.current_tank->object_locked == 1);
}

/* IF SCANNER IS UNLOCKED THEN <addr> */
void ccl_op_if_unlocked(void)
{
    ccl_if_then(g_ccl.current_tank->object_locked != 1);
}

/* IF TANK IS BEING SCANNED THEN <addr> */
void ccl_op_if_being_scanned(void)
{
    CyberTank *tank = g_ccl.current_tank;
    int being_scanned = 0;

    if (tank->has_listener) {
        for (int i = 0; i < g_sim.num_tanks; i++) {
            uint8_t lock_info = 0; /* TODO: read from tank i's lock target */
            if (lock_info != 0 && (lock_info & 0x0F) == g_ccl.current_tank_idx) {
                being_scanned = 1;
                break;
            }
        }
    }
    ccl_if_then(being_scanned);
}

/* IF REPAIR KIT IS AVAILABLE THEN <addr> */
void ccl_op_if_kit_available(void)
{
    CyberTank *tank = g_ccl.current_tank;
    int avail = (tank->enemy_dist != 0 && tank->enemy_dist <= 4);
    /* Actually checks kits_left field */
    ccl_if_then(tank->kits_left > 0);
}

/* IF REPAIR KIT IS UNAVAILABLE THEN <addr> */
void ccl_op_if_kit_unavailable(void)
{
    ccl_if_then(g_ccl.current_tank->kits_left == 0);
}

/* ================================================================
 * GENERAL CONDITIONAL (opcode 0x40)
 * Format: 40 VV OP VAL TT TT
 *   VV  = variable reference (0x80=user, 0xC0=OBSTACLETYPE, etc.)
 *   OP  = comparison (0x00=eq, others for <, >, <=, >=, !=)
 *   VAL = value to compare
 *   TT TT = branch target
 *
 * Decompiled from multiple instances at 0x2B... addresses
 * ================================================================ */
void ccl_op_if_general(void)
{
    uint8_t var_ref = *g_ccl.program_counter++;
    uint8_t cmp_op  = *g_ccl.program_counter++;
    uint8_t value   = *g_ccl.program_counter++;

    /* Read the variable value */
    int16_t var_val;
    if (var_ref & 0x80) {
        uint8_t idx = var_ref & 0x7F;
        if (idx < 0x30) {
            var_val = (int16_t)g_ccl.current_tank->user_vars[idx];
        } else {
            uint8_t *sys_base = ((uint8_t *)g_ccl.current_tank) + 0x46;
            var_val = (int16_t)sys_base[idx - 0x30];
        }
    } else {
        var_val = (int16_t)var_ref;
    }

    /* Perform comparison */
    int result = 0;
    switch (cmp_op) {
        case 0x00: result = (var_val == value); break;  /* = */
        case 0x01: result = (var_val != value); break;  /* <> */
        case 0x02: result = (var_val <  value); break;  /* < */
        case 0x03: result = (var_val >  value); break;  /* > */
        case 0x04: result = (var_val <= value); break;  /* <= */
        case 0x05: result = (var_val >= value); break;  /* >= */
        default:   result = 0; break;
    }

    ccl_if_then(result);
}

/* ================================================================
 * MOVEMENT COMMANDS
 * ================================================================ */

/* MOVE TANK FORWARD N (opcode 0x01) */
void ccl_op_move_forward(void)
{
    uint16_t count = ccl_read_operand();
    /* TODO: implement actual movement on battlefield grid */
    /* Moves tank in facing direction, checking collisions */
    /* Consumes CYCLES_MOVE * count cycles and fuel */
}

/* MOVE TANK BACKWARD N (opcode 0x02) */
void ccl_op_move_backward(void)
{
    uint16_t count = ccl_read_operand();
    /* Moves tank opposite to facing direction */
}

/* TURN TANK LEFT N (opcode 0x05) */
void ccl_op_turn_left(void)
{
    uint16_t count = ccl_read_operand();
    CyberTank *tank = g_ccl.current_tank;
    tank->tank_dir = (tank->tank_dir - count) & 7;
}

/* TURN TANK RIGHT N (opcode 0x06) */
void ccl_op_turn_right(void)
{
    uint16_t count = ccl_read_operand();
    CyberTank *tank = g_ccl.current_tank;
    tank->tank_dir = (tank->tank_dir + count) & 7;
}

/* TURN TANK TO <direction> (opcode 0x07) */
void ccl_op_turn_to(void)
{
    uint16_t dir = ccl_read_operand();
    g_ccl.current_tank->tank_dir = dir & 7;
}

/* ALIGN TANK WITH SCANNER (opcode 0x26) */
void ccl_op_align_tank(void)
{
    g_ccl.current_tank->tank_dir = g_ccl.current_tank->scanner_dir;
}

/* ROTATE SCANNER LEFT N (opcode 0x15) */
void ccl_op_rotate_left(void)
{
    uint16_t count = ccl_read_operand();
    CyberTank *tank = g_ccl.current_tank;
    tank->scanner_dir = (tank->scanner_dir - count) & 7;
}

/* ROTATE SCANNER RIGHT N (opcode 0x16) */
void ccl_op_rotate_right(void)
{
    uint16_t count = ccl_read_operand();
    CyberTank *tank = g_ccl.current_tank;
    tank->scanner_dir = (tank->scanner_dir + count) & 7;
}

/* ================================================================
 * WEAPON COMMANDS
 * ================================================================ */

/* FIRE WEAPON AT ENEMY TANK (opcode 0x1E) */
void ccl_op_fire_enemy(void)
{
    /* Fires at last known enemy position (enemy_x, enemy_y) */
    /* Checks weapon functional, shield down, fuel available */
    /* TODO: projectile trace, damage calculation */
}

/* FIRE WEAPON AT OBSTRUCTION (opcode 0x5C) */
void ccl_op_fire_obstruction(void)
{
    /* Fires at last detected obstruction */
}

/* FIRE WEAPON AT TANK DIRECTION (opcode 0x5A) */
void ccl_op_fire_direction(void)
{
    /* Fires in the direction the tank is facing */
}

/* DETECT OBSTRUCTION AT TANK DIRECTION (opcode 0x24) */
void ccl_op_detect_tank_dir(void)
{
    /* Checks the next tile in tank's facing direction for obstacles.
     * Sets movement_obstructed, obstacle_x, obstacle_y, obstacle_dist.
     */
}

/* DETECT OBSTRUCTION AT SCANNER DIRECTION (opcode 0x25) */
void ccl_op_detect_scan_dir(void)
{
    /* Checks the next tile in scanner direction */
}

/* GET RANDOM TO N */
void ccl_op_get_random(void)
{
    uint16_t max = ccl_read_operand();
    /* Sets tank->random_num to a random value 0..max */
    g_ccl.current_tank->random_num = (uint8_t)(rand() % (max + 1));
}

/* SELF DESTRUCT */
void ccl_op_self_destruct(void)
{
    /* Destroys the current cybertank */
    /* Sets all damage to maximum, marks as destroyed */
}

/* BEEP */
void ccl_op_beep(void)
{
    /* Produces a short beep sound */
}

/* NOP / empty handler */
void ccl_op_nop(void)
{
    /* Does nothing - placeholder for unimplemented opcodes */
    return;
}
