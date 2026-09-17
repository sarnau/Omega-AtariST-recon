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
# Updated after the 2026-05 boolean-inversion audit (validated against
# OMEGA.PRG raw m68k): tree/HQ bounce is 3/4 not 1/4, enemy/HQ scan is
# LOS-gated, weapon fire stops at craters, and GET RANDOM is [1,99].
# These all legitimately shift battle trajectories — longer target
# acquisition (LOS), more bounce-offs, crater cover — so several tick
# counts grew and three winners flipped (OGRE/EIDOLON#1, BUSTER/MIRAGE).
# Updated again for the C-reconstruction foundations: the game's own
# rand() (rand.c, seeded with the same value) replaces Python's random
# inside the battle, tnkhurt rolls 1..amt with clsred[class - 1]
# (usefuel.c:95-96; OGRE is class 8 and now takes a quarter of every
# hit instead of half), directions come from dirto/calcdir, and dead
# tanks leave TR_BLAST wrecks. OGRE now wins both OGRE/EIDOLON rows
# and DUCKY/OGRE; tick counts shift everywhere. Placement still uses
# Python's random until the battle-setup port.
GOLDEN_BATTLES = {
    # ---- 1v1 campaign matchups ----
    ('OGRE',     'EIDOLON',  42): (1, 12438, False),
    ('OGRE',     'EIDOLON',   1): (1, 7675, False),
    ('PANDA',    'EIDOLON',   7): (1, 2862, False),
    ('INTREPID', 'DINKY',    42): (1, 3796, False),
    ('BUSTER',   'MIRAGE',    5): (2, 2717, False),
    ('DUCKY',    'OGRE',     42): (2, 9680, False),
}


# 3-way free-for-all: a separate table because the schema is
# (tanks, teams, seed) → (winner_team, ticks, survivors).
GOLDEN_FREEFORALL = [
    (
        # Winner flipped from EIDOLON to OGRE with the C-foundation
        # fixes (game rand(), clsred[class - 1]; see the note on
        # GOLDEN_BATTLES above). Kill order: PANDA, then EIDOLON.
        ('OGRE', 'EIDOLON', 'PANDA'), (1, 2, 3), 42,
        1, 18616, ('OGRE',),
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
