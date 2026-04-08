"""Shared scan-result table and commit helper.

Both scan walk paths (the simplified cone in :mod:`._cone` and the
SCANTBL.DAT-driven walker in :mod:`._scantbl`) call the same commit
function with the same ``(found, best_dist, found_y, found_x,
found_type)`` tuple. The result variable layout per scan kind is the
single source of truth for both ``do_scan``'s clear-at-start step and
``_commit_scan_result``'s write-on-find step, so they share this table.
"""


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
    state.idle_counter = 0
