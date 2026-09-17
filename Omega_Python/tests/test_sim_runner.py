"""Tests for the .SIM headless runner.

Fabricates ``SimConfig`` instances in-memory (the only real .SIM on
disk — ``ORIENTAT.SIM`` — references a VIPER tank that isn't on the
distribution disk, so we can't use it for an end-to-end test).
Coverage:

* ``run_sim_file`` runs the requested number of battles (the game's
  setting, 1 by default) and counts them in the .SIM (numbatl).
* The series seeds the game's generator once and carries R_WINS.
* ``format_sim_scoreboard`` renders a scoreboard containing every
  active tank and the team-wins tally.
* Lineups with fewer than 2 active tanks raise ``ValueError``.
"""

import os
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import SimConfig  # noqa: E402
from omega_sim.data.game_data import GameData  # noqa: E402
from omega_sim.tools.battle import run_headless_battle  # noqa: E402
from omega_sim.tools.sim_runner import (  # noqa: E402
    format_sim_scoreboard, run_sim_file,
)


DISK = os.path.join(_REPO, 'disk')


def _make_sim(tank_names, teams, *, battles=1, battlefield='AUSTIN'):
    """Build a ``SimConfig`` without touching the disk.

    Pads both ``tank_names`` and ``teams`` to the 15-slot layout the
    on-disk format stores.
    """
    padded_names = list(tank_names) + [''] * (15 - len(tank_names))
    padded_teams = [(t, 0) for t in teams] + [(0, 0)] * (15 - len(teams))
    return SimConfig(
        number_of_tanks=len(tank_names),
        number_of_battles=battles,
        tank_names=padded_names,
        tank_teams=padded_teams,
        battlefield_name=battlefield,
        tank_rankings=[[0] * 7 for _ in range(15)],
    )


class SimRunnerTest(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.gd = GameData(DISK, load_assets=False)

    def test_runs_requested_battle_count(self):
        # runsim.c:103: batltot = nbattle (the user's setting), not a
        # .SIM field. numbatl counts the battles fought (endbatl.c:91).
        sim = _make_sim(['PANDA', 'BUSTER'], [1, 2], battles=5)
        result = run_sim_file(self.gd, sim, battles=3, seed=42,
                              max_ticks=30_000)
        self.assertFalse(any(b.timed_out for b in result.battles))
        self.assertEqual(result.battles_run, 3)
        self.assertEqual(len(result.battles), 3)
        self.assertEqual(sim.number_of_battles, 8)
        self.assertEqual(sum(sim.tank_rankings[0]), 3)
        self.assertEqual(sum(sim.tank_rankings[1]), 3)

    def test_default_is_one_battle(self):
        # login.c:73: nbattle = 1.
        sim = _make_sim(['PANDA', 'BUSTER'], [1, 2], battles=0)
        result = run_sim_file(self.gd, sim, seed=1, max_ticks=30_000)
        self.assertFalse(result.battles[0].timed_out)
        self.assertEqual(result.battles_run, 1)
        self.assertEqual(sim.number_of_battles, 1)

    def test_series_runs_on_one_generator(self):
        """rand.c seeds once; the second battle starts where the first
        left the generator, so its placement differs."""
        sim = _make_sim(['PANDA', 'BUSTER'], [1, 2])
        result = run_sim_file(self.gd, sim, battles=3, seed=42,
                              max_ticks=30_000)
        again = run_sim_file(self.gd, _make_sim(['PANDA', 'BUSTER'], [1, 2]),
                             battles=3, seed=42, max_ticks=30_000)
        self.assertEqual([(b.winners, b.ticks) for b in result.battles],
                         [(b.winners, b.ticks) for b in again.battles])
        signatures = {(tuple(b.winners), b.ticks) for b in result.battles}
        self.assertGreater(len(signatures), 1)

    def test_wins_accumulate_over_the_series(self):
        # batlset.c:85-87 keeps R_WINS; endbatl.c adds one per win.
        sim = _make_sim(['PANDA', 'BUSTER'], [1, 2])
        result = run_sim_file(self.gd, sim, battles=3, seed=2,
                              max_ticks=30_000)
        per_tank = [0, 0]
        for b in result.battles:
            for i in b.winners:
                per_tank[i] += 1
        self.assertEqual(result.wins, per_tank)
        self.assertEqual([o.wins for o in result.battles[-1].outcomes],
                         per_tank)

    def test_tally_matches_battle_results(self):
        sim = _make_sim(['PANDA', 'BUSTER'], [1, 2])
        result = run_sim_file(self.gd, sim, battles=4, seed=1,
                              max_ticks=30_000)
        total_recorded = (sum(result.team_wins.values()) + result.draws
                          + result.timeouts + result.stalemates)
        self.assertEqual(total_recorded, result.battles_run)

    def test_scoreboard_lists_every_tank(self):
        names = ['PANDA', 'BUSTER', 'MIRAGE']
        sim = _make_sim(names, [0, 0, 0])
        result = run_sim_file(self.gd, sim, battles=2, seed=7,
                              max_ticks=30_000)
        text = format_sim_scoreboard(result, names, [0, 0, 0])
        for name in names:
            self.assertIn(name, text)
        self.assertIn('battle(s)', text)

    def test_start_squares_reach_the_battle(self):
        sim = _make_sim(['OGRE', 'EIDOLON'], [1, 2])
        sim.start_rows = [5, 50]
        sim.start_cols = [6, 51]
        seen = []
        orig = run_headless_battle

        def spy(state, **kw):
            seen.append((list(state.strty), list(state.strtx),
                         state.tanks[1].get_var('ALLYHQX')))
            return orig(state, **kw)

        import omega_sim.tools.sim_runner as runner
        runner.run_headless_battle = spy
        try:
            run_sim_file(self.gd, sim, seed=3, max_ticks=1)
        finally:
            runner.run_headless_battle = orig
        self.assertEqual(seen, [([5, 50], [6, 51], 51)])

    def test_rejects_single_tank_lineup(self):
        sim = _make_sim(['OGRE'], [1], battles=1)
        with self.assertRaises(ValueError):
            run_sim_file(self.gd, sim, max_ticks=1_000)

    def test_rejects_missing_battlefield(self):
        sim = _make_sim(['OGRE', 'EIDOLON'], [1, 2], battles=1,
                        battlefield='')
        with self.assertRaises(ValueError):
            run_sim_file(self.gd, sim, max_ticks=1_000)


if __name__ == '__main__':
    unittest.main()
