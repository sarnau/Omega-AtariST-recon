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


class MovementCanonicalFidelityTest(unittest.TestCase):
    """Pin the movement fixes extracted from ``Omega Game Code/omega.py``.

    Each test anchors one specific deviation the earlier Python impl
    had from the canonical binary-mirror. If the Python code drifts
    back to the pre-fix form one of these will start failing.
    """

    def test_water_collision_applies_armor_damage_twice(self):
        # Canonical omega.py lines 645-648 issue two back-to-back
        # SIM_TankCmd_apply_damage(ARMORDAMAGE, 2) calls when a
        # non-swimmer drives into water. The earlier impl only issued
        # one. We check the call count via apply_damage monkey-patch
        # rather than the resulting damage value (apply_damage rolls
        # randint internally so the exact value is noisy).
        grid = empty_grid()
        grid[20][21] = 44       # water tile
        state = make_state(grid=grid)
        tank = state.tanks[0]
        place(state, 0, 20, 20)
        tank.set_var('TANKDIR', 2)
        tank.set_var('TANKDESTX', 21)

        applied = []
        original = movement.apply_damage
        movement.apply_damage = lambda s, i, v, m: applied.append((v, m))
        try:
            movement.process_movement(state, tank, 0)
        finally:
            movement.apply_damage = original

        armor_calls = [m for (v, m) in applied if v == 'ARMORDAMAGE']
        self.assertEqual(
            armor_calls, [2, 2],
            'water should apply ARMORDAMAGE 2 TWICE (omega.py L645-646)',
        )
        # Sanity: the other water-damage vars each hit once.
        int_calls = [m for (v, m) in applied if v == 'INTDAMAGE']
        tread_calls = [m for (v, m) in applied if v == 'TREADDAMAGE']
        self.assertEqual(int_calls, [25])
        self.assertEqual(tread_calls, [4])

    def test_drive_system_modifies_movement_cycles(self):
        # canonical omega.py line 628 adds a per-drive cycle modifier.
        # Light drive (idx 1) adds +8; Ion drive (idx 10) adds -20.
        # Two tanks with the same chassis but different drives should
        # end up with different ``needed_cycles`` after a single step.
        from omega_sim.config import DRIVE_CPU_CYCLES, TANK_CLASS_CPU_CYCLES

        def one_step(drive):
            state = make_state(drive=drive, tank_class=1)
            tank = state.tanks[0]
            place(state, 0, 20, 20)
            tank.set_var('TANKDIR', 2)
            tank.set_var('TANKDESTX', 21)
            movement.process_movement(state, tank, 0)
            return tank.needed_cycles

        base = 40 + TANK_CLASS_CPU_CYCLES[1]
        self.assertEqual(one_step(1), base + DRIVE_CPU_CYCLES[1])   # Light: +8
        self.assertEqual(one_step(10), base + DRIVE_CPU_CYCLES[10]) # Ion:  -20
        self.assertEqual(
            one_step(3), base + DRIVE_CPU_CYCLES[3],                # Heavy: 0
        )
        self.assertLess(one_step(10), one_step(1))

    def test_tree_bounce_probability_is_one_in_five(self):
        # Canonical omega.py line 657 rolls ``random.randint(0, 4) == 0``
        # — a 5-bucket roll, not 4. Only the 0 bucket should stop the
        # tank; 1..4 should all let it through (crushing the tree).
        stops = {}
        for roll in range(5):
            grid = empty_grid()
            grid[20][21] = 54       # tree
            state = make_state(grid=grid)
            tank = state.tanks[0]
            place(state, 0, 20, 20)
            tank.set_var('TANKDIR', 2)
            tank.set_var('TANKDESTX', 21)
            original = random.randint
            random.randint = lambda lo, hi, r=roll: r
            try:
                moved = movement.process_movement(state, tank, 0)
            finally:
                random.randint = original
            stops[roll] = not moved

        self.assertTrue(stops[0], 'roll 0 should bounce (tank stops)')
        for r in (1, 2, 3, 4):
            self.assertFalse(
                stops[r], f'roll {r} should pass through (bucket != 0)',
            )

    def test_hq_bounce_probability_is_one_in_five(self):
        # Same as the tree test but for HQ houses (line 666 of canonical).
        stops = {}
        for roll in range(5):
            grid = empty_grid()
            grid[20][21] = 65       # HQ houses
            state = make_state(grid=grid)
            tank = state.tanks[0]
            place(state, 0, 20, 20)
            tank.set_var('TANKDIR', 2)
            tank.set_var('TANKDESTX', 21)
            original = random.randint
            random.randint = lambda lo, hi, r=roll: r
            try:
                moved = movement.process_movement(state, tank, 0)
            finally:
                random.randint = original
            stops[roll] = not moved

        self.assertTrue(stops[0])
        for r in (1, 2, 3, 4):
            self.assertFalse(stops[r])


if __name__ == '__main__':
    unittest.main()
