"""Shield raise, repair effect, and CommLink ally branches."""

import random
import unittest

from tests.opcodes._common import make_state

from omega_sim.config import (
    SPECIAL_COMMLINK, SPECIAL_REPAIR_KIT, SPECIAL_SHIELD,
)
from omega_sim.sim.opcodes import special


class SpecialCoverageTest(unittest.TestCase):
    def test_raise_shield_with_item_sets_shield_up(self):
        state = make_state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SHIELD] = True
        special.op_raise_shield(state, tank)
        self.assertTrue(tank.shield_up)

    def test_raise_shield_without_item_does_nothing(self):
        state = make_state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SHIELD] = False
        special.op_raise_shield(state, tank)
        self.assertFalse(tank.shield_up)

    def test_repair_consumes_kit_and_reduces_damage(self):
        state = make_state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_REPAIR_KIT] = True
        tank.set_var('KITSLEFT', 4)
        tank.set_var('TREADDAMAGE', 80)
        random.seed(0)
        special.op_repair_treads(state, tank)
        self.assertEqual(tank.get_var('KITSLEFT'), 3)
        self.assertLess(tank.get_var('TREADDAMAGE'), 80)

    def test_repair_armor_scanner_int_weapon_dispatch(self):
        # Hit the four other repair entry points so they're covered too.
        state = make_state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_REPAIR_KIT] = True
        for var, op in (
            ('SCANDAMAGE', special.op_repair_scanner),
            ('INTDAMAGE',  special.op_repair_internal),
            ('ARMORDAMAGE', special.op_repair_armor),
            ('WEAPDAMAGE', special.op_repair_weapon),
        ):
            tank.set_var('KITSLEFT', 4)
            tank.set_var(var, 50)
            random.seed(1)
            op(state, tank)
            self.assertLess(tank.get_var(var), 50)

    def test_copy_commlink_data_with_ally_having_no_enemy(self):
        # Ally has no last-scanned enemy → ALLYENEMYDIR must be 0.
        state = make_state(n=2)
        for i in (0, 1):
            state.tanks[i].special_items[SPECIAL_COMMLINK] = True
            state.tanks[i].team = 1
        state.commlink_enabled.add(1)
        state.tanks[1].set_var('ENEMYDIST', 0)
        special.op_copy_commlink_data(state, state.tanks[0])
        self.assertEqual(state.tanks[0].get_var('ALLYENEMYDIR'), 0)


if __name__ == '__main__':
    unittest.main()
