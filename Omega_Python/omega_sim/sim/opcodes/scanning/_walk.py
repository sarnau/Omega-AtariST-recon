"""Shared scan-result table and commit helper.

Both scan walk paths (the simplified cone in :mod:`._cone` and the
SCANTBL.DAT-driven walker in :mod:`._scantbl`) call the same commit
function with the same ``(found, best_dist, found_y, found_x,
found_type)`` tuple. The result variable layout per scan kind is the
single source of truth for both ``do_scan``'s clear-at-start step and
``_commit_scan_result``'s write-on-find step, so they share this table.
"""

from omega_sim.config import OBJECT_TYPE_TREE
from omega_sim.sim.opcodes._helpers import calc_line_to_destination


def line_of_sight_clear(state, src_y, src_x, dst_y, dst_x):
    """Return True if the straight line src -> dst is unobstructed.

    Direct port of ``SIM_tank_check_line_of_sight`` (OMEGA.PRG at
    0x00028b90), reconstructed from the raw m68k because the Ghidra
    decompiler INVERTS this function's boolean result and its callers'
    branches. The asm semantics:

        cur = src
        loop:
            cur = step one tile toward dst   (calc_line_to_destination)
            if cur == dst:  return TRUE       # reached target = clear
            if tile(cur) is a tank:  return FALSE
            if type(tile(cur)) >= TREE: return FALSE

    The target tile itself is never treated as a blocker (reaching it
    returns clear before the obstacle test), so scanning to an enemy
    standing next to a tree still works. Intermediate tank tiles and
    any tile of type >= TREE (tree / HQ / building) block the line.

    ``battlefield.get_type`` already reports a tank-flagged tile as the
    cybertank type (>= TREE), so the explicit tank test is belt-and-
    suspenders that mirrors the binary's separate ``tile & 0x80`` check.
    """
    cur_y, cur_x = src_y, src_x
    for _ in range(64):
        new_y, new_x = calc_line_to_destination(
            src_y, src_x, cur_y, cur_x, dst_y, dst_x,
        )
        if (new_y, new_x) == (cur_y, cur_x):
            return True  # no further progress — treat as reached
        cur_y, cur_x = new_y, new_x
        if (cur_y, cur_x) == (dst_y, dst_x):
            return True  # reached the target tile: clear
        if state.battlefield.is_occupied_by_tank(cur_y, cur_x):
            return False
        if state.battlefield.get_type(cur_y, cur_x) >= OBJECT_TYPE_TREE:
            return False
    return True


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


def _commit_scan_result(state, tank, scan_mode, found, best_dist,
                        found_y, found_x, found_type):
    """Write scan results into the appropriate system variables.

    Drives every scan kind from the single ``_SCAN_RESULT_VARS`` table:
    each entry maps to ``(TYPE, DIST, Y, X)`` slot names. ``enemy_hq``
    has no TYPE slot (its tuple holds ``None`` there) so the type write
    is skipped for it. The found_type semantics depend on scan_mode:

    - enemy_tank: tank index | 0x80 (high bit indicates 'tank', mirrors
      SIM_tank_scan line 14074:
      ``varIndex2 = (char)tile + OBJECT_TYPE_LOST_LOCK``)
    - closest_object / obstacle_at_*: ``TILE_TO_TYPE[tile_index]``
    - enemy_hq: ignored (no TYPE field)
    """
    if not found:
        return
    result_vars = _SCAN_RESULT_VARS.get(scan_mode)
    if result_vars is None:
        return
    type_var, dist_var, y_var, x_var = result_vars
    tank.set_var(x_var, found_x)
    tank.set_var(y_var, found_y)
    tank.set_var(dist_var, best_dist)
    if type_var is not None:
        tank.set_var(type_var, found_type)
    # No stall-timer reset here: only dofire.c:89 and tnkmove.c:132
    # clear simstat.stalltm.
