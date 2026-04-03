/*
 * data_tables.c - OMEGA Game Data Tables
 * Extracted from STRS resource and game data files
 * Original (C) 1989 Stuart B. Marks / Origin Systems
 */

#include "omega_types.h"

/* ================================================================
 * COMPONENT NAMES
 * Extracted from STRS resource at offsets 0x1282-0x14EE
 * ================================================================ */

const char *tank_class_names[] = {
    "None",
    "Mercury",
    "Centaur",
    "Challenger",
    "Britannia",
    "Bentley",
};

const char *drive_system_names[] = {
    "None",
    "Light",
    "Standard",
    "Heavy",
    "Turbo",
};

const char *fuel_type_names[] = {
    "None",
    "Gyro",
    "Flux",
    "Fission",
    "Fusion",
    "Ion",
};

const char *weapon_type_names[] = {
    "None",
    "Piercing",
    "Explosive",
    "HEAT",
    "Laser",
    "Nuke",
};

const char *special_item_names[] = {
    "Energy Miser",
    "Comm-Link",
    "Repair Kit",
    "Scanner Lock",
    "Listener",
    "Jammer",
    "Launcher",
    "Defense Shield",
    "Accelerator",
};

/* ================================================================
 * CCL KEYWORD TABLE
 * Extracted from STRS resource at offsets 0x0900-0x0DFF
 * Used by the CCL parser/tokenizer for command recognition.
 * 161 total keywords including commands, modifiers, and system variables.
 * ================================================================ */

const char *ccl_keywords[] = {
    "ACTIVE",  /* 0 */
    "ALIGN",  /* 1 */
    "ALIGNED",  /* 2 */
    "ALIGNMENT",  /* 3 */
    "ALLY",  /* 4 */
    "ALLYCODE",  /* 5 */
    "ALLYDIR",  /* 6 */
    "ALLYDIST",  /* 7 */
    "ALLYENEMYDIR",  /* 8 */
    "ALLYENEMYDIST",  /* 9 */
    "ALLYENEMYX",  /* 10 */
    "ALLYENEMYY",  /* 11 */
    "ALLYHQX",  /* 12 */
    "ALLYHQY",  /* 13 */
    "ALLYNUM",  /* 14 */
    "ALLYX",  /* 15 */
    "ALLYY",  /* 16 */
    "ANGLE",  /* 17 */
    "ARE",  /* 18 */
    "ARMOR",  /* 19 */
    "ARMORDAMAGE",  /* 20 */
    "AT",  /* 21 */
    "AVAILABLE",  /* 22 */
    "BACKWARD",  /* 23 */
    "BEEP",  /* 24 */
    "BEING",  /* 25 */
    "BEYOND",  /* 26 */
    "BRANCH",  /* 27 */
    "BREAK",  /* 28 */
    "CLEAR",  /* 29 */
    "CLOSEST",  /* 30 */
    "CODE",  /* 31 */
    "COMMLINK",  /* 32 */
    "CONDITIONAL",  /* 33 */
    "COORDINATES",  /* 34 */
    "COPY",  /* 35 */
    "COPYCODE",  /* 36 */
    "COPYDIR",  /* 37 */
    "COPYDIST",  /* 38 */
    "COPYENEMYDIR",  /* 39 */
    "COPYENEMYDIST",  /* 40 */
    "COPYENEMYX",  /* 41 */
    "COPYENEMYY",  /* 42 */
    "COPYNUM",  /* 43 */
    "COPYX",  /* 44 */
    "COPYY",  /* 45 */
    "DATA",  /* 46 */
    "DEFENSE",  /* 47 */
    "DESTRUCT",  /* 48 */
    "DETECT",  /* 49 */
    "DIRECTION",  /* 50 */
    "DISTANCE",  /* 51 */
    "DO",  /* 52 */
    "DOWN",  /* 53 */
    "EMPTY",  /* 54 */
    "ENEMY",  /* 55 */
    "ENEMYDIST",  /* 56 */
    "ENEMYHQDIST",  /* 57 */
    "ENEMYHQX",  /* 58 */
    "ENEMYHQY",  /* 59 */
    "ENEMYX",  /* 60 */
    "ENEMYY",  /* 61 */
    "ENTER",  /* 62 */
    "FACE",  /* 63 */
    "FACING",  /* 64 */
    "FIRE",  /* 65 */
    "FOR",  /* 66 */
    "FORWARD",  /* 67 */
    "FOUND",  /* 68 */
    "FROM",  /* 69 */
    "FUEL",  /* 70 */
    "FUELLEVEL",  /* 71 */
    "FUNCTIONAL",  /* 72 */
    "GET",  /* 73 */
    "GOSUB",  /* 74 */
    "GOTO",  /* 75 */
    "HQ",  /* 76 */
    "IF",  /* 77 */
    "INACTIVE",  /* 78 */
    "INCLUDE",  /* 79 */
    "INTDAMAGE",  /* 80 */
    "INTERNAL",  /* 81 */
    "IS",  /* 82 */
    "JAM",  /* 83 */
    "KEY",  /* 84 */
    "KIT",  /* 85 */
    "KITSLEFT",  /* 86 */
    "LABEL",  /* 87 */
    "LAST",  /* 88 */
    "LAUNCH",  /* 89 */
    "LEFT",  /* 90 */
    "LOCK",  /* 91 */
    "LOCKED",  /* 92 */
    "LOWER",  /* 93 */
    "MOVE",  /* 94 */
    "MOVEMENT",  /* 95 */
    "NOT",  /* 96 */
    "OBJDIST",  /* 97 */
    "OBJECT",  /* 98 */
    "OBJTYPE",  /* 99 */
    "OBJX",  /* 100 */
    "OBJY",  /* 101 */
    "OBSTACLEDIST",  /* 102 */
    "OBSTACLETYPE",  /* 103 */
    "OBSTACLEX",  /* 104 */
    "OBSTACLEY",  /* 105 */
    "OBSTRUCTED",  /* 106 */
    "OBSTRUCTION",  /* 107 */
    "OFF",  /* 108 */
    "ON",  /* 109 */
    "PRESSED",  /* 110 */
    "RAISE",  /* 111 */
    "RANDOM",  /* 112 */
    "RANDOMNUM",  /* 113 */
    "RANGE",  /* 114 */
    "REMAINING",  /* 115 */
    "REMOTE",  /* 116 */
    "REMOTESLEFT",  /* 117 */
    "REPAIR",  /* 118 */
    "RESULT",  /* 119 */
    "RESUME",  /* 120 */
    "RETURN",  /* 121 */
    "RIGHT",  /* 122 */
    "ROTATE",  /* 123 */
    "SCAN",  /* 124 */
    "SCANDAMAGE",  /* 125 */
    "SCANDIR",  /* 126 */
    "SCANNED",  /* 127 */
    "SCANNER",  /* 128 */
    "SEARCH",  /* 129 */
    "SELF",  /* 130 */
    "SHIELD",  /* 131 */
    "SIGNAL",  /* 132 */
    "SPECIAL",  /* 133 */
    "SWITCH",  /* 134 */
    "TANK",  /* 135 */
    "TANKDIR",  /* 136 */
    "TANKNUM",  /* 137 */
    "TANKX",  /* 138 */
    "TANKY",  /* 139 */
    "TEAM",  /* 140 */
    "THE",  /* 141 */
    "THEN",  /* 142 */
    "TO",  /* 143 */
    "TRANSMIT",  /* 144 */
    "TREADDAMAGE",  /* 145 */
    "TREADS",  /* 146 */
    "TURN",  /* 147 */
    "UNAVAILABLE",  /* 148 */
    "UNLOCK",  /* 149 */
    "UNLOCKED",  /* 150 */
    "UP",  /* 151 */
    "USER",  /* 152 */
    "VAR",  /* 153 */
    "WAS",  /* 154 */
    "WEAPDAMAGE",  /* 155 */
    "WEAPON",  /* 156 */
    "WITH",  /* 157 */
    "WITHIN",  /* 158 */
    "XY",  /* 159 */
    "XYDIST",  /* 160 */
};
const int num_ccl_keywords = 161;

/* ================================================================
 * CCL SYSTEM VARIABLES
 * These are read-only variables accessible in CCL programs.
 * The index column is the offset from the system variable base
 * (tank struct + 0x46) used in bytecode operand encoding.
 * ================================================================ */

typedef struct {
    const char *name;
    uint8_t     offset;     /* offset from tank+0x46 */
    const char *description;
} SysVarDef;

const SysVarDef ccl_system_vars[] = {
    {"TANKDIR", 0x01, "Direction tank faces (0-7)"},
    {"TANKX", 0x17, "Tank X position on grid"},
    {"TANKY", 0x16, "Tank Y position on grid"},
    {"TANKNUM", 0x02, "Tank number in simulation"},
    {"SCANDIR", 0x13, "Scanner direction (0-7)"},
    {"SCANDAMAGE", 0x25, "Scanner damage level"},
    {"WEAPDAMAGE", 0x26, "Weapon damage level"},
    {"TREADDAMAGE", 0x21, "Tread damage level"},
    {"ARMORDAMAGE", 0x1C, "Armor damage level"},
    {"INTDAMAGE", 0x24, "Internal damage level"},
    {"FUELLEVEL", 0x04, "Fuel remaining"},
    {"ENEMYX", 0x06, "Last scanned enemy X"},
    {"ENEMYY", 0x05, "Last scanned enemy Y"},
    {"ENEMYDIST", 0x07, "Distance to last scanned enemy"},
    {"OBSTACLEX", 0x0A, "Obstacle X position"},
    {"OBSTACLEY", 0x09, "Obstacle Y position"},
    {"OBSTACLEDIST", 0x0B, "Distance to obstacle"},
    {"OBSTACLETYPE", 0x08, "Type of obstacle detected"},
    {"RANDOMNUM", 0x2D, "Last random number generated"},
    {"XYDIST", 0x29, "Distance result from GET DISTANCE"},
    {"KITSLEFT", 0x27, "Repair kits remaining"},
    {"REMOTESLEFT", 0x2C, "Remote scanners remaining"},
};
const int num_system_vars = 22;

/* ================================================================
 * AUTHORIZATION ERROR MESSAGES
 * Extracted from ERRORS.BTX data file.
 * These are displayed by the Cybertank Authorization Module (CAM)
 * when CCL compilation or chassis validation fails.
 * ================================================================ */

const char *auth_error_messages[] = {
    "Duplicate Label Found: %s",
    "Fatal Error: Maximum Number of Labels Exceeded.",
    "Unknown Command: %s in: %s",
    "User Variables Exceeded.",
    "%s does not compute in the line: %s",
    "Memory overflow. Program too large.",
    "The following line does not compute: %s",
    "A value is missing in the following line: %s",
    "Illegal value used in the following line: %s",
    "Value used is out of range in following line: %s",
    "The label %s is referenced but not defined.",
    "The following line is an illegal label: %s",
    "The following label is too long: %s",
    "The following capsule was not found: %s.",
    "If you include a capsule, that capsule cannot include another.",
    "Your tank must be given intelligence before it can be verified.",
    "Your tank must be given intelligence before it can be authorized.",
    "You are missing one or more items from your tank's chassis.",
    "VERIFICATION COMPLETED",
    "AUTHORIZATION COMPLETED",
    "The cost of your tank's chassis exceeds your available budget.",
    "Malfunction in %s",
    "Press any key to cancel verification!",
    "Press any key to cancel authorization!",
};
const int num_auth_errors = 24;

/* ================================================================
 * DIRECTION DELTA TABLES
 * Used by movement and scanning to convert direction (0-7) to
 * X/Y deltas on the 64x64 grid.
 *
 *   0=N  1=NE  2=E  3=SE  4=S  5=SW  6=W  7=NW
 * ================================================================ */

const int8_t dir_dx[8] = { 0,  1,  1,  1,  0, -1, -1, -1 };
const int8_t dir_dy[8] = {-1, -1,  0,  1,  1,  1,  0, -1 };

/* Cycle costs for action commands */
const int16_t action_cycle_costs[] = {
    /* MOVE */      40,
    /* TURN */      16,
    /* ROTATE */    10,
    /* SCAN */       8,
    /* DETECT */     4,
    /* FIRE */      40,
    /* REPAIR */    60,
    /* RAISE */     10,
    /* LOWER */      5,
    /* JAM */        8,
    /* LAUNCH */    15,
    /* LOGIC */      1,
};
