"""Scanner sweep, scanner rotation, lock/unlock, and obstacle detection.

Mirrors SIM_tank_do_scan and the related opcodes in OMEGA.PRG.

When the active SimState carries a ``scan_table`` (loaded from
SCANTBL.DAT by GameData), ``do_scan`` walks the original game's
precomputed line-of-sight sweeps via :mod:`._scantbl`. Otherwise it
falls back to the simplified 5-wide cone in :mod:`._cone` — useful for
tests that don't bring up a full GameData.

This file holds the public dispatcher (``do_scan``), the opcode
handlers, and the scanner-lock encoding constants. The two scan walk
implementations live in their own private submodules so each can be
read/edited in isolation.
"""

from omega_sim.config import (
    DIR_DY, DIR_DX,
    OBJECT_TYPE_WATER,
    SPECIAL_SCANNER_LOCK,
)
from omega_sim.sim.opcodes._helpers import (
    burn_fuel, dirto, read_var_or_value,
)

from ._cone import _do_scan_cone
from ._scantbl import _do_scan_table
from ._walk import _SCAN_RESULT_VARS, _commit_scan_result


__all__ = [
    # Public dispatcher and constants
    'do_scan', 'LOCK_LOST_LOCK', 'LOCK_IS_ENEMY', 'LOCK_IS_OBJECT',
    # Scan opcodes
    'op_scan_for_enemy_tank', 'op_scan_for_closest_object',
    'op_scan_for_enemy_hq', 'op_scan_for_enemy_hq_xy',
    # Scanner rotation opcodes
    'op_rotate_scanner_left', 'op_rotate_scanner_right',
    'op_rotate_scanner_to', 'op_rotate_scanner_to_xy',
    'op_rotate_scanner_to_face_enemy', 'op_rotate_scanner_to_face_enemy_hq',
    'op_align_scanner_with_tank',
    # Scanner lock opcodes
    'op_lock_scanner', 'op_unlock_scanner',
    # Obstruction-detect opcodes
    'op_detect_obstruction_at_dir', 'op_detect_at_tank_dir',
    'op_detect_at_scanner_dir',
    # Re-exports for tests / cross-module callers
    '_commit_scan_result', '_SCAN_RESULT_VARS', '_detect',
]


# ================================================================
# CORE SCAN — top-level dispatcher
# ================================================================

def do_scan(state, tank, scan_mode):
    """Perform a scanner sweep.

    scan_mode: 'enemy_tank', 'closest_object', 'enemy_hq', or one of
    the obstacle-detect variants.

    Dispatches to the SCANTBL.DAT-driven sweep when the SimState was
    constructed with a scan_table; otherwise walks a simplified cone.
    """
    tank.needed_cycles = 8
    burn_fuel(tank, state)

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

def _turn_scanner(state, tank, new_dir):
    """Set SCANDIR with the canonical preconditions and fuel burn.

    Mirrors ``SIM_turn_scanner`` from OMEGA.PRG (decomp ~line 14050):

        neededCPUCycles = 16   # always set, even if the rotation fails
        if (WEAPDAMAGE < 100 && weapon != None && FUELLEVEL > 0):
            burn_fuel_cycle()
            SCANDIR = dir & 7

    The scanner is mounted on the gun in the OMEGA chassis, so it
    requires a functional WEAPON (not a functional scanner) to
    rotate. A destroyed weapon, no weapon, or empty fuel tank will
    silently leave SCANDIR unchanged but still pay the 16-cycle
    "attempted-rotation" cost. Used by every ROTATE/ALIGN SCANNER
    opcode below so the fuel + precondition logic isn't duplicated
    six times.
    """
    tank.needed_cycles = 16
    if (tank.get_var('WEAPDAMAGE') >= 100
            or tank.weapon == 0
            or tank.get_var('FUELLEVEL') <= 0):
        return
    burn_fuel(tank, state)
    tank.set_var('SCANDIR', new_dir & 7)


def op_rotate_scanner_left(state, tank):
    """0x15: Rotate scanner left N positions."""
    n = read_var_or_value(tank)
    _turn_scanner(state, tank, tank.get_var('SCANDIR') - n)


def op_rotate_scanner_right(state, tank):
    """0x16: Rotate scanner right N positions."""
    n = read_var_or_value(tank)
    _turn_scanner(state, tank, tank.get_var('SCANDIR') + n)


def op_rotate_scanner_to(state, tank):
    """0x17: Rotate scanner to specific direction."""
    direction = read_var_or_value(tank)
    _turn_scanner(state, tank, direction)


def op_rotate_scanner_to_xy(state, tank):
    """0x38: Rotate scanner to face X,Y coordinates."""
    x = read_var_or_value(tank)
    y = read_var_or_value(tank)
    d = dirto(tank.get_var('TANKY'), tank.get_var('TANKX'), y, x)
    _turn_scanner(state, tank, d)


def op_rotate_scanner_to_face_enemy(state, tank):
    """0x39: Rotate scanner to face last scanned enemy."""
    d = dirto(tank.get_var('TANKY'), tank.get_var('TANKX'),
                          tank.get_var('ENEMYY'), tank.get_var('ENEMYX'))
    _turn_scanner(state, tank, d)


def op_rotate_scanner_to_face_enemy_hq(state, tank):
    """Rotate scanner to face enemy HQ. Not in the canonical 108-opcode
    table; kept for callers that want the helper. Same fuel + cycle
    semantics as the other ROTATE SCANNER ops."""
    d = dirto(tank.get_var('TANKY'), tank.get_var('TANKX'),
                          tank.get_var('ENEMYHQY'), tank.get_var('ENEMYHQX'))
    _turn_scanner(state, tank, d)


def op_align_scanner_with_tank(state, tank):
    """0x50: Align scanner direction with tank direction."""
    _turn_scanner(state, tank, tank.get_var('TANKDIR'))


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
        # auto-tracker (scanner_lock_calculation in vm.py) to use.

    - SCANMODE = closest_object (1):
        if (OBJTYPE & 0x80) == 0:
            LOCKEDSTATE = OBJTYPE | LOST_LOCK
        else:
            LOCKEDSTATE = (OBJTYPE & 0x0F) | IS_OBJECT     (0x80)

    - Any other SCANMODE: returns without locking. The canonical
      explicitly excludes obstacle scans because LOCK piggybacks on
      the LAST scan kind (it has no operands of its own).
    """
    burn_fuel(tank, state)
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

    Mirrors SIM_OPCODE_19_UNLOCK from OMEGA.PRG (decomp ~line 15400):

        if (specialItems.ScannerLock):
            LOCKEDSTATE = 0
            neededCPUCycles = 5

    Requires the Scanner Lock special item — without it the lock
    cannot be cleared (matches the binary's gate). An earlier impl
    cleared LOCKEDSTATE unconditionally, which let tanks without
    Scanner Lock free-drop locks they shouldn't have been able to
    set in the first place.
    """
    if not tank.special_items[SPECIAL_SCANNER_LOCK]:
        return
    tank.set_var('LOCKEDSTATE', 0)
    tank.needed_cycles = 5


# ================================================================
# OBSTRUCTION DETECTION
# ================================================================

def _detect(state, tank, direction):
    """Probe up to 3 hectometers in ``direction`` for an obstruction.

    Mirrors the obstacle-mode branch of ``SIM_TankCmd_Scan`` in
    OMEGA.PRG: cycle cost 4, ``scanRange = 3``, one fuel cycle burned
    unconditionally. Notably, the canonical does NOT bail on
    ``SCANDAMAGE >= 100`` or ``FUELLEVEL == 0`` for obstacle scans —
    those checks live only inside the ``scanningMode < AT_XY`` branch.
    The MOS keeps working with a destroyed scanner and on an empty
    tank, matching the manual's "MOS is operational even when the
    Scanner is destroyed" rule.
    """
    tank.needed_cycles = 4
    burn_fuel(tank, state)
    tank_y = tank.get_var('TANKY')
    tank_x = tank.get_var('TANKX')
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
