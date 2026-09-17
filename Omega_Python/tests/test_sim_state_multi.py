"""Multi-tank SimState construction and team logic (batlset.c, simctl.c)."""

import os
import random
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import load_battlefield, load_tank  # noqa: E402
from omega_sim.sim.sim_state import SimState  # noqa: E402


DISK = os.path.join(_REPO, 'disk')


def _load_some_tanks(n):
    names = ['OGRE', 'EIDOLON', 'PANDA', 'MIRAGE',
             'BUSTER', 'DINKY', 'DUCKY', 'INTREPID']
    return [load_tank(os.path.join(DISK, names[i] + '.TN')) for i in range(n)]


def _load_grid():
    return load_battlefield(os.path.join(DISK, 'AUSTIN.FL'))


def _kill(state, tank):
    """What simkill() does to a DEAD_HIT tank."""
    tank.set_var('ISDEAD', -1)
    state.book_out(tank)


class MultiTankSimStateTest(unittest.TestCase):

    def setUp(self):
        random.seed(1234)

    def test_default_teams_free_for_all(self):
        # TEAM_NONE tanks stay team 0 and share tmlive[0].
        tanks = _load_some_tanks(4)
        state = SimState(_load_grid(), tanks)
        self.assertEqual([t.team for t in state.tanks], [0, 0, 0, 0])
        self.assertEqual(state.tmlive, [4, 0, 0])
        self.assertEqual(state.numlive, 4)
        self.assertEqual(len(state.alive_teams()), 4)
        self.assertFalse(state.simover())
        # no team: TANKNUM 0, no CommLink, no ally HQ
        for t in state.tanks:
            self.assertEqual(t.get_var('TANKNUM'), 0)
            self.assertEqual(t.commlink, 0)

    def test_explicit_teams_two_v_two(self):
        tanks = _load_some_tanks(4)
        state = SimState(_load_grid(), tanks, teams=[1, 1, 2, 2])
        self.assertEqual([t.team for t in state.tanks], [1, 1, 2, 2])
        self.assertEqual(state.tmlive, [0, 2, 2])
        self.assertEqual(state.alive_teams(), {1, 2})
        # savesim.c numbering when no place is given: 1, 2 per team.
        self.assertEqual([t.get_var('TANKNUM') for t in state.tanks],
                         [1, 2, 1, 2])
        self.assertEqual([t.commlink for t in state.tanks], [1, 1, 1, 1])

    def test_place_nibble_becomes_tanknum(self):
        # batlset.c:103: TANKNUM = PLACEOF(i) & TM_TEAM.
        tanks = _load_some_tanks(3)
        state = SimState(_load_grid(), tanks, teams=[(1, 3), (2, 7), 0x51])
        self.assertEqual([t.team for t in state.tanks], [1, 2, 1])
        self.assertEqual([t.get_var('TANKNUM') for t in state.tanks],
                         [3, 7, 5])
        state = SimState(_load_grid(), tanks, teams=[1, 2, 0],
                         places=[0, 4, 9])
        self.assertEqual([t.get_var('TANKNUM') for t in state.tanks],
                         [0, 4, 9])

    def test_team_zero_is_not_renumbered(self):
        tanks = _load_some_tanks(3)
        state = SimState(_load_grid(), tanks, teams=[0, 1, 0])
        self.assertEqual([t.team for t in state.tanks], [0, 1, 0])
        self.assertEqual(state.tmlive, [2, 1, 0])

    def test_only_two_teams(self):
        tanks = _load_some_tanks(4)
        with self.assertRaises(ValueError):
            SimState(_load_grid(), tanks, teams=[5, 5, 0, 0])

    def test_team_length_mismatch_raises(self):
        tanks = _load_some_tanks(3)
        with self.assertRaises(ValueError):
            SimState(_load_grid(), tanks, teams=[1, 2])

    def test_team_play_ends_when_one_team_is_gone(self):
        tanks = _load_some_tanks(4)
        state = SimState(_load_grid(), tanks, teams=[1, 1, 2, 2])
        _kill(state, state.tanks[2])
        self.assertFalse(state.simover())
        _kill(state, state.tanks[3])
        self.assertTrue(state.simover())
        self.assertEqual(state.alive_teams(), {1})
        self.assertEqual(state.winners(), [0, 1])

    def test_teamless_tank_keeps_the_battle_going(self):
        # simctl.c:54: the team rule needs tmlive[TEAM_NONE] <= 0.
        tanks = _load_some_tanks(4)
        state = SimState(_load_grid(), tanks, teams=[1, 1, 2, 0])
        _kill(state, state.tanks[2])
        self.assertFalse(state.simover())
        _kill(state, state.tanks[3])
        self.assertTrue(state.simover())

    def test_last_tank_standing(self):
        # simctl.c:53: numlive <= 1.
        tanks = _load_some_tanks(3)
        state = SimState(_load_grid(), tanks)
        _kill(state, state.tanks[0])
        self.assertFalse(state.simover())
        _kill(state, state.tanks[2])
        self.assertTrue(state.simover())
        self.assertEqual(state.winners(), [1])

    def test_nobody_left(self):
        tanks = _load_some_tanks(2)
        state = SimState(_load_grid(), tanks, teams=[1, 2])
        for t in state.tanks:
            _kill(state, t)
        self.assertEqual(state.alive_teams(), set())
        self.assertTrue(state.simover())
        self.assertEqual(state.winners(), [])

    def test_unique_spawn_positions(self):
        tanks = _load_some_tanks(8)
        state = SimState(_load_grid(), tanks)
        positions = {(t.get_var('TANKX'), t.get_var('TANKY')) for t in state.tanks}
        self.assertEqual(len(positions), 8, 'tanks must spawn on distinct tiles')
        for t in state.tanks:
            self.assertTrue(state.battlefield.is_occupied_by_tank(
                t.get_var('TANKY'), t.get_var('TANKX')))

    def test_placement_ignores_teams(self):
        # fldrnd.c draws from the whole map for every tank; with the
        # same seed the squares do not depend on the team bytes.
        from omega_sim.sim import rng
        tanks = _load_some_tanks(4)
        rng.seed(99)
        a = SimState(_load_grid(), tanks, teams=[1, 1, 2, 2])
        rng.seed(99)
        b = SimState(_load_grid(), tanks, teams=[0, 0, 0, 0])
        self.assertEqual(
            [(t.get_var('TANKY'), t.get_var('TANKX')) for t in a.tanks],
            [(t.get_var('TANKY'), t.get_var('TANKX')) for t in b.tanks])


if __name__ == '__main__':
    unittest.main()
