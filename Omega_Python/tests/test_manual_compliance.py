"""Cross-checks between the OMEGA player manual and the rebuild.

The manual (``Manual/Omega-Manual.txt``) and the canonical decompilation
(``Omega Game Code/omega.py`` mirror of OMEGA.PRG) sometimes disagree;
when they do, the binary wins. These tests pin down the points where
the rebuild has been hand-verified against BOTH sources, so a future
edit that drifts from one or the other gets caught.

Each test cites which side it is anchoring to.
"""

import os
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from tests.opcodes._common import make_state, place  # noqa: E402

from omega_sim.config import BATTLEFIELD_SIZE, TILE_WATER_DEEP  # noqa: E402

# A raw tile byte that ``TILE_TO_TYPE`` maps to OBJECT_TYPE_TREE (4).
# Tile index 54 is the canonical tree sprite; the obstacle scan tests
# need a tile whose mapped type crosses the WATER (==2) threshold.
TILE_TREE = 54
from omega_sim.sim.opcodes import scanning  # noqa: E402


# ----------------------------------------------------------------------
# MOS (Detect Obstruction) — manual + canonical agree
# ----------------------------------------------------------------------
#
# Manual, page "MOS": "the MOS has a range of 3 hectometers".
# Canonical SIM_TankCmd_Scan, obstacle branch: scanRange = 3.
# Manual, page "MOS": "a cybertank's MOS is operational even when the
#   Scanner is destroyed".
# Canonical: the SCANDAMAGE/scanner==0 checks live only inside the
#   ``scanningMode < AT_XY`` (real-scan) branch, NOT the obstacle branch.
#
# These behaviors are pinned by the tests below.

class MOSRangeAndDamageTest(unittest.TestCase):
    def test_detect_finds_obstruction_at_distance_3(self):
        """MOS reaches a tile exactly 3 hectometers ahead."""
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        tank.set_var('TANKDIR', 2)  # east
        # Place a tree 3 east. OBJECT_TYPE_TREE crosses the WATER
        # threshold the obstacle scan uses.
        state.battlefield.grid[30][33] = TILE_TREE
        scanning._detect(state, tank, tank.get_var('TANKDIR'))
        self.assertEqual(tank.get_var('OBSTACLEDIST'), 3)
        self.assertEqual(tank.get_var('OBSTACLEX'), 33)

    def test_detect_does_not_reach_distance_4(self):
        """Manual: MOS range is 3, not 4 — distance-4 obstruction is invisible."""
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        tank.set_var('TANKDIR', 2)
        state.battlefield.grid[30][34] = TILE_TREE
        scanning._detect(state, tank, tank.get_var('TANKDIR'))
        self.assertEqual(tank.get_var('OBSTACLEDIST'), 0)

    def test_detect_works_with_destroyed_scanner(self):
        """Manual: MOS keeps working with the Scanner destroyed."""
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        tank.set_var('TANKDIR', 2)
        tank.set_var('SCANDAMAGE', 100)  # scanner gone
        state.battlefield.grid[30][32] = TILE_WATER_DEEP
        scanning._detect(state, tank, tank.get_var('TANKDIR'))
        self.assertEqual(tank.get_var('OBSTACLEDIST'), 2)

    def test_detect_runs_with_empty_fuel(self):
        """Canonical: obstacle scans do NOT bail on FUELLEVEL == 0.

        The manual says "the MOS is...not [operational] when your
        cybertank runs out of fuel", but SIM_TankCmd_Scan only honours
        the FUELLEVEL == 0 check inside the ``scanningMode < AT_XY``
        branch — the obstacle branch falls through and walks the scan
        anyway. We anchor to the binary here. (If a future binary
        re-decomp ever proves the manual right we can flip this; for
        now, divergence is intentional.)
        """
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        tank.set_var('FUELLEVEL', 0)
        tank.set_var('TANKDIR', 2)
        state.battlefield.grid[30][32] = TILE_TREE
        scanning._detect(state, tank, tank.get_var('TANKDIR'))
        self.assertEqual(tank.get_var('OBSTACLEDIST'), 2)

    def test_detect_burns_fuel(self):
        """Canonical: SIM_TankCmd_Scan burns one fuel cycle for ALL
        scan modes (line 745, before the if/else split). Earlier
        versions of _detect skipped this and never ticked the fuel
        weight counter.
        """
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        tank.set_var('TANKDIR', 2)
        weight_before = tank.fuel_cycle_weight
        scanning._detect(state, tank, tank.get_var('TANKDIR'))
        self.assertEqual(tank.fuel_cycle_weight, weight_before - 3)

    def test_detect_sets_cycle_cost_4(self):
        """Manual + canonical: cycle cost for Detect is 4."""
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        scanning._detect(state, tank, 2)
        self.assertEqual(tank.needed_cycles, 4)


# ----------------------------------------------------------------------
# Battlefield size — manual: "64 x 64 grid"
# ----------------------------------------------------------------------

class BattlefieldGeometryTest(unittest.TestCase):
    def test_battlefield_is_64_by_64(self):
        self.assertEqual(BATTLEFIELD_SIZE, 64)


if __name__ == '__main__':
    unittest.main()
