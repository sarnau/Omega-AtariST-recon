"""Multi-tank SimState construction and team logic tests."""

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


class MultiTankSimStateTest(unittest.TestCase):

    def setUp(self):
        random.seed(1234)  # deterministic spawn placement

    def test_default_teams_free_for_all(self):
        # No teams argument → each tank gets a unique team (1, 2, 3, ...)
        tanks = _load_some_tanks(4)
        state = SimState(_load_grid(), tanks)
        self.assertEqual(len(state.tanks), 4)
        self.assertEqual([t.team for t in state.tanks], [1, 2, 3, 4])
        self.assertEqual(state.alive_teams(), {1, 2, 3, 4})
        self.assertEqual(state.battle_winner(), 0)  # battle in progress

    def test_explicit_teams_two_v_two(self):
        tanks = _load_some_tanks(4)
        state = SimState(_load_grid(), tanks, teams=[1, 1, 2, 2])
        self.assertEqual([t.team for t in state.tanks], [1, 1, 2, 2])
        self.assertEqual(state.alive_teams(), {1, 2})

    def test_team_zero_resolves_to_unique_team(self):
        tanks = _load_some_tanks(3)
        state = SimState(_load_grid(), tanks, teams=[0, 0, 0])
        self.assertEqual([t.team for t in state.tanks], [1, 2, 3])

    def test_mixed_team_resolution(self):
        tanks = _load_some_tanks(4)
        # Two on team 5, two free-for-all
        state = SimState(_load_grid(), tanks, teams=[5, 5, 0, 0])
        # team 0 entries get index+1 = 3 and 4
        self.assertEqual([t.team for t in state.tanks], [5, 5, 3, 4])

    def test_team_length_mismatch_raises(self):
        tanks = _load_some_tanks(3)
        with self.assertRaises(ValueError):
            SimState(_load_grid(), tanks, teams=[1, 2])

    def test_battle_winner_team_play(self):
        tanks = _load_some_tanks(4)
        state = SimState(_load_grid(), tanks, teams=[1, 1, 2, 2])
        # Kill both team-2 tanks
        for t in state.tanks:
            if t.team == 2:
                t.is_dead = True
        self.assertEqual(state.alive_teams(), {1})
        self.assertEqual(state.battle_winner(), 1)

    def test_battle_winner_draw(self):
        tanks = _load_some_tanks(2)
        state = SimState(_load_grid(), tanks, teams=[1, 2])
        for t in state.tanks:
            t.is_dead = True
        self.assertEqual(state.alive_teams(), set())
        self.assertEqual(state.battle_winner(), -1)

    def test_unique_spawn_positions(self):
        tanks = _load_some_tanks(8)
        state = SimState(_load_grid(), tanks)
        positions = {(t.get_var('TANKX'), t.get_var('TANKY')) for t in state.tanks}
        self.assertEqual(len(positions), 8, 'tanks must spawn on distinct tiles')

    def test_team_quadrant_separation(self):
        # In a 2-team battle, teams should spawn in different halves of
        # the map (the simple quadrant heuristic doesn't guarantee a
        # huge gap, but team 1 lands in the upper-left and team 2 in
        # the lower-right by construction).
        tanks = _load_some_tanks(4)
        state = SimState(_load_grid(), tanks, teams=[1, 1, 2, 2])
        for t in state.tanks:
            x = t.get_var('TANKX')
            y = t.get_var('TANKY')
            if t.team == 1:
                # upper-left quadrant
                self.assertLess(x, 33, f'team 1 tank at x={x} not in left half')
                self.assertLess(y, 33, f'team 1 tank at y={y} not in top half')
            else:
                self.assertGreaterEqual(x, 31, f'team 2 tank at x={x} not in right half')
                self.assertGreaterEqual(y, 31, f'team 2 tank at y={y} not in bottom half')


if __name__ == '__main__':
    unittest.main()
