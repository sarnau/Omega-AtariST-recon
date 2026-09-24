#ifndef OMEGA_CCL_VM_H
#define OMEGA_CCL_VM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * These two are the sizes of the operand encoding space, not counts of
 * variables: a tank has 32 user variables (an assignment masks its
 * destination to five bits) and 59 nameable system registers inside a
 * 98-byte register file.  The original does not bounds-check the read, so
 * operand bytes 0xA0-0xAF run past the register file into the program
 * image; the arrays below make that safe on the host.
 */
enum {
    OMEGA_CCL_USER_VARIABLES = 48,
    OMEGA_CCL_SYSTEM_VARIABLES = 80,
    OMEGA_CCL_RETURN_DEPTH = 8
};

/* Cycle costs the opcodes charge, at tank + 68 (CY_MOVE, CY_ROTATE). */
enum {
    OMEGA_CCL_CY_ROTATE = 16,
    OMEGA_CCL_CY_MOVE = 40,
    OMEGA_CCL_CY_FASTPASS = 10
};

enum {
    /* Offsets from the native system-variable base at tank + 0x46. */
    OMEGA_CCL_SYS_SCANNER_DIRECTION = 0x01,
    OMEGA_CCL_SYS_MOVE_DIRECTION = 0x13,
    OMEGA_CCL_SYS_DESTINATION_X = 0x14,
    OMEGA_CCL_SYS_DESTINATION_Y = 0x15,
    OMEGA_CCL_SYS_TANK_X = 0x16,
    OMEGA_CCL_SYS_TANK_Y = 0x17,
    OMEGA_CCL_SYS_XY_DISTANCE = 0x29,
    OMEGA_CCL_SYS_RANDOM_NUMBER = 0x2d
};

typedef enum OmegaCclResult {
    OMEGA_CCL_OK = 0,
    OMEGA_CCL_PROGRAM_OVERRUN,
    OMEGA_CCL_BAD_VARIABLE,
    OMEGA_CCL_BAD_TARGET,
    OMEGA_CCL_BAD_COMPARISON,
    OMEGA_CCL_NO_RANDOM_SOURCE,
    OMEGA_CCL_NO_TURN_SINK,
    OMEGA_CCL_NO_MOVEMENT_SINK,
    OMEGA_CCL_NO_EXECUTABLE_TANK,
    OMEGA_CCL_UNIMPLEMENTED_OPCODE
} OmegaCclResult;

/* Mirrors the original helper's 0..inclusive_max result contract. */
typedef uint8_t (*OmegaCclRandomBounded)(void *context, uint16_t inclusive_max);

/* Returns false when the simulation rejects a turn (fuel/damage/cooldown). */
typedef bool (*OmegaCclTurnTank)(void *context, uint8_t direction);
typedef bool (*OmegaCclTurnScanner)(void *context, uint8_t direction);

typedef enum OmegaCclDirection {
    OMEGA_CCL_NORTH = 0,
    OMEGA_CCL_NORTHEAST = 1,
    OMEGA_CCL_EAST = 2,
    OMEGA_CCL_SOUTHEAST = 3,
    OMEGA_CCL_SOUTH = 4,
    OMEGA_CCL_SOUTHWEST = 5,
    OMEGA_CCL_WEST = 6,
    OMEGA_CCL_NORTHWEST = 7
} OmegaCclDirection;

/*
 * A host-safe view of the state accessed by the verified VM helpers.  System
 * variable indices are the low-seven-bit operand value minus 0x30.
 */
typedef struct OmegaCclVm {
    const uint8_t *program;
    size_t program_size;
    uint16_t pc;
    uint8_t user_variables[OMEGA_CCL_USER_VARIABLES];
    uint8_t system_variables[OMEGA_CCL_SYSTEM_VARIABLES];
    uint16_t return_pc[OMEGA_CCL_RETURN_DEPTH];
    uint8_t return_depth;
    /*
     * The cycle count the last opcode charged, the byte at tank + 68 that
     * the scheduler counts down.  It is not an action code.
     */
    uint8_t cooldown;
    OmegaCclRandomBounded random_bounded;
    void *random_context;
    OmegaCclTurnTank turn_tank;
    void *turn_context;
    OmegaCclTurnScanner turn_scanner;
    void *scanner_context;
} OmegaCclVm;

void omega_ccl_vm_init(OmegaCclVm *vm, const uint8_t *program,
                       size_t program_size);
void omega_ccl_vm_set_random_source(OmegaCclVm *vm,
                                    OmegaCclRandomBounded random_bounded,
                                    void *context);
void omega_ccl_vm_set_turn_sink(OmegaCclVm *vm, OmegaCclTurnTank turn_tank,
                                void *context);
void omega_ccl_vm_set_scanner_sink(OmegaCclVm *vm,
                                   OmegaCclTurnScanner turn_scanner,
                                   void *context);

/*
 * The original calcdir: 0..7, North for the same square.  The game also has
 * dirto (1..8, 8 for due North, -1 for the same square, folded by & 7 at its
 * call sites), which IF TANK IS FACING and TURN TANK TO <x> <y> use; that one
 * is not reconstructed.
 */
OmegaCclDirection omega_ccl_direction_from_yx(int16_t from_y, int16_t from_x,
                                               int16_t to_y, int16_t to_x);

OmegaCclResult omega_ccl_read_operand(OmegaCclVm *vm, uint16_t *value);
OmegaCclResult omega_ccl_read_label(OmegaCclVm *vm, uint16_t *label);
OmegaCclResult omega_ccl_if_then(OmegaCclVm *vm, bool condition);
OmegaCclResult omega_ccl_branch_or_gosub(OmegaCclVm *vm);
OmegaCclResult omega_ccl_do(OmegaCclVm *vm);
OmegaCclResult omega_ccl_return(OmegaCclVm *vm);

/* Execute only the currently reconstructed control-flow subset. */
OmegaCclResult omega_ccl_execute_opcode(OmegaCclVm *vm, uint8_t opcode);

#endif
