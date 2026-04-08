# config.py — OMEGA Battle Simulator Data Tables
#
# All values extracted from the Atari ST binary (OMEGA.PRG) and verified
# against the game manual and Ghidra decompilations.

# ================================================================
# BATTLEFIELD TILE-TO-TYPE MAPPING
# ================================================================
# Maps terrain tile index (0-95) from TERRAIN.TLB to object type (0-6).
# Extracted from cSimCPU_BattlefieldTile2Type at 0x42f1e.
# Object types per Appendix 3:
#   0 = No object (open ground)
#   1 = Roads, grass, etc.
#   2 = Water
#   3 = Damaged cybertanks, squashed trees (rubble/craters)
#   4 = Trees (destructible, blocks scanner LOS)
#   5 = Houses, HQ (destructible, blocks scanner LOS)
#   6 = Buildings, barriers (indestructible, blocks scanner LOS)
TILE_TO_TYPE = [
    0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1,  # tiles  0-15
    1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,  # tiles 16-31
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2,  # tiles 32-47
    2, 2, 2, 2, 2, 0, 4, 0, 0, 1, 1, 1, 1, 6, 6, 6,  # tiles 48-63
    6, 5, 5, 5, 5, 0, 2, 2, 5, 5, 5, 5, 4, 1, 0, 0,  # tiles 64-79
    3, 3, 6, 5, 3, 6, 6, 6, 4, 1, 1, 1, 6, 4, 6, 0,  # tiles 80-95
]

# Object type constants
OBJECT_TYPE_NONE = 0
OBJECT_TYPE_ROAD = 1
OBJECT_TYPE_WATER = 2
OBJECT_TYPE_CRATER = 3       # damaged/rubble
OBJECT_TYPE_TREE = 4         # destructible, blocks LOS
OBJECT_TYPE_HOUSES_HQ = 5    # destructible, blocks LOS
OBJECT_TYPE_BUILDINGS = 6    # indestructible, blocks LOS
# > 6 = cybertank (tile byte has bit 7 set when occupied by a tank)
OBJECT_TYPE_TANK_FLAG = 0x80

# ================================================================
# HIT DAMAGE TABLE
# ================================================================
# cSimCPU_HitDamageTable at 0x42f7e: 5 damage types × 8 weapon types.
# Layout: [damage_type][weapon_index], where weapon_index = weapon - 1.
# Weapons: 1=Piercing, 2=Explosive, 3=HEAT, 4=Laser, 5=TurboLaser,
#           6=Gauss, 7=Plasma, 8=Nuke
# Damage types (rows): armor, internal, treads, scanner, weapon
HIT_DAMAGE_RAW = [
    10, 15, 18, 23, 28, 15, 40, 61,  # armor damage
     8, 10, 23, 28, 40, 56, 23, 61,  # internal damage
     4, 10, 15, 18, 35, 15, 45, 45,  # tread damage
     4, 10, 15, 10, 15, 15, 61, 45,  # scanner damage
     4, 10, 15, 10, 15, 61, 61, 45,  # weapon damage
]

# Reshaped as dict: HIT_DAMAGE[weapon_type] = [armor, internal, treads, scanner, weapon]
HIT_DAMAGE = {}
for w in range(8):
    HIT_DAMAGE[w + 1] = [HIT_DAMAGE_RAW[row * 8 + w] for row in range(5)]
# Result:
# HIT_DAMAGE[1] = [10,  8,  4,  4,  4]  # Piercing
# HIT_DAMAGE[2] = [15, 10, 10, 10, 10]  # Explosive
# HIT_DAMAGE[3] = [18, 23, 15, 15, 15]  # HEAT
# HIT_DAMAGE[4] = [23, 28, 18, 10, 10]  # Laser
# HIT_DAMAGE[5] = [28, 40, 35, 15, 15]  # Turbo Laser
# HIT_DAMAGE[6] = [15, 56, 15, 15, 61]  # Gauss Gun
# HIT_DAMAGE[7] = [40, 23, 45, 61, 61]  # Plasma Gun
# HIT_DAMAGE[8] = [61, 61, 45, 45, 45]  # Nuke

# Indices into tank vars array for each damage type
DAMAGE_VAR_INDICES = [0x11, 0x19, 0x18, 0x1C, 0x04]
# Maps to: INTDAMAGE(0x11), ARMORDAMAGE(0x19), TREADDAMAGE(0x18),
#           WEAPDAMAGE(0x1C), SCANDAMAGE(0x04)

# Variable name mapping for the 5 damage types
DAMAGE_VAR_NAMES = ['INTDAMAGE', 'ARMORDAMAGE', 'TREADDAMAGE', 'WEAPDAMAGE', 'SCANDAMAGE']

# ================================================================
# SHIELD PROTECTION
# ================================================================
# cSimCPU_WeaponShieldProtecionShift at 0x42f16: right-shift applied to
# max damage when target has shield up. Higher = more protection.
# Indexed by weapon - 1.
SHIELD_PROTECTION_SHIFT = [3, 3, 3, 2, 2, 1, 1, 1]
# Piercing/Explosive/HEAT: >>3 (87.5% reduction)
# Laser/Turbo Laser: >>2 (75% reduction)
# Gauss/Plasma/Nuke: >>1 (50% reduction)

# ================================================================
# TANK CLASS TABLES
# ================================================================
# Tank class names (index 0 = None, 1-10 = chassis types)
TANK_CLASS_NAMES = [
    'None', 'Cougar X', 'Sherman M7', 'Olympia', 'Bradley M4',
    'Mercury', 'Centaur', 'Challenger', 'M5 Turtle', 'Britannia', 'Bentley'
]

# Costs (at 0x031392)
TANK_CLASS_COSTS = [0, 200, 350, 500, 650, 750, 825, 975, 1100, 1500, 2000]

# cSimCPU_TankClassDamageReduction at 0x42d0a: right-shift for damage reduction
# Higher = more armor protection
TANK_CLASS_DAMAGE_REDUCTION = [0, 0, 0, 2, 0, 2, 1, 2, 1, 1, 0]

# cSimCPU_TankClassCanSwim at 0x42d14: amphibious flag
TANK_CLASS_CAN_SWIM = [0, 0, 1, 0, 0, 1, 0, 0, 1, 1, 1]

# cSimCPU_TankClassToCPUCycles at 0x42cf2: extra movement CPU cycles
# Added to base 40 + drive weight to determine movement cost
TANK_CLASS_CPU_CYCLES = [0, 5, 10, 0, 5, 5, 0, 10, 5, 5, 0]

# ================================================================
# DRIVE SYSTEM TABLES
# ================================================================
DRIVE_NAMES = [
    'None', 'Light', 'Standard', 'Heavy', 'Turbo', 'Dual-Turbo',
    'Gyro', 'Flux', 'Fission', 'Fusion', 'Ion'
]
DRIVE_COSTS = [0, 150, 275, 400, 525, 700, 900, 1200, 1500, 2000, 2500]

# cSimCPU_TankDriveSystemWeightTable at 0x42eda
# Used in movement cycle cost calculation
DRIVE_WEIGHTS = [0, 159, 116, 95, 116, 159, 95, 116, 159, 116, 159]

# Drive speed ratings (from manual): 1=slowest, 5=fastest
DRIVE_SPEED = [0, 1, 2, 3, 3, 3, 4, 4, 4, 5, 5]

# ================================================================
# WEAPON TABLES
# ================================================================
WEAPON_NAMES = [
    'None', 'Piercing', 'Explosive', 'HEAT', 'Laser', 'Turbo Laser',
    'Gauss Gun', 'Plasma Gun', 'Nuke'
]
WEAPON_COSTS = [0, 175, 250, 475, 675, 750, 900, 1300, 1800]

# Firing cycle costs (from SIM_tank_fire_weapon decompilation)
WEAPON_FIRE_CYCLES = [0, 50, 50, 50, 30, 30, 40, 40, 50]
# Piercing/Explosive/HEAT/Nuke = 50 (slow)
# Laser/Turbo Laser = 30 (fast)
# Gauss/Plasma = 40 (average)

# Maximum firing range in hectometers
WEAPON_MAX_RANGE = 4

# ================================================================
# SCANNER TABLES
# ================================================================
SCANNER_NAMES = [
    'None', '20 Hm - 30°', '20 Hm - 45°', '20 Hm - 60°',
    '35 Hm - 30°', '35 Hm - 45°', '35 Hm - 60°',
    '50 Hm - 30°', '50 Hm - 45°', '50 Hm - 60°', '50 Hm - 90°'
]
SCANNER_COSTS = [0, 100, 150, 225, 300, 375, 500, 650, 750, 850, 1000]

# Scanner initialization values (from SIM_startup decompilation)
SCANNER_RANGES = [0, 20, 20, 20, 35, 35, 35, 50, 50, 50, 50]
SCANNER_ANGLES = [0, 1, 2, 3, 1, 2, 3, 1, 2, 3, 4]  # 1=30°, 2=45°, 3=60°, 4=90°

# ================================================================
# SPECIAL ITEMS
# ================================================================
SPECIAL_NAMES = [
    'Energy Miser', 'Comm-Link', 'Repair Kit', 'Scanner Lock',
    'Listener', 'Jammer', 'Launcher', 'Shield', 'Accelerator'
]
SPECIAL_COSTS = [250, 325, 375, 450, 500, 750, 800, 1450, 1975]

# Special item indices
SPECIAL_ENERGY_MISER = 0
SPECIAL_COMMLINK = 1
SPECIAL_REPAIR_KIT = 2
SPECIAL_SCANNER_LOCK = 3
SPECIAL_LISTENER = 4
SPECIAL_JAMMER = 5
SPECIAL_LAUNCHER = 6
SPECIAL_SHIELD = 7
SPECIAL_ACCELERATOR = 8

# ================================================================
# FUEL CELLS
# ================================================================
FUEL_CELL_NAMES = [
    'None', '100 units', '200 units', '300 units',
    '400 units', '500 units', '600 units', '700 units'
]
FUEL_CELL_COSTS = [0, 20, 60, 100, 140, 180, 250, 300]

# Initial fuel = fuelCells * 10 (from SIM_startup)
# FuelLevel range: 0 (empty) to 100 (full)

# ================================================================
# DIRECTION TABLES
# ================================================================
# 8 standard directions: 0=N, 1=NE, 2=E, 3=SE, 4=S, 5=SW, 6=W, 7=NW
# cSimCPU_TankDir2YOffset at 0x42f06, cSimCPU_TankDir2XOffset at 0x42ef6
DIR_NAMES = ['N', 'NE', 'E', 'SE', 'S', 'SW', 'W', 'NW']

# SCANTBL.DAT direction rows are in the same clockwise order as
# DIR_NAMES (N, NE, E, SE, S, SW, W, NW) — verified by inspecting the
# raw deltas at every (angle=2, dir=0..7) entry. Note: the dirTab
# variable in Scripts/SCANTBL_DAT_reader.py mislabels these rows
# (it lists them as N, NW, W, SW, S, SE, E, NE) but that label table
# is only used for human display in the script and does not affect
# the binary semantics.
SCANTBL_DIR_MAP = (0, 1, 2, 3, 4, 5, 6, 7)
DIR_DY = [-1, -1, 0, 1, 1, 1, 0, -1]
DIR_DX = [0, 1, 1, 1, 0, -1, -1, -1]

# ================================================================
# SYSTEM VARIABLES
# ================================================================
# Layout taken from the canonical TANK_SIMULATOR_VARS struct in
# OMEGA.PRG.1.h (line 538) — the slot-by-slot order matters because
# the p-code disassembler reads byte ``0x80 + N`` for ``N >= 0x30``
# as ``SYSTEM_VARIABLES[N - 0x30]``. Earlier revisions had two
# scrambled slots (0x02/0x03 swapped, 0x0C named LOCKEDSTATE instead
# of ENEMYTYPE, 0x1B/0x28 mislabeled) which made several CCL
# conditionals always return false — most visibly,
# ``IF ENEMY TANK WAS NOT FOUND THEN ...`` checks ENEMYTYPE, and a
# tank that "found nothing" was being told the enemy was found.
SYSVAR = {
    0x00: 'PADDING0',       0x01: 'SCANDIR',        0x02: 'SCANRANGE',
    0x03: 'SCANANGLE',      0x04: 'SCANDAMAGE',     0x05: 'OBJX',
    0x06: 'OBJY',           0x07: 'OBJDIST',        0x08: 'OBJTYPE',
    0x09: 'ENEMYX',         0x0A: 'ENEMYY',         0x0B: 'ENEMYDIST',
    0x0C: 'ENEMYTYPE',      0x0D: 'OBSTACLEX',      0x0E: 'OBSTACLEY',
    0x0F: 'OBSTACLEDIST',   0x10: 'OBSTACLETYPE',   0x11: 'INTDAMAGE',
    0x12: 'FUELLEVEL',      0x13: 'TANKDIR',        0x14: 'TANKDESTX',
    0x15: 'TANKDESTY',      0x16: 'TANKX',          0x17: 'TANKY',
    0x18: 'TREADDAMAGE',    0x19: 'ARMORDAMAGE',    0x1A: 'TANKNUM',
    0x1B: 'TANKWEAPON',     0x1C: 'WEAPDAMAGE',     0x1D: 'ALLYX',
    0x1E: 'ALLYY',          0x1F: 'ALLYDIST',       0x20: 'ALLYDIR',
    0x21: 'ALLYENEMYX',     0x22: 'ALLYENEMYY',     0x23: 'ALLYENEMYDIST',
    0x24: 'ALLYENEMYDIR',   0x25: 'KITSLEFT',       0x26: 'REMOTESLEFT',
    0x27: 'ALLYCODE',       0x28: 'KEEPVAL',        0x29: 'XYDIST',
    0x2A: 'ENEMYHQX',       0x2B: 'ENEMYHQY',       0x2C: 'ENEMYHQDIST',
    0x2D: 'RANDOMNUM',      0x2E: 'COPYNUM',        0x2F: 'ALLYNUM',
    0x30: 'COPYX',          0x31: 'COPYY',          0x32: 'COPYDIST',
    0x33: 'COPYDIR',        0x34: 'COPYENEMYX',     0x35: 'COPYENEMYY',
    0x36: 'COPYENEMYDIST',  0x37: 'COPYENEMYDIR',   0x38: 'COPYCODE',
    0x39: 'ALLYHQX',        0x3A: 'ALLYHQY',        0x3B: 'LOCKEDSTATE',
    # The struct has additional system variables past 0x3B that the
    # VM uses internally but the p-code byte stream cannot directly
    # address (the encoding only handles indices < 0x3C). They live
    # in the same vars[] array, accessed via the named API only.
    0x3C: 'SHIELDUP',
    0x3D: 'ISDEAD',
    0x3E: 'GUNDIR',
    0x3F: 'SCANMODE',
}
# Reverse lookup so ``TankState.get_var('FUELLEVEL')`` is an O(1) dict
# hit instead of a 64-entry linear scan over SYSVAR.items() every time.
# 220+ call sites in the opcode modules and the per-tick scanner-distance
# refresh go through this — at multi-tank battles it adds up.
SYSVAR_NAME_TO_INDEX = {name: idx for idx, name in SYSVAR.items()}
# Total variable array size
VAR_COUNT = 0x40  # 64 entries (0x00-0x3F)
# User variables (programVars[]) live in tank.user_vars, NOT in
# tank.vars. P-code byte stream encoding splits at 0x30:
#   0x80..0xAF -> user_vars[N]   (N = 0..0x2F)
#   0xB0..0xEB -> vars[N - 0x30]  (system var, N >= 0x30)
USER_VAR_MAX = 0x30

# ================================================================
# CYCLE COSTS (from manual + code verification)
# ================================================================
CYCLE_COST = {
    'MOVE':              40,  # base, plus TANK_CLASS_CPU_CYCLES + drive weight
    'TURN':              16,
    'ALIGN_TANK':        16,
    'DETECT_OBSTRUCTION': 4,
    'SCAN':               8,
    'ROTATE_SCANNER':    16,
    'ALIGN_SCANNER':     16,
    'JAM':                8,
    'LOCK_SCANNER':       5,
    'UNLOCK_SCANNER':     5,
    'RAISE_SHIELD':      10,
    'LOWER_SHIELD':       5,
    'LAUNCH_REMOTE':     15,
    'REPAIR':            60,
    # Fire costs vary by weapon: see WEAPON_FIRE_CYCLES
    'LOGIC':              1,  # If, Set, Branch, Get Random, etc.
}

# ================================================================
# CLEARANCE LEVELS
# ================================================================
CLEARANCE_NAMES = [
    'STANDARD', 'CONFIDENTIAL', 'SENSITIVE', 'RESTRICTED', 'CLASSIFIED',
    'PRIVILEGED', 'SECRET', 'TOP SECRET', 'EYES ONLY', 'OMEGA'
]
# Budget = (level + 1) * 1000

# ================================================================
# PALETTE
# ================================================================
# Default 16-color palette at binary 0x0352e0, Atari ST 0x0RGB format
PALETTE_ST = [0x777, 0x131, 0x053, 0x361, 0x006, 0x347, 0x700, 0x740,
              0x761, 0x333, 0x555, 0x321, 0x532, 0x505, 0x643, 0x000]

PALETTE_RGB = []
for _v in PALETTE_ST:
    _r = ((_v >> 8) & 7) * 255 // 7
    _g = ((_v >> 4) & 7) * 255 // 7
    _b = (_v & 7) * 255 // 7
    PALETTE_RGB.append((_r, _g, _b))
# Result:
# [ (255,255,255), (36,109,36),  (0,182,109),  (109,218,36),
#   (0,0,218),     (109,145,255),(255,0,0),     (255,145,0),
#   (255,218,36),  (109,109,109),(182,182,182), (109,72,36),
#   (182,109,72),  (182,0,182),  (218,145,109), (0,0,0) ]

# ================================================================
# DISPLAY
# ================================================================
SCREEN_W = 320
SCREEN_H = 200
TILE_SIZE = 16
BATTLEFIELD_SIZE = 64  # 64×64 tiles

# ================================================================
# OPCODE TABLE
# ================================================================
# 108 opcode handler addresses (0x00-0x6B) from cSimCPU_OpcodeTable at 0x42d2a.
# Used for mapping opcode numbers to function names for disassembly/debug.
OPCODE_ADDRS = [
    0x02b1ba, 0x02af6e, 0x02af3e, 0x029876, 0x02b33e, 0x02b698,
    0x02b6c4, 0x02b6f0, 0x02b7b6, 0x02a12c, 0x0297fa, 0x02b74e,
    0x02b782, 0x02b2f6, 0x02a82c, 0x02a20e, 0x029f98, 0x02a098,
    0x02a766, 0x02a740, 0x02b30e, 0x02b1e6, 0x02b212, 0x02b23e,
    0x02ad14, 0x02b7dc, 0x02a5e0, 0x02a6e8, 0x02a6a8, 0x02a1a6,
    0x029952, 0x02a956, 0x02a23a, 0x02a982, 0x02a634, 0x02aa02,
    0x02982a, 0x029812, 0x029682, 0x02a592, 0x02a0da, 0x029cac,
    0x029fd6, 0x029f3e, 0x02a03e, 0x02a5be, 0x02a106, 0x029f0a,
    0x02a00a, 0x029b88, 0x029b70, 0x02b17c, 0x02ac64, 0x0299fa,
    0x02ac94, 0x02acd2, 0x02b2d0, 0x02b29c, 0x02b326, 0x02a788,
    0x02a1e8, 0x02b366, 0x02976c, 0x02a302, 0x02a858, 0x029e40,
    0x02a8a2, 0x02a8fa, 0x029ea2, 0x029f72, 0x02a3fa, 0x02a7aa,
    0x02a7ea, 0x02a3ba, 0x02a420, 0x029fb4, 0x02a0b4, 0x02af98,
    0x02ae46, 0x02a072, 0x0296a4, 0x02b12c, 0x02b118, 0x02b154,
    0x02b140, 0x02b168, 0x02b3b4, 0x02b38c, 0x02972c, 0x029a20,
    0x029986, 0x0298de, 0x0298aa, 0x02afe2, 0x02affc, 0x02a268,
    0x02a324, 0x02a462, 0x02a4fc, 0x029842, 0x029e62, 0x029ec8,
    0x029ce0, 0x029d90, 0x029a96, 0x029aba, 0x0296c6, 0x0296e6,
]

# ================================================================
# TILE CONSTANTS (from disassembly of SIM_tank_damage_battlefield_tile
# and SIM_tank_process_move)
# ================================================================
TILE_WATER_DEEP = 52         # 0x34 — replacement when bridge is destroyed
TILE_DAMAGED_STUMP = 61      # 0x3d — squashed tree (tank drives through tree)
TILE_CRATER = 79             # 0x4f — general destruction crater
TILE_HQ_PYRAMID = 83         # 0x53 — team headquarters tile
TILE_DAMAGED_HQ = 84         # 0x54 — destroyed headquarters
TILE_BRIDGE_NS = 90          # 0x5a — north-south bridge
TILE_BRIDGE_EW = 91          # 0x5b — east-west bridge
TILE_DEAD_TANK_BASE = 8      # TANKS.TLB index for destroyed tank sprite

# ================================================================
# TANK SPRITE INDICES (in TANKS.TLB)
# ================================================================
# Team 1 tank sprites: indices 0-7 (directions N,NE,E,SE,S,SW,W,NW)
# Team 2 tank sprites: indices 16-23
# Destroyed tanks: indices 8-15
# Projectiles: indices 24-31 (8 directions)
# Lasers: indices 32-39 (8 directions)
# Plasma: indices 40-43
# Explosion: index 44
SPRITE_TEAM1_BASE = 0
SPRITE_TEAM2_BASE = 16
SPRITE_DESTROYED_BASE = 8
SPRITE_PROJECTILE_BASE = 24
SPRITE_LASER_BASE = 32
SPRITE_PLASMA_BASE = 40
SPRITE_EXPLOSION = 44

# ================================================================
# TLB FILE NAMES (loaded from game disk)
# ================================================================
TLB_TERRAIN = 'TERRAIN.TLB'
TLB_TANKS = 'TANKS.TLB'
TLB_ALWAYS = 'ALWAYS.TLB'
TLB_COMBAT = 'COMBAT.TLB'
