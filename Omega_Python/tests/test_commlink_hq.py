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
    """HQs are the .SIM start squares (commons.h strty/strtx)."""

    def setUp(self):
        random.seed(99)

    def test_start_squares_get_hq_tiles_and_ally_hq(self):
        # simstrt.c:162-165 paints TR_HQ on each non-zero start square;
        # batlset.c:109-112 hands team tanks their own square.
        grid = _make_empty_grid()
        tanks = _load_some_tanks(3)
        state = SimState(grid, tanks, teams=[1, 2, 0],
                         start_squares=((5, 5), (58, 58)))
        self.assertEqual(state.battlefield.get_tile(5, 5), TILE_HQ_PYRAMID)
        self.assertEqual(state.battlefield.get_tile(58, 58), TILE_HQ_PYRAMID)
        self.assertEqual(state.hq_team_at(5, 5), 1)
        self.assertEqual(state.hq_team_at(58, 58), 2)
        self.assertEqual(state.hq_team_at(6, 6), 0)
        t1, t2, t0 = state.tanks
        self.assertEqual((t1.get_var('ALLYHQY'), t1.get_var('ALLYHQX')), (5, 5))
        self.assertEqual((t2.get_var('ALLYHQY'), t2.get_var('ALLYHQX')), (58, 58))
        self.assertEqual((t0.get_var('ALLYHQY'), t0.get_var('ALLYHQX')), (0, 0))
        # The input grid is not touched (ldfld loads a fresh map).
        self.assertEqual(grid[5][5], 0)

    def test_map_hq_tiles_are_not_start_squares(self):
        grid = _make_empty_grid()
        _place_hq(grid, 5, 5)
        state = SimState(grid, _load_some_tanks(2), teams=[1, 2])
        self.assertEqual(state.hq_team_at(5, 5), 0)
        self.assertEqual(state.tanks[0].get_var('ALLYHQX'), 0)

    def test_enemy_hq_scan_finds_enemy_and_not_own(self):
        # doscan.c:149-157: only TR_HQ on the other team's start square
        # counts. The own HQ (27, 50) lies in the sweep before the enemy
        # one and is passed over.
        grid = _make_empty_grid()
        tanks = _load_some_tanks(2)
        state = SimState(grid, tanks, teams=[1, 2],
                         start_squares=((27, 50), (50, 50)))

        t1, t2 = state.tanks
        _move_tank(state, t1, 25, 40)
        _move_tank(state, t2, 60, 10)

        t1.set_var('SCANDIR', 3)       # SE

        do_scan(state, t1, 'enemy_hq')

        self.assertEqual(t1.get_var('ENEMYHQX'), 50)
        self.assertEqual(t1.get_var('ENEMYHQY'), 50)
        self.assertEqual(t1.get_var('ENEMYHQDIST'), 25)

    def test_widest_scanner_misses_squares_past_the_clipped_ray(self):
        # doscan.c:113-121: the SCANANGLE 4 ray for SE moves its ends
        # by (+1, 0) and (0, +1) and fldclip() clamps them in place, so
        # from (20, 20) no ray gets past row + column = 83: the enemy
        # HQ at (50, 50), in plain sight on the diagonal, is not found.
        grid = _make_empty_grid()
        state = SimState(grid, _load_some_tanks(2), teams=[1, 2],
                         start_squares=((5, 5), (50, 50)))
        t1, t2 = state.tanks
        _move_tank(state, t1, 20, 20)
        _move_tank(state, t2, 60, 10)
        self.assertEqual(t1.get_var('SCANANGLE'), 4)
        t1.set_var('SCANDIR', 3)
        do_scan(state, t1, 'enemy_hq')
        self.assertEqual(t1.get_var('ENEMYHQX'), 0)

    def test_enemy_hq_scan_ignores_own_when_adjacent(self):
        # Regression for the old "dist > 2" fudge: place friendly HQ
        # right next to the tank, verify the scan doesn't pick it up.
        grid = _make_empty_grid()
        tanks = _load_some_tanks(2)
        state = SimState(grid, tanks, teams=[1, 2],
                         start_squares=((2, 2), (61, 61)))

        t1, t2 = state.tanks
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

    def test_team_tanks_start_with_commlink_on(self):
        # batlset.c:109-114: R_COMMLINK = 1 for every tank with a team,
        # whether or not it carries the item.
        self.assertEqual(set(self.state.commlink_enabled), {0, 1, 2, 3})
        state = SimState(self.grid, _load_some_tanks(2), teams=[0, 0])
        self.assertEqual(set(state.commlink_enabled), set())

    def test_commlink_on_adds_to_enabled_set(self):
        t = self.state.tanks[0]
        self.state.commlink_enabled.discard(0)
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
        self.state.commlink_enabled.discard(0)
        op_commlink_on(self.state, t)
        self.assertNotIn(0, self.state.commlink_enabled)

    # CommLink uses the canonical PUSH model — see
    # ADDITIONAL_VERIFICATION.md #7. TRANSMIT writes into teammates'
    # ALLY* slots; COPY snapshots ALLY* → COPY*.

    def test_transmit_pushes_position_to_teammate(self):
        # Tank 0 (team 1) transmits → tank 1 (team 1) gets ALLY* set.
        sender = self.state.tanks[0]
        receiver = self.state.tanks[1]
        op_commlink_on(self.state, sender)
        op_commlink_on(self.state, receiver)
        sender.set_var('TANKX', 11)
        sender.set_var('TANKY', 22)
        sender.pcode = bytes([42] + list(sender.pcode))
        sender.pc = 0
        op_transmit_code(self.state, sender)
        self.assertEqual(receiver.get_var('ALLYX'), 11)
        self.assertEqual(receiver.get_var('ALLYY'), 22)
        self.assertEqual(receiver.get_var('ALLYCODE'), 42)

    def test_transmit_then_copy_snapshots_to_copy_slots(self):
        # End-to-end: SCOUT-style sender transmits, STRIKER-style
        # receiver COPYs the latest ALLY* into COPY* for comparison.
        sender = self.state.tanks[1]
        receiver = self.state.tanks[0]
        op_commlink_on(self.state, sender)
        op_commlink_on(self.state, receiver)
        sender.set_var('TANKX', 50)
        sender.set_var('TANKY', 50)
        sender.set_var('ENEMYX', 40)
        sender.set_var('ENEMYY', 30)
        sender.pcode = bytes([99] + list(sender.pcode))
        sender.pc = 0
        op_transmit_code(self.state, sender)
        # ALLY* now populated on receiver.
        self.assertEqual(receiver.get_var('ALLYX'), 50)
        self.assertEqual(receiver.get_var('ALLYENEMYX'), 40)
        self.assertEqual(receiver.get_var('ALLYCODE'), 99)
        # COPY snapshots them into COPY*.
        op_copy_commlink_data(self.state, receiver)
        self.assertEqual(receiver.get_var('COPYX'), 50)
        self.assertEqual(receiver.get_var('COPYENEMYX'), 40)
        self.assertEqual(receiver.get_var('COPYCODE'), 99)

    def test_copy_without_transmit_leaves_ally_unset(self):
        # Pure pull from "nearest ally with CL" no longer happens. If
        # nobody TRANSMITs, ALLY*/COPY* both stay at zero.
        receiver = self.state.tanks[0]
        op_commlink_on(self.state, receiver)
        op_copy_commlink_data(self.state, receiver)
        self.assertEqual(receiver.get_var('ALLYX'), 0)
        self.assertEqual(receiver.get_var('COPYX'), 0)

    def test_transmit_does_not_leak_to_enemy_team(self):
        sender = self.state.tanks[2]  # team 2
        enemy_receiver = self.state.tanks[0]  # team 1
        op_commlink_on(self.state, sender)
        op_commlink_on(self.state, enemy_receiver)
        sender.set_var('TANKX', 99)
        sender.pcode = bytes([77] + list(sender.pcode))
        sender.pc = 0
        op_transmit_code(self.state, sender)
        self.assertEqual(enemy_receiver.get_var('ALLYX'), 0,
                         'enemy team must not receive the broadcast')
        self.assertEqual(enemy_receiver.get_var('ALLYCODE'), 0)

    def test_clear_commlink_data_zeros_ally_vars(self):
        receiver = self.state.tanks[0]
        receiver.set_var('ALLYX', 42)
        receiver.set_var('ALLYY', 13)
        # Note: ALLYCODE is OUTSIDE the 8-slot CLEAR range — only
        # ALLYX..ALLYENEMYDIR are zeroed (matches binary intent
        # without the off-by-2 bug; see op_clear_commlink_data).
        receiver.set_var('ALLYCODE', 99)
        op_clear_commlink_data(self.state, receiver)
        self.assertEqual(receiver.get_var('ALLYX'), 0)
        self.assertEqual(receiver.get_var('ALLYY'), 0)
        self.assertEqual(receiver.get_var('ALLYCODE'), 99,
                         'ALLYCODE is past the 8-slot CLEAR range')

    def test_clear_does_not_disable_broadcast(self):
        t = self.state.tanks[0]
        self.state.commlink_enabled.add(0)
        op_clear_commlink_data(self.state, t)
        # Clear only zeros the local ALLY* copy; broadcasting is unchanged.
        self.assertIn(0, self.state.commlink_enabled)


if __name__ == '__main__':
    unittest.main()
