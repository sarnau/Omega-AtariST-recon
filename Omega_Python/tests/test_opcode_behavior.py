"""Behavioral tests for every opcode group.

Complements ``test_cycle_costs.py`` (cycle-cost pinning) and
``test_special_items.py`` (special-item opcodes). This file tests the
**behavioral semantics** of each remaining handler: movement/turning,
combat/fire, scanning/detection, conditionals, and control flow.

Each test directly calls the opcode handler with a hand-built state,
then asserts that the handler mutated the correct system variables.
"""

import random
import unittest

from tests.opcodes._common import empty_grid, fake_tank_data, make_state, place, set_pcode

from omega_sim.config import (
    OBJECT_TYPE_HOUSES_HQ, OBJECT_TYPE_TREE, WEAPON_MAX_RANGE,
)
from omega_sim.sim.opcodes.movement import (
    op_move_forward, op_move_backward,
    op_turn_tank_left, op_turn_tank_right,
    op_turn_to_direction, op_turn_to_xy,
    op_turn_to_face_enemy_hq, op_turn_to_face_enemy_tank,
    op_align_tank_with_scanner,
    process_movement,
)
from omega_sim.sim.opcodes.combat import (
    fire_weapon, op_fire_at_closest_object, op_fire_at_obstruction,
    op_fire_at_xy, op_fire_at_enemy_tank, op_fire_at_tank_dir,
    op_fire_at_scanner_dir, op_fire_at_enemy_hq,
)
from omega_sim.sim.opcodes.scanning import (
    do_scan, _detect,
    op_scan_for_enemy_tank, op_scan_for_closest_object,
    op_scan_for_enemy_hq, op_scan_for_enemy_hq_xy,
    op_rotate_scanner_left, op_rotate_scanner_right,
    op_rotate_scanner_to, op_rotate_scanner_to_xy,
    op_rotate_scanner_to_face_enemy, op_rotate_scanner_to_face_enemy_hq,
    op_align_scanner_with_tank,
    op_detect_obstruction_at_dir, op_detect_at_tank_dir,
    op_detect_at_scanner_dir,
    LOCK_IS_ENEMY,
)
from omega_sim.sim.opcodes.conditionals import (
    op_if_treads_functional, op_if_treads_not_functional,
    op_if_fuel_remaining, op_if_fuel_empty,
    op_if_weapon_functional, op_if_weapon_not_functional,
    op_if_scanner_functional, op_if_scanner_not_functional,
    op_if_scanner_aligned, op_if_scanner_not_aligned,
    op_if_shield_up, op_if_shield_down,
    op_if_movement_obstructed, op_if_movement_not_obstructed,
    op_if_enemy_found, op_if_enemy_not_found,
    op_if_object_found, op_if_object_not_found,
    op_if_enemy_hq_found, op_if_enemy_hq_not_found,
    op_if_within_weapon_range, op_if_beyond_weapon_range,
    op_if_obj_within_range, op_if_obj_beyond_range,
    op_if_hq_within_range, op_if_hq_beyond_range,
    op_if_tank_facing_enemy, op_if_tank_not_facing_enemy,
    op_if_facing_xy, op_if_not_facing_xy,
    op_if_facing_enemy_hq, op_if_not_facing_enemy_hq,
    op_if_obstruction_is_enemy_hq, op_if_obstruction_ally_hq,
    op_if_any_key_pressed,
    op_if_ally_active, op_if_ally_inactive,
    op_if_var_cmp_value, op_if_var_cmp_var_plus, op_if_var_cmp_var_minus,
    op_if_being_scanned, op_if_not_being_scanned,
    op_if_scanner_locked, op_if_scanner_unlocked,
    op_if_remote_available, op_if_remote_unavailable,
    op_if_kit_available, op_if_kit_unavailable,
    op_if_object_is_enemy_hq, op_if_object_is_ally_hq,
)
from omega_sim.sim.opcodes.control import (
    op_branch_to, op_do_gosub, op_resume,
    op_goto, op_gosub,
    op_set_var, op_set_var_plus, op_set_var_minus,
    op_get_random, op_get_random_to, op_get_distance,
    op_self_destruct, op_beep, op_break, op_nop,
)
from omega_sim.sim.opcodes.special import op_key_pressed
from omega_sim.sim.opcodes._helpers import read_byte
from omega_sim.sim.sim_state import SimState


# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------

BRANCH_TARGET = 0x0020  # default target for branch tests


def _label(target=BRANCH_TARGET):
    """Encode a 2-byte plain branch label (bit 15 clear)."""
    return [(target >> 8) & 0x7F, target & 0xFF]


# ===================================================================
# MOVEMENT
# ===================================================================

class MovementOpcodeTest(unittest.TestCase):
    """MOVE FORWARD/BACKWARD destination calculation."""

    def setUp(self):
        self.state = make_state()
        self.tank = self.state.tanks[0]
        place(self.state, 0, 30, 30)

    def test_forward_north(self):
        self.tank.set_var('TANKDIR', 0)
        set_pcode(self.tank, [3])
        op_move_forward(self.state, self.tank)
        self.assertEqual(self.tank.get_var('TANKDESTY'), 27)
        self.assertEqual(self.tank.get_var('TANKDESTX'), 30)

    def test_forward_southeast(self):
        self.tank.set_var('TANKDIR', 3)
        set_pcode(self.tank, [5])
        op_move_forward(self.state, self.tank)
        self.assertEqual(self.tank.get_var('TANKDESTY'), 35)
        self.assertEqual(self.tank.get_var('TANKDESTX'), 35)

    def test_forward_clamped_to_map(self):
        place(self.state, 0, 2, 2)
        self.tank.set_var('TANKDIR', 0)
        set_pcode(self.tank, [10])
        op_move_forward(self.state, self.tank)
        self.assertEqual(self.tank.get_var('TANKDESTY'), 0)

    def test_backward_reverses_direction(self):
        self.tank.set_var('TANKDIR', 0)  # facing N, backward = S
        set_pcode(self.tank, [3])
        op_move_backward(self.state, self.tank)
        self.assertEqual(self.tank.get_var('TANKDESTY'), 33)
        self.assertEqual(self.tank.get_var('TANKDESTX'), 30)


class TurnOpcodeTest(unittest.TestCase):
    """All turn opcodes modify TANKDIR correctly."""

    def setUp(self):
        self.state = make_state()
        self.tank = self.state.tanks[0]
        place(self.state, 0, 30, 30)

    def test_turn_left(self):
        self.tank.set_var('TANKDIR', 2)
        set_pcode(self.tank, [1])
        op_turn_tank_left(self.state, self.tank)
        self.assertEqual(self.tank.get_var('TANKDIR'), 1)

    def test_turn_left_wraps(self):
        self.tank.set_var('TANKDIR', 0)
        set_pcode(self.tank, [2])
        op_turn_tank_left(self.state, self.tank)
        self.assertEqual(self.tank.get_var('TANKDIR'), 6)

    def test_turn_right(self):
        self.tank.set_var('TANKDIR', 2)
        set_pcode(self.tank, [3])
        op_turn_tank_right(self.state, self.tank)
        self.assertEqual(self.tank.get_var('TANKDIR'), 5)

    def test_turn_to_direction(self):
        set_pcode(self.tank, [5])
        op_turn_to_direction(self.state, self.tank)
        self.assertEqual(self.tank.get_var('TANKDIR'), 5)

    def test_turn_to_xy(self):
        set_pcode(self.tank, [35, 35])  # SE diagonal, unambiguous
        op_turn_to_xy(self.state, self.tank)
        self.assertEqual(self.tank.get_var('TANKDIR'), 3)

    def test_turn_to_face_enemy_hq(self):
        self.tank.set_var('ENEMYHQX', 30)
        self.tank.set_var('ENEMYHQY', 20)
        op_turn_to_face_enemy_hq(self.state, self.tank)
        self.assertEqual(self.tank.get_var('TANKDIR'), 0)

    def test_turn_to_face_enemy_tank(self):
        self.tank.set_var('ENEMYX', 35)
        self.tank.set_var('ENEMYY', 35)
        op_turn_to_face_enemy_tank(self.state, self.tank)
        self.assertEqual(self.tank.get_var('TANKDIR'), 3)

    def test_align_tank_with_scanner(self):
        self.tank.set_var('SCANDIR', 5)
        self.tank.set_var('TANKDIR', 0)
        op_align_tank_with_scanner(self.state, self.tank)
        self.assertEqual(self.tank.get_var('TANKDIR'), 5)


class ProcessMovementTest(unittest.TestCase):
    """Per-tick movement: position change, collision, terrain damage."""

    def setUp(self):
        self.state = make_state()
        self.tank = self.state.tanks[0]
        place(self.state, 0, 30, 30)

    def test_moves_toward_destination(self):
        self.tank.set_var('TANKDESTY', 28)
        self.tank.set_var('TANKDESTX', 30)
        self.assertTrue(process_movement(self.state, self.tank, 0))
        self.assertEqual(self.tank.get_var('TANKY'), 29)

    def test_no_move_when_at_destination(self):
        self.assertFalse(process_movement(self.state, self.tank, 0))

    def test_destroyed_treads_cancel_movement(self):
        self.tank.set_var('TANKDESTY', 28)
        self.tank.set_var('TREADDAMAGE', 100)
        self.assertFalse(process_movement(self.state, self.tank, 0))
        self.assertEqual(self.tank.get_var('TANKDESTX'), 30)

    def test_tank_tank_collision_damage(self):
        place(self.state, 1, 29, 30)
        self.tank.set_var('TANKDESTY', 28)
        random.seed(42)
        self.assertFalse(process_movement(self.state, self.tank, 0))
        self.assertGreater(self.tank.get_var('ARMORDAMAGE'), 0)
        self.assertGreater(self.state.tanks[1].get_var('ARMORDAMAGE'), 0)

    def test_building_collision_stops_tank(self):
        self.tank.set_var('TANKDESTY', 28)
        self.state.battlefield.grid[29][30] = 61  # type 6 (buildings)
        random.seed(42)
        self.assertFalse(process_movement(self.state, self.tank, 0))
        self.assertGreater(self.tank.get_var('ARMORDAMAGE'), 0)


# ===================================================================
# COMBAT
# ===================================================================

class FireWeaponTest(unittest.TestCase):
    """Core fire_weapon: hit, miss, shield, destroyed weapon."""

    def setUp(self):
        self.state = make_state(weapon=4)
        place(self.state, 0, 30, 30)
        place(self.state, 1, 30, 32)
        self.attacker = self.state.tanks[0]
        self.target = self.state.tanks[1]

    def test_hit(self):
        random.seed(42)
        fire_weapon(self.state, self.attacker, 30, 32)
        self.assertGreater(self.target.get_var('ARMORDAMAGE'), 0)

    def test_miss(self):
        place(self.state, 1, 10, 10)
        random.seed(42)
        fire_weapon(self.state, self.attacker, 30, 34)
        self.assertEqual(self.target.get_var('ARMORDAMAGE'), 0)

    def test_shield_reduces_damage(self):
        self.target.shield_up = True
        random.seed(42)
        fire_weapon(self.state, self.attacker, 30, 32)
        self.assertGreater(self.target.get_var('ARMORDAMAGE'), 0)

    def test_attacker_shield_blocks_firing(self):
        self.attacker.shield_up = True
        fire_weapon(self.state, self.attacker, 30, 32)
        self.assertEqual(self.target.get_var('ARMORDAMAGE'), 0)

    def test_destroyed_weapon_blocks_firing(self):
        self.attacker.set_var('WEAPDAMAGE', 100)
        fire_weapon(self.state, self.attacker, 30, 32)
        self.assertEqual(self.target.get_var('ARMORDAMAGE'), 0)

    def test_destroys_tree(self):
        place(self.state, 1, 10, 10)
        self.state.battlefield.grid[30][31] = 54  # tree
        fire_weapon(self.state, self.attacker, 30, 34)
        self.assertNotEqual(self.state.battlefield.get_type(30, 31), OBJECT_TYPE_TREE)


class FireOpcodeTest(unittest.TestCase):
    """Each fire opcode reads the correct target vars."""

    def setUp(self):
        self.state = make_state(weapon=4)
        place(self.state, 0, 30, 30)
        place(self.state, 1, 30, 32)
        self.attacker = self.state.tanks[0]
        self.attacker.set_var('TANKDIR', 2)

    def _assert_hit(self, op_fn, **setup):
        """Call op_fn after applying setup vars, assert target took damage."""
        for var, val in setup.items():
            self.attacker.set_var(var, val)
        random.seed(42)
        op_fn(self.state, self.attacker)
        self.assertGreater(self.state.tanks[1].get_var('ARMORDAMAGE'), 0,
                           f'{op_fn.__name__} did not hit target')

    def test_fire_at_enemy_tank(self):
        self._assert_hit(op_fire_at_enemy_tank, ENEMYX=32, ENEMYY=30)

    def test_fire_at_closest_object(self):
        self._assert_hit(op_fire_at_closest_object, OBJX=32, OBJY=30)

    def test_fire_at_obstruction(self):
        self._assert_hit(op_fire_at_obstruction, OBSTACLEX=32, OBSTACLEY=30)

    def test_fire_at_xy(self):
        set_pcode(self.attacker, [32, 30])
        random.seed(42)
        op_fire_at_xy(self.state, self.attacker)
        self.assertGreater(self.state.tanks[1].get_var('ARMORDAMAGE'), 0)

    def test_fire_at_tank_dir(self):
        self._assert_hit(op_fire_at_tank_dir)

    def test_fire_at_scanner_dir(self):
        self._assert_hit(op_fire_at_scanner_dir, SCANDIR=2)

    def test_fire_at_enemy_hq(self):
        self._assert_hit(op_fire_at_enemy_hq, ENEMYHQX=32, ENEMYHQY=30)


# ===================================================================
# SCANNING
# ===================================================================

class ScannerRotationTest(unittest.TestCase):
    """Scanner rotation opcodes modify SCANDIR."""

    def setUp(self):
        self.state = make_state()
        self.tank = self.state.tanks[0]
        place(self.state, 0, 30, 30)

    def test_rotate_left(self):
        self.tank.set_var('SCANDIR', 3)
        set_pcode(self.tank, [2])
        op_rotate_scanner_left(self.state, self.tank)
        self.assertEqual(self.tank.get_var('SCANDIR'), 1)

    def test_rotate_left_wraps(self):
        self.tank.set_var('SCANDIR', 0)
        set_pcode(self.tank, [1])
        op_rotate_scanner_left(self.state, self.tank)
        self.assertEqual(self.tank.get_var('SCANDIR'), 7)

    def test_rotate_right(self):
        self.tank.set_var('SCANDIR', 3)
        set_pcode(self.tank, [2])
        op_rotate_scanner_right(self.state, self.tank)
        self.assertEqual(self.tank.get_var('SCANDIR'), 5)

    def test_rotate_to(self):
        set_pcode(self.tank, [6])
        op_rotate_scanner_to(self.state, self.tank)
        self.assertEqual(self.tank.get_var('SCANDIR'), 6)

    def test_rotate_to_xy(self):
        set_pcode(self.tank, [30, 20])  # x=30, y=20 => N
        op_rotate_scanner_to_xy(self.state, self.tank)
        self.assertEqual(self.tank.get_var('SCANDIR'), 0)

    def test_rotate_to_face_enemy(self):
        self.tank.set_var('ENEMYX', 35)
        self.tank.set_var('ENEMYY', 35)  # SE, unambiguous
        op_rotate_scanner_to_face_enemy(self.state, self.tank)
        self.assertEqual(self.tank.get_var('SCANDIR'), 3)

    def test_rotate_to_face_enemy_hq(self):
        self.tank.set_var('ENEMYHQX', 25)
        self.tank.set_var('ENEMYHQY', 25)  # NW, unambiguous
        op_rotate_scanner_to_face_enemy_hq(self.state, self.tank)
        self.assertEqual(self.tank.get_var('SCANDIR'), 7)

    def test_align_scanner_with_tank(self):
        self.tank.set_var('TANKDIR', 4)
        self.tank.set_var('SCANDIR', 0)
        op_align_scanner_with_tank(self.state, self.tank)
        self.assertEqual(self.tank.get_var('SCANDIR'), 4)


class DetectObstructionTest(unittest.TestCase):
    """DETECT OBSTRUCTION sets OBSTACLE* vars."""

    def setUp(self):
        self.state = make_state()
        self.tank = self.state.tanks[0]
        place(self.state, 0, 30, 30)
        place(self.state, 1, 10, 10)  # move other tank away

    def test_finds_tree(self):
        self.state.battlefield.grid[30][32] = 54  # tree
        set_pcode(self.tank, [2])  # E
        op_detect_obstruction_at_dir(self.state, self.tank)
        self.assertEqual(self.tank.get_var('OBSTACLEX'), 32)
        self.assertEqual(self.tank.get_var('OBSTACLEY'), 30)
        self.assertEqual(self.tank.get_var('OBSTACLEDIST'), 2)
        self.assertEqual(self.tank.get_var('OBSTACLETYPE'), OBJECT_TYPE_TREE)

    def test_finds_enemy_tank(self):
        place(self.state, 1, 29, 30)
        set_pcode(self.tank, [0])  # N
        op_detect_obstruction_at_dir(self.state, self.tank)
        self.assertEqual(self.tank.get_var('OBSTACLEDIST'), 1)

    def test_nothing_sets_zero(self):
        set_pcode(self.tank, [2])  # E, open ground
        op_detect_obstruction_at_dir(self.state, self.tank)
        self.assertEqual(self.tank.get_var('OBSTACLEDIST'), 0)
        self.assertEqual(self.tank.get_var('OBSTACLETYPE'), 0)

    def test_at_tank_dir(self):
        self.tank.set_var('TANKDIR', 2)
        self.state.battlefield.grid[30][31] = 54
        op_detect_at_tank_dir(self.state, self.tank)
        self.assertEqual(self.tank.get_var('OBSTACLEDIST'), 1)

    def test_at_scanner_dir(self):
        self.tank.set_var('SCANDIR', 4)
        self.state.battlefield.grid[31][30] = 54
        op_detect_at_scanner_dir(self.state, self.tank)
        self.assertEqual(self.tank.get_var('OBSTACLEDIST'), 1)

    def test_works_with_destroyed_scanner(self):
        """MOS works with a destroyed scanner: doscan.c:91-95 tests
        R_SCANDAMAGE only in the ``what < SK_OBSDIR`` branch."""
        self.tank.set_var('SCANDAMAGE', 100)
        self.tank.set_var('SCANDIR', 2)
        self.state.battlefield.grid[30][31] = 54
        op_detect_at_scanner_dir(self.state, self.tank)
        self.assertEqual(self.tank.get_var('OBSTACLEDIST'), 1)

    def test_range_limit_3(self):
        self.state.battlefield.grid[30][34] = 54  # dist=4, out of range
        set_pcode(self.tank, [2])
        op_detect_obstruction_at_dir(self.state, self.tank)
        self.assertEqual(self.tank.get_var('OBSTACLEDIST'), 0)


class ScanBehaviorTest(unittest.TestCase):
    """Scan dispatch: LOCKEDSTATE clearing, result zeroing, wrappers."""

    def setUp(self):
        self.state = make_state()
        self.tank = self.state.tanks[0]
        place(self.state, 0, 30, 30)

    def test_clears_lockedstate(self):
        self.tank.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | 1)
        do_scan(self.state, self.tank, 'enemy_tank')
        self.assertEqual(self.tank.get_var('LOCKEDSTATE'), 0)

    def test_zeros_result_on_no_find(self):
        place(self.state, 1, 60, 60)
        self.tank.set_var('ENEMYX', 99)
        do_scan(self.state, self.tank, 'enemy_tank')
        self.assertEqual(self.tank.get_var('ENEMYX'), 0)
        self.assertEqual(self.tank.get_var('ENEMYDIST'), 0)

    def test_noop_with_destroyed_scanner(self):
        self.tank.set_var('SCANDAMAGE', 100)
        self.tank.set_var('ENEMYX', 5)
        do_scan(self.state, self.tank, 'enemy_tank')
        self.assertEqual(self.tank.get_var('ENEMYX'), 0)

    def test_obstacle_preserves_lockedstate(self):
        self.tank.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | 1)
        _detect(self.state, self.tank, 0)
        self.assertEqual(self.tank.get_var('LOCKEDSTATE'), LOCK_IS_ENEMY | 1)

    def test_scan_wrappers_set_scanmode(self):
        """All scan opcodes dispatch to do_scan with the right mode."""
        cases = [
            # tnkrec.h SK_OBJECT 1, SK_ENEMY 2, SK_HQ 3 (doscan.c:67)
            (op_scan_for_enemy_tank, 2),
            (op_scan_for_closest_object, 1),
            (op_scan_for_enemy_hq, 3),
            (op_scan_for_enemy_hq_xy, 3),
        ]
        for fn, expected_mode in cases:
            fn(self.state, self.tank)
            self.assertEqual(self.tank.get_var('SCANMODE'), expected_mode,
                             f'{fn.__name__} set wrong SCANMODE')
            self.assertEqual(self.tank.needed_cycles, 8)


# ===================================================================
# CONDITIONALS — branch logic
# ===================================================================

class ConditionalBranchLogicTest(unittest.TestCase):
    """Each conditional branches on true, skips on false."""

    def setUp(self):
        self.state = make_state()
        self.tank = self.state.tanks[0]
        place(self.state, 0, 30, 30)

    def _check(self, op_fn, setup_true, setup_false, operand_bytes=None):
        """Assert op branches when true, skips the 2-byte label when false."""
        payload = list(operand_bytes or []) + _label()

        setup_true(self.tank)
        set_pcode(self.tank, payload)
        op_fn(self.state, self.tank)
        self.assertEqual(self.tank.pc, BRANCH_TARGET,
                         f'{op_fn.__name__} did not branch on true')

        setup_false(self.tank)
        set_pcode(self.tank, payload)
        op_fn(self.state, self.tank)
        self.assertEqual(self.tank.pc, len(operand_bytes or []) + 2,
                         f'{op_fn.__name__} did not skip on false')

    # ---- Chassis health ----

    def test_treads_functional(self):
        self._check(op_if_treads_functional,
                     lambda t: t.set_var('TREADDAMAGE', 50),
                     lambda t: t.set_var('TREADDAMAGE', 100))

    def test_treads_not_functional(self):
        self._check(op_if_treads_not_functional,
                     lambda t: t.set_var('TREADDAMAGE', 100),
                     lambda t: t.set_var('TREADDAMAGE', 50))

    def _check_never_branches(self, op_fn, *setups):
        """simthen.c hasfuel/nofuel, ifops.c wpnok, ifnot.c nwpnok never
        call simthen(): nothing is read, so the label bytes are the next
        code the tank runs."""
        for setup in setups:
            setup(self.tank)
            set_pcode(self.tank, _label())
            op_fn(self.state, self.tank)
            self.assertEqual(self.tank.pc, 0, op_fn.__name__)

    def test_fuel_remaining(self):
        self._check_never_branches(op_if_fuel_remaining,
                                   lambda t: t.set_var('FUELLEVEL', 50),
                                   lambda t: t.set_var('FUELLEVEL', 0))

    def test_fuel_empty(self):
        self._check_never_branches(op_if_fuel_empty,
                                   lambda t: t.set_var('FUELLEVEL', 0),
                                   lambda t: t.set_var('FUELLEVEL', 50))

    def test_weapon_functional(self):
        self._check_never_branches(op_if_weapon_functional,
                                   lambda t: t.set_var('WEAPDAMAGE', 50),
                                   lambda t: t.set_var('WEAPDAMAGE', 100))

    def test_weapon_not_functional(self):
        self._check_never_branches(op_if_weapon_not_functional,
                                   lambda t: t.set_var('WEAPDAMAGE', 100),
                                   lambda t: t.set_var('WEAPDAMAGE', 50))

    def test_scanner_functional(self):
        self._check(op_if_scanner_functional,
                     lambda t: t.set_var('SCANDAMAGE', 50),
                     lambda t: t.set_var('SCANDAMAGE', 100))

    def test_scanner_not_functional(self):
        self._check(op_if_scanner_not_functional,
                     lambda t: t.set_var('SCANDAMAGE', 100),
                     lambda t: t.set_var('SCANDAMAGE', 50))

    # ---- Scanner / shield state ----

    def test_scanner_aligned(self):
        self._check(op_if_scanner_aligned,
                     lambda t: (t.set_var('SCANDIR', 3), t.set_var('TANKDIR', 3)),
                     lambda t: (t.set_var('SCANDIR', 3), t.set_var('TANKDIR', 5)))

    def test_scanner_not_aligned(self):
        self._check(op_if_scanner_not_aligned,
                     lambda t: (t.set_var('SCANDIR', 3), t.set_var('TANKDIR', 5)),
                     lambda t: (t.set_var('SCANDIR', 3), t.set_var('TANKDIR', 3)))

    def test_shield_up(self):
        self._check(op_if_shield_up,
                     lambda t: t.set_var('SHIELDUP', 1),
                     lambda t: t.set_var('SHIELDUP', 0))

    def test_shield_down(self):
        self._check(op_if_shield_down,
                     lambda t: t.set_var('SHIELDUP', 0),
                     lambda t: t.set_var('SHIELDUP', 1))

    # ---- Obstruction ----

    def test_movement_obstructed(self):
        self._check(op_if_movement_obstructed,
                     lambda t: t.set_var('OBSTACLEDIST', 1),
                     lambda t: t.set_var('OBSTACLEDIST', 2))

    def test_movement_not_obstructed(self):
        self._check(op_if_movement_not_obstructed,
                     lambda t: t.set_var('OBSTACLEDIST', 2),
                     lambda t: t.set_var('OBSTACLEDIST', 1))

    def _obstacle_at(self, y, x):
        def setup(t):
            t.set_var('OBSTACLEY', y)
            t.set_var('OBSTACLEX', x)
        return setup

    def test_obstruction_is_enemy_hq(self):
        # ifobj.c obsenhq(): OBSTACLEY/X == the other team's start square.
        self.state.strty[:] = [10, 50]
        self.state.strtx[:] = [11, 51]
        self._check(op_if_obstruction_is_enemy_hq,     # tank 0 is TEAM_1
                     self._obstacle_at(50, 51), self._obstacle_at(10, 11))

    def test_obstruction_ally_hq(self):
        # ifobj.c obsally(): the tank's own start square.
        self.state.strty[:] = [10, 50]
        self.state.strtx[:] = [11, 51]
        self._check(op_if_obstruction_ally_hq,
                     self._obstacle_at(10, 11), self._obstacle_at(50, 51))

    def test_obstruction_hq_tests_false_without_team(self):
        state = make_state(n=3)          # TEAM_NONE tanks
        tank = state.tanks[0]
        for op in (op_if_obstruction_ally_hq, op_if_obstruction_is_enemy_hq):
            set_pcode(tank, _label())
            op(state, tank)
            self.assertEqual(tank.pc, 2)

    # ---- Enemy / object found ----

    def test_enemy_found(self):
        self._check(op_if_enemy_found,
                     lambda t: t.set_var('ENEMYTYPE', 0x81),
                     lambda t: t.set_var('ENEMYTYPE', 0))

    def test_enemy_not_found(self):
        self._check(op_if_enemy_not_found,
                     lambda t: t.set_var('ENEMYTYPE', 0),
                     lambda t: t.set_var('ENEMYTYPE', 0x81))

    def test_object_found(self):
        self._check(op_if_object_found,
                     lambda t: t.set_var('OBJTYPE', OBJECT_TYPE_TREE),
                     lambda t: t.set_var('OBJTYPE', 0))

    def test_object_not_found(self):
        self._check(op_if_object_not_found,
                     lambda t: t.set_var('OBJTYPE', 0),
                     lambda t: t.set_var('OBJTYPE', OBJECT_TYPE_TREE))

    def test_enemy_hq_found(self):
        self._check(op_if_enemy_hq_found,
                     lambda t: t.set_var('ENEMYHQX', 10),
                     lambda t: t.set_var('ENEMYHQX', 0))

    def test_enemy_hq_not_found(self):
        self._check(op_if_enemy_hq_not_found,
                     lambda t: t.set_var('ENEMYHQX', 0),
                     lambda t: t.set_var('ENEMYHQX', 10))

    # ---- Range checks ----

    def test_within_weapon_range(self):
        self._check(op_if_within_weapon_range,
                     lambda t: t.set_var('ENEMYDIST', WEAPON_MAX_RANGE),
                     lambda t: t.set_var('ENEMYDIST', WEAPON_MAX_RANGE + 1))

    def test_beyond_weapon_range(self):
        self._check(op_if_beyond_weapon_range,
                     lambda t: t.set_var('ENEMYDIST', WEAPON_MAX_RANGE + 1),
                     lambda t: t.set_var('ENEMYDIST', WEAPON_MAX_RANGE))

    def test_within_weapon_range_zero_dist_is_false(self):
        """ENEMYDIST=0 means no enemy — not within range."""
        self.tank.set_var('ENEMYDIST', 0)
        set_pcode(self.tank, _label())
        op_if_within_weapon_range(self.state, self.tank)
        self.assertEqual(self.tank.pc, 2)

    def test_obj_within_range(self):
        self._check(op_if_obj_within_range,
                     lambda t: t.set_var('OBJDIST', 3),
                     lambda t: t.set_var('OBJDIST', WEAPON_MAX_RANGE + 1))

    def test_obj_beyond_range(self):
        self._check(op_if_obj_beyond_range,
                     lambda t: t.set_var('OBJDIST', WEAPON_MAX_RANGE + 1),
                     lambda t: t.set_var('OBJDIST', 3))

    def test_hq_within_range(self):
        self._check(op_if_hq_within_range,
                     lambda t: t.set_var('ENEMYHQDIST', 3),
                     lambda t: t.set_var('ENEMYHQDIST', WEAPON_MAX_RANGE + 1))

    def test_hq_beyond_range(self):
        self._check(op_if_hq_beyond_range,
                     lambda t: t.set_var('ENEMYHQDIST', WEAPON_MAX_RANGE + 1),
                     lambda t: t.set_var('ENEMYHQDIST', 3))

    # ---- Facing (need diagonal targets to avoid tie-break ambiguity) ----

    def test_tank_facing_enemy(self):
        self.tank.set_var('ENEMYX', 35)
        self.tank.set_var('ENEMYY', 35)  # SE
        self._check(op_if_tank_facing_enemy,
                     lambda t: t.set_var('TANKDIR', 3),
                     lambda t: t.set_var('TANKDIR', 0))

    def test_tank_not_facing_enemy(self):
        self.tank.set_var('ENEMYX', 35)
        self.tank.set_var('ENEMYY', 35)
        self._check(op_if_tank_not_facing_enemy,
                     lambda t: t.set_var('TANKDIR', 0),
                     lambda t: t.set_var('TANKDIR', 3))

    def test_facing_xy(self):
        # x=35 y=35 → SE; operand bytes come before the label
        self.tank.set_var('TANKDIR', 3)
        set_pcode(self.tank, [35, 35] + _label())
        op_if_facing_xy(self.state, self.tank)
        self.assertEqual(self.tank.pc, BRANCH_TARGET)

        self.tank.set_var('TANKDIR', 0)
        set_pcode(self.tank, [35, 35] + _label())
        op_if_facing_xy(self.state, self.tank)
        self.assertEqual(self.tank.pc, 4)

    def test_not_facing_xy(self):
        self.tank.set_var('TANKDIR', 0)
        set_pcode(self.tank, [35, 35] + _label())
        op_if_not_facing_xy(self.state, self.tank)
        self.assertEqual(self.tank.pc, BRANCH_TARGET)

    def test_facing_enemy_hq(self):
        self.tank.set_var('ENEMYHQX', 30)
        self.tank.set_var('ENEMYHQY', 20)  # N
        self._check(op_if_facing_enemy_hq,
                     lambda t: t.set_var('TANKDIR', 0),
                     lambda t: t.set_var('TANKDIR', 4))

    def test_not_facing_enemy_hq(self):
        self.tank.set_var('ENEMYHQX', 30)
        self.tank.set_var('ENEMYHQY', 20)
        self._check(op_if_not_facing_enemy_hq,
                     lambda t: t.set_var('TANKDIR', 4),
                     lambda t: t.set_var('TANKDIR', 0))

    # ---- Key press ----

    def test_any_key_pressed_always_false(self):
        set_pcode(self.tank, _label())
        op_if_any_key_pressed(self.state, self.tank)
        self.assertEqual(self.tank.pc, 2)

    # ---- Ally active/inactive (needs 3-tank state) ----

    def test_ally_active(self):
        # simthen.c alyact(): n is the place in the caller's team (tank
        # 0 is place 1, tank 1 place 2); a taken branch is followed by
        # the unconditional simpc += 2.
        random.seed(0)
        tanks = [fake_tank_data(name=n) for n in ('A', 'B', 'C')]
        st = SimState(empty_grid(), tanks, teams=[1, 1, 2])
        tank = st.tanks[0]

        set_pcode(tank, [2] + _label())
        op_if_ally_active(st, tank)
        self.assertEqual(tank.pc, BRANCH_TARGET + 2)

        st.tanks[1].is_dead = True
        set_pcode(tank, [2] + _label())
        op_if_ally_active(st, tank)
        self.assertEqual(tank.pc, 3)

        set_pcode(tank, [3] + _label())      # no place 3 in team 1
        op_if_ally_active(st, tank)
        self.assertEqual(tank.pc, 3)

    def test_ally_inactive(self):
        random.seed(0)
        tanks = [fake_tank_data(name=n) for n in ('A', 'B', 'C')]
        st = SimState(empty_grid(), tanks, teams=[1, 1, 2])
        tank = st.tanks[0]

        set_pcode(tank, [2] + _label())
        op_if_ally_inactive(st, tank)
        self.assertEqual(tank.pc, 3)

        st.tanks[1].is_dead = True
        set_pcode(tank, [2] + _label())
        op_if_ally_inactive(st, tank)
        self.assertEqual(tank.pc, BRANCH_TARGET + 2)


class VariableComparisonTest(unittest.TestCase):
    """IF var {op} expr THEN — all 6 operators + var+/var- forms."""

    def setUp(self):
        self.state = make_state()
        self.tank = self.state.tanks[0]

    def test_all_six_operators(self):
        self.tank.user_vars[0] = 5
        # (op_code, b_value, should_branch)
        cases = [
            (0, 5, True),   (0, 10, False),   # =
            (1, 10, True),  (1, 5, False),     # <>
            (2, 10, True),  (2, 3, False),     # <
            (3, 3, True),   (3, 10, False),    # >
            (4, 5, True),   (4, 10, False),    # >=
            (5, 5, True),   (5, 3, False),     # <=
        ]
        for op, b, expected in cases:
            set_pcode(self.tank, [0x80, op, b] + _label())
            op_if_var_cmp_value(self.state, self.tank)
            expect_pc = BRANCH_TARGET if expected else 5
            self.assertEqual(self.tank.pc, expect_pc,
                             f'op={op} a=5 b={b} expected {"branch" if expected else "skip"}')

    def test_var_cmp_var_plus(self):
        self.tank.user_vars[0] = 8
        self.tank.user_vars[1] = 5
        set_pcode(self.tank, [0x80, 0x00, 0x81, 3] + _label())
        op_if_var_cmp_var_plus(self.state, self.tank)
        self.assertEqual(self.tank.pc, BRANCH_TARGET)

    def test_var_cmp_var_minus(self):
        self.tank.user_vars[0] = 3
        self.tank.user_vars[1] = 5
        set_pcode(self.tank, [0x80, 0x00, 0x81, 2] + _label())
        op_if_var_cmp_var_minus(self.state, self.tank)
        self.assertEqual(self.tank.pc, BRANCH_TARGET)

    def test_var_minus_wraps_to_a_byte(self):
        # ifops.c ifsub(): oprel() masks w - k with & 255, so 1 - 5 is
        # 252 and 0 = 252 is false.
        self.tank.user_vars[0] = 0
        self.tank.user_vars[1] = 1
        set_pcode(self.tank, [0x80, 0x00, 0x81, 5] + _label())
        op_if_var_cmp_var_minus(self.state, self.tank)
        self.assertEqual(self.tank.pc, 6)
        self.tank.user_vars[0] = 100
        set_pcode(self.tank, [0x80, 0x02, 0x81, 5] + _label())   # 100 < 252
        op_if_var_cmp_var_minus(self.state, self.tank)
        self.assertEqual(self.tank.pc, BRANCH_TARGET)


# ===================================================================
# CONTROL FLOW
# ===================================================================

class BranchControlTest(unittest.TestCase):
    """BRANCH TO, DO, RESUME, GOTO, GOSUB + stack overflow."""

    def setUp(self):
        self.state = make_state()
        self.tank = self.state.tanks[0]

    def test_branch_to(self):
        set_pcode(self.tank, [0x00, 0x30])
        op_branch_to(self.state, self.tank)
        self.assertEqual(self.tank.pc, 0x0030)
        self.assertEqual(len(self.tank.call_stack), 0)

    def test_branch_to_with_push(self):
        set_pcode(self.tank, [0x80, 0x30])  # bit 15 set
        op_branch_to(self.state, self.tank)
        self.assertEqual(self.tank.pc, 0x0030)
        self.assertEqual(len(self.tank.call_stack), 1)

    def test_do_gosub(self):
        set_pcode(self.tank, [0x00, 0x20])
        op_do_gosub(self.state, self.tank)
        self.assertEqual(self.tank.pc, 0x0020)
        self.assertEqual(self.tank.call_stack, [2])

    def test_resume_pops(self):
        self.tank.call_stack = [0x0050]
        op_resume(self.state, self.tank)
        self.assertEqual(self.tank.pc, 0x0050)
        self.assertEqual(len(self.tank.call_stack), 0)

    def test_resume_noop_on_empty_stack(self):
        self.tank.pc = 5
        op_resume(self.state, self.tank)
        self.assertEqual(self.tank.pc, 5)

    def test_goto_is_branch_alias(self):
        set_pcode(self.tank, [0x00, 0x40])
        op_goto(self.state, self.tank)
        self.assertEqual(self.tank.pc, 0x0040)

    def test_gosub_is_do_alias(self):
        set_pcode(self.tank, [0x00, 0x40])
        op_gosub(self.state, self.tank)
        self.assertEqual(self.tank.pc, 0x0040)
        self.assertEqual(len(self.tank.call_stack), 1)

    def test_stack_circular_overflow(self):
        self.tank.call_stack = list(range(10, 90, 10))  # 8 entries
        set_pcode(self.tank, [0x00, 0x99])
        op_do_gosub(self.state, self.tank)
        self.assertEqual(len(self.tank.call_stack), 8)
        self.assertNotIn(10, self.tank.call_stack)
        self.assertEqual(self.tank.call_stack[-1], 2)


class SetVarTest(unittest.TestCase):
    """Variable assignment: SET, SET+, SET-."""

    def setUp(self):
        self.state = make_state()
        self.tank = self.state.tanks[0]

    def test_set_var(self):
        set_pcode(self.tank, [0x80, 42])
        op_set_var(self.state, self.tank)
        self.assertEqual(self.tank.user_vars[0], 42)

    def test_target_first_source_second(self):
        self.tank.user_vars[1] = 77
        set_pcode(self.tank, [0x80, 0x81])
        op_set_var(self.state, self.tank)
        self.assertEqual(self.tank.user_vars[0], 77)

    def test_set_var_plus(self):
        self.tank.user_vars[1] = 10
        set_pcode(self.tank, [0x80, 0x81, 5])
        op_set_var_plus(self.state, self.tank)
        self.assertEqual(self.tank.user_vars[0], 15)

    def test_set_var_plus_clamps_100(self):
        self.tank.user_vars[1] = 98
        set_pcode(self.tank, [0x80, 0x81, 10])
        op_set_var_plus(self.state, self.tank)
        self.assertEqual(self.tank.user_vars[0], 100)

    def test_set_var_minus(self):
        self.tank.user_vars[1] = 10
        set_pcode(self.tank, [0x80, 0x81, 3])
        op_set_var_minus(self.state, self.tank)
        self.assertEqual(self.tank.user_vars[0], 7)

    def test_set_var_minus_floors_zero(self):
        self.tank.user_vars[1] = 2
        set_pcode(self.tank, [0x80, 0x81, 10])
        op_set_var_minus(self.state, self.tank)
        self.assertEqual(self.tank.user_vars[0], 0)


class UtilityOpcodeTest(unittest.TestCase):
    """GET RANDOM, GET DISTANCE, SELF DESTRUCT, NOP, BEEP, BREAK, KEY."""

    def setUp(self):
        self.state = make_state()
        self.tank = self.state.tanks[0]

    def test_get_random_range(self):
        # fireops.c:350: rand(99) + 1 → [1, 99].
        op_get_random(self.state, self.tank)
        val = self.tank.get_var('RANDOMNUM')
        self.assertTrue(1 <= val <= 99)

    def test_get_random_to(self):
        # fireops.c:358: rand(N) + 1 → [1, N].
        set_pcode(self.tank, [10])
        values = set()
        for _ in range(100):
            self.tank.pc = 0
            op_get_random_to(self.state, self.tank)
            values.add(self.tank.get_var('RANDOMNUM'))
        self.assertTrue(all(1 <= v <= 10 for v in values))
        self.assertGreater(len(values), 1)

    def test_get_distance(self):
        place(self.state, 0, 30, 30)
        set_pcode(self.tank, [33, 35])  # max(|35-30|, |33-30|) = 5
        op_get_distance(self.state, self.tank)
        self.assertEqual(self.tank.get_var('XYDIST'), 5)

    def test_get_distance_zero(self):
        place(self.state, 0, 30, 30)
        set_pcode(self.tank, [30, 30])
        op_get_distance(self.state, self.tank)
        self.assertEqual(self.tank.get_var('XYDIST'), 0)

    def test_self_destruct(self):
        # scnfor.c selfdst: only DEAD_HIT; simkill does the rest.
        op_self_destruct(self.state, self.tank)
        self.assertTrue(self.tank.is_dead)
        self.assertEqual(self.tank.get_var('ISDEAD'), 1)

    def test_nop_beep_break_are_noops(self):
        for fn in (op_nop, op_beep, op_break):
            pc = self.tank.pc
            fn(self.state, self.tank)
            self.assertEqual(self.tank.pc, pc, f'{fn.__name__} changed PC')

    def test_key_pressed_always_skips(self):
        set_pcode(self.tank, [0x41] + _label(0x0050))
        op_key_pressed(self.state, self.tank)
        self.assertEqual(self.tank.pc, 3)  # 1 key byte + 2 label


# ===================================================================
# EDGE CASES
# ===================================================================

class EdgeCaseTest(unittest.TestCase):
    """PC wraparound, direction normalization, user/system var separation."""

    def setUp(self):
        self.state = make_state()
        self.tank = self.state.tanks[0]

    def test_pcode_wrap_around(self):
        self.tank.pcode = b'\x03\x05'
        self.tank.pc = 1
        self.assertEqual(read_byte(self.tank), 0x05)
        self.assertEqual(read_byte(self.tank), 0x03)  # wrapped

    def test_direction_vars_normalized(self):
        self.tank.set_var('TANKDIR', 10)
        self.assertEqual(self.tank.get_var('TANKDIR'), 2)
        self.tank.set_var('SCANDIR', 255)
        self.assertEqual(self.tank.get_var('SCANDIR'), 7)

    def test_user_system_var_separation(self):
        self.tank.user_vars[6] = 42
        self.tank.set_var('OBJY', 99)
        self.assertEqual(self.tank.user_vars[6], 42)
        self.assertEqual(self.tank.get_var('OBJY'), 99)


if __name__ == '__main__':
    unittest.main()
