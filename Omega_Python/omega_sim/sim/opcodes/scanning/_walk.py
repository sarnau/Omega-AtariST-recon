"""Scan-result register names and the line-of-sight test.

Kept for callers that name the scan answers by kind; the sweep itself
is :mod:`._scantbl`.
"""

from omega_sim.sim.opcodes._helpers import cansee


def line_of_sight_clear(state, src_y, src_x, dst_y, dst_x):
    """cansee.c cansee(): the line from src to dst is clear."""
    return cansee(state, src_y, src_x, dst_y, dst_x)


# scan_mode -> (TYPE, DIST, Y, X): lastreg, lastreg-1, -2, -3 of the
# doscan() call (scnfor.c, fireops.c). An HQ scan's lastreg is
# RANDOMNUM, which it leaves alone, so it has no TYPE here.
_SCAN_RESULT_VARS = {
    'enemy_tank': ('ENEMYTYPE', 'ENEMYDIST', 'ENEMYY', 'ENEMYX'),
    'closest_object': ('OBJTYPE', 'OBJDIST', 'OBJY', 'OBJX'),
    'enemy_hq': (None, 'ENEMYHQDIST', 'ENEMYHQY', 'ENEMYHQX'),
    'obstacle_at_xy': ('OBSTACLETYPE', 'OBSTACLEDIST', 'OBSTACLEY', 'OBSTACLEX'),
    'obstacle_at_tank_dir': ('OBSTACLETYPE', 'OBSTACLEDIST', 'OBSTACLEY', 'OBSTACLEX'),
    'obstacle_at_scanner_dir': ('OBSTACLETYPE', 'OBSTACLEDIST', 'OBSTACLEY', 'OBSTACLEX'),
}
