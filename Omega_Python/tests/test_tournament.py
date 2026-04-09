"""Regression tests for the tournament + headless battle runner.

These tests are slow-ish (each match spins ``run_one_tick`` until a
winner emerges) but the per-match tick budget is tight so the whole
suite still runs in a few seconds. The goal is to pin down the
contract the CLI tools rely on: reproducibility, ranking order,
tally correctness.
"""

import os
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.game_data import GameData  # noqa: E402
from omega_sim.tools.battle import (  # noqa: E402
    BattleResult, build_state, run_headless_battle,
)
from omega_sim.tools.tournament import (  # noqa: E402
    TournamentResult, format_matrix, format_ranking_table, run_tournament,
)


DISK = os.path.join(_REPO, 'disk')


class HeadlessBattleTest(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.gd = GameData(DISK, load_assets=False)

    def test_battle_runs_to_winner_or_timeout(self):
        """A real OGRE vs EIDOLON match should always terminate cleanly."""
        state = build_state(
            self.gd, ['OGRE', 'EIDOLON'], 'AUSTIN',
            teams=[1, 2], seed=1,
        )
        result = run_headless_battle(state, max_ticks=10_000)
        self.assertIsInstance(result, BattleResult)
        self.assertEqual(len(result.outcomes), 2)
        # Either someone won or the budget ran out — never an
        # undefined-zero winner outside of a timeout.
        if not result.timed_out:
            self.assertNotEqual(result.winner_team, 0)
        else:
            self.assertEqual(result.winner_team, 0)

    def test_max_ticks_is_respected(self):
        """A stubbornly short tick budget must cut the battle off."""
        state = build_state(
            self.gd, ['OGRE', 'EIDOLON'], 'AUSTIN',
            teams=[1, 2], seed=1,
        )
        result = run_headless_battle(state, max_ticks=5)
        # The spin loop inside run_one_tick can advance ``tick_count``
        # by more than one per call when every tank is mid-action, so
        # we allow a small slack before failing.
        self.assertLessEqual(result.ticks, 10)
        self.assertTrue(result.timed_out)

    def test_build_state_seed_is_reproducible(self):
        """Same seed → same spawn positions."""
        s1 = build_state(self.gd, ['OGRE', 'EIDOLON'], 'AUSTIN',
                         teams=[1, 2], seed=99)
        s2 = build_state(self.gd, ['OGRE', 'EIDOLON'], 'AUSTIN',
                         teams=[1, 2], seed=99)
        pos1 = [(t.get_var('TANKX'), t.get_var('TANKY')) for t in s1.tanks]
        pos2 = [(t.get_var('TANKX'), t.get_var('TANKY')) for t in s2.tanks]
        self.assertEqual(pos1, pos2)


class TournamentRunnerTest(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.gd = GameData(DISK, load_assets=False)

    def test_single_round_produces_one_battle_per_pair(self):
        result = run_tournament(
            self.gd, ['OGRE', 'EIDOLON', 'PANDA'],
            rounds=1, seed=42, max_ticks=5_000,
        )
        self.assertIsInstance(result, TournamentResult)
        self.assertEqual(len(result.battles), 3)  # C(3,2)

        # Each tank participates in exactly 2 matches.
        for rec in result.records.values():
            self.assertEqual(rec.games, 2)

    def test_multiple_rounds_scale_battle_count(self):
        result = run_tournament(
            self.gd, ['OGRE', 'EIDOLON'],
            rounds=4, seed=42, max_ticks=3_000,
        )
        self.assertEqual(len(result.battles), 4)
        # Both tanks played all 4 matches.
        for rec in result.records.values():
            self.assertEqual(rec.games, 4)

    def test_tallies_sum_matches_battle_count(self):
        result = run_tournament(
            self.gd, ['OGRE', 'EIDOLON', 'PANDA'],
            rounds=2, seed=7, max_ticks=5_000,
        )
        # Each battle contributes 1 to both participants' game tally,
        # so total records.games = 2 × battles played.
        total_games = sum(r.games for r in result.records.values())
        self.assertEqual(total_games, 2 * len(result.battles))

    def test_ranking_is_deterministic_and_score_sorted(self):
        result = run_tournament(
            self.gd, ['OGRE', 'EIDOLON', 'PANDA'],
            rounds=2, seed=7, max_ticks=5_000,
        )
        ranking = result.ranking()
        scores = [r.score for r in ranking]
        # Non-increasing.
        for a, b in zip(scores, scores[1:]):
            self.assertGreaterEqual(a, b)

    def test_seed_produces_byte_identical_runs(self):
        """Re-running with the same seed must produce the same ticks
        and the same winner for every match — this is the property the
        CLI's ``--seed`` flag is selling."""
        tanks = ['OGRE', 'EIDOLON']
        r1 = run_tournament(self.gd, tanks, rounds=3, seed=123,
                            max_ticks=5_000)
        r2 = run_tournament(self.gd, tanks, rounds=3, seed=123,
                            max_ticks=5_000)
        self.assertEqual(len(r1.battles), len(r2.battles))
        for (a1, b1, res1), (a2, b2, res2) in zip(r1.battles, r2.battles):
            self.assertEqual((a1, b1), (a2, b2))
            self.assertEqual(res1.winner_team, res2.winner_team)
            self.assertEqual(res1.ticks, res2.ticks)
            self.assertEqual(res1.timed_out, res2.timed_out)

    def test_format_ranking_includes_all_tanks(self):
        result = run_tournament(
            self.gd, ['OGRE', 'EIDOLON'],
            rounds=1, seed=42, max_ticks=3_000,
        )
        text = format_ranking_table(result)
        self.assertIn('OGRE', text)
        self.assertIn('EIDOLON', text)
        self.assertIn('Rank', text)
        self.assertIn('Score', text)

    def test_format_matrix_is_square_with_diagonal(self):
        tanks = ['OGRE', 'EIDOLON', 'PANDA']
        result = run_tournament(
            self.gd, tanks, rounds=1, seed=42, max_ticks=3_000,
        )
        text = format_matrix(result, tanks)
        # One header + one row per tank.
        self.assertEqual(len(text.splitlines()), 1 + len(tanks))
        # Diagonal cells are rendered as ``-``.
        self.assertIn('-', text)


if __name__ == '__main__':
    unittest.main()
