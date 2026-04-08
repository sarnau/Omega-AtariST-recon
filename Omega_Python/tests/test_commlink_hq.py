"""CommLink opcode + HQ ownership tests."""

import os
import random
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.config import (  # noqa: E402
    BATTLEFIELD_SIZE, SPECIAL_COMMLINK, TILE_HQ_PYRAMID,
)
from omega_sim.data.file_readers import load_battlefield, load_tank  # noqa: E402
from omega_sim.sim.opcodes.scanning import do_scan  # noqa: E402
from omega_sim.sim.opcodes.special import (  # noqa: E402
    op_clear_commlink_data, op_commlink_off, op_commlink_on,
    op_copy_commlink_data, op_transmit_code,
)
from omega_sim.sim.sim_state import SimState  # noqa: E402


DISK = os.path.join(_REPO, 'disk')


def _load_some_tanks(n):
    names = ['OGRE', 'EIDOLON', 'PANDA', 'MIRAGE',
             'BUSTER', 'DINKY', 'DUCKY', 'INTREPID']
    return [load_tank(os.path.join(DISK, names[i] + '.TN')) for i in range(n)]


def _make_empty_grid():
    """Build a 64x64 grid of grass (tile 0) with two HQ pyramids."""
    grid = [[0] * BATTLEFIELD_SIZE for _ in range(BATTLEFIELD_SIZE)]
    return grid


def _place_hq(grid, y, x):
    grid[y][x] = TILE_HQ_PYRAMID


def _enable_commlink_item(tank):
    """Force the tank to carry a CommLink special item (bypassing the
    chassis data). Needed because not all campaign tanks have one."""
    tank.special_items[SPECIAL_COMMLINK] = True


def _move_tank(state, tank, y, x):
    """Move a tank to (y, x), updating both its vars and the battlefield.

    Used by HQ scan tests that need a specific tank position instead of
    the random quadrant spawn. Clears the old battlefield tank flag and
    sets a new one at the destination.
    """
    old_y = tank.get_var('TANKY')
    old_x = tank.get_var('TANKX')
    state.battlefield.clear_tank_flag(old_y, old_x)
    tank.set_var('TANKX', x)
    tank.set_var('TANKY', y)
    tank.set_var('TANKDESTX', x)
    tank.set_var('TANKDESTY', y)
    state.battlefield.set_tank_flag(y, x)


class HQOwnershipTest(unittest.TestCase):

    def setUp(self):
        random.seed(99)

    def test_two_hqs_two_teams_assigned_by_proximity(self):
        grid = _make_empty_grid()
        _place_hq(grid, 5, 5)      # upper-left HQ
        _place_hq(grid, 58, 58)    # lower-right HQ
        tanks = _load_some_tanks(2)
        state = SimState(grid, tanks, teams=[1, 2])

        # Tank 1 is in upper-left quadrant, tank 2 in lower-right
        self.assertEqual(state.hq_team_at(5, 5), 1)
        self.assertEqual(state.hq_team_at(58, 58), 2)

        # Each tank's ALLYHQX/Y points at its friendly HQ
        t1 = [t for t in state.tanks if t.team == 1][0]
        t2 = [t for t in state.tanks if t.team == 2][0]
        self.assertEqual((t1.get_var('ALLYHQY'), t1.get_var('ALLYHQX')), (5, 5))
        self.assertEqual((t2.get_var('ALLYHQY'), t2.get_var('ALLYHQX')), (58, 58))

    def test_enemy_hq_scan_finds_enemy_and_not_own(self):
        grid = _make_empty_grid()
        _place_hq(grid, 5, 5)
        _place_hq(grid, 58, 58)
        tanks = _load_some_tanks(2)
        state = SimState(grid, tanks, teams=[1, 2])

        t1 = [t for t in state.tanks if t.team == 1][0]
        t2 = [t for t in state.tanks if t.team == 2][0]
        # Move t1 to the top-left corner and t2 out of the SE diagonal
        # so the cone has a clear line to the enemy HQ.
        _move_tank(state, t1, 3, 3)
        _move_tank(state, t2, 60, 10)

        t1.set_var('SCANDIR', 3)       # SE
        t1.set_var('SCANRANGE', 64)
        t1.set_var('ENEMYHQX', 0)
        t1.set_var('ENEMYHQY', 0)
        t1.set_var('ENEMYHQDIST', 0)

        do_scan(state, t1, 'enemy_hq')

        # Should have found the south-east HQ (team 2's), not the
        # friendly one at (5,5).
        self.assertEqual(t1.get_var('ENEMYHQX'), 58)
        self.assertEqual(t1.get_var('ENEMYHQY'), 58)
        self.assertGreater(t1.get_var('ENEMYHQDIST'), 0)

    def test_enemy_hq_scan_ignores_own_when_adjacent(self):
        # Regression for the old "dist > 2" fudge: place friendly HQ
        # right next to the tank, verify the scan doesn't pick it up.
        grid = _make_empty_grid()
        _place_hq(grid, 2, 2)       # team 1 HQ
        _place_hq(grid, 61, 61)     # team 2 HQ
        tanks = _load_some_tanks(2)
        state = SimState(grid, tanks, teams=[1, 2])

        t1 = [t for t in state.tanks if t.team == 1][0]
        t2 = [t for t in state.tanks if t.team == 2][0]
        _move_tank(state, t1, 3, 2)  # directly south of own HQ, 1 tile away
        _move_tank(state, t2, 60, 60)
        t1.set_var('SCANDIR', 0)  # N (toward own HQ)
        t1.set_var('SCANRANGE', 10)
        t1.set_var('ENEMYHQX', 0)
        t1.set_var('ENEMYHQY', 0)
        t1.set_var('ENEMYHQDIST', 0)

        do_scan(state, t1, 'enemy_hq')

        # Own HQ is right there but it's friendly, so nothing gets set.
        self.assertEqual(t1.get_var('ENEMYHQDIST'), 0)


class CommLinkTest(unittest.TestCase):

    def setUp(self):
        random.seed(77)
        self.grid = load_battlefield(os.path.join(DISK, 'AUSTIN.FL'))
        self.tanks = _load_some_tanks(4)
        self.state = SimState(self.grid, self.tanks, teams=[1, 1, 2, 2])
        for t in self.state.tanks:
            _enable_commlink_item(t)

    def test_commlink_on_adds_to_enabled_set(self):
        t = self.state.tanks[0]
        self.assertNotIn(0, self.state.commlink_enabled)
        op_commlink_on(self.state, t)
        self.assertIn(0, self.state.commlink_enabled)

    def test_commlink_off_removes_from_enabled_set(self):
        self.state.commlink_enabled.add(0)
        t = self.state.tanks[0]
        op_commlink_off(self.state, t)
        self.assertNotIn(0, self.state.commlink_enabled)

    def test_commlink_without_item_does_nothing(self):
        t = self.state.tanks[0]
        t.special_items[SPECIAL_COMMLINK] = False
        op_commlink_on(self.state, t)
        self.assertNotIn(0, self.state.commlink_enabled)

    def test_transmit_code_stores_broadcast(self):
        t = self.state.tanks[0]
        # Splice a literal 42 into the pcode for op_transmit_code to read
        t.pcode = bytes([42] + list(t.pcode))
        t.pc = 0
        op_transmit_code(self.state, t)
        self.assertEqual(self.state.broadcast_codes.get(0), 42)

    def test_copy_data_from_ally_fills_ally_vars(self):
        # Tank 0 (team 1) copies from tank 1 (team 1, broadcasting)
        team_ally = self.state.tanks[1]
        op_commlink_on(self.state, team_ally)
        team_ally.pcode = bytes([99]) + team_ally.pcode
        team_ally.pc = 0
        op_transmit_code(self.state, team_ally)

        # Give the ally a known scanned-enemy state
        team_ally.set_var('ENEMYX', 40)
        team_ally.set_var('ENEMYY', 30)
        team_ally.set_var('ENEMYDIST', 5)

        requester = self.state.tanks[0]
        op_copy_commlink_data(self.state, requester)

        self.assertEqual(requester.get_var('ALLYX'), team_ally.get_var('TANKX'))
        self.assertEqual(requester.get_var('ALLYY'), team_ally.get_var('TANKY'))
        self.assertEqual(requester.get_var('ALLYCODE'), 99)
        self.assertEqual(requester.get_var('ALLYNUM'), 1)
        self.assertEqual(requester.get_var('ALLYENEMYX'), 40)
        self.assertEqual(requester.get_var('ALLYENEMYY'), 30)
        self.assertEqual(requester.get_var('ALLYENEMYDIST'), 5)

    def test_copy_data_ignores_non_broadcasting_ally(self):
        requester = self.state.tanks[0]
        # Ally exists (tank 1, same team) but is not broadcasting
        op_copy_commlink_data(self.state, requester)
        # No ally found → ALLY* stays at defaults (0)
        self.assertEqual(requester.get_var('ALLYX'), 0)
        self.assertEqual(requester.get_var('ALLYY'), 0)

    def test_copy_data_ignores_enemy_team(self):
        # Turn on commlink for an enemy-team tank
        enemy = self.state.tanks[2]  # team 2
        op_commlink_on(self.state, enemy)
        enemy.pcode = bytes([77]) + enemy.pcode
        enemy.pc = 0
        op_transmit_code(self.state, enemy)

        requester = self.state.tanks[0]  # team 1
        op_copy_commlink_data(self.state, requester)

        # Enemy broadcasts are ignored
        self.assertEqual(requester.get_var('ALLYCODE'), 0)
        self.assertEqual(requester.get_var('ALLYX'), 0)

    def test_clear_commlink_data_zeros_ally_vars(self):
        requester = self.state.tanks[0]
        requester.set_var('ALLYX', 42)
        requester.set_var('ALLYY', 13)
        requester.set_var('ALLYCODE', 99)
        op_clear_commlink_data(self.state, requester)
        self.assertEqual(requester.get_var('ALLYX'), 0)
        self.assertEqual(requester.get_var('ALLYY'), 0)
        self.assertEqual(requester.get_var('ALLYCODE'), 0)

    def test_clear_does_not_disable_broadcast(self):
        t = self.state.tanks[0]
        self.state.commlink_enabled.add(0)
        self.state.broadcast_codes[0] = 5
        op_clear_commlink_data(self.state, t)
        # Clear only zeros the local ALLY* copy; broadcasting is unchanged
        self.assertIn(0, self.state.commlink_enabled)
        self.assertEqual(self.state.broadcast_codes[0], 5)


if __name__ == '__main__':
    unittest.main()
