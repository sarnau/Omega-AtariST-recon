"""Scanner sweep, scanner rotation, lock/unlock, and obstacle detection.

The sweep is doscan.c, ported in :mod:`._scantbl`; it always walks the
SCANTBL.DAT rays (the SimState's table, or the shipped copy in
:mod:`._scantbl_data`). The opcode handlers are scnfor.c (the three
SCAN FORs), fireops.c (the three DETECTs), rotscn.c/rotface.c/oprot.c
(ROTATE SCANNER), lokscan.c (LOCK) and trnface.c (UNLOCK).
"""

from omega_sim.config import SPECIAL_SCANNER_LOCK
from omega_sim.sim.opcodes._helpers import (
    CY_LOCK, FT_TANK, FT_WHO, LK_ENEMY, LK_OBJECT, R_ENEMYTYPE, R_OBJTYPE,
    R_OBSTACLETYPE, R_RANDOMNUM, SK_ENEMY, SK_HQ, SK_OBJECT, SK_OBSDIR,
    SK_OBSSCAN, SK_OBSTANK,
    burn_fuel, cansee, dirto, read_var_or_value,
)

from ._scantbl import doscan, scan_table, sweep
from ._walk import _SCAN_RESULT_VARS, line_of_sight_clear


__all__ = [
    # The sweep and constants
    'doscan', 'do_scan', 'sweep', 'scan_table',
    'LOCK_LOST_LOCK', 'LOCK_IS_ENEMY', 'LOCK_IS_OBJECT', 'LOCK_NOT_TANK',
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
    '_SCAN_RESULT_VARS', '_detect', 'line_of_sight_clear', 'cansee',
]


# ================================================================
# CORE SCAN
# ================================================================

# scan_mode name -> (what, lastreg), as scnfor.c and fireops.c call
# doscan().
_DOSCAN_ARGS = {
    'closest_object': (SK_OBJECT, R_OBJTYPE),
    'enemy_tank': (SK_ENEMY, R_ENEMYTYPE),
    'enemy_hq': (SK_HQ, R_RANDOMNUM),
    'obstacle_at_xy': (SK_OBSDIR, R_OBSTACLETYPE),
    'obstacle_at_tank_dir': (SK_OBSTANK, R_OBSTACLETYPE),
    'obstacle_at_scanner_dir': (SK_OBSSCAN, R_OBSTACLETYPE),
}


def do_scan(state, tank, scan_mode):
    """doscan() for a scan named the old way ('enemy_tank', ...).

    'obstacle_at_xy' reads its heading operand from the program, as
    DETECT OBSTRUCTION AT <dir> does.
    """
    what, lastreg = _DOSCAN_ARGS[scan_mode]
    doscan(state, tank, what, lastreg)


# ================================================================
# SCAN OPCODES
# ================================================================

def op_scan_for_enemy_tank(state, tank):
    """OP_SCANENEMY (58) -- scnfor.c scnenm()."""
    doscan(state, tank, SK_ENEMY, R_ENEMYTYPE)


def op_scan_for_closest_object(state, tank):
    """OP_SCANOBJ (20) -- scnfor.c scnobj()."""
    doscan(state, tank, SK_OBJECT, R_OBJTYPE)


def op_scan_for_enemy_hq(state, tank):
    """OP_SCANEHQ (13) -- scnfor.c scnehq(): doscan(SK_HQ, R_RANDOMNUM)."""
    doscan(state, tank, SK_HQ, R_RANDOMNUM)


def op_scan_for_enemy_hq_xy(state, tank):
    """Not an opcode; the same as SCAN FOR ENEMY HQ."""
    op_scan_for_enemy_hq(state, tank)


# ================================================================
# SCANNER ROTATION
# ================================================================

def _turn_scanner(state, tank, new_dir):
    """Set SCANDIR with the canonical preconditions and fuel burn.

    ``oprot()`` (oprot.c:120-132):

        tr_wait = CY_ROTATE;            /* 16, always, even on refusal */
        if (tr_reg[R_WEAPDAMAGE] < DMG_MAX && tr_part[PART_WEAPON]
            && tr_reg[R_FUELLEVEL]) {
            dir &= DIR_MASK;
            usefuel();
            tnkrot(simcur, dir);
            tr_reg[R_SCANDIR] = dir;
        }

    What oprot swings is the turret, which carries the gun, so it
    gates on the WEAPON and not on the scanner: a destroyed weapon, no
    weapon, or an empty fuel tank silently leaves SCANDIR unchanged
    but still pays the 16-cycle "attempted-rotation" cost. Used by
    every ROTATE/ALIGN SCANNER opcode below so the fuel + precondition
    logic isn't duplicated six times.
    """
    tank.needed_cycles = 16
    if (tank.get_var('WEAPDAMAGE') >= 100
            or tank.weapon == 0
            or tank.get_var('FUELLEVEL') <= 0):
        return
    new_dir &= 7
    burn_fuel(tank, state)
    # tnkrot.c ends with INVSet(tank, R_DRAWDIR, dir).
    tank.set_var('GUNDIR', new_dir)
    tank.set_var('SCANDIR', new_dir)


def op_rotate_scanner_left(state, tank):
    """Opcode 21: Rotate scanner left N positions."""
    n = read_var_or_value(tank)
    _turn_scanner(state, tank, tank.get_var('SCANDIR') - n)


def op_rotate_scanner_right(state, tank):
    """Opcode 22: Rotate scanner right N positions."""
    n = read_var_or_value(tank)
    _turn_scanner(state, tank, tank.get_var('SCANDIR') + n)


def op_rotate_scanner_to(state, tank):
    """Opcode 23: Rotate scanner to specific direction."""
    direction = read_var_or_value(tank)
    _turn_scanner(state, tank, direction)


def op_rotate_scanner_to_xy(state, tank):
    """Opcode 56: Rotate scanner to face X,Y coordinates."""
    x = read_var_or_value(tank)
    y = read_var_or_value(tank)
    d = dirto(tank.get_var('TANKY'), tank.get_var('TANKX'), y, x)
    _turn_scanner(state, tank, d)


def op_rotate_scanner_to_face_enemy(state, tank):
    """Opcode 57: Rotate scanner to face last scanned enemy."""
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
    """Opcode 80: Align scanner direction with tank direction."""
    _turn_scanner(state, tank, tank.get_var('TANKDIR'))


# ================================================================
# SCANNER LOCK
# ================================================================

# R_SCANLOCK encoding (tnkrec.h, lokscan.c):
#   0                    no lock
#   tank | LK_OBJECT     a tank found by SCAN FOR OBJECT (0x10..0x1F)
#   tank | LK_ENEMY      a tank found by SCAN FOR ENEMY  (0x20..0x2F)
#   type | FT_TANK       anything that is not a tank     (0x80..)
# scnlock() (vm.scanner_lock_calculation) follows the two tank forms and
# drops the last.
LOCK_IS_OBJECT = LK_OBJECT
LOCK_IS_ENEMY = LK_ENEMY
LOCK_NOT_TANK = FT_TANK
LOCK_LOST_LOCK = FT_TANK      # old name


def op_lock_scanner(state, tank):
    """Opcode 24: LOCK SCANNER -- lokscan.c.

        usefuel();
        if (tr_spcl[SI_LOCK] && SCANDAMAGE != DMG_MAX
            && WEAPDAMAGE != DMG_MAX) {
            switch (R_SCANMODE) {
            case SK_OBJECT: lock = R_OBJTYPE;   ... LK_OBJECT
            case SK_ENEMY:  lock = R_ENEMYTYPE; ... LK_ENEMY
            default: return;
            }
            -- a zero type returns; FT_TANK | n becomes n | LK_*,
            -- any other type becomes type | FT_TANK
            R_SCANLOCK = lock;
            tr_wait = CY_LOCK;
        }
    """
    burn_fuel(tank, state)
    if not tank.special_items[SPECIAL_SCANNER_LOCK]:
        return
    if tank.get_var('SCANDAMAGE') == 100 or tank.get_var('WEAPDAMAGE') == 100:
        return
    scan_mode = tank.get_var('SCANMODE')
    if scan_mode == SK_OBJECT:
        lock, kind = tank.get_var('OBJTYPE'), LK_OBJECT
    elif scan_mode == SK_ENEMY:
        lock, kind = tank.get_var('ENEMYTYPE'), LK_ENEMY
    else:
        return
    if lock == 0:
        return
    if lock & FT_TANK:
        lock = (lock & FT_WHO) | kind
    else:
        lock = lock | FT_TANK
    tank.set_var('LOCKEDSTATE', lock)
    tank.needed_cycles = CY_LOCK


def op_unlock_scanner(state, tank):
    """Opcode 25: Unlock scanner.

    unlscn() (trnface.c:106-112):

        if (tr_spcl[SI_LOCK]) {
            tr_reg[R_SCANLOCK] = 0;
            tr_wait = CY_LOCK;          /* 5 */
        }

    Requires the Scanner Lock special item — without it the lock
    cannot be cleared. An earlier impl
    cleared LOCKEDSTATE unconditionally, which let tanks without
    Scanner Lock free-drop locks they shouldn't have been able to
    set in the first place.
    """
    if not tank.special_items[SPECIAL_SCANNER_LOCK]:
        return
    tank.set_var('LOCKEDSTATE', 0)
    tank.needed_cycles = CY_LOCK


# ================================================================
# OBSTRUCTION DETECTION
# ================================================================

def _detect(state, tank, direction):
    """DETECT OBSTRUCTION AT ``direction``: doscan(SK_OBSDIR, ...).

    The heading is given here instead of read from the program.
    """
    doscan(state, tank, SK_OBSDIR, R_OBSTACLETYPE, direction=direction)


def op_detect_obstruction_at_dir(state, tank):
    """OP_DETECTDIR (10) -- fireops.c detobs()."""
    doscan(state, tank, SK_OBSDIR, R_OBSTACLETYPE)


def op_detect_at_tank_dir(state, tank):
    """OP_DETECTTANKDIR (36) -- fireops.c dettnk()."""
    doscan(state, tank, SK_OBSTANK, R_OBSTACLETYPE)


def op_detect_at_scanner_dir(state, tank):
    """OP_DETECTSCANDIR (37) -- fireops.c detscn()."""
    doscan(state, tank, SK_OBSSCAN, R_OBSTACLETYPE)
