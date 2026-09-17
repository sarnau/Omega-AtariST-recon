"""Tests for .SIM file write-back and cumulative tank rankings.

Covers:

1. ``save_sim`` / ``load_sim`` round-trip — writing a ``SimConfig``
   back to a 272-byte file must produce the same ``SimConfig`` when
   reloaded.

2. ``rank_tanks_from_battle`` — the game's rule (endbatl.c): survivors
   score column 0, the j-th tank to die ``min(6, numtank - j - 1)``.

3. ``update_sim_rankings`` — ranking grid increments in the correct
   column for each tank's placement, and numbatl counts the battle.
"""

import os
import sys
import tempfile
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import (  # noqa: E402
    SimConfig, finishing_places, load_sim, record_battle, save_sim,
)
from omega_sim.tools.battle import BattleResult, TankOutcome  # noqa: E402
from omega_sim.tools.sim_runner import (  # noqa: E402
    rank_tanks_from_battle, update_sim_rankings,
)

DISK_DIR = os.path.join(_REPO, 'disk')


# ================================================================
# save_sim / load_sim round-trip
# ================================================================

class SaveSimRoundTripTest(unittest.TestCase):
    """Write a SimConfig to disk and reload it; fields must match."""

    def _roundtrip(self, sim):
        """Save ``sim`` to a temp file, reload, and return the reloaded copy."""
        with tempfile.NamedTemporaryFile(suffix='.SIM', delete=False) as f:
            path = f.name
        try:
            save_sim(path, sim)
            return load_sim(path)
        finally:
            os.unlink(path)

    def test_roundtrip_synthetic(self):
        """A synthetic SimConfig survives a write/read cycle."""
        sim = SimConfig(
            number_of_tanks=3,
            number_of_battles=5,
            tank_names=['ALPHA', 'BETA', 'GAMMA'] + [''] * 12,
            tank_teams=[(1, 0), (1, 1), (2, 0)] + [(0, 0)] * 12,
            battlefield_name='AUSTIN',
            tank_rankings=[[0] * 7 for _ in range(15)],
            name='TEST',
        )
        sim.tank_rankings[0][0] = 3  # ALPHA won 3 times
        sim.tank_rankings[1][1] = 2  # BETA placed 2nd twice
        sim.tank_rankings[2][2] = 1  # GAMMA placed 3rd once

        reloaded = self._roundtrip(sim)

        self.assertEqual(reloaded.number_of_tanks, 3)
        self.assertEqual(reloaded.number_of_battles, 5)
        self.assertEqual(reloaded.active_tank_names(), ['ALPHA', 'BETA', 'GAMMA'])
        self.assertEqual(reloaded.battlefield_name, 'AUSTIN')
        self.assertEqual(reloaded.tank_teams[:3], [(1, 0), (1, 1), (2, 0)])
        self.assertEqual(reloaded.start_rows, [0, 0])
        self.assertEqual(reloaded.tank_rankings[0][0], 3)
        self.assertEqual(reloaded.tank_rankings[1][1], 2)
        self.assertEqual(reloaded.tank_rankings[2][2], 1)

    def test_roundtrip_orientat_sim(self):
        """The shipped ORIENTAT.SIM survives a save/reload cycle."""
        path = os.path.join(DISK_DIR, 'USER', 'ORIENTAT.SIM')
        if not os.path.exists(path):
            self.skipTest('ORIENTAT.SIM not found on disk')
        original = load_sim(path)
        reloaded = self._roundtrip(original)

        self.assertEqual(reloaded.number_of_tanks, original.number_of_tanks)
        self.assertEqual(reloaded.number_of_battles, original.number_of_battles)
        self.assertEqual(reloaded.active_tank_names(),
                         original.active_tank_names())
        self.assertEqual(reloaded.battlefield_name, original.battlefield_name)
        self.assertEqual(reloaded.tank_teams, original.tank_teams)
        self.assertEqual(reloaded.tank_rankings, original.tank_rankings)

    def test_roundtrip_scoutstr_sim(self):
        """The shipped SCOUTSTR.SIM survives a save/reload cycle."""
        path = os.path.join(DISK_DIR, 'USER', 'SCOUTSTR.SIM')
        if not os.path.exists(path):
            self.skipTest('SCOUTSTR.SIM not found on disk')
        original = load_sim(path)
        reloaded = self._roundtrip(original)

        self.assertEqual(reloaded.number_of_tanks, original.number_of_tanks)
        self.assertEqual(reloaded.number_of_battles, original.number_of_battles)
        self.assertEqual(reloaded.active_tank_names(),
                         original.active_tank_names())
        self.assertEqual(reloaded.battlefield_name, original.battlefield_name)
        self.assertEqual(reloaded.tank_teams, original.tank_teams)
        self.assertEqual(reloaded.tank_rankings, original.tank_rankings)

    def test_hq_squares_survive(self):
        # commons.h strty/strtx at +163/+165 (the player's HQ squares)
        sim = SimConfig(
            number_of_tanks=2, number_of_battles=0,
            tank_names=['A', 'B'] + [''] * 13,
            tank_teams=[(1, 1), (2, 1)] + [(0, 0)] * 13,
            battlefield_name='AUSTIN',
            tank_rankings=[[0] * 7 for _ in range(15)],
            start_rows=[5, 60], start_cols=[7, 58],
        )
        reloaded = self._roundtrip(sim)
        self.assertEqual(reloaded.start_rows, [5, 60])
        self.assertEqual(reloaded.start_cols, [7, 58])

    def test_save_produces_272_bytes(self):
        sim = SimConfig(
            number_of_tanks=2, number_of_battles=1,
            tank_names=['A', 'B'] + [''] * 13,
            tank_teams=[(1, 0), (2, 0)] + [(0, 0)] * 13,
            battlefield_name='AUSTIN',
            tank_rankings=[[0] * 7 for _ in range(15)],
        )
        with tempfile.NamedTemporaryFile(suffix='.SIM', delete=False) as f:
            path = f.name
        try:
            save_sim(path, sim)
            self.assertEqual(os.path.getsize(path), 272)
        finally:
            os.unlink(path)


# ================================================================
# RANKING LOGIC
# ================================================================

def _make_outcome(name, team, alive, fuel=100,
                  armor_dmg=0, int_dmg=0, tread_dmg=0,
                  scan_dmg=0, weap_dmg=0):
    return TankOutcome(
        name=name, team=team, alive=alive, fuel=fuel,
        armor_dmg=armor_dmg, int_dmg=int_dmg, tread_dmg=tread_dmg,
        scan_dmg=scan_dmg, weap_dmg=weap_dmg,
    )


def _fake_state_with_tanks(n, killist=None):
    """Return a minimal stand-in for SimState with ``n`` tanks."""
    import types
    state = types.SimpleNamespace(
        tanks=[types.SimpleNamespace(name=f'T{i}', team=i + 1)
               for i in range(n)]
    )
    if killist is not None:
        state.killist = list(killist)
        state.endbatl = lambda: finishing_places(n, state.killist)
    return state


class FinishingPlacesTest(unittest.TestCase):
    """endbatl.c: n = memchr(killist, dead, i); min(6, numtank - n - 1)."""

    def test_survivors_share_first_place(self):
        self.assertEqual(finishing_places(3, []), [0, 0, 0])
        self.assertEqual(finishing_places(3, [1]), [0, 2, 0])

    def test_death_order(self):
        # the first to die is last
        self.assertEqual(finishing_places(3, [2, 0, 1]), [1, 0, 2])

    def test_places_past_seventh_share_column_six(self):
        places = finishing_places(10, [0, 1, 2, 3, 4])
        self.assertEqual(places[:5], [6, 6, 6, 6, 5])
        self.assertEqual(places[5:], [0] * 5)

    def test_record_battle_counts(self):
        sim = SimConfig(2, 255, ['A', 'B'] + [''] * 13, [(0, 0)] * 15,
                        'AUSTIN', [[0] * 7 for _ in range(15)])
        record_battle(sim, [1])
        self.assertEqual(sim.tank_rankings[0][0], 1)
        self.assertEqual(sim.tank_rankings[1][1], 1)
        self.assertEqual(sim.number_of_battles, 0)   # a byte


class RankTanksTest(unittest.TestCase):
    """rank_tanks_from_battle follows endbatl.c given the kill order."""

    def _battle(self, n, alive):
        return BattleResult(
            winner_team=1, ticks=100, timed_out=False,
            outcomes=[_make_outcome(f'T{i}', i + 1, alive=alive[i],
                                    armor_dmg=10 * i) for i in range(n)],
        )

    def test_survivors_all_first(self):
        state = _fake_state_with_tanks(3, killist=[])
        placements = rank_tanks_from_battle(state, self._battle(3, [True] * 3))
        self.assertEqual(placements, [0, 0, 0])

    def test_dead_by_death_order(self):
        state = _fake_state_with_tanks(3, killist=[1, 2])
        placements = rank_tanks_from_battle(
            state, self._battle(3, [True, False, False]))
        # T1 died first -> 3rd (column 2), T2 second -> 2nd (column 1)
        self.assertEqual(placements, [0, 2, 1])


class UpdateSimRankingsTest(unittest.TestCase):
    """Pin the ranking grid update after a battle."""

    def test_first_place_increments_column_zero(self):
        sim = SimConfig(
            number_of_tanks=2, number_of_battles=1,
            tank_names=['ALPHA', 'BETA'] + [''] * 13,
            tank_teams=[(1, 0), (2, 0)] + [(0, 0)] * 13,
            battlefield_name='AUSTIN',
            tank_rankings=[[0] * 7 for _ in range(15)],
        )
        state = _fake_state_with_tanks(2, killist=[1])
        battle = BattleResult(
            winner_team=1, ticks=100, timed_out=False,
            outcomes=[
                _make_outcome('ALPHA', 1, alive=True),
                _make_outcome('BETA', 2, alive=False),
            ],
        )
        update_sim_rankings(sim, state, battle)
        self.assertEqual(sim.number_of_battles, 2)   # endbatl.c numbatl++
        # ALPHA (idx 0) → 1st place → column 0
        self.assertEqual(sim.tank_rankings[0][0], 1)
        # BETA (idx 1) → 2nd place → column 1
        self.assertEqual(sim.tank_rankings[1][1], 1)

    def test_rankings_accumulate(self):
        sim = SimConfig(
            number_of_tanks=2, number_of_battles=3,
            tank_names=['A', 'B'] + [''] * 13,
            tank_teams=[(1, 0), (2, 0)] + [(0, 0)] * 13,
            battlefield_name='AUSTIN',
            tank_rankings=[[0] * 7 for _ in range(15)],
        )
        state = _fake_state_with_tanks(2, killist=[1])

        # Run 3 battles where A always wins.
        for _ in range(3):
            battle = BattleResult(
                winner_team=1, ticks=100, timed_out=False,
                outcomes=[
                    _make_outcome('A', 1, alive=True),
                    _make_outcome('B', 2, alive=False),
                ],
            )
            update_sim_rankings(sim, state, battle)

        self.assertEqual(sim.tank_rankings[0][0], 3)  # A: 3 first-place finishes
        self.assertEqual(sim.tank_rankings[1][1], 3)  # B: 3 second-place finishes
        self.assertEqual(sim.number_of_battles, 6)


if __name__ == '__main__':
    unittest.main()
