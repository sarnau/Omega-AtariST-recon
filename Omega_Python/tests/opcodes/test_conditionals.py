"""The HQ-object conditionals compare against the start squares (ifobj.c)."""

import unittest

from tests.opcodes._common import make_state, set_pcode

from omega_sim.sim.opcodes import conditionals


class ConditionalsCoverageTest(unittest.TestCase):
    def _label_pcode(self):
        # Branch label 0x0010, then padding.
        return bytes([0x00, 0x10, 0x00])

    def test_object_is_enemy_hq_compares_the_enemy_start_square(self):
        """ifobj.c objehq(): OBJY/OBJX == strty/strtx[2 - team].

        There is no OBJDIST gate. With no HQs (both squares 0,0) a
        cleared OBJX/OBJY matches, and the branch is taken.
        """
        state = make_state()
        tank = state.tanks[0]          # TEAM_1
        tank.set_var('OBJDIST', 0)
        set_pcode(tank, self._label_pcode())
        conditionals.op_if_object_is_enemy_hq(state, tank)
        self.assertEqual(tank.pc, 0x10)

    def test_object_is_ally_hq_compares_the_own_start_square(self):
        """ifobj.c objally(): OBJY/OBJX == strty/strtx[team - 1]."""
        state = make_state()
        tank = state.tanks[1]          # TEAM_2
        state.strty[1], state.strtx[1] = 30, 31
        tank.set_var('OBJY', 30)
        tank.set_var('OBJX', 31)
        set_pcode(tank, self._label_pcode())
        conditionals.op_if_object_is_ally_hq(state, tank)
        self.assertEqual(tank.pc, 0x10)
        tank.set_var('OBJX', 32)
        set_pcode(tank, self._label_pcode())
        conditionals.op_if_object_is_ally_hq(state, tank)
        self.assertEqual(tank.pc, 2)

    def test_hq_object_tests_are_false_without_a_team(self):
        """ifobj.c: ``if (simcpu.tkteams[simcur]) ... else simthen(0)``."""
        state = make_state(n=3)        # all TEAM_NONE
        tank = state.tanks[0]
        for op in (conditionals.op_if_object_is_enemy_hq,
                   conditionals.op_if_object_is_ally_hq):
            set_pcode(tank, self._label_pcode())
            op(state, tank)
            self.assertEqual(tank.pc, 2)


if __name__ == '__main__':
    unittest.main()
