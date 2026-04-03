/*
 * file_formats.c - OMEGA File Format Handlers
 * Reconstructed from extracted data file analysis and decompilation
 * Original (C) 1989 Stuart B. Marks / Origin Systems
 *
 * File extensions used by OMEGA:
 *   .DSN  - Cybertank design (chassis config + CCL source text)
 *   .TNK  - Authorized cybertank (chassis config + compiled CCL bytecode)
 *   .SIM  - Simulation design (tank list + battlefield + teams)
 *   .FLD  - Battlefield map (64x64 tile grid)
 *   .BLK  - Block configurations from Battlefield Design Module
 *   .SIP  - Saved simulation in progress
 *   .EIP  - Saved evaluation in progress
 *   .CAP  - AI Library Capsule (plain text CCL routine)
 */

#include "omega_types.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ================================================================
 * DSN FORMAT - Cybertank Design File
 *
 * Verified by hex analysis of VIPER.DSN, ALPHA.DSN, etc.
 *
 * Offset  Size  Description
 * 0x00    6     Tank name (null-terminated ASCII, padded)
 * 0x06    2     Security/version flags
 * 0x08    1     Padding
 * 0x09    1     Tank class index
 * 0x0A    1     Drive system index
 * 0x0B    1     Fuel cells selection
 * 0x0C    1     Weapon type index
 * 0x0D    1     Scanner type index
 * 0x0E    14    Special items flags (1 byte per possible item)
 * 0x1C    4     Reserved
 * 0x20    var   CCL source code (CR+LF line endings, ASCII text)
 *               Comments start with * in column 1
 *               Labels are unindented
 *               Commands are tab-indented
 * ================================================================ */

#define DSN_HEADER_SIZE     0x20
#define DSN_NAME_OFFSET     0x00
#define DSN_NAME_LENGTH     6
#define DSN_SECURITY_OFFSET 0x06
#define DSN_CLASS_OFFSET    0x09
#define DSN_DRIVE_OFFSET    0x0A
#define DSN_FUEL_OFFSET     0x0B
#define DSN_WEAPON_OFFSET   0x0C
#define DSN_SCANNER_OFFSET  0x0D
#define DSN_SPECIAL_OFFSET  0x0E
#define DSN_CCL_OFFSET      0x20

int dsn_load(const char *filename, ChassisConfig *config, char **ccl_source)
{
    FILE *f = fopen(filename, "rb");
    if (!f) return -1;

    /* Get file size */
    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (fsize < DSN_HEADER_SIZE) {
        fclose(f);
        return -1;
    }

    /* Read header */
    uint8_t header[DSN_HEADER_SIZE];
    fread(header, 1, DSN_HEADER_SIZE, f);

    /* Parse chassis configuration */
    memcpy(config->name, &header[DSN_NAME_OFFSET], DSN_NAME_LENGTH);
    config->name[DSN_NAME_LENGTH] = '\0';
    config->security_flags[0] = header[DSN_SECURITY_OFFSET];
    config->security_flags[1] = header[DSN_SECURITY_OFFSET + 1];
    config->tank_class    = header[DSN_CLASS_OFFSET];
    config->drive_system  = header[DSN_DRIVE_OFFSET];
    config->fuel_cells    = header[DSN_FUEL_OFFSET];
    config->weapon_type   = header[DSN_WEAPON_OFFSET];
    config->scanner_type  = header[DSN_SCANNER_OFFSET];
    memcpy(config->special_items, &header[DSN_SPECIAL_OFFSET], 14);

    /* Read CCL source code */
    long ccl_size = fsize - DSN_HEADER_SIZE;
    if (ccl_source && ccl_size > 0) {
        *ccl_source = (char *)malloc(ccl_size + 1);
        fread(*ccl_source, 1, ccl_size, f);
        (*ccl_source)[ccl_size] = '\0';
    }

    fclose(f);
    return 0;
}

int dsn_save(const char *filename, const ChassisConfig *config, const char *ccl_source)
{
    FILE *f = fopen(filename, "wb");
    if (!f) return -1;

    /* Write header */
    uint8_t header[DSN_HEADER_SIZE];
    memset(header, 0, DSN_HEADER_SIZE);

    memcpy(&header[DSN_NAME_OFFSET], config->name, DSN_NAME_LENGTH);
    header[DSN_SECURITY_OFFSET]     = config->security_flags[0];
    header[DSN_SECURITY_OFFSET + 1] = config->security_flags[1];
    header[DSN_CLASS_OFFSET]   = config->tank_class;
    header[DSN_DRIVE_OFFSET]   = config->drive_system;
    header[DSN_FUEL_OFFSET]    = config->fuel_cells;
    header[DSN_WEAPON_OFFSET]  = config->weapon_type;
    header[DSN_SCANNER_OFFSET] = config->scanner_type;
    memcpy(&header[DSN_SPECIAL_OFFSET], config->special_items, 14);

    fwrite(header, 1, DSN_HEADER_SIZE, f);

    /* Write CCL source */
    if (ccl_source) {
        fwrite(ccl_source, 1, strlen(ccl_source), f);
    }

    fclose(f);
    return 0;
}

/* ================================================================
 * TNK FORMAT - Authorized (Compiled) Cybertank
 *
 * Verified by hex analysis of VIPER.TNK, ALPHA.TNK, BETA.TNK
 * and cross-referenced against DSN source to crack the bytecode.
 *
 * Offset  Size  Description
 * 0x00    2     Padding (always 0x00 0x00)
 * 0x02    1     Tank class index
 * 0x03    1     Drive system index
 * 0x04    1     Fuel cells selection
 * 0x05    1     Weapon type index
 * 0x06    1     Scanner type index
 * 0x07    9     Special items flags
 * 0x10    1     Bytecode flags
 * 0x11    1     Additional flags
 * 0x12    2     Bytecode metadata
 * 0x14    108   Reserved (user variable initial state, zeroed)
 * 0x80    var   CCL bytecode program
 *
 * Bytecode format: see omega_types.h for opcode definitions.
 * Branch targets are 2-byte big-endian offsets relative to 0x80.
 * Operands with bit 7 set are variable references.
 * ================================================================ */

#define TNK_HEADER_SIZE     0x80
#define TNK_CLASS_OFFSET    0x02
#define TNK_DRIVE_OFFSET    0x03
#define TNK_FUEL_OFFSET     0x04
#define TNK_WEAPON_OFFSET   0x05
#define TNK_SCANNER_OFFSET  0x06
#define TNK_SPECIAL_OFFSET  0x07
#define TNK_BYTECODE_OFFSET 0x80

int tnk_load(const char *filename, CyberTank *tank)
{
    FILE *f = fopen(filename, "rb");
    if (!f) return -1;

    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (fsize < TNK_HEADER_SIZE) {
        fclose(f);
        return -1;
    }

    /* Read entire file */
    uint8_t *data = (uint8_t *)malloc(fsize);
    fread(data, 1, fsize, f);
    fclose(f);

    /* Parse chassis from header */
    tank->tank_class      = data[TNK_CLASS_OFFSET];
    tank->drive_system    = data[TNK_DRIVE_OFFSET];
    tank->fuel_cells_type = data[TNK_FUEL_OFFSET];
    tank->weapon_type     = data[TNK_WEAPON_OFFSET];
    tank->scanner_type    = data[TNK_SCANNER_OFFSET];
    tank->special_flags   = data[TNK_SPECIAL_OFFSET];

    /* Copy special items */
    memcpy(&tank->special_flags, &data[TNK_SPECIAL_OFFSET], 9);

    /* Zero out runtime state */
    memset(tank->return_stack, 0, sizeof(tank->return_stack));
    tank->return_depth = 0;
    tank->cycle_counter = 0;
    memset(tank->user_vars, 0, MAX_USER_VARS);

    /* Copy bytecode program */
    long program_size = fsize - TNK_BYTECODE_OFFSET;
    if (program_size > 0) {
        memcpy(tank->program, &data[TNK_BYTECODE_OFFSET], program_size);
    }

    free(data);
    return 0;
}

/* ================================================================
 * FLD FORMAT - Battlefield Map
 *
 * The battlefield is a 64x64 grid stored as 4096 raw bytes.
 * Each byte is a tile type index. The grid is stored row-major
 * (Y increases downward, X increases rightward).
 *
 * Verified: SMALL.FLD, AUSTIN.FLD, HOUSTON.FLD are all 4096 bytes.
 * ================================================================ */

#define FLD_SIZE            4096
#define FLD_WIDTH           64
#define FLD_HEIGHT          64

int fld_load(const char *filename, uint8_t *battlefield)
{
    FILE *f = fopen(filename, "rb");
    if (!f) return -1;

    size_t read = fread(battlefield, 1, FLD_SIZE, f);
    fclose(f);

    return (read == FLD_SIZE) ? 0 : -1;
}

int fld_save(const char *filename, const uint8_t *battlefield)
{
    FILE *f = fopen(filename, "wb");
    if (!f) return -1;

    fwrite(battlefield, 1, FLD_SIZE, f);
    fclose(f);
    return 0;
}

/* ================================================================
 * SIM FORMAT - Simulation Design
 *
 * Stores the configuration for a combat simulation:
 * which tanks, which battlefield, team assignments, HQ positions.
 *
 * Offset  Size  Description
 * 0x00    var   Simulation configuration
 *               - Primary tank name
 *               - Other tank names
 *               - Battlefield name
 *               - Team assignments
 *               - HQ positions
 *               - Number of battles
 *
 * The ORIENTAT.SIM (orientation simulation) is 272 bytes.
 * ================================================================ */

typedef struct SimDesign {
    char        primary_tank[16];
    char        other_tanks[MAX_TANKS - 1][16];
    int16_t     num_other_tanks;
    char        battlefield_name[16];
    int16_t     teams[MAX_TANKS]; /* 0 = no team, 1 = team 1, 2 = team 2 */
    int16_t     hq_x[2];
    int16_t     hq_y[2];
    int16_t     num_battles;
    int16_t     sim_type;       /* 0=melee, 1=team absolute, 2=team HQ */
} SimDesign;

/* ================================================================
 * CAP FORMAT - AI Library Capsule
 *
 * Capsule files are plain ASCII text containing CCL source code.
 * They are self-contained subroutines that can be included in
 * a cybertank design via the "Include <capsule_name>" command.
 *
 * When included, the CCL compiler reads the capsule file and
 * inlines its code into the tank's AI, replacing the Include
 * statement with the capsule's contents.
 *
 * Standard OSI capsules:
 *   SEARCH.CAP    - Seek out enemy (rotate scanner, move around)
 *   SEEK.CAP      - Track enemy within range
 *   DESTROY.CAP   - Fire at enemy until destroyed or lost
 *   KILLTANK.CAP  - Aggressive pursuit and destroy
 *   NORMALAT.CAP  - Normal attack pattern
 *   BERSERKA.CAP  - Berserk attack (fire continuously)
 *   PANIC.CAP     - Flee from enemy
 *   AVOIDOBS.CAP  - Avoid obstacles
 *   AVOIDWAT.CAP  - Avoid water
 *   CLEAROBS.CAP  - Clear obstacles (shoot them)
 *   etc.
 * ================================================================ */

int cap_load(const char *filename, char **source)
{
    FILE *f = fopen(filename, "rb");
    if (!f) return -1;

    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET);

    *source = (char *)malloc(fsize + 1);
    fread(*source, 1, fsize, f);
    (*source)[fsize] = '\0';
    fclose(f);
    return 0;
}

/* ================================================================
 * USER.UID FORMAT - User Identity
 *
 * 512 bytes storing the player's identity, clearance level,
 * combat record, and security data.
 *
 * Contains: name, password hash, retina pattern data,
 * clearance level, budget, win/loss record.
 * ================================================================ */

typedef struct UserIdentity {
    char        name[32];
    uint8_t     password_hash[16];
    uint8_t     retina_data[64];
    int16_t     clearance_level;    /* 0 (STANDARD) through 9 */
    int32_t     budget;             /* 1000 * (clearance_level + 1) */
    int16_t     wins;
    int16_t     losses;
    int16_t     total_battles;
    uint8_t     reserved[376];
} UserIdentity;
