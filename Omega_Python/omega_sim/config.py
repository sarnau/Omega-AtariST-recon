# config.py — OMEGA Battle Simulator Data Tables
#
# All values extracted from the Atari ST binary (OMEGA.PRG) and verified
# against the game manual and the byte-identical C reconstruction in
# recon/omega/. Most of the interpreter's tables live in operand.c.

# ================================================================
# BATTLEFIELD TILE-TO-TYPE MAPPING
# ================================================================
# Maps terrain tile index (0-95) from TERRAIN.TLB to object type (0-6).
# operand.c:253 terrtyp[] (0x32f1e); the classes are tile.h's TT_*.
# Object types per Appendix 3, with tile.h's own name for each class:
#   0 = TT_ROAD    open road
#   1 = TT_GROUND  grass, verges, rubble
#   2 = TT_WATER   only amphibious hulls cross it
#   3 = TT_DEBRIS  fire and wreckage; from here up a square stops shots
#   4 = TT_TREES   knocked flat to TR_STUMPS; from here up it blocks sight
#   5 = TT_HOUSE   houses and the HQ, knocked down to TR_CRATER
#   6 = TT_WALL    walls and large buildings (indestructible)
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
# operand.c:279 hitdmg[][8] (0x32f7e): 5 damage types × 8 weapon types.
# Layout: [damage_type][weapon_index], where weapon_index = weapon - 1.
# Weapons (tnkrec.h WP_*): 1=Piercing, 2=Explosive, 3=HEAT, 4=Laser,
#           5=TurboLaser, 6=Gauss, 7=Plasma, 8=Nuke
# Rows are operand.c:247 hitreg[] (0x32ef0) in order: R_INTDAMAGE,
# R_ARMORDAMAGE, R_TREADDAMAGE, R_WEAPDAMAGE, R_SCANDAMAGE.
HIT_DAMAGE_RAW = [
    10, 15, 18, 23, 28, 15, 40, 61,  # internal damage
     8, 10, 23, 28, 40, 56, 23, 61,  # armor damage
     4, 10, 15, 18, 35, 15, 45, 45,  # tread damage
     4, 10, 15, 10, 15, 15, 61, 45,  # weapon damage
     4, 10, 15, 10, 15, 61, 61, 45,  # scanner damage
]

# Reshaped as dict: HIT_DAMAGE[weapon_type] = [internal, armor, treads,
# weapon, scanner], the hitreg[] order hittnk() applies (usefuel.c:119-124).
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

# ================================================================
# SHIELD PROTECTION
# ================================================================
# operand.c:252 shldsft[] (0x32f16): right-shift applied to max damage
# when the target has its shield up (usefuel.c:121-122). Higher = more
# protection. Indexed by weapon - 1.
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

# clsred at 0x32d0a (operand.c:122): right-shift for damage reduction.
# Higher = more armor protection. Ten entries, one per chassis class 1..10,
# so it is indexed by ``class - 1`` (usefuel.c:95), unlike the 11-entry
# mvcost/amphib tables around it.
TANK_CLASS_DAMAGE_REDUCTION = [0, 0, 0, 2, 0, 2, 1, 2, 1, 1]

# operand.c:125 amphib[] (0x32d14): may this body cross water
# (tnkmove.c:153). Eleven entries, indexed by ``class`` directly.
TANK_CLASS_CAN_SWIM = [0, 0, 1, 0, 0, 1, 0, 0, 1, 1, 1]

# operand.c:116 mvcost[] (0x32cf2): cycles the body costs a move, added
# to CY_MOVE (40) and the drive's cpuadj (tnkmove.c:133-134).
TANK_CLASS_CPU_CYCLES = [0, 5, 10, 0, 5, 5, 0, 10, 5, 5, 0]

# ================================================================
# DRIVE SYSTEM TABLES
# ================================================================
DRIVE_NAMES = [
    'None', 'Light', 'Standard', 'Heavy', 'Turbo', 'Dual-Turbo',
    'Gyro', 'Flux', 'Fission', 'Fusion', 'Ion'
]
DRIVE_COSTS = [0, 150, 275, 400, 525, 700, 900, 1200, 1500, 2000, 2500]

# operand.c:244 cpuspd[] (0x32eda): NOT a movement cost. It is what the
# drive (the C calls it the CPU part) is worth as an interpreter-clock
# refill — tkclock[], batlset.c:101 for the initial fill and
# usefuel.c:75 for the refill — so it paces how often a tank burns a
# unit of fuel. WORDs, one per part 0..10.
DRIVE_WEIGHTS = [0, 159, 116, 95, 116, 159, 95, 116, 159, 116, 159]

# operand.c:119 cpuadj[] (0x32cfe): what the drive part takes off the
# movement cost, tnkmove.c:133-134
#   tr_wait = CY_MOVE + mvcost[class] + cpuadj[drive]
# Slower drives (Light/Standard) cost MORE cycles per tile; faster
# drives (Turbo .. Ion) subtract cycles so the tank moves more often.
# The C table is eleven BYTEs plus an alignment pad; the trailing 0
# here stands in for that pad so an out-of-range part cannot crash.
DRIVE_CPU_CYCLES = [0, 8, 4, 0, -3, -6, -7, -10, -13, -17, -20, 0]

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

# Firing cycle costs, dofire.c:90-109 (tnkrec.h CY_* constants)
WEAPON_FIRE_CYCLES = [0, 50, 50, 50, 30, 30, 40, 40, 50]
# Piercing/Explosive/HEAT/Nuke = CY_SHELL 50 (slow)
# Laser/Turbo Laser = CY_BEAM 30 (fast)
# Gauss/Plasma = CY_GAUSS 40 (average)

# Maximum firing range in hectometers. dofire.c:113 enforces it with the
# walk itself (at most four stpline steps), not with a refusal.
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

# Scanner initialization values, batlset.c:94-99. SCANRANGE is
# ``n < 4 ? 20 : n < 7 ? 35 : 50``, so part 0 (no scanner) gets 20 too.
SCANNER_RANGES = [20, 20, 20, 20, 35, 35, 35, 50, 50, 50, 50]
SCANNER_ANGLES = [0, 1, 2, 3, 1, 2, 3, 1, 2, 3, 4]  # 1=30°, 2=45°, 3=60°, 4=90°

# ================================================================
# SPECIAL ITEMS
# ================================================================
SPECIAL_NAMES = [
    'Energy Miser', 'Comm-Link', 'Repair Kit', 'Scanner Lock',
    'Listener', 'Jammer', 'Launcher', 'Shield', 'Accelerator'
]
SPECIAL_COSTS = [250, 325, 375, 450, 500, 750, 800, 1450, 1975]

# Special item indices — tnkrec.h SI_*, the tr_spcl[] flag order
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

# Initial fuel = fuelCells * 10, batlset.c:100
#   curtnk->tr_reg[R_FUELLEVEL] = curtnk->tr_part[PART_FUEL] * 10
# FuelLevel range: 0 (empty) to 100 (full)

# ================================================================
# DIRECTION TABLES
# ================================================================
# 8 standard directions: 0=N, 1=NE, 2=E, 3=SE, 4=S, 5=SW, 6=W, 7=NW
# (commons.h DIR_N .. DIR_NW)
DIR_NAMES = ['N', 'NE', 'E', 'SE', 'S', 'SW', 'W', 'NW']

# SCANTBL.DAT direction rows are in the same clockwise order as
# DIR_NAMES (N, NE, E, SE, S, SW, W, NW) — verified by inspecting the
# raw deltas at every (angle=2, dir=0..7) entry. Note: the dirTab
# variable in Scripts/SCANTBL_DAT_reader.py mislabels these rows
# (it lists them as N, NW, W, SW, S, SE, E, NE) but that label table
# is only used for human display in the script and does not affect
# the binary semantics.
SCANTBL_DIR_MAP = (0, 1, 2, 3, 4, 5, 6, 7)
# operand.c:250-251 simdrow[] (0x32f06) and simdcol[] (0x32ef6): the row
# and column step per compass point (movshld.c setdest, fireops.c:301).
DIR_DY = [-1, -1, 0, 1, 1, 1, 0, -1]
DIR_DX = [0, 1, 1, 1, 0, -1, -1, -1]

# ================================================================
# SYSTEM VARIABLES
# ================================================================
# Layout taken from tnkrec.h's R_* register numbers (tr_reg[], the OCPL
# variables) — the slot-by-slot order matters because the p-code
# disassembler reads byte ``0x80 + N`` for ``N >= 0x30`` as
# ``SYSTEM_VARIABLES[N - 0x30]``; the C's own split is
# ``VAR_SYS`` (48) in operand.c:295-301 opval(). Earlier revisions had two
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
    0x27: 'ALLYCODE',       0x28: 'WINS',           0x29: 'XYDIST',
    0x2A: 'ENEMYHQX',       0x2B: 'ENEMYHQY',       0x2C: 'ENEMYHQDIST',
    0x2D: 'RANDOMNUM',      0x2E: 'COPYNUM',        0x2F: 'ALLYNUM',
    0x30: 'COPYX',          0x31: 'COPYY',          0x32: 'COPYDIST',
    0x33: 'COPYDIR',        0x34: 'COPYENEMYX',     0x35: 'COPYENEMYY',
    0x36: 'COPYENEMYDIST',  0x37: 'COPYENEMYDIR',   0x38: 'COPYCODE',
    0x39: 'ALLYHQX',        0x3A: 'ALLYHQY',        0x3B: 'LOCKEDSTATE',
    # 0x3B is tnkrec.h R_SCANLOCK. NSYSVAR is 59, so 0x00..0x3A are the
    # registers a program can NAME (txtres.c varword[]); from here up
    # they are the simulator's own state, written only by the engine.
    # They are in the same tr_reg[] file and this impl reaches them by
    # name only, like the C does.
    0x3C: 'SHIELDUP',       # R_SHIELDUP
    0x3D: 'ISDEAD',         # R_ISDEAD: DEAD_NO / DEAD_HIT / DEAD_GONE
    0x3E: 'GUNDIR',         # R_DRAWDIR
    0x3F: 'SCANMODE',       # R_SCANMODE: doscan()'s SK_* kind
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
# TILE CONSTANTS — tile.h's TR_* codes, written by hitfld()
# (usefuel.c:127-154) and tnkmove() (tnkmove.c:159-187)
# ================================================================
TILE_WATER_DEEP = 52         # 0x34 — what a destroyed bridge becomes (usefuel.c:145-147)
TILE_STUMPS = 80             # 0x50 — TR_STUMPS, a tree a tank crushed (tnkmove.c:168)
TILE_CRATER = 79             # 0x4f — TR_CRATER, hitfld's default (usefuel.c:150)
TILE_BLAST = 81              # 0x51 — TR_BLAST, wreck a destroyed tank leaves (explode.c)
TILE_HQ_PYRAMID = 83         # 0x53 — TR_HQ, a team's headquarters
TILE_DAMAGED_HQ = 84         # 0x54 — TR_HQRUIN (usefuel.c:138-143)

# status.h: passes without a move step or a shot that end a battle.
STALL_MAX = 5120
TILE_BRIDGE_NS = 90          # 0x5a — north-south bridge
TILE_BRIDGE_EW = 91          # 0x5b — east-west bridge

# ================================================================
# TANK SPRITE INDICES (in TANKS.TLB)
# ================================================================
# TANKS.TLB indices 24..43 are TNK_SHOT (tile.h) plus drwshot()'s pic:
# four banks of five shapes, the bank picked by the sub-pixel ``x & 3``
# and the shape by the shot kind and the step's parity
# (drwshot.c:59-67). They are NOT directional sprites. Our renderer
# can't do per-pixel projectile animation, so every visual event uses
# index 44 — TNK_BLAST, the non-directional explosion tnkfire.c:179
# draws at the target. Only this single index is referenced.
SPRITE_EXPLOSION = 44
