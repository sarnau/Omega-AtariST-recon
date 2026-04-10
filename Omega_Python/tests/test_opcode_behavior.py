"""Behavioral tests for every opcode group.

The ``test_cycle_costs.py`` file pins cycle costs, and
``test_special_items.py`` covers the 9 special-item opcodes in depth.
This file closes the remaining coverage gap by testing the **behavioral
semantics** of each opcode handler: movement/turning, combat/fire,
scanning/detection, conditionals (branch logic), and control flow.

Each test class directly calls the opcode handler with a hand-built
TankState + SimState, then asserts that the handler mutated exactly
the correct system variables and PC. This isolates the opcode from the
VM scheduler (no ``run_one_tick``), making failures easy to pinpoint.

Coverage target: every opcode 0x00-0x6B must have at least one
behavioral assertion beyond just the cycle cost.
"""

import os
import random
import sys
import types
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.config import (  # noqa: E402
    BATTLEFIELD_SIZE,
    DIR_DX, DIR_DY,
    OBJECT_TYPE_TREE, OBJECT_TYPE_WATER, OBJECT_TYPE_BUILDINGS,
    OBJECT_TYPE_HOUSES_HQ,
    SPECIAL_SCANNER_LOCK,
    WEAPON_MAX_RANGE,
)
from omega_sim.sim.opcodes.movement import (  # noqa: E402
    op_move_forward, op_move_backward,
    op_turn_tank_left, op_turn_tank_right,
    op_turn_to_direction, op_turn_to_xy,
    op_turn_to_face_enemy_hq, op_turn_to_face_enemy_tank,
    op_align_tank_with_scanner,
    process_movement,
)
from omega_sim.sim.opcodes.combat import (  # noqa: E402
    fire_weapon, op_fire_at_closest_object, op_fire_at_obstruction,
    op_fire_at_xy, op_fire_at_enemy_tank, op_fire_at_tank_dir,
    op_fire_at_scanner_dir, op_fire_at_enemy_hq,
)
from omega_sim.sim.opcodes.scanning import (  # noqa: E402
    do_scan, _detect,
    op_rotate_scanner_left, op_rotate_scanner_right,
    op_rotate_scanner_to, op_rotate_scanner_to_xy,
    op_rotate_scanner_to_face_enemy, op_rotate_scanner_to_face_enemy_hq,
    op_align_scanner_with_tank,
    op_detect_obstruction_at_dir, op_detect_at_tank_dir,
    op_detect_at_scanner_dir,
    LOCK_IS_ENEMY, LOCK_IS_OBJECT,
)
from omega_sim.sim.opcodes.conditionals import (  # noqa: E402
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
from omega_sim.sim.opcodes.control import (  # noqa: E402
    op_branch_to, op_do_gosub, op_resume,
    op_goto, op_gosub,
    op_set_var, op_set_var_plus, op_set_var_minus,
    op_get_random, op_get_random_to, op_get_distance,
    op_self_destruct, op_beep, op_break, op_nop,
)
from omega_sim.sim.sim_state import SimState  # noqa: E402


# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------

def _empty_grid():
    return [[0] * BATTLEFIELD_SIZE for _ in range(BATTLEFIELD_SIZE)]


def _tank_data(name='T', pcode=b'\x00' * 64, drive=3, weapon=1, scanner=1,
               tank_class=1, fuel_cells=10, special_items=None):
    if special_items is None:
        special_items = [False] * 9
    return types.SimpleNamespace(
        name=name, pcode=pcode, drive_system=drive, weapon=weapon,
        scanner=scanner, tank_class=tank_class, fuel_cells=fuel_cells,
        special_items=list(special_items),
    )


def _make_state(n=2, **tank_kw):
    random.seed(0)
    tanks = [_tank_data(name=f'T{i}', **tank_kw) for i in range(n)]
    return SimState(_empty_grid(), tanks, teams=list(range(1, n + 1)))


def _place(state, idx, y, x):
    t = state.tanks[idx]
    state.battlefield.clear_tank_flag(t.get_var('TANKY'), t.get_var('TANKX'))
    t.set_var('TANKX', x)
    t.set_var('TANKY', y)
    t.set_var('TANKDESTX', x)
    t.set_var('TANKDESTY', y)
    state.battlefield.set_tank_flag(y, x)


def _set_pcode(tank, payload):
    """Inject a short pcode sequence and reset PC to 0."""
    tank.pcode = bytes(payload) + b'\x00' * 64
    tank.pc = 0


def _branch_pcode(target=0x0010):
    """Return 2-byte label encoding for a plain branch (bit 15 clear)."""
    return [(target >> 8) & 0x7F, target & 0xFF]


def _branch_pcode_push(target=0x0010):
    """Return 2-byte label encoding for a push+branch (bit 15 set)."""
    return [((target >> 8) & 0x7F) | 0x80, target & 0xFF]


# ===================================================================
# MOVEMENT OPCODES
# ===================================================================

class MoveForwardTest(unittest.TestCase):
    """0x01: MOVE TANK FORWARD {n}."""

    def test_sets_destination_north(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('TANKDIR', 0)  # North
        _set_pcode(tank, [3])  # distance=3
        op_move_forward(state, tank)
        self.assertEqual(tank.get_var('TANKDESTY'), 27)
        self.assertEqual(tank.get_var('TANKDESTX'), 30)

    def test_sets_destination_southeast(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('TANKDIR', 3)  # SE
        _set_pcode(tank, [5])  # distance=5
        op_move_forward(state, tank)
        self.assertEqual(tank.get_var('TANKDESTY'), 35)
        self.assertEqual(tank.get_var('TANKDESTX'), 35)

    def test_destination_clamped_to_map(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 2, 2)
        tank.set_var('TANKDIR', 0)  # North
        _set_pcode(tank, [10])
        op_move_forward(state, tank)
        self.assertEqual(tank.get_var('TANKDESTY'), 0)  # clamped


class MoveBackwardTest(unittest.TestCase):
    """0x02: MOVE TANK BACKWARD {n}."""

    def test_reverses_direction(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('TANKDIR', 0)  # facing N, move backward = S
        _set_pcode(tank, [3])
        op_move_backward(state, tank)
        self.assertEqual(tank.get_var('TANKDESTY'), 33)
        self.assertEqual(tank.get_var('TANKDESTX'), 30)


class TurnOpcodeTest(unittest.TestCase):
    """Turn opcodes modify TANKDIR correctly."""

    def test_turn_left(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.set_var('TANKDIR', 2)  # East
        _set_pcode(tank, [1])
        op_turn_tank_left(state, tank)
        self.assertEqual(tank.get_var('TANKDIR'), 1)  # NE

    def test_turn_left_wraps(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.set_var('TANKDIR', 0)  # N
        _set_pcode(tank, [2])
        op_turn_tank_left(state, tank)
        self.assertEqual(tank.get_var('TANKDIR'), 6)  # W

    def test_turn_right(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.set_var('TANKDIR', 2)  # East
        _set_pcode(tank, [3])
        op_turn_tank_right(state, tank)
        self.assertEqual(tank.get_var('TANKDIR'), 5)  # SW

    def test_turn_to_direction(self):
        state = _make_state()
        tank = state.tanks[0]
        _set_pcode(tank, [5])
        op_turn_to_direction(state, tank)
        self.assertEqual(tank.get_var('TANKDIR'), 5)  # SW

    def test_turn_to_xy(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        # Target at SE: (35, 35) — clearly diagonal, no tie-break ambiguity
        _set_pcode(tank, [35, 35])  # x=35, y=35
        op_turn_to_xy(state, tank)
        self.assertEqual(tank.get_var('TANKDIR'), 3)  # SE

    def test_turn_to_face_enemy_hq(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('ENEMYHQX', 30)
        tank.set_var('ENEMYHQY', 20)  # HQ is to the north
        op_turn_to_face_enemy_hq(state, tank)
        self.assertEqual(tank.get_var('TANKDIR'), 0)  # N

    def test_turn_to_face_enemy_tank(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('ENEMYX', 35)
        tank.set_var('ENEMYY', 35)  # SE
        op_turn_to_face_enemy_tank(state, tank)
        self.assertEqual(tank.get_var('TANKDIR'), 3)  # SE


class AlignTankTest(unittest.TestCase):
    """0x26: ALIGN TANK WITH SCANNER."""

    def test_copies_scandir_to_tankdir(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.set_var('SCANDIR', 5)
        tank.set_var('TANKDIR', 0)
        op_align_tank_with_scanner(state, tank)
        self.assertEqual(tank.get_var('TANKDIR'), 5)


class ProcessMovementTest(unittest.TestCase):
    """Per-tick movement processor: position changes, terrain damage."""

    def test_moves_toward_destination(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('TANKDESTY', 28)
        tank.set_var('TANKDESTX', 30)
        moved = process_movement(state, tank, 0)
        self.assertTrue(moved)
        self.assertEqual(tank.get_var('TANKY'), 29)

    def test_no_move_when_at_destination(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        moved = process_movement(state, tank, 0)
        self.assertFalse(moved)

    def test_destroyed_treads_cancel_movement(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('TANKDESTY', 28)
        tank.set_var('TANKDESTX', 30)
        tank.set_var('TREADDAMAGE', 100)
        moved = process_movement(state, tank, 0)
        self.assertFalse(moved)
        # Destination reset to current pos
        self.assertEqual(tank.get_var('TANKDESTX'), 30)

    def test_tank_tank_collision_damage(self):
        state = _make_state()
        _place(state, 0, 30, 30)
        _place(state, 1, 29, 30)  # enemy directly north
        state.tanks[0].set_var('TANKDESTY', 28)
        state.tanks[0].set_var('TANKDESTX', 30)
        random.seed(42)
        moved = process_movement(state, state.tanks[0], 0)
        self.assertFalse(moved)
        # Both tanks take armor damage
        self.assertGreater(state.tanks[0].get_var('ARMORDAMAGE'), 0)
        self.assertGreater(state.tanks[1].get_var('ARMORDAMAGE'), 0)

    def test_building_collision_stops_tank(self):
        state = _make_state()
        _place(state, 0, 30, 30)
        state.tanks[0].set_var('TANKDESTY', 28)
        state.tanks[0].set_var('TANKDESTX', 30)
        # Place building at (29,30)
        state.battlefield.grid[29][30] = 61  # tile 61 -> type 6 (buildings)
        random.seed(42)
        moved = process_movement(state, state.tanks[0], 0)
        self.assertFalse(moved)
        self.assertGreater(state.tanks[0].get_var('ARMORDAMAGE'), 0)


# ===================================================================
# COMBAT / FIRE OPCODES
# ===================================================================

class FireWeaponTest(unittest.TestCase):
    """Core fire_weapon behavior: projectile hits, misses, shield blocks."""

    def test_fire_hits_enemy_tank(self):
        state = _make_state(weapon=4)  # Laser
        _place(state, 0, 30, 30)
        _place(state, 1, 30, 32)  # 2 tiles east
        state.tanks[0].set_var('TANKDIR', 2)
        random.seed(42)
        fire_weapon(state, state.tanks[0], 30, 32)
        # Enemy should take damage
        self.assertGreater(state.tanks[1].get_var('ARMORDAMAGE'), 0)

    def test_fire_misses_empty_tile(self):
        state = _make_state(weapon=4)
        _place(state, 0, 30, 30)
        _place(state, 1, 10, 10)  # far away
        random.seed(42)
        fire_weapon(state, state.tanks[0], 30, 34)
        # Enemy untouched
        self.assertEqual(state.tanks[1].get_var('ARMORDAMAGE'), 0)

    def test_fire_blocked_by_shield(self):
        """Shield up reduces damage via right-shift."""
        state = _make_state(weapon=1)  # Piercing, shift=3
        _place(state, 0, 30, 30)
        _place(state, 1, 30, 32)
        state.tanks[1].shield_up = True
        random.seed(42)
        armor_before = state.tanks[1].get_var('ARMORDAMAGE')
        fire_weapon(state, state.tanks[0], 30, 32)
        # With shift=3 on Piercing max_dmg=10, effective max=10>>3=1
        # Still takes damage but much less
        self.assertGreater(state.tanks[1].get_var('ARMORDAMAGE'), armor_before)

    def test_cannot_fire_with_shield_up(self):
        state = _make_state(weapon=4)
        _place(state, 0, 30, 30)
        _place(state, 1, 30, 32)
        state.tanks[0].shield_up = True  # attacker's shield
        fire_weapon(state, state.tanks[0], 30, 32)
        self.assertEqual(state.tanks[1].get_var('ARMORDAMAGE'), 0)

    def test_cannot_fire_destroyed_weapon(self):
        state = _make_state(weapon=4)
        _place(state, 0, 30, 30)
        _place(state, 1, 30, 32)
        state.tanks[0].set_var('WEAPDAMAGE', 100)
        fire_weapon(state, state.tanks[0], 30, 32)
        self.assertEqual(state.tanks[1].get_var('ARMORDAMAGE'), 0)

    def test_fire_destroys_tree(self):
        state = _make_state(weapon=4)
        _place(state, 0, 30, 30)
        _place(state, 1, 10, 10)
        state.battlefield.grid[30][31] = 54  # tile 54 -> type 4 (tree)
        fire_weapon(state, state.tanks[0], 30, 34)
        # Tree should be destroyed
        tile_type = state.battlefield.get_type(30, 31)
        self.assertNotEqual(tile_type, OBJECT_TYPE_TREE)


class FireOpcodeTest(unittest.TestCase):
    """Each fire opcode reads the correct target vars."""

    def _setup(self):
        state = _make_state(weapon=4)
        _place(state, 0, 30, 30)
        _place(state, 1, 30, 32)
        state.tanks[0].set_var('TANKDIR', 2)  # East
        return state

    def test_fire_at_enemy_tank(self):
        state = self._setup()
        state.tanks[0].set_var('ENEMYX', 32)
        state.tanks[0].set_var('ENEMYY', 30)
        random.seed(42)
        op_fire_at_enemy_tank(state, state.tanks[0])
        self.assertGreater(state.tanks[1].get_var('ARMORDAMAGE'), 0)

    def test_fire_at_closest_object(self):
        state = self._setup()
        state.tanks[0].set_var('OBJX', 32)
        state.tanks[0].set_var('OBJY', 30)
        random.seed(42)
        op_fire_at_closest_object(state, state.tanks[0])
        self.assertGreater(state.tanks[1].get_var('ARMORDAMAGE'), 0)

    def test_fire_at_obstruction(self):
        """0x5C: fire at OBSTACLEY/OBSTACLEX — the zero-coverage opcode."""
        state = self._setup()
        state.tanks[0].set_var('OBSTACLEX', 32)
        state.tanks[0].set_var('OBSTACLEY', 30)
        random.seed(42)
        op_fire_at_obstruction(state, state.tanks[0])
        self.assertGreater(state.tanks[1].get_var('ARMORDAMAGE'), 0)

    def test_fire_at_xy(self):
        state = self._setup()
        _set_pcode(state.tanks[0], [32, 30])  # x=32, y=30
        random.seed(42)
        op_fire_at_xy(state, state.tanks[0])
        self.assertGreater(state.tanks[1].get_var('ARMORDAMAGE'), 0)

    def test_fire_at_tank_dir(self):
        state = self._setup()
        random.seed(42)
        op_fire_at_tank_dir(state, state.tanks[0])
        self.assertGreater(state.tanks[1].get_var('ARMORDAMAGE'), 0)

    def test_fire_at_scanner_dir(self):
        state = self._setup()
        state.tanks[0].set_var('SCANDIR', 2)  # East
        random.seed(42)
        op_fire_at_scanner_dir(state, state.tanks[0])
        self.assertGreater(state.tanks[1].get_var('ARMORDAMAGE'), 0)

    def test_fire_at_enemy_hq(self):
        state = self._setup()
        state.tanks[0].set_var('ENEMYHQX', 32)
        state.tanks[0].set_var('ENEMYHQY', 30)
        random.seed(42)
        op_fire_at_enemy_hq(state, state.tanks[0])
        self.assertGreater(state.tanks[1].get_var('ARMORDAMAGE'), 0)


# ===================================================================
# SCANNING OPCODES
# ===================================================================

class ScannerRotationTest(unittest.TestCase):
    """Scanner rotation opcodes modify SCANDIR."""

    def test_rotate_left(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.set_var('SCANDIR', 3)  # SE
        _set_pcode(tank, [2])
        op_rotate_scanner_left(state, tank)
        self.assertEqual(tank.get_var('SCANDIR'), 1)  # NE

    def test_rotate_left_wraps(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.set_var('SCANDIR', 0)
        _set_pcode(tank, [1])
        op_rotate_scanner_left(state, tank)
        self.assertEqual(tank.get_var('SCANDIR'), 7)  # NW

    def test_rotate_right(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.set_var('SCANDIR', 3)
        _set_pcode(tank, [2])
        op_rotate_scanner_right(state, tank)
        self.assertEqual(tank.get_var('SCANDIR'), 5)  # SW

    def test_rotate_to(self):
        state = _make_state()
        tank = state.tanks[0]
        _set_pcode(tank, [6])
        op_rotate_scanner_to(state, tank)
        self.assertEqual(tank.get_var('SCANDIR'), 6)  # W

    def test_rotate_to_xy(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        _set_pcode(tank, [30, 20])  # x=30, y=20 => N
        op_rotate_scanner_to_xy(state, tank)
        self.assertEqual(tank.get_var('SCANDIR'), 0)  # N

    def test_rotate_to_face_enemy(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('ENEMYX', 35)
        tank.set_var('ENEMYY', 35)  # SE — unambiguous diagonal
        op_rotate_scanner_to_face_enemy(state, tank)
        self.assertEqual(tank.get_var('SCANDIR'), 3)  # SE

    def test_rotate_to_face_enemy_hq(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('ENEMYHQX', 25)
        tank.set_var('ENEMYHQY', 25)  # NW — unambiguous diagonal
        op_rotate_scanner_to_face_enemy_hq(state, tank)
        self.assertEqual(tank.get_var('SCANDIR'), 7)  # NW

    def test_align_scanner_with_tank(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.set_var('TANKDIR', 4)  # S
        tank.set_var('SCANDIR', 0)
        op_align_scanner_with_tank(state, tank)
        self.assertEqual(tank.get_var('SCANDIR'), 4)  # S


class DetectObstructionTest(unittest.TestCase):
    """DETECT OBSTRUCTION sets OBSTACLE* vars."""

    def test_detect_finds_tree(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        state.battlefield.grid[30][32] = 54  # tree at (30,32)
        _set_pcode(tank, [2])  # dir=E
        op_detect_obstruction_at_dir(state, tank)
        self.assertEqual(tank.get_var('OBSTACLEX'), 32)
        self.assertEqual(tank.get_var('OBSTACLEY'), 30)
        self.assertEqual(tank.get_var('OBSTACLEDIST'), 2)
        self.assertEqual(tank.get_var('OBSTACLETYPE'), OBJECT_TYPE_TREE)

    def test_detect_finds_enemy_tank(self):
        state = _make_state()
        _place(state, 0, 30, 30)
        _place(state, 1, 29, 30)  # 1 tile north
        tank = state.tanks[0]
        _set_pcode(tank, [0])  # dir=N
        op_detect_obstruction_at_dir(state, tank)
        self.assertEqual(tank.get_var('OBSTACLEDIST'), 1)
        self.assertEqual(tank.get_var('OBSTACLEY'), 29)

    def test_detect_nothing_sets_zero(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        _place(state, 1, 10, 10)
        _set_pcode(tank, [2])  # dir=E, open ground
        op_detect_obstruction_at_dir(state, tank)
        self.assertEqual(tank.get_var('OBSTACLEDIST'), 0)
        self.assertEqual(tank.get_var('OBSTACLETYPE'), 0)

    def test_detect_at_tank_dir(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        _place(state, 1, 10, 10)
        tank.set_var('TANKDIR', 2)  # E
        state.battlefield.grid[30][31] = 54  # tree at dist=1
        op_detect_at_tank_dir(state, tank)
        self.assertEqual(tank.get_var('OBSTACLEDIST'), 1)

    def test_detect_at_scanner_dir(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        _place(state, 1, 10, 10)
        tank.set_var('SCANDIR', 4)  # S
        state.battlefield.grid[31][30] = 54  # tree
        op_detect_at_scanner_dir(state, tank)
        self.assertEqual(tank.get_var('OBSTACLEDIST'), 1)

    def test_detect_works_with_destroyed_scanner(self):
        """MOS works even with destroyed scanner (canonical)."""
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        _place(state, 1, 10, 10)
        tank.set_var('SCANDAMAGE', 100)
        tank.set_var('SCANDIR', 2)
        state.battlefield.grid[30][31] = 54
        op_detect_at_scanner_dir(state, tank)
        self.assertEqual(tank.get_var('OBSTACLEDIST'), 1)

    def test_detect_range_limit_3(self):
        """Only probes up to 3 tiles."""
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        _place(state, 1, 10, 10)
        state.battlefield.grid[30][34] = 54  # tree at dist=4, out of range
        _set_pcode(tank, [2])  # E
        op_detect_obstruction_at_dir(state, tank)
        self.assertEqual(tank.get_var('OBSTACLEDIST'), 0)


class ScanBehaviorTest(unittest.TestCase):
    """Scan opcodes clear LOCKEDSTATE and zero result vars."""

    def test_scan_clears_lockedstate(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | 1)
        do_scan(state, tank, 'enemy_tank')
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)

    def test_scan_zeros_result_on_no_find(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        _place(state, 1, 60, 60)  # far away
        tank.set_var('ENEMYX', 99)
        tank.set_var('ENEMYY', 99)
        do_scan(state, tank, 'enemy_tank')
        self.assertEqual(tank.get_var('ENEMYX'), 0)
        self.assertEqual(tank.get_var('ENEMYY'), 0)
        self.assertEqual(tank.get_var('ENEMYDIST'), 0)

    def test_scan_noop_with_destroyed_scanner(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('SCANDAMAGE', 100)
        tank.set_var('ENEMYX', 5)
        do_scan(state, tank, 'enemy_tank')
        # Result vars zeroed at scan start
        self.assertEqual(tank.get_var('ENEMYX'), 0)

    def test_obstacle_scan_does_not_clear_lockedstate(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | 1)
        _detect(state, tank, 0)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), LOCK_IS_ENEMY | 1)


# ===================================================================
# CONDITIONAL OPCODES — branch logic
# ===================================================================

class ConditionalBranchLogicTest(unittest.TestCase):
    """Each conditional sets PC correctly on true/false."""

    def _assert_branches(self, op_fn, setup_true, setup_false,
                         state=None, operand_bytes=None):
        """Helper: check that op branches on true and skips on false.

        ``setup_true`` / ``setup_false`` are callables that configure
        the tank's vars for the respective conditions.
        """
        if state is None:
            state = _make_state()
        tank = state.tanks[0]
        target = 0x0020

        # --- true case: should jump to target
        setup_true(tank)
        payload = list(operand_bytes or []) + _branch_pcode(target)
        _set_pcode(tank, payload)
        op_fn(state, tank)
        self.assertEqual(tank.pc, target,
                         f'{op_fn.__name__} did not branch on true')

        # --- false case: should skip the 2-byte label
        setup_false(tank)
        _set_pcode(tank, payload)
        op_fn(state, tank)
        expected_skip = len(operand_bytes or []) + 2
        self.assertEqual(tank.pc, expected_skip,
                         f'{op_fn.__name__} did not skip on false')

    # ---- Chassis health ----

    def test_if_treads_functional(self):
        self._assert_branches(
            op_if_treads_functional,
            lambda t: t.set_var('TREADDAMAGE', 50),
            lambda t: t.set_var('TREADDAMAGE', 100),
        )

    def test_if_treads_not_functional(self):
        self._assert_branches(
            op_if_treads_not_functional,
            lambda t: t.set_var('TREADDAMAGE', 100),
            lambda t: t.set_var('TREADDAMAGE', 50),
        )

    def test_if_fuel_remaining(self):
        self._assert_branches(
            op_if_fuel_remaining,
            lambda t: t.set_var('FUELLEVEL', 50),
            lambda t: t.set_var('FUELLEVEL', 0),
        )

    def test_if_fuel_empty(self):
        self._assert_branches(
            op_if_fuel_empty,
            lambda t: t.set_var('FUELLEVEL', 0),
            lambda t: t.set_var('FUELLEVEL', 50),
        )

    def test_if_weapon_functional(self):
        self._assert_branches(
            op_if_weapon_functional,
            lambda t: t.set_var('WEAPDAMAGE', 50),
            lambda t: t.set_var('WEAPDAMAGE', 100),
        )

    def test_if_weapon_not_functional(self):
        self._assert_branches(
            op_if_weapon_not_functional,
            lambda t: t.set_var('WEAPDAMAGE', 100),
            lambda t: t.set_var('WEAPDAMAGE', 50),
        )

    def test_if_scanner_functional(self):
        self._assert_branches(
            op_if_scanner_functional,
            lambda t: t.set_var('SCANDAMAGE', 50),
            lambda t: t.set_var('SCANDAMAGE', 100),
        )

    def test_if_scanner_not_functional(self):
        self._assert_branches(
            op_if_scanner_not_functional,
            lambda t: t.set_var('SCANDAMAGE', 100),
            lambda t: t.set_var('SCANDAMAGE', 50),
        )

    # ---- Scanner alignment ----

    def test_if_scanner_aligned(self):
        self._assert_branches(
            op_if_scanner_aligned,
            lambda t: (t.set_var('SCANDIR', 3), t.set_var('TANKDIR', 3)),
            lambda t: (t.set_var('SCANDIR', 3), t.set_var('TANKDIR', 5)),
        )

    def test_if_scanner_not_aligned(self):
        self._assert_branches(
            op_if_scanner_not_aligned,
            lambda t: (t.set_var('SCANDIR', 3), t.set_var('TANKDIR', 5)),
            lambda t: (t.set_var('SCANDIR', 3), t.set_var('TANKDIR', 3)),
        )

    # ---- Shield ----

    def test_if_shield_up(self):
        self._assert_branches(
            op_if_shield_up,
            lambda t: t.set_var('SHIELDUP', 1),
            lambda t: t.set_var('SHIELDUP', 0),
        )

    def test_if_shield_down(self):
        self._assert_branches(
            op_if_shield_down,
            lambda t: t.set_var('SHIELDUP', 0),
            lambda t: t.set_var('SHIELDUP', 1),
        )

    # ---- Movement obstruction ----

    def test_if_movement_obstructed(self):
        self._assert_branches(
            op_if_movement_obstructed,
            lambda t: t.set_var('OBSTACLEDIST', 1),
            lambda t: t.set_var('OBSTACLEDIST', 2),
        )

    def test_if_movement_not_obstructed(self):
        self._assert_branches(
            op_if_movement_not_obstructed,
            lambda t: t.set_var('OBSTACLEDIST', 2),
            lambda t: t.set_var('OBSTACLEDIST', 1),
        )

    # ---- Enemy found ----

    def test_if_enemy_found(self):
        self._assert_branches(
            op_if_enemy_found,
            lambda t: t.set_var('ENEMYTYPE', 0x81),
            lambda t: t.set_var('ENEMYTYPE', 0),
        )

    def test_if_enemy_not_found(self):
        self._assert_branches(
            op_if_enemy_not_found,
            lambda t: t.set_var('ENEMYTYPE', 0),
            lambda t: t.set_var('ENEMYTYPE', 0x81),
        )

    # ---- Object found ----

    def test_if_object_found(self):
        self._assert_branches(
            op_if_object_found,
            lambda t: t.set_var('OBJTYPE', OBJECT_TYPE_TREE),
            lambda t: t.set_var('OBJTYPE', 0),
        )

    def test_if_object_not_found(self):
        self._assert_branches(
            op_if_object_not_found,
            lambda t: t.set_var('OBJTYPE', 0),
            lambda t: t.set_var('OBJTYPE', OBJECT_TYPE_TREE),
        )

    # ---- Enemy HQ found ----

    def test_if_enemy_hq_found(self):
        self._assert_branches(
            op_if_enemy_hq_found,
            lambda t: t.set_var('ENEMYHQX', 10),
            lambda t: t.set_var('ENEMYHQX', 0),
        )

    def test_if_enemy_hq_not_found(self):
        self._assert_branches(
            op_if_enemy_hq_not_found,
            lambda t: t.set_var('ENEMYHQX', 0),
            lambda t: t.set_var('ENEMYHQX', 10),
        )

    # ---- Weapon range ----

    def test_if_within_weapon_range(self):
        self._assert_branches(
            op_if_within_weapon_range,
            lambda t: t.set_var('ENEMYDIST', WEAPON_MAX_RANGE),
            lambda t: t.set_var('ENEMYDIST', WEAPON_MAX_RANGE + 1),
        )

    def test_if_beyond_weapon_range(self):
        self._assert_branches(
            op_if_beyond_weapon_range,
            lambda t: t.set_var('ENEMYDIST', WEAPON_MAX_RANGE + 1),
            lambda t: t.set_var('ENEMYDIST', WEAPON_MAX_RANGE),
        )

    def test_if_within_weapon_range_zero_dist_is_false(self):
        """ENEMYDIST=0 means no enemy found — not within range."""
        state = _make_state()
        tank = state.tanks[0]
        tank.set_var('ENEMYDIST', 0)
        _set_pcode(tank, _branch_pcode(0x0020))
        op_if_within_weapon_range(state, tank)
        self.assertEqual(tank.pc, 2)  # skipped, did not branch

    # ---- Object range ----

    def test_if_obj_within_range(self):
        self._assert_branches(
            op_if_obj_within_range,
            lambda t: t.set_var('OBJDIST', 3),
            lambda t: t.set_var('OBJDIST', WEAPON_MAX_RANGE + 1),
        )

    def test_if_obj_beyond_range(self):
        self._assert_branches(
            op_if_obj_beyond_range,
            lambda t: t.set_var('OBJDIST', WEAPON_MAX_RANGE + 1),
            lambda t: t.set_var('OBJDIST', 3),
        )

    # ---- HQ range ----

    def test_if_hq_within_range(self):
        self._assert_branches(
            op_if_hq_within_range,
            lambda t: t.set_var('ENEMYHQDIST', 3),
            lambda t: t.set_var('ENEMYHQDIST', WEAPON_MAX_RANGE + 1),
        )

    def test_if_hq_beyond_range(self):
        self._assert_branches(
            op_if_hq_beyond_range,
            lambda t: t.set_var('ENEMYHQDIST', WEAPON_MAX_RANGE + 1),
            lambda t: t.set_var('ENEMYHQDIST', 3),
        )

    # ---- Facing enemy ----

    def test_if_tank_facing_enemy(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        target = 0x0020

        # True: facing SE, enemy at SE (unambiguous diagonal)
        tank.set_var('TANKDIR', 3)  # SE
        tank.set_var('ENEMYX', 35)
        tank.set_var('ENEMYY', 35)
        _set_pcode(tank, _branch_pcode(target))
        op_if_tank_facing_enemy(state, tank)
        self.assertEqual(tank.pc, target)

        # False: facing North, enemy at SE
        tank.set_var('TANKDIR', 0)
        _set_pcode(tank, _branch_pcode(target))
        op_if_tank_facing_enemy(state, tank)
        self.assertEqual(tank.pc, 2)

    def test_if_tank_not_facing_enemy(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('ENEMYX', 35)
        tank.set_var('ENEMYY', 35)  # SE
        target = 0x0020

        # True: facing North, not facing SE
        tank.set_var('TANKDIR', 0)
        _set_pcode(tank, _branch_pcode(target))
        op_if_tank_not_facing_enemy(state, tank)
        self.assertEqual(tank.pc, target)

        # False: facing SE
        tank.set_var('TANKDIR', 3)
        _set_pcode(tank, _branch_pcode(target))
        op_if_tank_not_facing_enemy(state, tank)
        self.assertEqual(tank.pc, 2)

    # ---- Facing XY ----

    def test_if_facing_xy(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        target = 0x0020

        # Facing SE, target at SE (unambiguous diagonal)
        tank.set_var('TANKDIR', 3)  # SE
        _set_pcode(tank, [35, 35] + _branch_pcode(target))  # x=35 y=35
        op_if_facing_xy(state, tank)
        self.assertEqual(tank.pc, target)

        # Not facing
        tank.set_var('TANKDIR', 0)  # N
        _set_pcode(tank, [35, 35] + _branch_pcode(target))
        op_if_facing_xy(state, tank)
        self.assertEqual(tank.pc, 4)  # 2 operand bytes + 2 label bytes

    def test_if_not_facing_xy(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        target = 0x0020

        # Not facing: tank faces N, target at SE
        tank.set_var('TANKDIR', 0)
        _set_pcode(tank, [35, 35] + _branch_pcode(target))
        op_if_not_facing_xy(state, tank)
        self.assertEqual(tank.pc, target)

    # ---- Facing enemy HQ ----

    def test_if_facing_enemy_hq(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('ENEMYHQX', 30)
        tank.set_var('ENEMYHQY', 20)  # N
        tank.set_var('TANKDIR', 0)
        _set_pcode(tank, _branch_pcode(0x0020))
        op_if_facing_enemy_hq(state, tank)
        self.assertEqual(tank.pc, 0x0020)

    def test_if_not_facing_enemy_hq(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('ENEMYHQX', 30)
        tank.set_var('ENEMYHQY', 20)  # N
        tank.set_var('TANKDIR', 4)  # S, not facing
        _set_pcode(tank, _branch_pcode(0x0020))
        op_if_not_facing_enemy_hq(state, tank)
        self.assertEqual(tank.pc, 0x0020)

    # ---- Obstruction type ----

    def test_if_obstruction_is_enemy_hq(self):
        self._assert_branches(
            op_if_obstruction_is_enemy_hq,
            lambda t: t.set_var('OBSTACLETYPE', OBJECT_TYPE_HOUSES_HQ),
            lambda t: t.set_var('OBSTACLETYPE', OBJECT_TYPE_TREE),
        )

    def test_if_obstruction_ally_hq_always_false(self):
        """Without HQ ownership tracking, always skips."""
        state = _make_state()
        tank = state.tanks[0]
        tank.set_var('OBSTACLETYPE', OBJECT_TYPE_HOUSES_HQ)
        _set_pcode(tank, _branch_pcode(0x0020))
        op_if_obstruction_ally_hq(state, tank)
        self.assertEqual(tank.pc, 2)  # never branches

    # ---- Key press ----

    def test_if_any_key_pressed_always_false(self):
        state = _make_state()
        tank = state.tanks[0]
        _set_pcode(tank, _branch_pcode(0x0020))
        op_if_any_key_pressed(state, tank)
        self.assertEqual(tank.pc, 2)

    # ---- Ally active/inactive ----

    def test_if_ally_active(self):
        # Need 3+ tanks; tank0 checks ally#1 on its team
        random.seed(0)
        tanks = [
            _tank_data(name='A'),
            _tank_data(name='B'),
            _tank_data(name='C'),
        ]
        state = SimState(_empty_grid(), tanks, teams=[1, 1, 2])
        tank = state.tanks[0]
        target = 0x0020

        # Ally B is alive -> ally_num=1 should branch
        _set_pcode(tank, [1] + _branch_pcode(target))
        op_if_ally_active(state, tank)
        self.assertEqual(tank.pc, target)

        # Kill the ally -> should not branch
        state.tanks[1].is_dead = True
        _set_pcode(tank, [1] + _branch_pcode(target))
        op_if_ally_active(state, tank)
        self.assertEqual(tank.pc, 3)

    def test_if_ally_inactive(self):
        random.seed(0)
        tanks = [_tank_data(name='A'), _tank_data(name='B'), _tank_data(name='C')]
        state = SimState(_empty_grid(), tanks, teams=[1, 1, 2])
        tank = state.tanks[0]
        target = 0x0020

        # Alive ally -> not inactive
        _set_pcode(tank, [1] + _branch_pcode(target))
        op_if_ally_inactive(state, tank)
        self.assertEqual(tank.pc, 3)

        # Dead ally -> inactive -> branches
        state.tanks[1].is_dead = True
        _set_pcode(tank, [1] + _branch_pcode(target))
        op_if_ally_inactive(state, tank)
        self.assertEqual(tank.pc, target)


class VariableComparisonTest(unittest.TestCase):
    """0x40, 0x42, 0x43: IF var {op} expr THEN."""

    def test_var_eq_value_true(self):
        state = _make_state()
        tank = state.tanks[0]
        target = 0x0020
        # UserVar0 (0x80) == literal 5
        tank.user_vars[0] = 5
        _set_pcode(tank, [0x80, 0x00, 5] + _branch_pcode(target))
        op_if_var_cmp_value(state, tank)
        self.assertEqual(tank.pc, target)

    def test_var_eq_value_false(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.user_vars[0] = 3
        _set_pcode(tank, [0x80, 0x00, 5] + _branch_pcode(0x0020))
        op_if_var_cmp_value(state, tank)
        self.assertEqual(tank.pc, 5)  # 3 operand bytes + 2 label

    def test_var_less_than(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.user_vars[0] = 3
        _set_pcode(tank, [0x80, 0x02, 5] + _branch_pcode(0x0020))
        op_if_var_cmp_value(state, tank)
        self.assertEqual(tank.pc, 0x0020)

    def test_var_greater_equal(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.user_vars[0] = 5
        _set_pcode(tank, [0x80, 0x04, 5] + _branch_pcode(0x0020))  # >= 5
        op_if_var_cmp_value(state, tank)
        self.assertEqual(tank.pc, 0x0020)

    def test_var_cmp_var_plus(self):
        state = _make_state()
        tank = state.tanks[0]
        # UserVar0 == UserVar1 + 3
        tank.user_vars[0] = 8
        tank.user_vars[1] = 5
        _set_pcode(tank, [0x80, 0x00, 0x81, 3] + _branch_pcode(0x0020))
        op_if_var_cmp_var_plus(state, tank)
        self.assertEqual(tank.pc, 0x0020)

    def test_var_cmp_var_minus(self):
        state = _make_state()
        tank = state.tanks[0]
        # UserVar0 == UserVar1 - 2
        tank.user_vars[0] = 3
        tank.user_vars[1] = 5
        _set_pcode(tank, [0x80, 0x00, 0x81, 2] + _branch_pcode(0x0020))
        op_if_var_cmp_var_minus(state, tank)
        self.assertEqual(tank.pc, 0x0020)

    def test_var_minus_floors_at_zero(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.user_vars[0] = 0
        tank.user_vars[1] = 1  # 1 - 5 => max(0,...) = 0
        _set_pcode(tank, [0x80, 0x00, 0x81, 5] + _branch_pcode(0x0020))
        op_if_var_cmp_var_minus(state, tank)
        self.assertEqual(tank.pc, 0x0020)

    def test_all_six_operators(self):
        """Verify all 6 comparison operators (=, <>, <, >, >=, <=)."""
        state = _make_state()
        tank = state.tanks[0]
        # a=5, b=10
        tank.user_vars[0] = 5
        cases = [
            (0, 5, True),    # 5 == 5
            (0, 10, False),  # 5 == 10
            (1, 10, True),   # 5 <> 10
            (1, 5, False),   # 5 <> 5
            (2, 10, True),   # 5 < 10
            (2, 3, False),   # 5 < 3
            (3, 3, True),    # 5 > 3
            (3, 10, False),  # 5 > 10
            (4, 5, True),    # 5 >= 5
            (4, 10, False),  # 5 >= 10
            (5, 5, True),    # 5 <= 5
            (5, 3, False),   # 5 <= 3
        ]
        target = 0x0020
        for op, b, expected in cases:
            _set_pcode(tank, [0x80, op, b] + _branch_pcode(target))
            op_if_var_cmp_value(state, tank)
            if expected:
                self.assertEqual(tank.pc, target,
                                 f'op={op} a=5 b={b} expected branch')
            else:
                self.assertEqual(tank.pc, 5,
                                 f'op={op} a=5 b={b} expected skip')


# ===================================================================
# CONTROL FLOW OPCODES
# ===================================================================

class BranchControlTest(unittest.TestCase):
    """BRANCH TO, DO, RESUME, GOTO, GOSUB."""

    def test_branch_to_jumps(self):
        state = _make_state()
        tank = state.tanks[0]
        _set_pcode(tank, [0x00, 0x30])  # target = 0x0030
        op_branch_to(state, tank)
        self.assertEqual(tank.pc, 0x0030)
        self.assertEqual(len(tank.call_stack), 0)

    def test_branch_to_with_push(self):
        state = _make_state()
        tank = state.tanks[0]
        # Bit 15 set: 0x80 | 0x00, 0x30 => push + jump to 0x0030
        _set_pcode(tank, [0x80, 0x30])
        op_branch_to(state, tank)
        self.assertEqual(tank.pc, 0x0030)
        self.assertEqual(len(tank.call_stack), 1)

    def test_do_gosub_pushes_and_jumps(self):
        state = _make_state()
        tank = state.tanks[0]
        _set_pcode(tank, [0x00, 0x20])
        op_do_gosub(state, tank)
        self.assertEqual(tank.pc, 0x0020)
        self.assertEqual(len(tank.call_stack), 1)
        self.assertEqual(tank.call_stack[0], 2)  # return to byte after label

    def test_resume_pops_stack(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.call_stack = [0x0050]
        op_resume(state, tank)
        self.assertEqual(tank.pc, 0x0050)
        self.assertEqual(len(tank.call_stack), 0)

    def test_resume_noop_empty_stack(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.pc = 5
        op_resume(state, tank)
        self.assertEqual(tank.pc, 5)

    def test_goto_is_branch_alias(self):
        state = _make_state()
        tank = state.tanks[0]
        _set_pcode(tank, [0x00, 0x40])
        op_goto(state, tank)
        self.assertEqual(tank.pc, 0x0040)

    def test_gosub_is_do_alias(self):
        state = _make_state()
        tank = state.tanks[0]
        _set_pcode(tank, [0x00, 0x40])
        op_gosub(state, tank)
        self.assertEqual(tank.pc, 0x0040)
        self.assertEqual(len(tank.call_stack), 1)

    def test_call_stack_circular_overflow(self):
        """Stack at 8 levels drops oldest on push."""
        state = _make_state()
        tank = state.tanks[0]
        tank.call_stack = [10, 20, 30, 40, 50, 60, 70, 80]
        _set_pcode(tank, [0x00, 0x99])
        op_do_gosub(state, tank)
        self.assertEqual(len(tank.call_stack), 8)
        self.assertNotIn(10, tank.call_stack)  # oldest dropped
        self.assertEqual(tank.call_stack[-1], 2)  # new return addr


class SetVarTest(unittest.TestCase):
    """Variable assignment opcodes."""

    def test_set_var(self):
        state = _make_state()
        tank = state.tanks[0]
        # Set UserVar0 = 42
        _set_pcode(tank, [0x80, 42])
        op_set_var(state, tank)
        self.assertEqual(tank.user_vars[0], 42)

    def test_set_var_plus(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.user_vars[1] = 10
        # UserVar0 = UserVar1 + 5
        _set_pcode(tank, [0x80, 0x81, 5])
        op_set_var_plus(state, tank)
        self.assertEqual(tank.user_vars[0], 15)

    def test_set_var_plus_clamps_100(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.user_vars[1] = 98
        _set_pcode(tank, [0x80, 0x81, 10])
        op_set_var_plus(state, tank)
        self.assertEqual(tank.user_vars[0], 100)

    def test_set_var_minus(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.user_vars[1] = 10
        # UserVar0 = UserVar1 - 3
        _set_pcode(tank, [0x80, 0x81, 3])
        op_set_var_minus(state, tank)
        self.assertEqual(tank.user_vars[0], 7)

    def test_set_var_minus_floors_zero(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.user_vars[1] = 2
        _set_pcode(tank, [0x80, 0x81, 10])
        op_set_var_minus(state, tank)
        self.assertEqual(tank.user_vars[0], 0)

    def test_target_first_source_second(self):
        """Critical: target byte comes FIRST in the stream."""
        state = _make_state()
        tank = state.tanks[0]
        tank.user_vars[0] = 0
        tank.user_vars[1] = 77
        # Bytes: target=UserVar0 (0x80), source=UserVar1 (0x81)
        _set_pcode(tank, [0x80, 0x81])
        op_set_var(state, tank)
        self.assertEqual(tank.user_vars[0], 77)


class GetRandomTest(unittest.TestCase):
    """GET RANDOM / GET RANDOM TO."""

    def test_get_random_range(self):
        state = _make_state()
        tank = state.tanks[0]
        random.seed(42)
        op_get_random(state, tank)
        val = tank.get_var('RANDOMNUM')
        self.assertGreaterEqual(val, 0)
        self.assertLessEqual(val, 99)

    def test_get_random_to_max(self):
        state = _make_state()
        tank = state.tanks[0]
        _set_pcode(tank, [10])  # max=10
        values = set()
        for seed in range(100):
            random.seed(seed)
            tank.pc = 0
            op_get_random_to(state, tank)
            values.add(tank.get_var('RANDOMNUM'))
        self.assertTrue(all(0 <= v <= 10 for v in values))
        # Should produce at least a few distinct values
        self.assertGreater(len(values), 1)


class GetDistanceTest(unittest.TestCase):
    """GET DISTANCE TO X, Y."""

    def test_chebyshev_distance(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        # Distance to (35, 33): max(|33-30|, |35-30|) = 5
        _set_pcode(tank, [33, 35])  # x=33, y=35
        op_get_distance(state, tank)
        self.assertEqual(tank.get_var('XYDIST'), 5)

    def test_distance_same_position(self):
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        _set_pcode(tank, [30, 30])
        op_get_distance(state, tank)
        self.assertEqual(tank.get_var('XYDIST'), 0)


class SelfDestructTest(unittest.TestCase):
    """SELF DESTRUCT sets death flags."""

    def test_kills_tank(self):
        state = _make_state()
        tank = state.tanks[0]
        op_self_destruct(state, tank)
        self.assertTrue(tank.is_dead)
        self.assertEqual(tank.get_var('ISDEAD'), 1)


class NopBeepBreakTest(unittest.TestCase):
    """NOP, BEEP, BREAK are no-ops that don't crash."""

    def test_nop(self):
        state = _make_state()
        tank = state.tanks[0]
        pc_before = tank.pc
        op_nop(state, tank)
        self.assertEqual(tank.pc, pc_before)

    def test_beep(self):
        state = _make_state()
        tank = state.tanks[0]
        pc_before = tank.pc
        op_beep(state, tank)
        self.assertEqual(tank.pc, pc_before)

    def test_break(self):
        state = _make_state()
        tank = state.tanks[0]
        pc_before = tank.pc
        op_break(state, tank)
        self.assertEqual(tank.pc, pc_before)


# ===================================================================
# EDGE CASES
# ===================================================================

class ScanOpcodeWrapperTest(unittest.TestCase):
    """The scan opcodes are thin wrappers around do_scan — verify dispatch."""

    def test_scan_for_enemy_tank(self):
        from omega_sim.sim.opcodes.scanning import op_scan_for_enemy_tank
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        op_scan_for_enemy_tank(state, tank)
        self.assertEqual(tank.get_var('SCANMODE'), 0)
        self.assertEqual(tank.needed_cycles, 8)

    def test_scan_for_closest_object(self):
        from omega_sim.sim.opcodes.scanning import op_scan_for_closest_object
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        op_scan_for_closest_object(state, tank)
        self.assertEqual(tank.get_var('SCANMODE'), 1)
        self.assertEqual(tank.needed_cycles, 8)

    def test_scan_for_enemy_hq(self):
        from omega_sim.sim.opcodes.scanning import op_scan_for_enemy_hq
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        op_scan_for_enemy_hq(state, tank)
        self.assertEqual(tank.get_var('SCANMODE'), 2)
        self.assertEqual(tank.needed_cycles, 8)

    def test_scan_for_enemy_hq_xy(self):
        from omega_sim.sim.opcodes.scanning import op_scan_for_enemy_hq_xy
        state = _make_state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        op_scan_for_enemy_hq_xy(state, tank)
        self.assertEqual(tank.get_var('SCANMODE'), 2)
        self.assertEqual(tank.needed_cycles, 8)


class KeyPressedTest(unittest.TestCase):
    """0x5E: IF KEY PRESSED — consumes key byte + label, never branches."""

    def test_key_pressed_always_skips(self):
        from omega_sim.sim.opcodes.special import op_key_pressed
        state = _make_state()
        tank = state.tanks[0]
        # key_code byte + 2-byte label
        _set_pcode(tank, [0x41] + _branch_pcode(0x0050))
        op_key_pressed(state, tank)
        # Should skip: 1 key byte + 2 label bytes = PC at 3
        self.assertEqual(tank.pc, 3)


class PcodeWrapAroundTest(unittest.TestCase):
    """read_byte wraps PC to 0 when it passes end of pcode."""

    def test_wrap_around(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.pcode = b'\x03\x05'
        tank.pc = 1
        # read one byte: 0x05, pc -> 2
        # read another: wraps to 0, reads 0x03
        from omega_sim.sim.opcodes._helpers import read_byte
        b1 = read_byte(tank)
        self.assertEqual(b1, 0x05)
        b2 = read_byte(tank)
        self.assertEqual(b2, 0x03)


class DirectionNormalizationTest(unittest.TestCase):
    """set_var normalizes TANKDIR/SCANDIR to 0-7."""

    def test_tankdir_normalized(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.set_var('TANKDIR', 10)
        self.assertEqual(tank.get_var('TANKDIR'), 2)  # 10 & 7 = 2

    def test_scandir_normalized(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.set_var('SCANDIR', 255)
        self.assertEqual(tank.get_var('SCANDIR'), 7)  # 255 & 7 = 7


class UserVarSystemVarSeparationTest(unittest.TestCase):
    """User vars and system vars occupy separate storage."""

    def test_no_collision(self):
        state = _make_state()
        tank = state.tanks[0]
        # User var 6 is NOT the same as system var OBJY (index 6)
        tank.user_vars[6] = 42
        tank.set_var('OBJY', 99)
        self.assertEqual(tank.user_vars[6], 42)
        self.assertEqual(tank.get_var('OBJY'), 99)


if __name__ == '__main__':
    unittest.main()
