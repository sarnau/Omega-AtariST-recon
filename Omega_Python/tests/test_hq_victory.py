"""HQs and the end of a team battle, as the C has them.

An HQ is one of the two .SIM start squares (commons.h strty/strtx),
painted with TR_HQ when the battle is set up (simstrt.c:162-165,
rstbatl.c:81-84). A shot that hits an HQ square (usefuel.c hitfld)
turns it into TR_HQRUIN and zeroes a team's live count: team 1's when
it is start square 0, team 2's for any other HQ square. The battle is
over (simctl.c simover) when at most one tank is live, on a stall, or
when no TEAM_NONE tank is live and one of the teams has a count <= 0.
Only tanks whose team count is non-zero win (endbatl.c:78-82).
"""

import os
import random
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.config import TILE_DAMAGED_HQ, TILE_HQ_PYRAMID  # noqa: E402
from omega_sim.sim.opcodes.combat import fire_weapon  # noqa: E402
from omega_sim.sim.opcodes.conditionals import (  # noqa: E402
    op_if_obstruction_ally_hq,
    op_if_obstruction_is_enemy_hq,
)
from omega_sim.sim.sim_state import SimState  # noqa: E402
from tests.opcodes._common import (  # noqa: E402
    empty_grid, fake_tank_data, place, set_pcode,
)


HQ1 = (5, 5)
HQ2 = (58, 58)


def _state(teams=(1, 2), squares=(HQ1, HQ2), grid=None):
    random.seed(0)
    tanks = [fake_tank_data(name=f'T{i}', fuel_cells=5)
             for i in range(len(teams))]
    return SimState(grid or empty_grid(), tanks, teams=list(teams),
                    start_squares=squares)


class HitfldTest(unittest.TestCase):
    """usefuel.c:120-148."""

    def test_team_1_square_zeroes_team_1(self):
        state = _state()
        self.assertEqual(state.tmlive, [0, 1, 1])
        state.hitfld(*HQ1)
        self.assertEqual(state.battlefield.get_tile(*HQ1), TILE_DAMAGED_HQ)
        self.assertEqual(state.tmlive, [0, 0, 1])

    def test_any_other_hq_zeroes_team_2(self):
        # Even an HQ tile that is on the map rather than a start square.
        grid = empty_grid()
        grid[30][30] = TILE_HQ_PYRAMID
        state = _state(grid=grid)
        state.hitfld(30, 30)
        self.assertEqual(state.tmlive, [0, 1, 0])
        self.assertEqual(state.battlefield.get_tile(30, 30), TILE_DAMAGED_HQ)

    def test_ruin_and_walls_are_left_alone(self):
        grid = empty_grid()
        grid[30][30] = 61          # TT_WALL
        grid[31][31] = 44          # TT_WATER
        state = _state(grid=grid)
        state.hitfld(30, 30)
        state.hitfld(31, 31)
        self.assertEqual(state.battlefield.get_tile(30, 30), 61)
        self.assertEqual(state.battlefield.get_tile(31, 31), 44)
        state.hitfld(*HQ2)
        state.hitfld(*HQ2)         # 84 is TT_DEBRIS: becomes a crater
        self.assertEqual(state.battlefield.get_tile(*HQ2), 79)
        self.assertEqual(state.tmlive, [0, 1, 0])

    def test_bridge_falls_into_the_water(self):
        grid = empty_grid()
        grid[30][30] = 90
        state = _state(grid=grid)
        state.hitfld(30, 30)
        self.assertEqual(state.battlefield.get_tile(30, 30), 52)

    def test_shot_at_hq_goes_through_hitfld(self):
        state = _state()
        place(state, 0, 58, 62)
        shooter = state.tanks[0]
        fire_weapon(state, shooter, 58, 58)
        self.assertEqual(state.battlefield.get_tile(*HQ2), TILE_DAMAGED_HQ)
        self.assertEqual(state.tmlive[2], 0)


class HqEndTest(unittest.TestCase):

    def test_hq_loss_ends_a_pure_team_battle(self):
        state = _state(teams=(1, 1, 2))
        self.assertFalse(state.simover())
        state.hitfld(*HQ2)
        self.assertTrue(state.simover())
        self.assertEqual(state.winners(), [0, 1])
        # the team-2 tank is still on the map and still in numlive
        self.assertEqual(state.numlive, 3)
        self.assertFalse(state.tanks[2].is_dead)

    def test_hq_loss_does_not_end_with_a_teamless_tank_alive(self):
        state = _state(teams=(1, 2, 0))
        state.hitfld(*HQ1)
        self.assertFalse(state.simover())
        # The teamless tank and team 2 can still win; team 1 cannot.
        state.book_out(state.tanks[2])
        self.assertTrue(state.simover())
        self.assertEqual(state.winners(), [1])

    def test_mutual_hq_destruction_pays_nobody(self):
        state = _state()
        state.hitfld(*HQ1)
        state.hitfld(*HQ2)
        self.assertTrue(state.simover())
        self.assertEqual(state.winners(), [])

    def test_negative_team_count_still_pays(self):
        # endbatl.c tests ``simstat.tmlive[TEAMOF(i)]`` for truth: an HQ
        # loss zeroes the count, a later death takes it to -1, and the
        # team's survivors win again.
        state = _state(teams=(1, 1, 2, 0))
        state.hitfld(*HQ1)
        state.tanks[1].set_var('ISDEAD', -1)
        state.book_out(state.tanks[1])
        self.assertEqual(state.tmlive[1], -1)
        state.book_out(state.tanks[3])
        self.assertTrue(state.simover())
        self.assertEqual(state.winners(), [0, 2])

    def test_tank_elimination_without_hqs(self):
        state = _state(teams=(1, 2), squares=((0, 0), (0, 0)))
        state.tanks[1].set_var('ISDEAD', -1)
        state.book_out(state.tanks[1])
        self.assertTrue(state.simover())
        self.assertEqual(state.winners(), [0])

    def test_winner_needs_fuel(self):
        state = _state(teams=(1, 1, 2))
        state.tanks[1].set_var('FUELLEVEL', 0)
        state.hitfld(*HQ2)
        self.assertEqual(state.winners(), [0])


class ObstructionHqTest(unittest.TestCase):
    """ifobj.c obsenhq()/obsally(): OBSTACLEY/X against the start squares."""

    def _setup(self, team_slot=0):
        state = _state()
        tank = state.tanks[team_slot]
        set_pcode(tank, [0x00, 0x10])  # label 0x0010
        return state, tank

    def _at(self, tank, yx):
        tank.set_var('OBSTACLEY', yx[0])
        tank.set_var('OBSTACLEX', yx[1])

    def test_ally_hq(self):
        state, tank = self._setup()
        self._at(tank, HQ1)
        op_if_obstruction_ally_hq(state, tank)
        self.assertEqual(tank.pc, 0x10)
        state, tank = self._setup()
        self._at(tank, HQ2)
        op_if_obstruction_ally_hq(state, tank)
        self.assertEqual(tank.pc, 2)

    def test_enemy_hq(self):
        state, tank = self._setup(team_slot=1)      # team 2
        self._at(tank, HQ1)
        op_if_obstruction_is_enemy_hq(state, tank)
        self.assertEqual(tank.pc, 0x10)
        state, tank = self._setup(team_slot=1)
        self._at(tank, HQ2)
        op_if_obstruction_is_enemy_hq(state, tank)
        self.assertEqual(tank.pc, 2)

    def test_type_is_not_consulted(self):
        # The C never reads OBSTACLETYPE here.
        state, tank = self._setup()
        tank.set_var('OBSTACLETYPE', 4)
        self._at(tank, HQ1)
        op_if_obstruction_ally_hq(state, tank)
        self.assertEqual(tank.pc, 0x10)


if __name__ == '__main__':
    unittest.main()
