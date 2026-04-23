"""Tests for .SIM file write-back and cumulative tank rankings.

Covers:

1. ``save_sim`` / ``load_sim`` round-trip — writing a ``SimConfig``
   back to a 272-byte file must produce the same ``SimConfig`` when
   reloaded.

2. ``rank_tanks_from_battle`` — placement algorithm matches the
   manual's "Simulation Statistics" semantics (alive > dead, less
   damaged > more damaged).

3. ``update_sim_rankings`` — ranking grid increments in the correct
   column for each tank's placement.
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
    SimConfig, load_sim, save_sim,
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


def _fake_state_with_tanks(n):
    """Return a minimal stand-in for SimState with ``n`` tanks."""
    import types
    return types.SimpleNamespace(
        tanks=[types.SimpleNamespace(name=f'T{i}', team=i + 1)
               for i in range(n)]
    )


class RankTanksTest(unittest.TestCase):
    """Pin the placement algorithm."""

    def test_alive_outranks_dead(self):
        state = _fake_state_with_tanks(3)
        battle = BattleResult(
            winner_team=1, ticks=100, timed_out=False,
            outcomes=[
                _make_outcome('T0', 1, alive=True, armor_dmg=50),
                _make_outcome('T1', 2, alive=False, armor_dmg=10),
                _make_outcome('T2', 3, alive=False, armor_dmg=90),
            ],
        )
        placements = rank_tanks_from_battle(state, battle)
        # T0 alive → 1st, T1 dead with low damage → 2nd, T2 dead high damage → 3rd
        self.assertEqual(placements[0], 0)  # T0: 1st
        self.assertEqual(placements[1], 1)  # T1: 2nd
        self.assertEqual(placements[2], 2)  # T2: 3rd

    def test_less_damaged_alive_tank_ranks_higher(self):
        state = _fake_state_with_tanks(2)
        battle = BattleResult(
            winner_team=1, ticks=100, timed_out=False,
            outcomes=[
                _make_outcome('T0', 1, alive=True, armor_dmg=80),
                _make_outcome('T1', 2, alive=True, armor_dmg=10),
            ],
        )
        placements = rank_tanks_from_battle(state, battle)
        # T1 has less damage → ranked higher
        self.assertEqual(placements[0], 1)  # T0: 2nd
        self.assertEqual(placements[1], 0)  # T1: 1st

    def test_dead_tanks_ranked_by_fuel(self):
        """Among dead tanks, higher remaining fuel = died later = ranked higher."""
        state = _fake_state_with_tanks(3)
        battle = BattleResult(
            winner_team=0, ticks=100, timed_out=True,
            outcomes=[
                _make_outcome('T0', 1, alive=False, fuel=50,
                              armor_dmg=100, int_dmg=100),
                _make_outcome('T1', 2, alive=False, fuel=80,
                              armor_dmg=100, int_dmg=100),
                _make_outcome('T2', 3, alive=False, fuel=20,
                              armor_dmg=100, int_dmg=100),
            ],
        )
        placements = rank_tanks_from_battle(state, battle)
        # All dead, same damage. T1 has most fuel → 1st among dead.
        self.assertEqual(placements[1], 0)  # T1: 1st
        self.assertEqual(placements[0], 1)  # T0: 2nd
        self.assertEqual(placements[2], 2)  # T2: 3rd

    def test_tiebreak_by_index(self):
        state = _fake_state_with_tanks(2)
        battle = BattleResult(
            winner_team=0, ticks=100, timed_out=True,
            outcomes=[
                _make_outcome('T0', 1, alive=True, fuel=100),
                _make_outcome('T1', 2, alive=True, fuel=100),
            ],
        )
        placements = rank_tanks_from_battle(state, battle)
        self.assertEqual(placements[0], 0)  # T0: 1st (lower index)
        self.assertEqual(placements[1], 1)  # T1: 2nd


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
        state = _fake_state_with_tanks(2)
        battle = BattleResult(
            winner_team=1, ticks=100, timed_out=False,
            outcomes=[
                _make_outcome('ALPHA', 1, alive=True),
                _make_outcome('BETA', 2, alive=False),
            ],
        )
        update_sim_rankings(sim, state, battle)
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
        state = _fake_state_with_tanks(2)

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


if __name__ == '__main__':
    unittest.main()
