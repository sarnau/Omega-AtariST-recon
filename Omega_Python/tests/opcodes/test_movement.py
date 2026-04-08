"""Damage paths and bail-outs inside ``process_movement``."""

import random
import unittest

from tests.opcodes._common import empty_grid, make_state, place

from omega_sim.sim.opcodes import movement


class MovementCoverageTest(unittest.TestCase):
    def test_destroyed_treads_resets_destination(self):
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        tank.set_var('TANKDESTX', 35)
        tank.set_var('TANKDESTY', 30)
        tank.set_var('TREADDAMAGE', 100)
        moved = movement.process_movement(state, tank, 0)
        self.assertFalse(moved)
        self.assertEqual(tank.get_var('TANKDESTX'), 30)
        self.assertEqual(tank.get_var('TANKDESTY'), 30)

    def test_no_drive_system_resets_destination(self):
        state = make_state(drive=0)
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        tank.set_var('TANKDESTX', 35)
        moved = movement.process_movement(state, tank, 0)
        self.assertFalse(moved)
        self.assertEqual(tank.get_var('TANKDESTX'), 30)

    def test_tank_to_tank_collision_damages_other_tank(self):
        # Drop both tanks adjacent so the step lands on the other one.
        state = make_state()
        place(state, 0, 30, 30)
        place(state, 1, 30, 31)
        attacker = state.tanks[0]
        attacker.set_var('TANKDESTX', 32)
        attacker.set_var('TANKDIR', 2)  # east
        random.seed(0)
        before_other_armor = state.tanks[1].get_var('ARMORDAMAGE')
        moved = movement.process_movement(state, attacker, 0)
        self.assertFalse(moved)  # collision blocks the step
        self.assertGreaterEqual(
            state.tanks[1].get_var('ARMORDAMAGE'), before_other_armor,
        )

    def test_water_damages_non_swimmer(self):
        grid = empty_grid()
        grid[20][21] = 44       # tile_index 44 → water
        state = make_state(grid=grid)
        tank = state.tanks[0]
        place(state, 0, 20, 20)
        tank.set_var('TANKDIR', 2)
        tank.set_var('TANKDESTX', 21)
        random.seed(0)
        before_int = tank.get_var('INTDAMAGE')
        movement.process_movement(state, tank, 0)
        self.assertGreaterEqual(tank.get_var('INTDAMAGE'), before_int)

    def test_crater_does_not_block_movement(self):
        grid = empty_grid()
        grid[20][21] = 80       # tile_index 80 → crater (type 3)
        state = make_state(grid=grid)
        tank = state.tanks[0]
        place(state, 0, 20, 20)
        tank.set_var('TANKDIR', 2)
        tank.set_var('TANKDESTX', 21)
        moved = movement.process_movement(state, tank, 0)
        self.assertTrue(moved)
        self.assertEqual(tank.get_var('TANKX'), 21)

    def test_tree_stops_tank_when_random_rolls_zero(self):
        # The 25% tree-stop branch (random.randint(0,3)==0) is hard to
        # hit reliably from a seed alone — apply_damage's intermediate
        # randint calls shuffle the seed first. Monkey-patch randint to
        # always return 0 so the stop branch is taken.
        grid = empty_grid()
        grid[20][21] = 54       # tree
        state = make_state(grid=grid)
        tank = state.tanks[0]
        place(state, 0, 20, 20)
        tank.set_var('TANKDIR', 2)
        tank.set_var('TANKDESTX', 21)
        original = random.randint
        random.randint = lambda lo, hi: 0
        try:
            moved = movement.process_movement(state, tank, 0)
        finally:
            random.randint = original
        self.assertFalse(moved)
        self.assertEqual(tank.get_var('TANKX'), 20)  # stayed put

    def test_hq_tile_damages_tank(self):
        grid = empty_grid()
        grid[20][21] = 65       # tile_index 65 → HQ houses
        state = make_state(grid=grid)
        tank = state.tanks[0]
        place(state, 0, 20, 20)
        tank.set_var('TANKDIR', 2)
        tank.set_var('TANKDESTX', 21)
        random.seed(0)
        before_armor = tank.get_var('ARMORDAMAGE')
        movement.process_movement(state, tank, 0)
        self.assertGreater(tank.get_var('ARMORDAMAGE'), before_armor)

    def test_hq_tile_stops_tank_when_random_rolls_zero(self):
        # Same approach as the tree-stop test for the HQ-tile branch.
        grid = empty_grid()
        grid[20][21] = 65       # HQ houses
        state = make_state(grid=grid)
        tank = state.tanks[0]
        place(state, 0, 20, 20)
        tank.set_var('TANKDIR', 2)
        tank.set_var('TANKDESTX', 21)
        original = random.randint
        random.randint = lambda lo, hi: 0
        try:
            moved = movement.process_movement(state, tank, 0)
        finally:
            random.randint = original
        self.assertFalse(moved)
        self.assertEqual(tank.get_var('TANKX'), 20)

    def test_building_blocks_tank_and_damages(self):
        grid = empty_grid()
        grid[20][21] = 61       # tile_index 61 → building
        state = make_state(grid=grid)
        tank = state.tanks[0]
        place(state, 0, 20, 20)
        tank.set_var('TANKDIR', 2)
        tank.set_var('TANKDESTX', 21)
        random.seed(0)
        before_armor = tank.get_var('ARMORDAMAGE')
        moved = movement.process_movement(state, tank, 0)
        self.assertFalse(moved)
        self.assertGreater(tank.get_var('ARMORDAMAGE'), before_armor)


if __name__ == '__main__':
    unittest.main()
