"""Scanner sweep, scanner rotation, lock/unlock, and obstacle detection.

Mirrors SIM_tank_do_scan and the related opcodes in OMEGA.PRG.
The 5-angle/8-direction SCANTBL.DAT lookup is not yet wired in; this
implementation walks a simple 5-wide cone in scanner direction. The
HQ and closest-object branches were ``pass`` stubs in the previous
revision and are now populated.
"""

from omega_sim.config import (
    DIR_DY, DIR_DX,
    OBJECT_TYPE_NONE, OBJECT_TYPE_TREE, OBJECT_TYPE_WATER,
    OBJECT_TYPE_HOUSES_HQ,
    SPECIAL_SCANNER_LOCK,
    TILE_HQ_PYRAMID, TILE_DAMAGED_HQ,
)
from omega_sim.sim.opcodes._helpers import (
    burn_fuel, calc_direction_to, read_var_or_value,
)


# ================================================================
# CORE SCAN
# ================================================================

def do_scan(state, tank, scan_mode):
    """Perform a scanner sweep.

    scan_mode: 'enemy_tank', 'closest_object', 'enemy_hq'

    Walks a cone (5 angle slots wide) extending from the tank in the
    scanner direction up to ``SCANRANGE`` hectometers. Line of sight
    is blocked by anything classified as TREE or larger.
    """
    tank.needed_cycles = 8
    burn_fuel(tank)

    if tank.get_var('SCANDAMAGE') >= 100 or tank.scanner == 0:
        return
    if tank.get_var('FUELLEVEL') <= 0:
        return

    scan_range = tank.get_var('SCANRANGE')
    if tank.shield_up:
        scan_range //= 2

    scan_dir = tank.get_var('SCANDIR')
    tank_y = tank.get_var('TANKY')
    tank_x = tank.get_var('TANKX')

    best_dist = 999
    found_y, found_x = 0, 0
    found_type = 0
    found = False

    # Track LOS blockers per angle so we don't see past them.
    blocked_at = {}  # angle_offset -> distance at which the cone was blocked

    for dist in range(1, scan_range + 1):
        for angle_offset in range(-2, 3):
            if blocked_at.get(angle_offset, 999) <= dist:
                continue

            check_dir = (scan_dir + angle_offset) % 8
            cy = tank_y + DIR_DY[check_dir] * dist
            cx = tank_x + DIR_DX[check_dir] * dist

            if not (0 <= cy < 64 and 0 <= cx < 64):
                blocked_at[angle_offset] = dist
                continue

            tile_index = state.battlefield.get_tile_index(cy, cx)
            tile_type = state.battlefield.get_type(cy, cx)
            occupied = state.battlefield.is_occupied_by_tank(cy, cx)

            # ENEMY TANK detection (only mode that uses tank flag)
            if scan_mode == 'enemy_tank' and occupied:
                enemy_idx = state.find_tank_at(cy, cx)
                if (enemy_idx >= 0
                        and enemy_idx < len(state.tanks)
                        and state.tanks[enemy_idx].team != tank.team):
                    if dist < best_dist:
                        best_dist = dist
                        found_y, found_x = cy, cx
                        found = True
                # Tanks always block further LOS in this cone slot
                blocked_at[angle_offset] = dist
                continue

            # CLOSEST OBJECT detection: any non-empty terrain tile
            if scan_mode == 'closest_object' and tile_type != OBJECT_TYPE_NONE:
                if dist < best_dist:
                    best_dist = dist
                    found_y, found_x = cy, cx
                    found_type = tile_type
                    found = True
                blocked_at[angle_offset] = dist
                continue

            # ENEMY HQ detection: HQ pyramid tiles owned by an enemy team.
            # HQ ownership is assigned by SimState._assign_hq_ownership()
            # at spawn time based on nearest-tank proximity. Unowned HQs
            # (e.g. on a map with no tanks near them) are treated as
            # enemy so neutral HQs still become valid targets.
            #
            # Friendly HQs on the line do NOT block LOS (the tank's
            # own base is transparent to its enemy-HQ scanner). Enemy
            # HQs do block LOS once recorded — you don't look past an
            # enemy HQ you've already found.
            if scan_mode == 'enemy_hq' and tile_index in (TILE_HQ_PYRAMID, TILE_DAMAGED_HQ):
                owner = state.hq_team_at(cy, cx)
                if owner != tank.team:
                    if dist < best_dist:
                        best_dist = dist
                        found_y, found_x = cy, cx
                        found = True
                    blocked_at[angle_offset] = dist
                continue

            # LOS blocker (tree/building/HQ/tank) for any other scan
            if tile_type >= OBJECT_TYPE_TREE:
                blocked_at[angle_offset] = dist

    # Write results into the appropriate system variables
    if found:
        if scan_mode == 'enemy_tank':
            tank.set_var('ENEMYX', found_x)
            tank.set_var('ENEMYY', found_y)
            tank.set_var('ENEMYDIST', best_dist)
        elif scan_mode == 'closest_object':
            tank.set_var('OBJX', found_x)
            tank.set_var('OBJY', found_y)
            tank.set_var('OBJDIST', best_dist)
            tank.set_var('OBJTYPE', found_type)
        elif scan_mode == 'enemy_hq':
            tank.set_var('ENEMYHQX', found_x)
            tank.set_var('ENEMYHQY', found_y)
            tank.set_var('ENEMYHQDIST', best_dist)
        state.idle_counter = 0


# ================================================================
# SCAN OPCODES
# ================================================================

def op_scan_for_enemy_tank(state, tank):
    """0x06: Scan for enemy tank."""
    do_scan(state, tank, 'enemy_tank')


def op_scan_for_closest_object(state, tank):
    """0x07: Scan for closest object."""
    do_scan(state, tank, 'closest_object')


def op_scan_for_enemy_hq(state, tank):
    """0x0D: Scan for enemy headquarters."""
    do_scan(state, tank, 'enemy_hq')


def op_scan_for_enemy_hq_xy(state, tank):
    """0x6B: Scan for enemy HQ at specific coordinates."""
    do_scan(state, tank, 'enemy_hq')


# ================================================================
# SCANNER ROTATION
# ================================================================

def op_rotate_scanner_left(state, tank):
    """0x08: Rotate scanner left N positions."""
    n = read_var_or_value(tank)
    tank.set_var('SCANDIR', (tank.get_var('SCANDIR') - n) % 8)
    tank.needed_cycles = 16


def op_rotate_scanner_right(state, tank):
    """0x18: Rotate scanner right N positions."""
    n = read_var_or_value(tank)
    tank.set_var('SCANDIR', (tank.get_var('SCANDIR') + n) % 8)
    tank.needed_cycles = 16


def op_rotate_scanner_to(state, tank):
    """0x17: Rotate scanner to specific direction."""
    direction = read_var_or_value(tank)
    tank.set_var('SCANDIR', direction % 8)
    tank.needed_cycles = 16


def op_rotate_scanner_to_xy(state, tank):
    """0x38: Rotate scanner to face X,Y coordinates."""
    x = read_var_or_value(tank)
    y = read_var_or_value(tank)
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'), y, x)
    tank.set_var('SCANDIR', d)
    tank.needed_cycles = 16


def op_rotate_scanner_to_face_enemy(state, tank):
    """0x39: Rotate scanner to face last scanned enemy."""
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'),
                          tank.get_var('ENEMYY'), tank.get_var('ENEMYX'))
    tank.set_var('SCANDIR', d)
    tank.needed_cycles = 16


def op_rotate_scanner_to_face_enemy_hq(state, tank):
    """0x3A: Rotate scanner to face enemy HQ."""
    d = calc_direction_to(tank.get_var('TANKY'), tank.get_var('TANKX'),
                          tank.get_var('ENEMYHQY'), tank.get_var('ENEMYHQX'))
    tank.set_var('SCANDIR', d)
    tank.needed_cycles = 16


def op_align_scanner_with_tank(state, tank):
    """0x2D: Align scanner direction with tank direction."""
    tank.set_var('SCANDIR', tank.get_var('TANKDIR'))
    tank.needed_cycles = 16


# ================================================================
# SCANNER LOCK
# ================================================================

def op_lock_scanner(state, tank):
    """0x23: Lock scanner on target."""
    if tank.special_items[SPECIAL_SCANNER_LOCK]:
        tank.set_var('LOCKEDSTATE', 1)
    tank.needed_cycles = 5


def op_unlock_scanner(state, tank):
    """0x63: Unlock scanner."""
    tank.set_var('LOCKEDSTATE', 0)
    tank.needed_cycles = 5


# ================================================================
# OBSTRUCTION DETECTION
# ================================================================

def _detect(state, tank, direction):
    """Probe up to 4 hectometers in ``direction`` for an obstruction."""
    tank_y = tank.get_var('TANKY')
    tank_x = tank.get_var('TANKX')
    tank.needed_cycles = 4
    for dist in range(1, 4):
        cy = tank_y + DIR_DY[direction % 8] * dist
        cx = tank_x + DIR_DX[direction % 8] * dist
        if not (0 <= cy < 64 and 0 <= cx < 64):
            break
        tile_type = state.battlefield.get_type(cy, cx)
        if tile_type >= OBJECT_TYPE_WATER or state.battlefield.is_occupied_by_tank(cy, cx):
            tank.set_var('OBSTACLEX', cx)
            tank.set_var('OBSTACLEY', cy)
            tank.set_var('OBSTACLEDIST', dist)
            tank.set_var('OBSTACLETYPE', tile_type)
            return
    tank.set_var('OBSTACLEDIST', 0)
    tank.set_var('OBSTACLETYPE', 0)


def op_detect_obstruction_at_dir(state, tank):
    """0x1F: Detect obstruction at a given direction."""
    direction = read_var_or_value(tank)
    _detect(state, tank, direction)


def op_detect_at_tank_dir(state, tank):
    """0x20: Detect obstruction at tank direction."""
    _detect(state, tank, tank.get_var('TANKDIR'))


def op_detect_at_scanner_dir(state, tank):
    """0x62: Detect obstruction at scanner direction."""
    _detect(state, tank, tank.get_var('SCANDIR'))
