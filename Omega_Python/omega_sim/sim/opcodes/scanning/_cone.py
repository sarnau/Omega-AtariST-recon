"""Simplified 5-wide cone scan — fallback when SCANTBL.DAT is unavailable.

Used by tests that don't bring up a full :class:`GameData` (no scan
table loaded), and by ``_scantbl._do_scan_table`` when SCANANGLE is
out of range. Walks 5 angle offsets per distance step, tracking LOS
blockers per offset so a tree at distance 3 doesn't hide a tank at
distance 5 in the same column.
"""

from omega_sim.config import (
    DIR_DY, DIR_DX,
    OBJECT_TYPE_CRATER, OBJECT_TYPE_TREE,
    TILE_HQ_PYRAMID, TILE_DAMAGED_HQ,
)

from ._walk import _commit_scan_result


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
