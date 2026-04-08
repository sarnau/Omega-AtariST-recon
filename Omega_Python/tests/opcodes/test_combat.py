"""Early-out branches in ``combat.fire_weapon`` and the shield-shift path."""

import random
import unittest

from tests.opcodes._common import make_state

from omega_sim.config import SHIELD_PROTECTION_SHIFT
from omega_sim.sim.opcodes import combat


class CombatCoverageTest(unittest.TestCase):
    def test_fire_skipped_when_weapon_destroyed(self):
        state = make_state()
        tank = state.tanks[0]
        tank.set_var('WEAPDAMAGE', 100)
        before = list(state.visual_events)
        combat.fire_weapon(state, tank, 10, 10)
        self.assertEqual(state.visual_events, before)

    def test_fire_skipped_when_no_weapon_equipped(self):
        state = make_state(weapon=0)
        tank = state.tanks[0]
        before = list(state.visual_events)
        combat.fire_weapon(state, tank, 10, 10)
        self.assertEqual(state.visual_events, before)

    def test_fire_skipped_when_out_of_fuel(self):
        state = make_state()
        tank = state.tanks[0]
        tank.set_var('FUELLEVEL', 0)
        before = list(state.visual_events)
        combat.fire_weapon(state, tank, 10, 10)
        self.assertEqual(state.visual_events, before)

    def test_fire_skipped_when_shield_up(self):
        state = make_state()
        tank = state.tanks[0]
        tank.shield_up = True
        before = list(state.visual_events)
        combat.fire_weapon(state, tank, 10, 10)
        self.assertEqual(state.visual_events, before)

    def test_damage_against_shielded_target_uses_shift(self):
        # Shielded target should take a per-weapon-shifted damage roll.
        # We just confirm the code path runs (shifts max_dmg by the
        # weapon's SHIELD_PROTECTION_SHIFT entry) without exception.
        state = make_state()
        attacker = state.tanks[0]
        target = state.tanks[1]
        target.shield_up = True
        random.seed(0)
        before_int = target.get_var('INTDAMAGE')
        combat.damage_tank_by_weapon(state, attacker, 1)
        # Some damage may or may not have been applied depending on
        # the random roll, but the call must have completed.
        self.assertGreaterEqual(target.get_var('INTDAMAGE'), before_int)
        self.assertGreater(SHIELD_PROTECTION_SHIFT[attacker.weapon - 1], 0)


if __name__ == '__main__':
    unittest.main()
