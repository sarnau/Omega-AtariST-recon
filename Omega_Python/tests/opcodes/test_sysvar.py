"""Round-trip every SYSVAR + the user-var bank.

The encoded operand format (``read_var_or_value`` / ``write_var_at``)
is the canonical way the VM addresses storage:

  0x00..0x7F           literal value (only when reading)
  0x80..0xAF           user variable N  (N = byte & 0x7F, < 0x30)
  0xB0..0xFB           system variable N (N = byte & 0x7F, idx>=0x30)

These tests verify (a) that every named SYSVAR slot round-trips
through ``get_var``/``set_var``, (b) that the encoded reader picks
up writes done by name, and (c) that user_vars and system vars are
held in separate storage so 0x86 (user var 6) cannot collide with
sysvar OBJY (also at slot 6).
"""

import random
import unittest

from tests.opcodes._common import make_state, set_pcode

from omega_sim.config import SYSVAR
from omega_sim.sim.opcodes._helpers import read_var_or_value, write_var_at


class SystemVariableTest(unittest.TestCase):
    def setUp(self):
        random.seed(0)
        self.state = make_state()
        self.tank = self.state.tanks[0]

    # ---------- get/set round-trip ----------

    def test_every_sysvar_is_round_trippable_by_name(self):
        # Direction-typed vars are normalized to 0..7, so probe them
        # with a value inside that range.
        for idx, name in SYSVAR.items():
            value = 5 if name in ('TANKDIR', 'SCANDIR') else 42
            self.tank.set_var(name, value)
            self.assertEqual(self.tank.get_var(name), value,
                             f'{name} round-trip')

    def test_direction_vars_are_normalized_to_0_7(self):
        self.tank.set_var('TANKDIR', 42)
        self.assertEqual(self.tank.get_var('TANKDIR'), 42 & 7)
        self.tank.set_var('SCANDIR', 100)
        self.assertEqual(self.tank.get_var('SCANDIR'), 100 & 7)

    def test_unknown_sysvar_name_raises(self):
        with self.assertRaises(KeyError):
            self.tank.set_var('NOPE', 1)
        with self.assertRaises(KeyError):
            self.tank.get_var('NOPE')

    # ---------- encoded operand reader / writer ----------

    def test_read_var_or_value_literal(self):
        set_pcode(self.tank, [0x2A])    # high bit clear → literal 42
        self.assertEqual(read_var_or_value(self.tank), 0x2A)

    def test_read_var_or_value_user_bank(self):
        # 0x80..0xAF → user var
        self.tank.user_vars[6] = 77
        set_pcode(self.tank, [0x86])
        self.assertEqual(read_var_or_value(self.tank), 77)

    def test_read_var_or_value_system_bank(self):
        # idx >= 0x30 selects the system bank.
        # FUELLEVEL is at SYSVAR slot 0x12 → encoded byte 0x80|(0x30+0x12)=0xC2
        encoded = 0x80 | (0x30 + 0x12)
        self.tank.set_var('FUELLEVEL', 88)
        set_pcode(self.tank, [encoded])
        self.assertEqual(read_var_or_value(self.tank), 88)

    def test_write_var_at_user_bank(self):
        write_var_at(self.tank, 0x80 | 0x05, 33)
        self.assertEqual(self.tank.user_vars[5], 33)

    def test_write_var_at_system_byte_lands_in_a_user_variable(self):
        # operand.c opset(): tr_reg[R_USER + (reg & 31)] = clamp(val).
        # INTDAMAGE's operand byte 0x80|(0x30+0x11) = 0xC1 writes user
        # variable 0xC1 & 31 = 1, never the system register.
        encoded = 0x80 | (0x30 + 0x11)
        write_var_at(self.tank, encoded, 250)  # over 100 → clamp
        self.assertEqual(self.tank.user_vars[1], 100)
        self.assertEqual(self.tank.get_var('INTDAMAGE'), 0)
        write_var_at(self.tank, encoded, -50)  # under 0 → clamp
        self.assertEqual(self.tank.user_vars[1], 0)

    def test_user_and_system_vars_have_separate_storage(self):
        # User var 6 must NOT alias with sysvar OBJY (also slot 6).
        self.tank.set_var('OBJY', 17)
        self.tank.user_vars[6] = 88
        self.assertEqual(self.tank.get_var('OBJY'), 17)
        self.assertEqual(self.tank.user_vars[6], 88)

    def test_set_var_clamps_to_byte(self):
        # Non-direction vars are masked to 8 bits on write.
        self.tank.set_var('FUELLEVEL', 0x1FF)
        self.assertEqual(self.tank.get_var('FUELLEVEL'), 0xFF)


if __name__ == '__main__':
    unittest.main()
