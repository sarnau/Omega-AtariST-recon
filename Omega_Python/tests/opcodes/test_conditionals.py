"""The ``OBJDIST==0`` early-out in the two HQ-object conditionals."""

import unittest

from tests.opcodes._common import make_state, set_pcode

from omega_sim.sim.opcodes import conditionals


class ConditionalsCoverageTest(unittest.TestCase):
    def _two_byte_label_pcode(self):
        # Branch handler reads 2 operand bytes; 0x00 0x00 = "no jump".
        return bytes([0x00, 0x00, 0x00])

    def test_object_is_enemy_hq_branches_false_when_objdist_zero(self):
        state = make_state()
        tank = state.tanks[0]
        tank.set_var('OBJDIST', 0)
        set_pcode(tank, self._two_byte_label_pcode())
        conditionals.op_if_object_is_enemy_hq(state, tank)
        self.assertEqual(tank.pc, 2)  # operand consumed, no jump

    def test_object_is_ally_hq_branches_false_when_objdist_zero(self):
        state = make_state()
        tank = state.tanks[0]
        tank.set_var('OBJDIST', 0)
        set_pcode(tank, self._two_byte_label_pcode())
        conditionals.op_if_object_is_ally_hq(state, tank)
        self.assertEqual(tank.pc, 2)


if __name__ == '__main__':
    unittest.main()
