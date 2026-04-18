"""Golden-battle regression tests.

Pins down the exact outcome (winner, tick count, timeout flag) of a
handful of known campaign matchups at fixed RNG seeds. Every future
VM / movement / scanner change must either keep these passing or
deliberately update the golden table — making this file the early
warning bell for "I shifted a damage formula and now EIDOLON no
longer beats OGRE the way it used to".

The seeds and tanks were picked so the full table runs in under a
second on a laptop: short-tick pairings are preferred over long
stalemates, and we deliberately skip OGRE-vs-PANDA which is the one
known-timeout matchup from the tournament CLI output.

Updating a golden row is a *policy decision*: if a VM change
legitimately improves fidelity and the old number is wrong, update
the expected tuple AND leave a short note in the ``GOLDEN_BATTLES``
entry explaining what shifted. Never silently bump numbers to make
a red test go green.
"""

import os
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.game_data import GameData  # noqa: E402
from omega_sim.tools.battle import build_state, run_headless_battle  # noqa: E402


DISK = os.path.join(_REPO, 'disk')
BATTLEFIELD = 'AUSTIN'
MAX_TICKS = 30_000


# (tank_a, tank_b, seed) → (winner_team, ticks, timed_out)
#
# tank_a is team 1 (spawns NW), tank_b is team 2 (spawns SE). The
# seed resets Python's random before SimState construction, so spawn
# placements are byte-reproducible.
GOLDEN_BATTLES = {
    # ---- 1v1 campaign matchups ----
    ('OGRE',     'EIDOLON',  42): (2, 5002, False),
    ('OGRE',     'EIDOLON',   1): (1, 4467, False),
    ('PANDA',    'EIDOLON',   7): (1, 1240, False),
    ('INTREPID', 'DINKY',    42): (1, 9092, False),
    ('BUSTER',   'MIRAGE',    5): (1, 1724, False),
    ('DUCKY',    'OGRE',     42): (1, 6253, False),
}


# 3-way free-for-all: a separate table because the schema is
# (tanks, teams, seed) → (winner_team, ticks, survivors).
GOLDEN_FREEFORALL = [
    (
        ('OGRE', 'EIDOLON', 'PANDA'), (1, 2, 3), 42,
        2, 4492, ('EIDOLON',),
    ),
]


class GoldenBattleTest(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.gd = GameData(DISK, load_assets=False)

    def test_1v1_golden_outcomes(self):
        for (a, b, seed), (exp_winner, exp_ticks, exp_timeout) \
                in GOLDEN_BATTLES.items():
            with self.subTest(matchup=f'{a} vs {b} seed={seed}'):
                state = build_state(
                    self.gd, [a, b], BATTLEFIELD,
                    teams=[1, 2], seed=seed,
                )
                result = run_headless_battle(state, max_ticks=MAX_TICKS)
                self.assertEqual(
                    result.winner_team, exp_winner,
                    f'{a} vs {b} @ seed={seed}: '
                    f'winner_team changed from {exp_winner} to '
                    f'{result.winner_team}',
                )
                self.assertEqual(
                    result.ticks, exp_ticks,
                    f'{a} vs {b} @ seed={seed}: '
                    f'tick count changed from {exp_ticks} to '
                    f'{result.ticks} (winner still {result.winner_team})',
                )
                self.assertEqual(result.timed_out, exp_timeout)

    def test_free_for_all_golden_outcomes(self):
        for (names, teams, seed,
             exp_winner, exp_ticks, exp_survivors) in GOLDEN_FREEFORALL:
            with self.subTest(matchup=f'{names} seed={seed}'):
                state = build_state(
                    self.gd, list(names), BATTLEFIELD,
                    teams=list(teams), seed=seed,
                )
                result = run_headless_battle(state, max_ticks=MAX_TICKS)
                self.assertEqual(result.winner_team, exp_winner)
                self.assertEqual(result.ticks, exp_ticks)
                survivors = tuple(o.name for o in result.outcomes if o.alive)
                self.assertEqual(survivors, exp_survivors)


class GoldenReproducibilityTest(unittest.TestCase):
    """Additional guarantees the golden table relies on."""

    @classmethod
    def setUpClass(cls):
        cls.gd = GameData(DISK, load_assets=False)

    def test_same_seed_same_outcome_back_to_back(self):
        """Two identical calls in the same process must match exactly.

        If this fails it means something is reading from ``random`` or
        the ``time`` module outside of ``build_state``'s seed reset —
        and the golden table is unfixable without hunting that source
        down first.
        """
        def run():
            state = build_state(
                self.gd, ['OGRE', 'EIDOLON'], BATTLEFIELD,
                teams=[1, 2], seed=42,
            )
            return run_headless_battle(state, max_ticks=MAX_TICKS)
        a = run()
        b = run()
        self.assertEqual(a.winner_team, b.winner_team)
        self.assertEqual(a.ticks, b.ticks)
        self.assertEqual(
            [o.fuel for o in a.outcomes],
            [o.fuel for o in b.outcomes],
        )


if __name__ == '__main__':
    unittest.main()
