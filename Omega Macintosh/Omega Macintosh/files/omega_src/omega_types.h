/*
 * omega_types.h - OMEGA Neural Cybertank: Core Data Types
 * Reconstructed from Macintosh binary decompilation
 * Original (C) 1989 Stuart B. Marks / Origin Systems
 */

#ifndef OMEGA_TYPES_H
#define OMEGA_TYPES_H

#include <stdint.h>

/* ================================================================
 * CONSTANTS
 * ================================================================ */

#define MAX_TANKS           15
#define MAX_BATTLEFIELD_W   64
#define MAX_BATTLEFIELD_H   64
#define BATTLEFIELD_SIZE    (MAX_BATTLEFIELD_W * MAX_BATTLEFIELD_H)  /* 4096 */

#define MAX_CCL_LABELS      256
#define MAX_USER_VARS       48      /* 0x00-0x2F in operand encoding */
#define MAX_RETURN_STACK    8
#define MAX_CCL_PROGRAM     16384

#define TANK_NAME_LEN       8

/* Cycle costs for CCL commands (from manual) */
#define CYCLES_MOVE         40
#define CYCLES_TURN         16
#define CYCLES_ROTATE_SCAN  10
#define CYCLES_SCAN         8
#define CYCLES_DETECT       4
#define CYCLES_FIRE         40
#define CYCLES_REPAIR       60
#define CYCLES_RAISE_SHIELD 10
#define CYCLES_LOWER_SHIELD 5
#define CYCLES_JAM          8
#define CYCLES_LAUNCH       15
#define CYCLES_LOGIC        1
#define CYCLES_SELF_DESTRUCT 1
#define CYCLES_BEEP         1

/* Tank class indices (from DSN header byte 0x02) */
#define TANK_CLASS_NONE         0
#define TANK_CLASS_MERCURY      1
#define TANK_CLASS_SHERMAN_M1   2
#define TANK_CLASS_CENTAUR      3
#define TANK_CLASS_CHALLENGER   4
#define TANK_CLASS_BRITANNIA    5
#define TANK_CLASS_BENTLEY      6

/* Drive system indices (DSN byte 0x03) */
#define DRIVE_NONE      0
#define DRIVE_LIGHT     1
#define DRIVE_STANDARD  2
#define DRIVE_HEAVY     3
#define DRIVE_TURBO     4

/* Weapon type indices (DSN byte 0x05) */
#define WEAPON_NONE         0
#define WEAPON_PIERCING     1
#define WEAPON_EXPLOSIVE    2
#define WEAPON_HEAT         3
#define WEAPON_LASER        4
#define WEAPON_NUKE         5

/* Special items (DSN bytes 0x07-0x0F) */
#define SPECIAL_ENERGY_MISER    0x01
#define SPECIAL_COMMLINK        0x02
#define SPECIAL_REPAIR_KIT      0x04
#define SPECIAL_SCANNER_LOCK    0x08
#define SPECIAL_LISTENER        0x10
#define SPECIAL_JAMMER          0x20
#define SPECIAL_LAUNCHER        0x40
#define SPECIAL_DEFENSE_SHIELD  0x80
#define SPECIAL_ACCELERATOR     0x100

/* Directions (8-way, 45-degree increments) */
#define DIR_NORTH       0
#define DIR_NORTHEAST   1
#define DIR_EAST        2
#define DIR_SOUTHEAST   3
#define DIR_SOUTH       4
#define DIR_SOUTHWEST   5
#define DIR_WEST        6
#define DIR_NORTHWEST   7

/* Tile types (battlefield grid) */
#define TILE_EMPTY          0
#define TILE_GRASS          1
#define TILE_WATER          2
#define TILE_TREE           3
#define TILE_ROAD           4
#define TILE_HOUSE          5
#define TILE_BUILDING       6   /* indestructible */
#define TILE_WALL           7   /* indestructible */
#define TILE_OCCUPIED       0x80 /* flag: tank present on tile */

/* Obstacle types returned by DETECT */
#define OBSTACLE_NONE       0
#define OBSTACLE_TANK       1
#define OBSTACLE_PASSABLE   2   /* water */
#define OBSTACLE_TREE       3
#define OBSTACLE_HOUSE      5
#define OBSTACLE_INDESTR    6   /* building/wall */

/* Simulation modes */
#define SIM_MODE_MELEE      0
#define SIM_MODE_TEAM_ABS   1   /* Absolute Termination */
#define SIM_MODE_TEAM_HQ    2   /* Headquarters Termination */

/* Clearance levels */
#define CLEARANCE_STANDARD  0
#define CLEARANCE_MAX       9

/* ================================================================
 * TANK STRUCTURE
 * Reconstructed from A5-0x30c pointer dereferences in decompiled code.
 * Each field's offset is annotated with the hex offset from struct base.
 * ================================================================ */

typedef struct CyberTank {
    /* --- Identity & Configuration (0x00 - 0x23) --- */
    char        name[TANK_NAME_LEN];    /* 0x00: tank codename */
    uint8_t     tank_class;             /* 0x08: TANK_CLASS_xxx */
    uint8_t     drive_system;           /* 0x09: DRIVE_xxx */
    uint8_t     fuel_cells_type;        /* 0x0A: fuel cell selection */
    uint8_t     weapon_type;            /* 0x0B: WEAPON_xxx */
    uint8_t     scanner_functional;     /* 0x0C: nonzero = scanner works */
    uint8_t     fuel_available;         /* 0x0D: nonzero = has fuel */
    uint8_t     scanner_type;           /* 0x0E: scanner model */
    uint8_t     special_flags;          /* 0x0F: bitmask of installed specials */
    uint8_t     _pad10[2];              /* 0x10-0x11 */
    uint8_t     has_listener;           /* 0x12: listener device installed */
    uint8_t     _pad13[11];             /* 0x13-0x1D */
    uint8_t     _pad1e[6];             /* 0x1E-0x23 */

    /* --- Return stack for DO/GOSUB (0x24 - 0x43) --- */
    uint32_t    return_stack[MAX_RETURN_STACK]; /* 0x24: return addresses */
    uint8_t     cycle_counter;          /* 0x44: current cycle wait */
    uint8_t     return_depth;           /* 0x45: current return stack depth */

    /* --- System Variables (0x46 - 0x87) --- */
    /* These are the CCL "system variables" indexed at +0x46 from struct base.
     * ccl_read_operand() reads these when operand byte >= 0xB0 (0x80|0x30+). */

    uint8_t     sv_reserved_46;         /* 0x46 */
    uint8_t     tank_dir;               /* 0x47: TankDir - direction tank faces (0-7) */
    uint8_t     tank_max_range;         /* 0x48: scanner max range */
    uint8_t     tank_sweep_angle;       /* 0x49: scanner sweep angle */
    uint8_t     fuel_level;             /* 0x4A: FuelLevel (0-99, 0x64='d'=empty) */
    uint8_t     enemy_y;                /* 0x4B: EnemyY */
    uint8_t     enemy_x;                /* 0x4C: EnemyX */
    uint8_t     enemy_dist;             /* 0x4D: EnemyDist (0=none, 1-4=in range) */
    uint8_t     enemy_found;            /* 0x4E: nonzero if last scan found enemy */
    uint8_t     obstacle_y;             /* 0x4F: ObstacleY */
    uint8_t     obstacle_x;             /* 0x50: ObstacleX */
    uint8_t     obstacle_dist;          /* 0x51: ObstacleDist */
    uint8_t     movement_obstructed;    /* 0x52: nonzero if movement blocked */
    uint8_t     object_y;               /* 0x53: closest object Y */
    uint8_t     object_x;               /* 0x54: closest object X */
    uint8_t     object_locked;          /* 0x55: scanner lock state (1=locked) */
    uint8_t     _sv_56[3];              /* 0x56-0x58 */
    uint8_t     scanner_dir;            /* 0x59: ScanDir - scanner direction (0-7) */
    uint8_t     _sv_5a[2];              /* 0x5A-0x5B */
    uint8_t     tank_y;                 /* 0x5C: TankY position on grid */
    uint8_t     tank_x;                 /* 0x5D: TankX position on grid */
    uint8_t     fuel_consumption;       /* 0x5E: current fuel burn rate */
    uint8_t     _sv_5f[3];              /* 0x5F-0x61 */
    uint8_t     armor_damage;           /* 0x62: ArmorDamage (0-99, 0x64=destroyed) */
    uint8_t     _sv_63[4];              /* 0x63-0x66 */
    uint8_t     tread_damage;           /* 0x67: TreadDamage */
    uint8_t     _sv_68[2];              /* 0x68-0x69 */
    uint8_t     internal_damage;        /* 0x6A: IntDamage */
    uint8_t     scanner_damage_flag;    /* 0x6B: nonzero = scanner damaged */
    uint8_t     weapon_damage_flag;     /* 0x6C: nonzero = weapon damaged */
    uint8_t     kits_left;              /* 0x6D: repair kits remaining */
    uint8_t     _sv_6e;                 /* 0x6E */
    uint8_t     get_distance_result;    /* 0x6F: XYDist result */
    uint8_t     scan_result_found;      /* 0x70: last scan found something */
    uint8_t     scan_result_y;          /* 0x71: last scan result Y */
    uint8_t     scan_result_x;          /* 0x72: last scan result X (also remotes) */
    uint8_t     random_num;             /* 0x73: RandomNum */
    uint8_t     _sv_74[10];             /* 0x74-0x7D */
    uint8_t     _sv_7e[3];             /* 0x7E-0x80 */
    uint8_t     weapon_can_fire;        /* 0x81: 0 = can fire, nonzero = blocked */
    uint8_t     shield_up;              /* 0x82: nonzero = defense shield raised */
    uint8_t     _sv_83[2];              /* 0x83-0x84 */
    uint8_t     last_action;            /* 0x85: last action type performed */
    uint8_t     _sv_86[2];              /* 0x86-0x87 */

    /* --- User Variables (0x88 - 0xA7) --- */
    /* CCL user variables, indexed by ccl_read_operand() when operand < 0x30 */
    uint8_t     user_vars[MAX_USER_VARS]; /* 0x88: user-defined variables */

    /* --- CCL Program Bytecode (0xA8+) --- */
    uint8_t     program[];              /* 0xA8: compiled CCL bytecode starts here */

} CyberTank;

/* ================================================================
 * CCL INTERPRETER STATE
 * Globals at A5-relative offsets
 * ================================================================ */

typedef struct CCLState {
    CyberTank  *current_tank;       /* A5-0x30C: pointer to current tank struct */
    int16_t     current_tank_idx;   /* A5-0x30E: index of current tank (0-14) */
    uint8_t    *program_counter;    /* A5-0x308: current bytecode execution position */
    int16_t     enemy_dx;           /* A5-0x344: X offset to last scanned enemy */
    int16_t     enemy_dy;           /* A5-0x342: Y offset to last scanned enemy */
    int16_t     scan_temp;          /* A5-0x34E: scan temporary */
} CCLState;

/* ================================================================
 * SIMULATION STATE
 * ================================================================ */

typedef struct SimState {
    int16_t     sim_running;        /* A5-0x493A: 0=running, nonzero=done */
    int16_t     num_tanks;          /* A5-0x880: total tanks in simulation */
    int16_t     num_battles;        /* number of battles to simulate */
    int16_t     battles_fought;     /* battles completed */
    int16_t     battles_won;        /* successful battles */
    int16_t     active_tanks;       /* tanks still alive */
    int16_t     view_tank_idx;      /* A5-0x4B68: currently viewed tank index */

    /* Tank pointers */
    CyberTank  *tanks[MAX_TANKS];   /* A5-0x716 area: pointers to tank structs */
    uint8_t     team_data[MAX_TANKS]; /* A5-0x7F5: team membership bytes */
                                    /*   low nibble = team number */
                                    /*   high nibble = comm channel */

    /* Headquarters positions */
    uint8_t     hq_x[2];           /* A5-0x7DD area: HQ X for team 1,2 */
    uint8_t     hq_y[2];           /* A5-0x7DB area: HQ Y for team 1,2 */

    /* Battlefield */
    uint8_t     battlefield[BATTLEFIELD_SIZE]; /* A5-0x5B6A: 64x64 tile grid */

    /* Display state */
    int16_t     pause_mode;         /* A5-0x71A: pause state */
    int16_t     step_mode;          /* A5-0x719: single-step state */
    int16_t     sim_mode;           /* A5-0x6D6: simulation type */
    int16_t     satellite_view;     /* satellite view active */
    int16_t     sound_on;           /* sound enabled */
} SimState;

/* ================================================================
 * CHASSIS CONFIGURATION (from .DSN file header)
 * ================================================================ */

typedef struct ChassisConfig {
    char        name[9];            /* 0x00: up to 8 characters and a NUL;
                                       the bytes after the NUL are not
                                       cleared, so read only to the NUL */
    uint8_t     tank_class;         /* 0x09: tank class index */
    uint8_t     fuel_cells;         /* 0x0A: fuel cell selection */
    uint8_t     drive_system;       /* 0x0B: drive system */
    uint8_t     weapon_type;        /* 0x0C: weapon type */
    uint8_t     scanner_type;       /* 0x0D: scanner type */
    uint8_t     special_items[9];   /* 0x0E: one byte per item */
    uint8_t     unused[9];          /* 0x17 */
    /* 0x20: CCL source code follows (in .DSN files) */
} ChassisConfig;

/* ================================================================
 * TNK FILE HEADER (compiled tank, 0x80 bytes)
 * ================================================================ */

typedef struct TNKHeader {
    uint8_t     checksum[2];        /* 0x00: left out of the sum they make
                                       come to zero modulo 256 */
    uint8_t     tank_class;         /* 0x02 */
    uint8_t     fuel_cells;         /* 0x03 */
    uint8_t     drive_system;       /* 0x04 */
    uint8_t     weapon_type;        /* 0x05 */
    uint8_t     scanner_type;       /* 0x06 */
    uint8_t     special_items[9];   /* 0x07-0x0F */
    uint8_t     file_length[2];     /* 0x10: whole file, LITTLE-endian */
    uint8_t     unknown_12;         /* 0x12: differs between tanks */
    uint8_t     format_version;     /* 0x13: must be 1 */
    uint8_t     reserved[108];      /* 0x14-0x7F */
    /* 0x80: CCL bytecode follows */
} TNKHeader;

/* ================================================================
 * CCL BYTECODE OPCODES
 * ================================================================ */

/* Movement */
#define OP_MOVE_FORWARD     0x01    /* 2 bytes: op, count */
#define OP_MOVE_BACKWARD    0x02    /* 2 bytes: op, count (probable) */
#define OP_TURN_LEFT        0x05    /* 2 bytes: op, count */
#define OP_TURN_RIGHT       0x06    /* 2 bytes: op, count */
#define OP_TURN_TO_VAR      0x07    /* 2 bytes: op, var */
#define OP_ALIGN_TANK       0x26    /* 1 byte */

/* Scanner */
#define OP_ROTATE_LEFT      0x15    /* 2 bytes: op, count */
#define OP_ROTATE_RIGHT     0x16    /* 2 bytes: op, count (probable) */
#define OP_SCAN_ENEMY       0x3A    /* 1 byte */

/* Weapon */
#define OP_FIRE_ENEMY       0x1E    /* 1 byte: fire at enemy tank */
#define OP_FIRE_DIRECTION   0x5A    /* 1 byte: fire at tank direction */
#define OP_FIRE_OBSTRUCTION 0x5C    /* 1 byte: fire at obstruction */

/* Detection */
#define OP_DETECT_TANK_DIR  0x24    /* 1 byte: detect at tank direction */
#define OP_DETECT_SCAN_DIR  0x25    /* 1 byte: detect at scanner direction */

/* Conditionals - scan results */
#define OP_IF_FOUND         0x3B    /* 3 bytes: op, addr_hi, addr_lo */
#define OP_IF_NOT_FOUND     0x3C    /* 3 bytes */
#define OP_IF_WITHIN_RANGE  0x47    /* 3 bytes */
#define OP_IF_BEYOND_RANGE  0x48    /* 3 bytes */

/* Conditionals - obstruction */
#define OP_IF_OBSTRUCTED    0x27    /* 3 bytes */
#define OP_IF_NOT_OBSTRUCTED 0x28   /* 3 bytes (probable) */

/* Conditionals - general (IF var op val THEN) */
#define OP_IF_GENERAL       0x40    /* 6 bytes: op, var, cmp, val, addr_hi, addr_lo */

/* Flow control */
#define OP_BRANCH_TO        0x31    /* 3 bytes: op, addr_hi, addr_lo */
#define OP_DO_GOSUB         0x32    /* 3 bytes: op, addr_hi, addr_lo */
#define OP_RESUME           0x33    /* 1 byte */

/* Variable assignment */
#define OP_ASSIGN           0x34    /* variable length */

/* Operand encoding:
 * Byte value 0x00-0x7F: literal value
 * Byte value 0x80-0xAF: user variable [value & 0x7F] at tank+0x88
 * Byte value 0xB0-0xFF: system variable [(value & 0x7F) - 0x30] at tank+0x46
 */
#define OPERAND_IS_VAR(b)       ((b) & 0x80)
#define OPERAND_IS_USER_VAR(b)  (((b) & 0x80) && (((b) & 0x7F) < 0x30))
#define OPERAND_IS_SYS_VAR(b)   (((b) & 0x80) && (((b) & 0x7F) >= 0x30))
#define OPERAND_USER_IDX(b)     ((b) & 0x7F)
#define OPERAND_SYS_IDX(b)      (((b) & 0x7F) - 0x30)

/* Branch target encoding:
 * 2-byte big-endian value
 * Bit 15 (0x8000): if set, target is a DO/GOSUB; if clear, BRANCH TO
 * Bits 0-13: bytecode offset from start of program
 */
#define BRANCH_IS_GOSUB(addr)   ((addr) & 0x8000)
#define BRANCH_TARGET(addr)     ((addr) & 0x3FFF)

#endif /* OMEGA_TYPES_H */
