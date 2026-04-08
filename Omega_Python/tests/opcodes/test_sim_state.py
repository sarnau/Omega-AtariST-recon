"""Spawn fallback path when the team's quadrant is fully blocked."""

import random
import unittest

from tests.opcodes._common import empty_grid, fake_tank_data

from omega_sim.config import BATTLEFIELD_SIZE
from omega_sim.sim.sim_state import SimState


class SimStateCoverageTest(unittest.TestCase):
    def test_placement_falls_back_to_full_map_when_quadrant_blocked(self):
        # Fill the team-1 quadrant (y 1..32, x 1..32) with a building
        # tile so the first 2000-attempt spawn loop fails. The fallback
        # second 2000-attempt loop searches the whole map and should
        # successfully place the tank somewhere outside the quadrant.
        random.seed(0)
        grid = empty_grid()
        for y in range(1, 33):
            for x in range(1, 33):
                grid[y][x] = 61   # building
        tanks = [fake_tank_data(name='A'), fake_tank_data(name='B')]
        state = SimState(grid, tanks, teams=[1, 2])
        a = state.tanks[0]
        # The fallback loop placed it somewhere on the map (anywhere
        # the building grid does not cover).
        self.assertTrue(a.get_var('TANKX') > 32 or a.get_var('TANKY') > 32)

    def test_placement_raises_when_entire_map_is_blocked(self):
        # When BOTH the per-quadrant loop AND the whole-map fallback
        # fail to find an open tile, the placer should raise — not
        # silently spin or return with an invalid position.
        random.seed(0)
        grid = [[61] * BATTLEFIELD_SIZE for _ in range(BATTLEFIELD_SIZE)]
        tanks = [fake_tank_data(name='A')]
        with self.assertRaises(RuntimeError):
            SimState(grid, tanks, teams=[1])


if __name__ == '__main__':
    unittest.main()
