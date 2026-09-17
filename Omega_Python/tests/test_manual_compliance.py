"""Cross-checks between the OMEGA player manual and the rebuild.

The manual (``Manual/Omega-Manual.txt``) and the byte-identical C
reconstruction in ``recon/omega/`` sometimes disagree; when they do, the
C wins — it is what OMEGA.PRG actually does. These tests pin down the
points where the rebuild has been verified against BOTH sources, so a
future edit that drifts from one or the other gets caught.

Every scan expectation here comes from ``doscan.c``; each test cites the
line.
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
# MOS (Detect Obstruction) — manual and doscan.c agree
# ----------------------------------------------------------------------
#
# Manual, page "MOS": "the MOS has a range of 3 hectometers".
# doscan.c:88-89, the ``what >= SK_OBSDIR`` branch: ``range = 0; n = 3``.
# Manual, page "MOS": "a cybertank's MOS is operational even when the
#   Scanner is destroyed".
# doscan.c:91-95: the R_SCANDAMAGE / tr_part[PART_SCANNER] / R_FUELLEVEL
#   refusals live only in the ``else`` (SCAN FOR) branch, never in the
#   DETECT OBSTRUCTION one.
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
        """doscan.c:89 walks n = 3 rays — a distance-4 obstruction is invisible."""
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        tank.set_var('TANKDIR', 2)
        state.battlefield.grid[30][34] = TILE_TREE
        scanning._detect(state, tank, tank.get_var('TANKDIR'))
        self.assertEqual(tank.get_var('OBSTACLEDIST'), 0)

    def test_detect_works_with_destroyed_scanner(self):
        """doscan.c:91-95 never checks R_SCANDAMAGE for a DETECT."""
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        tank.set_var('TANKDIR', 2)
        tank.set_var('SCANDAMAGE', 100)  # scanner gone
        state.battlefield.grid[30][32] = TILE_WATER_DEEP
        scanning._detect(state, tank, tank.get_var('TANKDIR'))
        self.assertEqual(tank.get_var('OBSTACLEDIST'), 2)

    def test_detect_runs_with_empty_fuel(self):
        """doscan.c: DETECT OBSTRUCTION does NOT bail on R_FUELLEVEL == 0.

        The manual says "the MOS is...not [operational] when your
        cybertank runs out of fuel", but the ``!curtnk->tr_reg[
        R_FUELLEVEL]`` refusal at doscan.c:93 sits inside the
        ``what < SK_OBSDIR`` else-branch only; ``what >= SK_OBSDIR``
        takes doscan.c:83-89 and walks the rays anyway. The C wins, so
        the divergence from the manual is intentional.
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
        """doscan.c:81 calls usefuel() for ALL scan modes, before the
        if/else split, and usefuel.c:73 takes CLK_STEP == 3 off the
        clock. Earlier versions of _detect skipped this and never
        ticked the fuel weight counter.
        """
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        tank.set_var('TANKDIR', 2)
        weight_before = tank.fuel_cycle_weight
        scanning._detect(state, tank, tank.get_var('TANKDIR'))
        self.assertEqual(tank.fuel_cycle_weight, weight_before - 3)

    def test_detect_sets_cycle_cost_4(self):
        """Manual and doscan.c:69 agree: CY_DETECT == 4 (tnkrec.h:170)."""
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        scanning._detect(state, tank, 2)
        self.assertEqual(tank.needed_cycles, 4)


# ----------------------------------------------------------------------
# Battlefield size — manual "64 x 64 grid", MAPSIZE (commons.h:80)
# ----------------------------------------------------------------------

class BattlefieldGeometryTest(unittest.TestCase):
    def test_battlefield_is_64_by_64(self):
        self.assertEqual(BATTLEFIELD_SIZE, 64)


if __name__ == '__main__':
    unittest.main()
