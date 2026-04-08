"""Branch-to-with-push, the goto/gosub aliases, and the no-op."""

import unittest

from tests.opcodes._common import make_state, set_pcode

from omega_sim.sim.opcodes import control


class ControlCoverageTest(unittest.TestCase):
    def test_branch_to_with_bit15_set_pushes_return_address(self):
        # Encoded label: 0x80 0x10 → bit 15 set, target = 0x0010.
        state = make_state()
        tank = state.tanks[0]
        set_pcode(tank, [0x80, 0x10])
        before_stack_len = len(tank.call_stack)
        control.op_branch_to(state, tank)
        self.assertEqual(tank.pc, 0x10)
        self.assertEqual(len(tank.call_stack), before_stack_len + 1)

    def test_op_goto_is_alias_for_branch_to(self):
        state = make_state()
        tank = state.tanks[0]
        set_pcode(tank, [0x00, 0x05])
        control.op_goto(state, tank)
        self.assertEqual(tank.pc, 5)

    def test_op_gosub_pushes_and_jumps(self):
        state = make_state()
        tank = state.tanks[0]
        set_pcode(tank, [0x00, 0x07])
        before = len(tank.call_stack)
        control.op_gosub(state, tank)
        self.assertEqual(tank.pc, 7)
        self.assertEqual(len(tank.call_stack), before + 1)

    def test_op_nop_is_a_no_op(self):
        state = make_state()
        tank = state.tanks[0]
        # Snapshot: nothing on the tank should change.
        snapshot = (tank.pc, tuple(tank.vars), tuple(tank.user_vars))
        control.op_nop(state, tank)
        self.assertEqual(
            (tank.pc, tuple(tank.vars), tuple(tank.user_vars)),
            snapshot,
        )


if __name__ == '__main__':
    unittest.main()
