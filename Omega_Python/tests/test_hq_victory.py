"""HQ destruction as a victory condition.

The OMEGA manual (Section 3) states two routes to victory:

    1. Terminate all opposing team members.
    2. Destroy the enemy team's headquarters.

This file pins route 2 — a team whose HQ tiles have ALL been
destroyed (converted from ``TILE_HQ_PYRAMID`` to ``TILE_DAMAGED_HQ``)
loses even if it still has alive tanks. Tests also cover the
``op_if_obstruction_ally_hq`` conditional, which was previously
hardcoded to False and is now wired to ``SimState.hq_team_at()``.
"""

import os
import random
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.config import (  # noqa: E402
    BATTLEFIELD_SIZE, OBJECT_TYPE_HOUSES_HQ,
    TILE_DAMAGED_HQ, TILE_HQ_PYRAMID,
)
from omega_sim.sim.opcodes._helpers import do_branch, read_byte  # noqa: E402
from omega_sim.sim.opcodes.conditionals import (  # noqa: E402
    op_if_obstruction_ally_hq,
    op_if_obstruction_is_enemy_hq,
)
from tests.opcodes._common import (  # noqa: E402
    empty_grid, fake_tank_data, make_state, place, set_pcode,
)


def _grid_with_hqs(team1_hqs, team2_hqs):
    """Build a grid with HQ pyramids at the specified positions.

    ``team1_hqs`` and ``team2_hqs`` are lists of ``(y, x)`` tuples.
    The HQ tiles are just placed; ownership assignment happens inside
    ``SimState.__init__`` based on nearest-tank proximity.
    """
    grid = empty_grid()
    for y, x in team1_hqs + team2_hqs:
        grid[y][x] = TILE_HQ_PYRAMID
    return grid


def _two_team_state(grid, *, t1_pos=(5, 5), t2_pos=(58, 58)):
    """Build a 2-tank, 2-team state on *grid* with tanks placed at
    the given positions. Team 1 tank at ``t1_pos``, team 2 at ``t2_pos``.
    """
    random.seed(0)
    tanks = [
        fake_tank_data(name='T1', fuel_cells=50),
        fake_tank_data(name='T2', fuel_cells=50),
    ]
    state = SimState(grid, tanks, teams=[1, 2])
    place(state, 0, *t1_pos)
    place(state, 1, *t2_pos)
    return state


# Re-import SimState for the type (used in assertions)
from omega_sim.sim.sim_state import SimState  # noqa: E402


# ================================================================
# HQ VICTORY CONDITION
# ================================================================

class HqVictoryTest(unittest.TestCase):
    """Destroying all HQ tiles of a team eliminates that team."""

    def test_destroying_all_enemy_hqs_wins(self):
        """Team 1 wins by destroying team 2's HQ."""
        # HQs near each team's spawn so ownership is deterministic.
        grid = _grid_with_hqs(
            team1_hqs=[(4, 4)],       # near T1 at (5,5)
            team2_hqs=[(57, 57)],     # near T2 at (58,58)
        )
        state = _two_team_state(grid)

        # Both teams alive, no HQ destroyed — no winner yet.
        self.assertEqual(state.battle_winner(), 0)

        # Destroy team 2's HQ.
        state.battlefield.destroy_tile(57, 57)
        self.assertEqual(
            state.battlefield.get_tile_index(57, 57), TILE_DAMAGED_HQ,
        )

        # Team 2 is eliminated by HQ destruction — team 1 wins.
        self.assertEqual(state.battle_winner(), 1)

    def test_partial_hq_destruction_does_not_eliminate(self):
        """A team with 2 HQs survives losing one."""
        grid = _grid_with_hqs(
            team1_hqs=[(4, 4)],
            team2_hqs=[(57, 57), (59, 59)],  # two HQs for team 2
        )
        state = _two_team_state(grid)

        # Destroy one of team 2's HQs.
        state.battlefield.destroy_tile(57, 57)

        # Team 2 still has one intact HQ — battle continues.
        self.assertEqual(state.battle_winner(), 0)

        # Destroy the second HQ.
        state.battlefield.destroy_tile(59, 59)

        # Now team 2 is eliminated.
        self.assertEqual(state.battle_winner(), 1)

    def test_mutual_hq_destruction_is_draw(self):
        """Both teams losing all HQs simultaneously is a draw."""
        grid = _grid_with_hqs(
            team1_hqs=[(4, 4)],
            team2_hqs=[(57, 57)],
        )
        state = _two_team_state(grid)

        state.battlefield.destroy_tile(4, 4)
        state.battlefield.destroy_tile(57, 57)

        # Both teams have lost HQs — draw.
        self.assertEqual(state.battle_winner(), -1)

    def test_no_hqs_on_battlefield_uses_tank_elimination_only(self):
        """Battlefields without HQ tiles use route-1 (tank elimination) only."""
        grid = empty_grid()  # no HQs
        state = _two_team_state(grid)

        # Both alive — no winner.
        self.assertEqual(state.battle_winner(), 0)

        # Kill team 2's tank.
        state.tanks[1].is_dead = True
        state.tanks[1].set_var('ISDEAD', 1)

        # Team 1 wins by elimination.
        self.assertEqual(state.battle_winner(), 1)

    def test_team_without_hqs_not_affected_by_hq_rule(self):
        """If only team 1 has HQs, team 2 cannot be eliminated by HQ loss."""
        # Place HQs only near team 1's spawn.
        grid = _grid_with_hqs(team1_hqs=[(4, 4)], team2_hqs=[])
        state = _two_team_state(grid)

        # Team 2 has no HQs — cannot be eliminated by HQ destruction.
        # Both tanks alive → no winner.
        self.assertEqual(state.battle_winner(), 0)

        # Destroy team 1's HQ.
        state.battlefield.destroy_tile(4, 4)

        # Team 1 is eliminated (it had HQs, all destroyed) — team 2 wins.
        self.assertEqual(state.battle_winner(), 2)

    def test_tank_death_still_wins_even_with_hqs(self):
        """Route 1 (tank elimination) still works when HQs are present."""
        grid = _grid_with_hqs(
            team1_hqs=[(4, 4)],
            team2_hqs=[(57, 57)],
        )
        state = _two_team_state(grid)

        # Kill team 2's tank (HQ still intact).
        state.tanks[1].is_dead = True
        state.tanks[1].set_var('ISDEAD', 1)

        # Team 1 wins by tank elimination, even though team 2's HQ is fine.
        self.assertEqual(state.battle_winner(), 1)


class TeamsWithIntactHqTest(unittest.TestCase):
    """Unit tests for the ``teams_with_intact_hq()`` helper."""

    def test_all_intact(self):
        grid = _grid_with_hqs(
            team1_hqs=[(4, 4)],
            team2_hqs=[(57, 57)],
        )
        state = _two_team_state(grid)
        self.assertEqual(state.teams_with_intact_hq(), {1, 2})

    def test_one_destroyed(self):
        grid = _grid_with_hqs(
            team1_hqs=[(4, 4)],
            team2_hqs=[(57, 57)],
        )
        state = _two_team_state(grid)
        state.battlefield.destroy_tile(57, 57)
        self.assertEqual(state.teams_with_intact_hq(), {1})

    def test_no_hqs_returns_empty(self):
        state = _two_team_state(empty_grid())
        self.assertEqual(state.teams_with_intact_hq(), set())


# ================================================================
# op_if_obstruction_ally_hq CONDITIONAL
# ================================================================

class ObstructionAllyHqTest(unittest.TestCase):
    """Pin ``op_if_obstruction_ally_hq`` (0x57) now that it's wired to
    ``hq_team_at()`` instead of hardcoded False."""

    def _setup(self):
        grid = _grid_with_hqs(
            team1_hqs=[(4, 4)],
            team2_hqs=[(57, 57)],
        )
        state = _two_team_state(grid)
        tank = state.tanks[0]  # team 1
        # Give the tank a branch target to read.
        set_pcode(tank, [0x00, 0x10])  # label 0x0010
        return state, tank

    def test_ally_hq_branches_true(self):
        state, tank = self._setup()
        # Simulate having detected team 1's HQ as an obstruction.
        tank.set_var('OBSTACLETYPE', OBJECT_TYPE_HOUSES_HQ)
        tank.set_var('OBSTACLEX', 4)
        tank.set_var('OBSTACLEY', 4)
        op_if_obstruction_ally_hq(state, tank)
        # The branch should have been taken (PC advanced past the label).
        self.assertEqual(tank.pc, 0x10)

    def test_enemy_hq_does_not_branch(self):
        state, tank = self._setup()
        # Simulate having detected team 2's HQ as an obstruction.
        tank.set_var('OBSTACLETYPE', OBJECT_TYPE_HOUSES_HQ)
        tank.set_var('OBSTACLEX', 57)
        tank.set_var('OBSTACLEY', 57)
        op_if_obstruction_ally_hq(state, tank)
        # Should NOT have branched — PC consumed the 2-byte label but
        # continued past it (fall-through).
        self.assertEqual(tank.pc, 2)

    def test_non_hq_obstruction_does_not_branch(self):
        state, tank = self._setup()
        # Obstruction is a tree, not an HQ.
        tank.set_var('OBSTACLETYPE', 4)  # OBJECT_TYPE_TREE
        tank.set_var('OBSTACLEX', 4)
        tank.set_var('OBSTACLEY', 4)
        op_if_obstruction_ally_hq(state, tank)
        self.assertEqual(tank.pc, 2)

    def test_enemy_hq_conditional_still_works(self):
        """Sanity-check that 0x56 (enemy HQ) isn't broken by our changes."""
        state, tank = self._setup()
        tank.set_var('OBSTACLETYPE', OBJECT_TYPE_HOUSES_HQ)
        op_if_obstruction_is_enemy_hq(state, tank)
        # 0x56 only checks OBSTACLETYPE, not ownership — branches True.
        self.assertEqual(tank.pc, 0x10)


if __name__ == '__main__':
    unittest.main()
