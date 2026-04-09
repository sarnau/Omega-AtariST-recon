"""Tests for the .SIM headless runner.

Fabricates ``SimConfig`` instances in-memory (the only real .SIM on
disk — ``ORIENTAT.SIM`` — references a VIPER tank that isn't on the
distribution disk, so we can't use it for an end-to-end test).
Coverage:

* ``run_sim_file`` honors ``number_of_battles`` and produces exactly
  that many ``BattleResult`` entries.
* ``number_of_battles == 0`` (legacy ORIENTAT-style) still runs at
  least one battle rather than silently returning nothing.
* Per-battle seed derivation (``seed + i``) diversifies placements
  enough that two consecutive battles on the same lineup don't both
  have to resolve identically.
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

    def test_runs_declared_battle_count(self):
        sim = _make_sim(['OGRE', 'EIDOLON'], [1, 2], battles=3)
        result = run_sim_file(self.gd, sim, max_ticks=10_000, seed=42)
        self.assertEqual(result.battles_run, 3)
        self.assertEqual(len(result.battles), 3)

    def test_zero_battles_still_runs_one(self):
        """ORIENTAT.SIM ships with ``number_of_battles == 0``; the
        runner must not silently treat that as 'do nothing'."""
        sim = _make_sim(['OGRE', 'EIDOLON'], [1, 2], battles=0)
        result = run_sim_file(self.gd, sim, max_ticks=10_000, seed=1)
        self.assertEqual(result.battles_run, 1)

    def test_per_battle_seed_rotation(self):
        """Three battles with seed=42 should NOT all produce an
        identical winner/tick pair — that would mean ``seed + i`` is
        being ignored. We don't assert what they resolve to (that's
        the golden test's job) — only that variation exists."""
        sim = _make_sim(['OGRE', 'EIDOLON'], [1, 2], battles=3)
        result = run_sim_file(self.gd, sim, max_ticks=15_000, seed=42)
        signatures = {(b.winner_team, b.ticks) for b in result.battles}
        self.assertGreater(
            len(signatures), 1,
            'seed+i rotation should produce at least two distinct '
            'battle outcomes across three battles',
        )

    def test_tally_matches_battle_results(self):
        sim = _make_sim(['OGRE', 'EIDOLON'], [1, 2], battles=4)
        result = run_sim_file(self.gd, sim, max_ticks=15_000, seed=1)
        total_recorded = (sum(result.team_wins.values())
                          + result.draws + result.timeouts)
        self.assertEqual(total_recorded, result.battles_run)

    def test_scoreboard_lists_every_tank(self):
        sim = _make_sim(['OGRE', 'EIDOLON', 'PANDA'],
                        [1, 2, 3], battles=2)
        result = run_sim_file(self.gd, sim, max_ticks=15_000, seed=7)
        text = format_sim_scoreboard(
            result, ['OGRE', 'EIDOLON', 'PANDA'], [1, 2, 3],
        )
        self.assertIn('OGRE', text)
        self.assertIn('EIDOLON', text)
        self.assertIn('PANDA', text)
        self.assertIn('battle(s)', text)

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
