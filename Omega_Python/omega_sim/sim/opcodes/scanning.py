"""Scanner sweep, scanner rotation, lock/unlock, and obstacle detection.

Mirrors SIM_tank_do_scan and the related opcodes in OMEGA.PRG.

When the active SimState carries a ``scan_table`` (loaded from
SCANTBL.DAT by GameData), ``do_scan`` walks the original game's
precomputed line-of-sight sweeps. Otherwise it falls back to a
simplified 5-wide cone — useful for tests that don't bring up a
full GameData.
"""

from omega_sim.config import (
    BATTLEFIELD_SIZE,
    DIR_DY, DIR_DX,
    OBJECT_TYPE_CRATER, OBJECT_TYPE_NONE, OBJECT_TYPE_TREE,
    OBJECT_TYPE_WATER, OBJECT_TYPE_HOUSES_HQ,
    SCANTBL_DIR_MAP,
    SPECIAL_SCANNER_LOCK,
    TILE_HQ_PYRAMID, TILE_DAMAGED_HQ,
)
from omega_sim.sim.opcodes._helpers import (
    burn_fuel, calc_direction_to, read_var_or_value,
)


# ================================================================
# CORE SCAN
# ================================================================

# Mapping of scan_mode -> (TYPE, DIST, Y, X) variable names. Each
# scan kind writes its result into a quartet of variables that are
# zeroed at the start of every scan call so a no-find leaves them
# all 0. The TYPE variable is what op_if_*_found / op_if_*_not_found
# check (NOT the DIST var). Verified against the canonical
# SIM_tank_scan in OMEGA.PRG (decomp line 13957-13961).
_SCAN_RESULT_VARS = {
    'enemy_tank': ('ENEMYTYPE', 'ENEMYDIST', 'ENEMYY', 'ENEMYX'),
    'closest_object': ('OBJTYPE', 'OBJDIST', 'OBJY', 'OBJX'),
    'enemy_hq': (None, 'ENEMYHQDIST', 'ENEMYHQY', 'ENEMYHQX'),
    'obstacle_at_xy': ('OBSTACLETYPE', 'OBSTACLEDIST', 'OBSTACLEY', 'OBSTACLEX'),
    'obstacle_at_tank_dir': ('OBSTACLETYPE', 'OBSTACLEDIST', 'OBSTACLEY', 'OBSTACLEX'),
    'obstacle_at_scanner_dir': ('OBSTACLETYPE', 'OBSTACLEDIST', 'OBSTACLEY', 'OBSTACLEX'),
}


def do_scan(state, tank, scan_mode):
    """Perform a scanner sweep.

    scan_mode: 'enemy_tank', 'closest_object', 'enemy_hq', or one of
    the obstacle-detect variants.

    Dispatches to the SCANTBL.DAT-driven sweep when the SimState was
    constructed with a scan_table; otherwise walks a simplified cone.
    """
    tank.needed_cycles = 8
    burn_fuel(tank)

    # Track the active scan mode in SCANMODE so the rest of the VM and
    # the renderer can introspect what kind of scan was last issued.
    # Mirrors line 13948 of SIM_tank_scan in OMEGA.PRG.
    _SCANMODE_NUMERIC = {
        'enemy_tank': 0,
        'closest_object': 1,
        'enemy_hq': 2,
        'obstacle_at_xy': 3,
        'obstacle_at_tank_dir': 4,
        'obstacle_at_scanner_dir': 5,
    }
    mode_num = _SCANMODE_NUMERIC.get(scan_mode, 0)
    tank.set_var('SCANMODE', mode_num)

    # The canonical SIM_tank_scan (decomp line 13950) clears LOCKEDSTATE
    # at the start of every "real" scan (mode < AT_XY = 3 — that is,
    # enemy_tank, closest_object, enemy_hq) but NOT for the obstacle
    # detection variants. Issuing a fresh scan logically invalidates
    # any prior lock-on, since the lock targeted the *previous* scan
    # result. Without this, a tank that was locked onto an enemy that
    # later moved out of LOS would never re-lock, because LOCKEDSTATE
    # stayed pointing at the stale target index.
    if mode_num < 3:
        tank.set_var('LOCKEDSTATE', 0)

    # Zero result vars at scan start so a no-find leaves them at 0.
    # ENEMY_HQ does NOT zero its TYPE slot — it has none — but does
    # zero DIST/Y/X. Mirrors lines 13957-13961 of SIM_tank_scan.
    result_vars = _SCAN_RESULT_VARS.get(scan_mode)
    if result_vars:
        type_var, dist_var, y_var, x_var = result_vars
        if type_var is not None and scan_mode != 'enemy_hq':
            tank.set_var(type_var, 0)
        tank.set_var(dist_var, 0)
        tank.set_var(y_var, 0)
        tank.set_var(x_var, 0)

    if tank.get_var('SCANDAMAGE') >= 100 or tank.scanner == 0:
        return
    if tank.get_var('FUELLEVEL') <= 0:
        return

    if state.scan_table is not None:
        _do_scan_table(state, tank, scan_mode)
    else:
        _do_scan_cone(state, tank, scan_mode)


def _do_scan_cone(state, tank, scan_mode):
    """Simplified 5-wide cone fallback (used when SCANTBL is unavailable)."""
    scan_range = tank.get_var('SCANRANGE')
    if tank.shield_up:
        scan_range //= 2

    scan_dir = tank.get_var('SCANDIR')

    # Diagonal directions get double range — verified against
    # SIM_tank_scan in OMEGA.PRG (decomp line 13983):
    #   if ((scanDir & 1) != 0) scanningRange = scanningRange << 1;
    if scan_dir & 1:
        scan_range *= 2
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
                        # ENEMYTYPE = tank index | 0x80, mirrors
                        # SIM_tank_scan line 14074:
                        # varIndex2 = (char)tile + OBJECT_TYPE_LOST_LOCK
                        found_type = enemy_idx | 0x80
                        found = True
                # Tanks always block further LOS in this cone slot
                blocked_at[angle_offset] = dist
                continue

            # CLOSEST OBJECT detection: only CRATER+ tiles count.
            # Mirrors SIM_tank_scan (decomp line 14036):
            # ``OBJECT_TYPE_CRATER - 1 < type``. Road/grass and water
            # are NOT "objects" — they're just terrain — so a closest-
            # object scan over an empty plain returns nothing, which is
            # what scripts like PANDA's "find a tree to hide behind"
            # rely on. The earlier ``!= NONE`` check pulled in roads.
            if scan_mode == 'closest_object' and tile_type >= OBJECT_TYPE_CRATER:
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

    _commit_scan_result(state, tank, scan_mode, found, best_dist,
                        found_y, found_x, found_type)


# ================================================================
# SCANTBL.DAT-DRIVEN SCAN
# ================================================================

def _commit_scan_result(state, tank, scan_mode, found, best_dist,
                        found_y, found_x, found_type):
    """Write scan results into the appropriate system variables.

    The found_type semantics depend on scan_mode:
    - enemy_tank: tank index | 0x80 (high bit indicates 'tank',
      mirrors SIM_tank_scan line 14074:
      ``varIndex2 = (char)tile + OBJECT_TYPE_LOST_LOCK``)
    - closest_object: TILE_TO_TYPE[tile_index] (e.g. WATER, TREE,
      BUILDING)
    - enemy_hq: not stored (no TYPE field for HQ)
    - obstacle_at_*: TILE_TO_TYPE[tile_index]
    """
    if not found:
        return
    if scan_mode == 'enemy_tank':
        tank.set_var('ENEMYX', found_x)
        tank.set_var('ENEMYY', found_y)
        tank.set_var('ENEMYDIST', best_dist)
        tank.set_var('ENEMYTYPE', found_type)
    elif scan_mode == 'closest_object':
        tank.set_var('OBJX', found_x)
        tank.set_var('OBJY', found_y)
        tank.set_var('OBJDIST', best_dist)
        tank.set_var('OBJTYPE', found_type)
    elif scan_mode == 'enemy_hq':
        tank.set_var('ENEMYHQX', found_x)
        tank.set_var('ENEMYHQY', found_y)
        tank.set_var('ENEMYHQDIST', best_dist)
    elif scan_mode in ('obstacle_at_xy', 'obstacle_at_tank_dir',
                       'obstacle_at_scanner_dir'):
        tank.set_var('OBSTACLEX', found_x)
        tank.set_var('OBSTACLEY', found_y)
        tank.set_var('OBSTACLEDIST', best_dist)
        tank.set_var('OBSTACLETYPE', found_type)
    state.idle_counter = 0


def _scantbl_tiles_in_step(left_y, left_x, right_y, right_x):
    """Yield all tiles between (left) and (right) at one scan step.

    Mirrors the inner walk loop in SIM_scan_walk_table from the binary:
    starts at the left edge, advances y toward right_y and x toward
    right_x one tile per iteration, yielding each (y, x) along the way.
    """
    yield left_y, left_x
    y, x = left_y, left_x
    while True:
        if y < right_y:
            y += 1
        elif right_y < y:
            y -= 1
        if x < right_x:
            x += 1
        elif right_x < x:
            x -= 1
        yield y, x
        if y == right_y and x == right_x:
            return


def _do_scan_table(state, tank, scan_mode):
    """Walk a precomputed scan path from SCANTBL.DAT."""
    angle = tank.get_var('SCANANGLE')
    if angle < 0 or angle > 4:
        # Out of range — treat as the simplified cone fallback.
        return _do_scan_cone(state, tank, scan_mode)

    direction = tank.get_var('SCANDIR') % 8
    scantbl_dir = SCANTBL_DIR_MAP[direction]

    scan_range = tank.get_var('SCANRANGE')
    if tank.shield_up:
        scan_range //= 2
    # Diagonal directions get double range — see _do_scan_cone above
    # for the original-source citation.
    if direction & 1:
        scan_range *= 2
    if scan_range <= 0:
        return

    offsets, data = state.scan_table
    start_offset = offsets[angle * 8 + scantbl_dir]

    tank_y = tank.get_var('TANKY')
    tank_x = tank.get_var('TANKX')

    left_y = tank_y
    left_x = tank_x
    right_y = tank_y
    right_x = tank_x
    pos = start_offset

    best_dist = 999
    found = False
    found_y = found_x = 0
    found_type = 0

    max_y = BATTLEFIELD_SIZE - 1
    max_x = BATTLEFIELD_SIZE - 1

    for step in range(1, scan_range + 1):
        # JUMP marker: pattern restarts at start_offset + (byte & 0x0F)
        if pos < len(data) and (data[pos] & 0xF0) == 0x80:
            pos = start_offset + (data[pos] & 0x0F)
        if pos + 4 > len(data):
            break

        left_y += data[pos]
        left_x += data[pos + 1]
        right_y += data[pos + 2]
        right_x += data[pos + 3]
        pos += 4

        # Clip to battlefield (matches SIM_clip_to_battlefield from
        # Scripts/SCANTBL_DAT_reader.py).
        left_y = max(0, min(max_y, left_y))
        left_x = max(0, min(max_x, left_x))
        right_y = max(0, min(max_y, right_y))
        right_x = max(0, min(max_x, right_x))

        # Walk every tile inside the cone slab at this step. The
        # canonical SIM_tank_scan (decomp lines 14051-14054) reports
        # the *actual Chebyshev distance* from the tank to the found
        # tile, not the loop step counter — at the widest scan angles
        # a single step can cover tiles 1..N hectometers away from the
        # tank, so step != distance.
        for cy, cx in _scantbl_tiles_in_step(left_y, left_x, right_y, right_x):
            tile_index = state.battlefield.get_tile_index(cy, cx)
            tile_type = state.battlefield.get_type(cy, cx)
            cheby = max(abs(cy - tank_y), abs(cx - tank_x))

            if scan_mode == 'enemy_tank':
                if state.battlefield.is_occupied_by_tank(cy, cx):
                    enemy_idx = state.find_tank_at(cy, cx)
                    if (enemy_idx >= 0
                            and enemy_idx < len(state.tanks)
                            and state.tanks[enemy_idx].team != tank.team):
                        if cheby < best_dist:
                            best_dist = cheby
                            found_y, found_x = cy, cx
                            # ENEMYTYPE = enemy_idx | 0x80
                            found_type = enemy_idx | 0x80
                            found = True
            elif scan_mode == 'closest_object':
                # Mirrors SIM_tank_scan decomp line 14036:
                # ``OBJECT_TYPE_CRATER - 1 < type`` — see _do_scan_cone
                # for the full citation.
                if tile_type >= OBJECT_TYPE_CRATER:
                    if cheby < best_dist:
                        best_dist = cheby
                        found_y, found_x = cy, cx
                        found_type = tile_type
                        found = True
            elif scan_mode == 'enemy_hq':
                if tile_index in (TILE_HQ_PYRAMID, TILE_DAMAGED_HQ):
                    owner = state.hq_team_at(cy, cx)
                    if owner != tank.team and cheby < best_dist:
                        best_dist = cheby
                        found_y, found_x = cy, cx
                        found = True

        # Found at this step → done (later steps are farther away).
        if found:
            break

        # Stop if both edges have walked off the same side of the map.
        if (left_y == 0 and right_y == 0) or \
           (left_x == 0 and right_x == 0) or \
           (left_y == max_y and right_y == max_y) or \
           (left_x == max_x and right_x == max_x):
            break

    _commit_scan_result(state, tank, scan_mode, found, best_dist,
                        found_y, found_x, found_type)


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

# LOCKEDSTATE encoding (mirrors OBJECT_TYPE constants in OMEGA.PRG):
#   0x00         = no lock
#   0x10..0x1F   = lock that lost sight (LOST_LOCK marker, bit 4)
#   0x20..0x2F   = enemy tank lock; low nibble = target tank index
#   0x80..0x8F   = closest-object lock; low nibble = object tile type
# SIM_tank_scanner_calculation walks (state >> 4) == 2 to detect the
# enemy-tank case so it can read the target tank's CURRENT position
# each tick.
LOCK_LOST_LOCK = 0x10
LOCK_IS_ENEMY  = 0x20
LOCK_IS_OBJECT = 0x80


def op_lock_scanner(state, tank):
    """0x18: Lock scanner on target.

    Mirrors SIM_OPCODE_18_LOCK from OMEGA.PRG (decomp line 15301).
    Requires the ScannerLock special item, a working scanner and a
    working weapon. Encoding depends on what was last scanned:

    - SCANMODE = enemy_tank (0):
        if (ENEMYTYPE & 0x80) == 0:  # high bit clear → "lost"
            LOCKEDSTATE = ENEMYTYPE | LOST_LOCK    (0x10)
        else:
            LOCKEDSTATE = (ENEMYTYPE & 0x0F) | IS_ENEMY    (0x20)
        # ENEMYTYPE for our scans is ``enemy_idx | 0x80``, so the
        # else branch fires and stores ``enemy_idx | 0x20``. The
        # low nibble holds the target tank index for the per-tick
        # auto-tracker (_scanner_lock_calculation in vm.py) to use.

    - SCANMODE = closest_object (1):
        if (OBJTYPE & 0x80) == 0:
            LOCKEDSTATE = OBJTYPE | LOST_LOCK
        else:
            LOCKEDSTATE = (OBJTYPE & 0x0F) | IS_OBJECT     (0x80)

    - Any other SCANMODE: returns without locking. The canonical
      explicitly excludes obstacle scans because LOCK piggybacks on
      the LAST scan kind (it has no operands of its own).
    """
    from omega_sim.sim.opcodes._helpers import burn_fuel
    burn_fuel(tank)
    if not tank.special_items[SPECIAL_SCANNER_LOCK]:
        return
    if tank.get_var('SCANDAMAGE') >= 100:
        return
    if tank.get_var('WEAPDAMAGE') >= 100:
        return

    scan_mode = tank.get_var('SCANMODE')
    if scan_mode == 1:  # closest_object
        type_val = tank.get_var('OBJTYPE')
        if type_val == 0:
            return
        if (type_val & 0x80) == 0:
            locked = (type_val | LOCK_LOST_LOCK) & 0xFF
        else:
            locked = (type_val & 0x0F) | LOCK_IS_OBJECT
    elif scan_mode == 0:  # enemy_tank
        type_val = tank.get_var('ENEMYTYPE')
        if type_val == 0:
            return
        if (type_val & 0x80) == 0:
            locked = (type_val | LOCK_LOST_LOCK) & 0xFF
        else:
            locked = (type_val & 0x0F) | LOCK_IS_ENEMY
    else:
        return

    tank.set_var('LOCKEDSTATE', locked)
    tank.needed_cycles = 5


def op_unlock_scanner(state, tank):
    """0x19: Unlock scanner.

    Mirrors SIM_OPCODE_19_UNLOCK from OMEGA.PRG. Just clears
    LOCKEDSTATE; no LOST_LOCK bookkeeping.
    """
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
