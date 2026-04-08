"""Branches in ``omega_sim/sim/opcodes/_helpers.py``."""

import unittest

from tests.opcodes._common import make_state, set_pcode

from omega_sim.sim.opcodes._helpers import (
    _do_push, burn_fuel, calc_direction_to, read_byte,
)


class HelpersCoverageTest(unittest.TestCase):
    def test_read_byte_wraps_pc_at_end_of_pcode(self):
        # An off-the-end PC silently wraps to 0 (canonical reset).
        state = make_state()
        tank = state.tanks[0]
        set_pcode(tank, [0xAB, 0xCD])
        tank.pc = 5
        b = read_byte(tank)
        self.assertEqual(b, 0xAB)
        self.assertEqual(tank.pc, 1)

    def test_burn_fuel_short_circuits_when_already_empty(self):
        # FUELLEVEL=0 → return immediately (no SHIELDUP toggling).
        state = make_state()
        tank = state.tanks[0]
        tank.set_var('FUELLEVEL', 0)
        tank.shield_up = True
        tank.fuel_cycle_weight = 1   # would otherwise tip over
        burn_fuel(tank)
        self.assertEqual(tank.get_var('FUELLEVEL'), 0)
        self.assertTrue(tank.shield_up)  # still up — never reached the drop

    def test_burn_fuel_drops_shield_when_fuel_runs_out(self):
        # FUELLEVEL=1 + weight tipping over should both burn the cell
        # AND lower the shield (canonical SIM_tank_burn_fuel_cycle).
        state = make_state()
        tank = state.tanks[0]
        tank.set_var('FUELLEVEL', 1)
        tank.shield_up = True
        tank.fuel_cycle_weight = 1
        burn_fuel(tank)
        self.assertEqual(tank.get_var('FUELLEVEL'), 0)
        self.assertFalse(tank.shield_up)

    def test_do_push_drops_oldest_when_stack_full(self):
        # 8 entries already on the stack — the next push drops the oldest.
        state = make_state()
        tank = state.tanks[0]
        tank.call_stack = [10, 20, 30, 40, 50, 60, 70, 80]
        tank.pc = 999
        _do_push(tank)
        self.assertEqual(len(tank.call_stack), 8)
        self.assertEqual(tank.call_stack[0], 20)
        self.assertEqual(tank.call_stack[-1], 999)

    def test_calc_direction_to_returns_zero_at_origin(self):
        # Same point → direction 0 (the canonical doesn't care which).
        self.assertEqual(calc_direction_to(5, 5, 5, 5), 0)


if __name__ == '__main__':
    unittest.main()
