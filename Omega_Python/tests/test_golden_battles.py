"""Golden-battle regression tests.

Pins down the exact outcome (winner, tick count, timeout flag) of a
handful of known campaign matchups at fixed RNG seeds. The expectations
were regenerated after the phase-2 port of the battle loop, setup and
end (see the note on GOLDEN_BATTLES). Every future
VM / movement / scanner change must either keep these passing or
deliberately update the golden table — making this file the early
warning bell for "I shifted a damage formula and now EIDOLON no
longer beats OGRE the way it used to".

The seeds and tanks were picked so the full table runs in a few
seconds; one long row (OGRE/EIDOLON seed 1) is kept on purpose because
it ends the way the game ends a battle nobody can win outright: the
busy tank runs out of fuel.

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
# The game has no tick limit; this only guards against a hang. The
# longest row below ends at ~209k ticks, when EIDOLON runs dry.
MAX_TICKS = 250_000


# (tank_a, tank_b, seed) -> (winner_team, ticks, timed_out)
#
# tank_a is roster slot 0 on TEAM_1, tank_b slot 1 on TEAM_2. The seed
# is the game's rand() seed (rand.c), which also places the tanks.
# Updated after the 2026-05 boolean-inversion audit (validated against
# OMEGA.PRG raw m68k): tree/HQ bounce is 3/4 not 1/4, enemy/HQ scan is
# LOS-gated, weapon fire stops at craters, and GET RANDOM is [1,99].
# Updated again for the C-reconstruction foundations: the game's own
# rand() (rand.c) inside the battle, tnkhurt with clsred[class - 1]
# (usefuel.c:95-96), dirto/calcdir, TR_BLAST wrecks.
# Regenerated for the battle loop/setup/end port (phase 2): fldrnd.c
# places every tank anywhere on the map from rand(62) (no team
# quadrants), TANKDIR/SCANDIR start at 0, team tanks start with the
# CommLink on and TANKNUM = place, LOCK/scnlock use the C lock encoding
# and charge CY_LOCK on a lost lock, tnkdist refreshes all eight
# distances, OP_END restarts the program, the stall timer counts passes
# (STALL_MAX 5120), and a battle ends by simover(): a tank that runs
# dry leaves the battle (OGRE/EIDOLON#1 now ends when EIDOLON, stuck
# firing at a wall, runs out of fuel after 209,245 ticks).
# Checked again after the movement/combat port (phase 3): crushed trees
# become TR_STUMPS 80, every crushed class-5 square (an HQ too) becomes
# TR_CRATER 79, a shot always ends in hitfld() (open ground -> 79,
# bridge -> 52) and turns/rotations write R_DRAWDIR. None of these rows
# crushes a tree or a house or drops a bridge, and craters on open
# ground do not change the terrain class, so every expectation held
# unchanged.
# Regenerated for the scanning/handler port (phase 4): doscan.c takes
# the first hit in walk order, the object scan reports enemy tanks as
# FT_TANK + n and skips allies, DETECT records SCANMODE and clears all
# four OBSTACLE registers, IF FUEL / IF WEAPON (NOT) FUNCTIONAL never
# branch (their label bytes run as code), BEYOND WEAPON RANGE is true
# with nothing sighted, LAUNCH follows launscn.c's lagged choice, the
# CommLink statements cost no wait and CLEAR DATA clears 10 registers.
# OGRE/EIDOLON#1 no longer ends with EIDOLON firing at a wall until it
# runs dry: it is destroyed after 2,726 ticks.
GOLDEN_BATTLES = {
    # ---- 1v1 campaign matchups ----
    ('OGRE',     'EIDOLON',  42): (1, 8020, False),
    ('OGRE',     'EIDOLON',   1): (1, 2726, False),
    ('PANDA',    'EIDOLON',   7): (1, 1760, False),
    ('INTREPID', 'DINKY',    42): (1, 5895, False),
    ('BUSTER',   'MIRAGE',    5): (2, 2139, False),
    ('DUCKY',    'OGRE',     42): (2, 6130, False),
    ('EIDOLON',  'INTREPID',  5): (2, 1585, False),
}


# Multi-tank battles: (tanks, teams, seed) -> (winners, ticks, stalled,
# placings). ``winners`` and ``placings`` are endbatl.c's, by roster
# slot; placings are 0-based (0 = first).
GOLDEN_MULTI = [
    # Three TEAM_NONE tanks: PANDA, then EIDOLON leave; OGRE wins
    # (phase 4; it was a stall with no winner before).
    (('OGRE', 'EIDOLON', 'PANDA'), (0, 0, 0), 42,
     (0,), 7470, False, (0, 1, 2)),
    # Three TEAM_NONE tanks: PANDA, then BUSTER; MIRAGE wins.
    (('PANDA', 'BUSTER', 'MIRAGE'), (0, 0, 0), 42,
     (2,), 4110, False, (2, 1, 0)),
    # Two against two: BUSTER, MIRAGE, DUCKY fall; team 1's PANDA wins
    # (phase 4; team 2's MIRAGE won before).
    (('PANDA', 'BUSTER', 'MIRAGE', 'DUCKY'), (1, 1, 2, 2), 4,
     (0,), 8289, False, (0, 3, 2, 1)),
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

    def test_multi_tank_golden_outcomes(self):
        for (names, teams, seed, exp_winners, exp_ticks, exp_stalled,
             exp_places) in GOLDEN_MULTI:
            with self.subTest(matchup=f'{names} seed={seed}'):
                state = build_state(
                    self.gd, list(names), BATTLEFIELD,
                    teams=list(teams), seed=seed,
                )
                result = run_headless_battle(state, max_ticks=MAX_TICKS)
                self.assertFalse(result.timed_out)
                self.assertEqual(tuple(result.winners), exp_winners)
                self.assertEqual(result.ticks, exp_ticks)
                self.assertEqual(result.stalled, exp_stalled)
                self.assertEqual(tuple(result.placings), exp_places)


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
