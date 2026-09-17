"""SCANTBL.DAT-driven scan walker.

Walks one of 40 precomputed line-of-sight sweeps from the original
game's SCANTBL.DAT (5 angles × 8 directions). The data is loaded by
:class:`omega_sim.data.game_data.GameData` and attached to the
:class:`SimState` as ``scan_table``. When SCANANGLE is out of range
(0..4) we fall back to the simplified cone walker so the function is
always safe to call.
"""

from omega_sim.config import (
    BATTLEFIELD_SIZE,
    OBJECT_TYPE_CRATER,
    SCANTBL_DIR_MAP,
    TILE_HQ_PYRAMID, TILE_DAMAGED_HQ,
)

from omega_sim.sim.opcodes._helpers import is_enemy

from ._cone import _do_scan_cone
from ._walk import _commit_scan_result, line_of_sight_clear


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
                            and is_enemy(tank, state.tanks[enemy_idx])):
                        # SIM_tank_scan gates ENEMY_TANK detection on a
                        # clear line of sight (check_los at 0x291d8;
                        # the binary reports the tank only when the ray
                        # is unobstructed). The slab walk alone does not
                        # model occlusion, so we ray-cast here.
                        if (cheby < best_dist
                                and line_of_sight_clear(
                                    state, tank_y, tank_x, cy, cx)):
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
                    # ENEMY_HQ detection is also LOS-gated in the binary
                    # (the second check_los call at 0x292ca).
                    if (owner != tank.team and cheby < best_dist
                            and line_of_sight_clear(
                                state, tank_y, tank_x, cy, cx)):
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
