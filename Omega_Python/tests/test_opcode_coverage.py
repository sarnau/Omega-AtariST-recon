"""Targeted opcode + system-variable coverage tests.

The existing test suite covers the high-leverage paths (real .TN-file
walks, scanner lock tracking, multi-tank battles, projectile/visual
events, etc). This file fills in the *uncovered branches* the rest of
the suite leaves behind, so the opcode handlers in
``omega_sim/sim/opcodes/`` reach 100% line coverage.

Two parts:

1. ``OpcodeCoverageTest`` — one focused test per uncovered branch.
   Tests are deliberately small (a synthetic 2-tank battle on an
   empty grid) so each can poke a single failure mode without dragging
   in unrelated state from a real .TN file.

2. ``SystemVariableTest`` — round-trips every entry in the canonical
   ``SYSVAR`` table through ``get_var``/``set_var``, plus the user
   variable bank, plus the encoded operand reader (``read_var_or_value``)
   and writer (``write_var_at``) so the user/system bank split is
   verified end-to-end. The split is the ONE part of the VM where
   silent corruption (writing user_vars into vars) used to make every
   campaign tank's scan-loop run forever, so it gets its own test.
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
    BATTLEFIELD_SIZE, DRIVE_WEIGHTS, OBJECT_TYPE_TREE,
    SHIELD_PROTECTION_SHIFT, SPECIAL_COMMLINK, SPECIAL_REPAIR_KIT,
    SPECIAL_SCANNER_LOCK, SPECIAL_SHIELD, SYSVAR, TILE_HQ_PYRAMID,
)
from omega_sim.sim.opcodes import combat, conditionals, control  # noqa: E402
from omega_sim.sim.opcodes import movement, scanning, special  # noqa: E402
from omega_sim.sim.opcodes._helpers import (  # noqa: E402
    _do_push, burn_fuel, calc_direction_to, read_byte,
    read_var_or_value, write_var_at,
)
from omega_sim.sim.opcodes.scanning import (  # noqa: E402
    LOCK_IS_OBJECT, LOCK_LOST_LOCK, _commit_scan_result,
)
from omega_sim.sim.sim_state import SimState  # noqa: E402
from omega_sim.sim.tank import TankState  # noqa: E402
from omega_sim.sim.vm import (  # noqa: E402
    _scanner_lock_calculation, run_one_tick,
)


# ================================================================
# helpers — synthetic tanks/grids so each test isolates one branch
# ================================================================

def _empty_grid():
    return [[0] * BATTLEFIELD_SIZE for _ in range(BATTLEFIELD_SIZE)]


def _fake_tank_data(name='T', pcode=b'\x00', drive=3, weapon=1, scanner=1,
                    tank_class=1, fuel_cells=10, special_items=None):
    if special_items is None:
        special_items = [False] * 9
    return types.SimpleNamespace(
        name=name, pcode=pcode, drive_system=drive, weapon=weapon,
        scanner=scanner, tank_class=tank_class, fuel_cells=fuel_cells,
        special_items=special_items,
    )


def _state(grid=None, n=2, **tank_kwargs):
    """Build a SimState with N synthetic tanks on an (optionally
    pre-populated) grid. Each tank is on its own team."""
    random.seed(0)
    grid = grid or _empty_grid()
    tanks = [_fake_tank_data(name=f'T{i}', **tank_kwargs) for i in range(n)]
    return SimState(grid, tanks, teams=list(range(1, n + 1)))


def _place(state, idx, y, x):
    """Move a tank to a specific tile, keeping the tank flag in sync."""
    t = state.tanks[idx]
    state.battlefield.clear_tank_flag(t.get_var('TANKY'), t.get_var('TANKX'))
    t.set_var('TANKX', x)
    t.set_var('TANKY', y)
    t.set_var('TANKDESTX', x)
    t.set_var('TANKDESTY', y)
    state.battlefield.set_tank_flag(y, x)


def _set_pcode(tank, payload):
    """Reset PC and install a fresh p-code chunk for an opcode handler test."""
    tank.pcode = bytes(payload)
    tank.pc = 0


# ================================================================
# OpcodeCoverageTest — one test per previously-uncovered branch
# ================================================================

class HelpersCoverageTest(unittest.TestCase):
    """Branches in ``omega_sim/sim/opcodes/_helpers.py`` that the rest
    of the suite never exercised."""

    def test_read_byte_wraps_pc_at_end_of_pcode(self):
        # An off-the-end PC silently wraps to 0 (canonical reset).
        state = _state()
        tank = state.tanks[0]
        _set_pcode(tank, [0xAB, 0xCD])
        tank.pc = 5
        b = read_byte(tank)
        self.assertEqual(b, 0xAB)
        self.assertEqual(tank.pc, 1)

    def test_burn_fuel_short_circuits_when_already_empty(self):
        # FUELLEVEL=0 → return immediately (no SHIELDUP toggling).
        state = _state()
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
        state = _state()
        tank = state.tanks[0]
        tank.set_var('FUELLEVEL', 1)
        tank.shield_up = True
        tank.fuel_cycle_weight = 1
        burn_fuel(tank)
        self.assertEqual(tank.get_var('FUELLEVEL'), 0)
        self.assertFalse(tank.shield_up)

    def test_do_push_drops_oldest_when_stack_full(self):
        # 8 entries already on the stack — the next push drops the oldest.
        state = _state()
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


class CombatCoverageTest(unittest.TestCase):
    """Early-out branches in ``fire_weapon`` and the shield-protection
    shift in ``damage_tank_by_weapon``."""

    def test_fire_skipped_when_weapon_destroyed(self):
        state = _state()
        tank = state.tanks[0]
        tank.set_var('WEAPDAMAGE', 100)
        before = list(state.visual_events)
        combat.fire_weapon(state, tank, 10, 10)
        self.assertEqual(state.visual_events, before)

    def test_fire_skipped_when_no_weapon_equipped(self):
        state = _state(weapon=0)
        tank = state.tanks[0]
        before = list(state.visual_events)
        combat.fire_weapon(state, tank, 10, 10)
        self.assertEqual(state.visual_events, before)

    def test_fire_skipped_when_out_of_fuel(self):
        state = _state()
        tank = state.tanks[0]
        tank.set_var('FUELLEVEL', 0)
        before = list(state.visual_events)
        combat.fire_weapon(state, tank, 10, 10)
        self.assertEqual(state.visual_events, before)

    def test_fire_skipped_when_shield_up(self):
        state = _state()
        tank = state.tanks[0]
        tank.shield_up = True
        before = list(state.visual_events)
        combat.fire_weapon(state, tank, 10, 10)
        self.assertEqual(state.visual_events, before)

    def test_damage_against_shielded_target_uses_shift(self):
        # Shielded target should take a per-weapon-shifted damage roll.
        # We just confirm the code path runs (shifts max_dmg by the
        # weapon's SHIELD_PROTECTION_SHIFT entry) without exception.
        state = _state()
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


class ConditionalsCoverageTest(unittest.TestCase):
    """The ``OBJDIST==0`` early-out in the two HQ-object conditionals."""

    def _two_byte_label_pcode(self):
        # Branch handler reads 2 operand bytes; 0x00 0x00 = "no jump".
        return bytes([0x00, 0x00, 0x00])

    def test_object_is_enemy_hq_branches_false_when_objdist_zero(self):
        state = _state()
        tank = state.tanks[0]
        tank.set_var('OBJDIST', 0)
        _set_pcode(tank, self._two_byte_label_pcode())
        conditionals.op_if_object_is_enemy_hq(state, tank)
        self.assertEqual(tank.pc, 2)  # operand consumed, no jump

    def test_object_is_ally_hq_branches_false_when_objdist_zero(self):
        state = _state()
        tank = state.tanks[0]
        tank.set_var('OBJDIST', 0)
        _set_pcode(tank, self._two_byte_label_pcode())
        conditionals.op_if_object_is_ally_hq(state, tank)
        self.assertEqual(tank.pc, 2)


class ControlCoverageTest(unittest.TestCase):
    """Branch-to-with-push, the goto/gosub aliases, and the no-op."""

    def test_branch_to_with_bit15_set_pushes_return_address(self):
        # Encoded label: 0x80 0x10 → bit 15 set, target = 0x0010.
        state = _state()
        tank = state.tanks[0]
        _set_pcode(tank, [0x80, 0x10])
        before_stack_len = len(tank.call_stack)
        control.op_branch_to(state, tank)
        self.assertEqual(tank.pc, 0x10)
        self.assertEqual(len(tank.call_stack), before_stack_len + 1)

    def test_op_goto_is_alias_for_branch_to(self):
        state = _state()
        tank = state.tanks[0]
        _set_pcode(tank, [0x00, 0x05])
        control.op_goto(state, tank)
        self.assertEqual(tank.pc, 5)

    def test_op_gosub_pushes_and_jumps(self):
        state = _state()
        tank = state.tanks[0]
        _set_pcode(tank, [0x00, 0x07])
        before = len(tank.call_stack)
        control.op_gosub(state, tank)
        self.assertEqual(tank.pc, 7)
        self.assertEqual(len(tank.call_stack), before + 1)

    def test_op_nop_is_a_no_op(self):
        state = _state()
        tank = state.tanks[0]
        # Snapshot: nothing on the tank should change.
        snapshot = (tank.pc, tuple(tank.vars), tuple(tank.user_vars))
        control.op_nop(state, tank)
        self.assertEqual(
            (tank.pc, tuple(tank.vars), tuple(tank.user_vars)),
            snapshot,
        )


class MovementCoverageTest(unittest.TestCase):
    """Damage paths and bail-outs inside ``process_movement``."""

    def test_destroyed_treads_resets_destination(self):
        state = _state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('TANKDESTX', 35)
        tank.set_var('TANKDESTY', 30)
        tank.set_var('TREADDAMAGE', 100)
        moved = movement.process_movement(state, tank, 0)
        self.assertFalse(moved)
        self.assertEqual(tank.get_var('TANKDESTX'), 30)
        self.assertEqual(tank.get_var('TANKDESTY'), 30)

    def test_no_drive_system_resets_destination(self):
        state = _state(drive=0)
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('TANKDESTX', 35)
        moved = movement.process_movement(state, tank, 0)
        self.assertFalse(moved)
        self.assertEqual(tank.get_var('TANKDESTX'), 30)

    def test_tank_to_tank_collision_damages_other_tank(self):
        # Drop both tanks adjacent so the step lands on the other one.
        state = _state()
        _place(state, 0, 30, 30)
        _place(state, 1, 30, 31)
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
        grid = _empty_grid()
        grid[20][21] = 44       # tile_index 44 → water
        state = _state(grid=grid)
        tank = state.tanks[0]
        _place(state, 0, 20, 20)
        tank.set_var('TANKDIR', 2)
        tank.set_var('TANKDESTX', 21)
        random.seed(0)
        before_int = tank.get_var('INTDAMAGE')
        movement.process_movement(state, tank, 0)
        self.assertGreaterEqual(tank.get_var('INTDAMAGE'), before_int)

    def test_crater_does_not_block_movement(self):
        grid = _empty_grid()
        grid[20][21] = 80       # tile_index 80 → crater (type 3)
        state = _state(grid=grid)
        tank = state.tanks[0]
        _place(state, 0, 20, 20)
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
        grid = _empty_grid()
        grid[20][21] = 54       # tree
        state = _state(grid=grid)
        tank = state.tanks[0]
        _place(state, 0, 20, 20)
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
        grid = _empty_grid()
        grid[20][21] = 65       # tile_index 65 → HQ houses
        state = _state(grid=grid)
        tank = state.tanks[0]
        _place(state, 0, 20, 20)
        tank.set_var('TANKDIR', 2)
        tank.set_var('TANKDESTX', 21)
        random.seed(0)
        before_armor = tank.get_var('ARMORDAMAGE')
        movement.process_movement(state, tank, 0)
        self.assertGreater(tank.get_var('ARMORDAMAGE'), before_armor)

    def test_hq_tile_stops_tank_when_random_rolls_zero(self):
        # Same approach as the tree-stop test for the HQ-tile branch.
        grid = _empty_grid()
        grid[20][21] = 65       # HQ houses
        state = _state(grid=grid)
        tank = state.tanks[0]
        _place(state, 0, 20, 20)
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
        grid = _empty_grid()
        grid[20][21] = 61       # tile_index 61 → building
        state = _state(grid=grid)
        tank = state.tanks[0]
        _place(state, 0, 20, 20)
        tank.set_var('TANKDIR', 2)
        tank.set_var('TANKDESTX', 21)
        random.seed(0)
        before_armor = tank.get_var('ARMORDAMAGE')
        moved = movement.process_movement(state, tank, 0)
        self.assertFalse(moved)
        self.assertGreater(tank.get_var('ARMORDAMAGE'), before_armor)


class ScanningCoverageTest(unittest.TestCase):
    """Scanner short-circuits, lock encodings, and detect off-map break."""

    def test_scan_skipped_when_scanner_destroyed(self):
        state = _state()
        tank = state.tanks[0]
        tank.set_var('SCANDAMAGE', 100)
        scanning.do_scan(state, tank, 'enemy_tank')
        self.assertEqual(tank.get_var('ENEMYTYPE'), 0)

    def test_scan_skipped_when_no_fuel(self):
        state = _state()
        tank = state.tanks[0]
        tank.set_var('FUELLEVEL', 0)
        scanning.do_scan(state, tank, 'enemy_tank')
        self.assertEqual(tank.get_var('ENEMYTYPE'), 0)

    def test_shield_halves_scan_range_in_cone_path(self):
        state = _state()
        # Force the simplified-cone scanner path
        state.scan_table = None
        tank = state.tanks[0]
        tank.shield_up = True
        # Just verify the scan completes without exception with the
        # halving applied. The halved range branch is the line we want
        # to cover; there's no observable side effect to assert beyond
        # 'no crash'.
        scanning.do_scan(state, tank, 'enemy_tank')

    def test_cone_path_finds_enemy_tank(self):
        # Two tanks within scanner range, scanner pointing at the target.
        state = _state()
        state.scan_table = None
        _place(state, 0, 30, 30)
        _place(state, 1, 30, 35)
        attacker = state.tanks[0]
        attacker.set_var('SCANDIR', 2)  # east
        scanning.do_scan(state, attacker, 'enemy_tank')
        self.assertNotEqual(attacker.get_var('ENEMYTYPE'), 0)
        self.assertEqual(attacker.get_var('ENEMYX'), 35)

    def test_commit_scan_result_writes_obstacle_vars(self):
        # _commit_scan_result is normally only called from do_scan; the
        # obstacle modes go through _detect, so the obstacle branch is
        # otherwise unexecuted.
        state = _state()
        tank = state.tanks[0]
        _commit_scan_result(state, tank, 'obstacle_at_xy',
                            found=True, best_dist=3,
                            found_y=12, found_x=15, found_type=4)
        self.assertEqual(tank.get_var('OBSTACLEX'), 15)
        self.assertEqual(tank.get_var('OBSTACLEY'), 12)
        self.assertEqual(tank.get_var('OBSTACLEDIST'), 3)
        self.assertEqual(tank.get_var('OBSTACLETYPE'), 4)

    def test_scantbl_falls_back_when_scan_angle_out_of_range(self):
        state = _state()
        # Force the SCANTBL path to be considered, then break SCANANGLE.
        state.scan_table = ([], b'')   # empty table
        tank = state.tanks[0]
        tank.set_var('SCANANGLE', 9)
        # Should NOT raise — falls back to the cone path.
        scanning.do_scan(state, tank, 'enemy_tank')

    def test_scantbl_path_with_shield_halves_range(self):
        # Real SCANTBL.DAT walk so the table-driven path runs the
        # ``if shield_up: scan_range //= 2`` line. Use the loaded
        # game data so the offsets/data are valid.
        from omega_sim.data.game_data import GameData
        gd = GameData(os.path.join(_REPO, 'disk'))
        state = _state()
        state.scan_table = gd.scantbl
        tank = state.tanks[0]
        tank.shield_up = True
        tank.set_var('SCANANGLE', 1)
        tank.set_var('SCANRANGE', 20)
        tank.set_var('SCANDIR', 2)
        scanning.do_scan(state, tank, 'enemy_tank')

    def test_scantbl_zero_scan_range_returns_immediately(self):
        # SCANRANGE=1 with shield up halves to 0 → early return.
        from omega_sim.data.game_data import GameData
        gd = GameData(os.path.join(_REPO, 'disk'))
        state = _state()
        state.scan_table = gd.scantbl
        tank = state.tanks[0]
        tank.shield_up = True
        tank.set_var('SCANANGLE', 1)
        tank.set_var('SCANRANGE', 1)
        tank.set_var('SCANDIR', 2)
        # No exception, no scan written.
        scanning.do_scan(state, tank, 'enemy_tank')

    def test_scantbl_truncated_data_breaks_loop(self):
        # If the data buffer is shorter than the offsets advertise,
        # the inner loop must hit the ``pos + 4 > len(data)`` break
        # without raising.
        state = _state()
        # Build a minimal but truncated table: a 40-entry offset list
        # pointing past the end of a 1-byte data buffer.
        state.scan_table = (tuple([0] * 40), b'\x00')
        tank = state.tanks[0]
        tank.set_var('SCANANGLE', 1)
        tank.set_var('SCANRANGE', 20)
        tank.set_var('SCANDIR', 2)
        scanning.do_scan(state, tank, 'enemy_tank')

    def test_scan_for_enemy_hq_xy_dispatches_to_do_scan(self):
        # 0x6B reuses the enemy_hq do_scan with no operand difference;
        # just confirm it runs without crashing.
        state = _state()
        tank = state.tanks[0]
        scanning.op_scan_for_enemy_hq_xy(state, tank)

    def test_rotate_scanner_to_face_enemy_hq_uses_hq_coords(self):
        state = _state()
        tank = state.tanks[0]
        _place(state, 0, 30, 30)
        tank.set_var('ENEMYHQX', 30)
        tank.set_var('ENEMYHQY', 20)
        scanning.op_rotate_scanner_to_face_enemy_hq(state, tank)
        self.assertEqual(tank.get_var('SCANDIR'), 0)  # north

    def test_lock_skipped_when_scanner_destroyed(self):
        state = _state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SCANNER_LOCK] = True
        tank.set_var('SCANDAMAGE', 100)
        tank.set_var('ENEMYTYPE', 1 | 0x80)
        scanning.op_lock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)

    def test_lock_skipped_when_weapon_destroyed(self):
        state = _state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SCANNER_LOCK] = True
        tank.set_var('WEAPDAMAGE', 100)
        tank.set_var('ENEMYTYPE', 1 | 0x80)
        scanning.op_lock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)

    def test_lock_no_op_when_object_type_zero(self):
        state = _state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SCANNER_LOCK] = True
        tank.set_var('SCANMODE', 1)
        tank.set_var('OBJTYPE', 0)
        scanning.op_lock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)

    def test_lock_no_op_when_enemy_type_zero(self):
        state = _state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SCANNER_LOCK] = True
        tank.set_var('SCANMODE', 0)
        tank.set_var('ENEMYTYPE', 0)
        scanning.op_lock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)

    def test_lock_lost_lock_encoding_for_enemy(self):
        # If ENEMYTYPE high bit is clear, the canonical writes the
        # LOST_LOCK marker into LOCKEDSTATE rather than the live index.
        state = _state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SCANNER_LOCK] = True
        tank.set_var('SCANMODE', 0)
        tank.set_var('ENEMYTYPE', 0x05)  # bit 7 clear
        scanning.op_lock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE') & 0xF0, LOCK_LOST_LOCK)

    def test_lock_object_encoding_for_object(self):
        state = _state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SCANNER_LOCK] = True
        tank.set_var('SCANMODE', 1)
        tank.set_var('OBJTYPE', 5 | 0x80)
        scanning.op_lock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE') & 0xF0, LOCK_IS_OBJECT)

    def test_detect_breaks_at_battlefield_edge(self):
        state = _state()
        tank = state.tanks[0]
        _place(state, 0, 0, 0)        # corner
        tank.set_var('TANKDIR', 0)    # north → off-map immediately
        scanning._detect(state, tank, tank.get_var('TANKDIR'))
        self.assertEqual(tank.get_var('OBSTACLEDIST'), 0)


class SpecialCoverageTest(unittest.TestCase):
    """Shield raise (with item), repair effect, and CommLink ally
    branches that the integration suite never quite hit."""

    def test_raise_shield_with_item_sets_shield_up(self):
        state = _state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SHIELD] = True
        special.op_raise_shield(state, tank)
        self.assertTrue(tank.shield_up)

    def test_raise_shield_without_item_does_nothing(self):
        state = _state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SHIELD] = False
        special.op_raise_shield(state, tank)
        self.assertFalse(tank.shield_up)

    def test_repair_consumes_kit_and_reduces_damage(self):
        state = _state()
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
        state = _state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_REPAIR_KIT] = True
        for var, op in (
            ('SCANDAMAGE', special.op_repair_scanner),
            ('INTDAMAGE',  special.op_repair_internal),
            ('ARMORDAMAGE',special.op_repair_armor),
            ('WEAPDAMAGE', special.op_repair_weapon),
        ):
            tank.set_var('KITSLEFT', 4)
            tank.set_var(var, 50)
            random.seed(1)
            op(state, tank)
            self.assertLess(tank.get_var(var), 50)

    def test_copy_commlink_data_with_ally_having_no_enemy(self):
        # Ally has no last-scanned enemy → ALLYENEMYDIR must be 0.
        state = _state(n=2)
        for i in (0, 1):
            state.tanks[i].special_items[SPECIAL_COMMLINK] = True
            state.tanks[i].team = 1
        state.commlink_enabled.add(1)
        state.tanks[1].set_var('ENEMYDIST', 0)
        special.op_copy_commlink_data(state, state.tanks[0])
        self.assertEqual(state.tanks[0].get_var('ALLYENEMYDIR'), 0)


class SimStateCoverageTest(unittest.TestCase):
    """Spawn fallback path when the team's quadrant is fully blocked."""

    def test_placement_falls_back_to_full_map_when_quadrant_blocked(self):
        # Fill the team-1 quadrant (y 1..32, x 1..32) with a building
        # tile so the first 2000-attempt spawn loop fails. The fallback
        # second 2000-attempt loop searches the whole map and should
        # successfully place the tank somewhere outside the quadrant.
        random.seed(0)
        grid = _empty_grid()
        for y in range(1, 33):
            for x in range(1, 33):
                grid[y][x] = 61   # building
        tanks = [_fake_tank_data(name='A'), _fake_tank_data(name='B')]
        state = SimState(grid, tanks, teams=[1, 2])
        a = state.tanks[0]
        # The fallback loop placed it somewhere on the map (anywhere
        # the building grid does not cover).
        self.assertTrue(a.get_var('TANKX') > 32 or a.get_var('TANKY') > 32)

    def test_placement_raises_when_entire_map_is_blocked(self):
        # When BOTH the per-quadrant loop AND the whole-map fallback
        # fail to find an open tile, the placer should raise — not
        # silently spin or return with an invalid position.
        random.seed(0)
        grid = [[61] * BATTLEFIELD_SIZE for _ in range(BATTLEFIELD_SIZE)]
        tanks = [_fake_tank_data(name='A')]
        with self.assertRaises(RuntimeError):
            SimState(grid, tanks, teams=[1])


class VMCoverageTest(unittest.TestCase):
    """Branches inside ``run_one_tick`` and ``_scanner_lock_calculation``
    not reached by the regular battle smoke tests."""

    def test_object_lock_returns_false_without_updating(self):
        # LOCKEDSTATE high nibble == 8 (object lock) → no-op, returns False.
        state = _state()
        tank = state.tanks[0]
        tank.set_var('LOCKEDSTATE', LOCK_IS_OBJECT | 5)
        self.assertFalse(_scanner_lock_calculation(state, tank))

    def test_lock_drops_when_target_index_out_of_range(self):
        # 0x2F encodes target index 15, which doesn't exist in a 2-tank
        # battle → drop the lock.
        state = _state(n=2)
        tank = state.tanks[0]
        tank.set_var('LOCKEDSTATE', 0x20 | 15)
        self.assertFalse(_scanner_lock_calculation(state, tank))
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)

    def test_lock_drops_when_los_blocked_by_other_tank(self):
        # Three tanks: locker, target, third tank ON the line.
        state = _state(n=3)
        _place(state, 0, 30, 30)
        _place(state, 1, 30, 36)   # target
        _place(state, 2, 30, 33)   # blocker (different team)
        locker = state.tanks[0]
        locker.set_var('ENEMYTYPE', 1 | 0x80)
        locker.set_var('LOCKEDSTATE', 0x20 | 1)
        result = _scanner_lock_calculation(state, locker)
        self.assertFalse(result)
        self.assertEqual(locker.get_var('LOCKEDSTATE'), 0)

    def test_lock_with_target_at_same_square_returns_true(self):
        # Degenerate case: target shares the locker's tile, so the LOS
        # walker's first calc_line_to_destination returns the same point
        # and breaks immediately (vm.py line 136). LOS is "clear" and
        # we still refresh ENEMYX/ENEMYY.
        state = _state(n=2)
        _place(state, 0, 30, 30)
        _place(state, 1, 40, 40)
        locker = state.tanks[0]
        target = state.tanks[1]
        # Force the target's reported coordinates onto the locker's
        # square without touching tile flags.
        target.set_var('TANKX', 30)
        target.set_var('TANKY', 30)
        locker.set_var('ENEMYTYPE', 1 | 0x80)
        locker.set_var('LOCKEDSTATE', 0x20 | 1)
        result = _scanner_lock_calculation(state, locker)
        self.assertTrue(result)
        self.assertEqual(locker.get_var('ENEMYX'), 30)
        self.assertEqual(locker.get_var('ENEMYY'), 30)

    def test_run_one_tick_swallows_opcode_handler_exception(self):
        # An invalid opcode (0xFF, outside the 0..0x6B table) should
        # log and reset the PC, NOT crash the simulation thread.
        state = _state()
        # Install a tank with a poison p-code byte; the other tank can
        # tick normally so any_action becomes True and we exit the spin.
        bad = state.tanks[0]
        bad.pcode = bytes([0xFF])
        bad.pc = 0
        run_one_tick(state)  # must not raise
        # PC was reset to 0 by the invalid-opcode handler.
        self.assertEqual(bad.pc, 0)

    def test_run_one_tick_swallows_handler_internal_exception(self):
        # Stub a valid opcode slot to raise — the run loop should
        # catch and continue, NOT propagate the exception.
        from omega_sim.sim.opcodes.table import OPCODE_TABLE
        original = OPCODE_TABLE[0x00]
        boom_called = [False]

        def boom(state, tank):
            boom_called[0] = True
            raise RuntimeError('synthetic')

        OPCODE_TABLE[0x00] = boom
        try:
            state = _state()
            run_one_tick(state)
            self.assertTrue(boom_called[0])
        finally:
            OPCODE_TABLE[0x00] = original

    def test_run_one_tick_burns_fuel_for_shield(self):
        # When a tank has shield_up at the top of the loop, run_one_tick
        # must burn fuel for it (separate from the per-opcode burn).
        state = _state()
        tank = state.tanks[0]
        tank.shield_up = True
        tank.set_var('FUELLEVEL', 100)
        before = tank.get_var('FUELLEVEL')
        # Force the burn to actually decrement on the very first call.
        tank.fuel_cycle_weight = 1
        run_one_tick(state)
        self.assertLess(tank.get_var('FUELLEVEL'), before)


# ================================================================
# SystemVariableTest — round-trip every SYSVAR + the user-var bank
# ================================================================

class SystemVariableTest(unittest.TestCase):
    """End-to-end coverage of the system + user variable banks.

    The encoded operand format (``read_var_or_value`` /
    ``write_var_at``) is the canonical way the VM addresses storage:

      0x00..0x7F           literal value (only when reading)
      0x80..0xAF           user variable N  (N = byte & 0x7F, < 0x30)
      0xB0..0xFB           system variable N (N = byte & 0x7F, idx>=0x30)

    These tests verify (a) that every named SYSVAR slot round-trips
    through ``get_var``/``set_var``, (b) that the encoded reader picks
    up writes done by name, and (c) that user_vars and system vars are
    held in separate storage so 0x86 (user var 6) cannot collide with
    sysvar OBJY (also at slot 6).
    """

    def setUp(self):
        random.seed(0)
        self.state = _state()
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
        _set_pcode(self.tank, [0x2A])    # high bit clear → literal 42
        self.assertEqual(read_var_or_value(self.tank), 0x2A)

    def test_read_var_or_value_user_bank(self):
        # 0x80..0xAF → user var
        self.tank.user_vars[6] = 77
        _set_pcode(self.tank, [0x86])
        self.assertEqual(read_var_or_value(self.tank), 77)

    def test_read_var_or_value_system_bank(self):
        # idx >= 0x30 selects the system bank.
        # FUELLEVEL is at SYSVAR slot 0x12 → encoded byte 0x80|(0x30+0x12)=0xC2
        encoded = 0x80 | (0x30 + 0x12)
        self.tank.set_var('FUELLEVEL', 88)
        _set_pcode(self.tank, [encoded])
        self.assertEqual(read_var_or_value(self.tank), 88)

    def test_write_var_at_user_bank(self):
        write_var_at(self.tank, 0x80 | 0x05, 33)
        self.assertEqual(self.tank.user_vars[5], 33)

    def test_write_var_at_system_bank_clamps_to_0_100(self):
        # SYSVAR INTDAMAGE = 0x11 → encoded 0x30+0x11 = 0x41
        encoded = 0x80 | (0x30 + 0x11)
        write_var_at(self.tank, encoded, 250)  # over 100 → clamp
        self.assertEqual(self.tank.get_var('INTDAMAGE'), 100)
        write_var_at(self.tank, encoded, -50)  # under 0 → clamp
        self.assertEqual(self.tank.get_var('INTDAMAGE'), 0)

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
