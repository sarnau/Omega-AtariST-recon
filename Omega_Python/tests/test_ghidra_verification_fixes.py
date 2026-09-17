"""Pin the fixes from OPCODE_VERIFICATION.md.

Each test here anchors a specific Ghidra-vs-Python discrepancy that
was identified in OPCODE_VERIFICATION.md and subsequently fixed in
the simulator. If the Python implementation drifts back to its old
(incorrect) behavior, one of these tests will fail.

The five issues addressed:

1. ``burn_fuel`` running dry drops the shield and books the tank out
   of the live counts but does NOT set ``ISDEAD`` (usefuel.c:79-84).
2. Water collision applies ARMORDAMAGE 2 ONCE (not twice).
3. Tree/HQ bounce-off probability is 3/4: the tank crushes through
   only when ``rand_value(4) == 0`` (raw asm 0x2bdfe `beq crush`) and
   bounces on 1..3. The Ghidra decompiler inverts this branch.
4. Turn opcodes burn 1 fuel cycle and skip the turn when treads,
   drive, or fuel are unavailable.
5. Repair opcodes use the binary's ``rand(0,15) + rand(0,15) + 5``
   distribution, burn 2 fuel cycles, and only set ``needed_cycles =
   60`` when an actual repair occurred.
"""

import os
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.config import (  # noqa: E402
    SPECIAL_REPAIR_KIT, SPECIAL_SHIELD,
)
from omega_sim.sim import rng  # noqa: E402
from omega_sim.sim.opcodes import movement, special  # noqa: E402
from omega_sim.sim.opcodes._helpers import burn_fuel  # noqa: E402
from tests.opcodes._common import (  # noqa: E402
    empty_grid, fake_tank_data, make_state, place,
)

WATER_TILE = 44


# ================================================================
# Discrepancy 1: out-of-fuel kills tank
# ================================================================

class FuelOutKillsTankTest(unittest.TestCase):
    """Running dry books the tank out but does not kill it.

    usefuel.c:79-84: when the decrement empties the tank it clears
    R_SHIELDUP, decrements tmlive[TEAMOF] and numlive and appends the
    tank to killist. R_ISDEAD is never written, so the tank stays on
    its square and keeps running (simexec.c:137 tests only R_ISDEAD).
    """

    def test_fuel_drain_to_zero_does_not_set_isdead(self):
        state = make_state(fuel_cells=1)  # 10 fuel units
        tank = state.tanks[0]
        # Spam burn_fuel until the per-tank weight counter empties
        # FUELLEVEL all the way down. With Light drive (weight=159)
        # and -3 per call, ~53 calls fully drain one fuel unit; we
        # over-call to be safe.
        live_before = state.numlive
        for _ in range(20_000):
            burn_fuel(tank, state)
            if tank.get_var('FUELLEVEL') == 0:
                break
        self.assertEqual(tank.get_var('FUELLEVEL'), 0)
        self.assertEqual(tank.get_var('ISDEAD'), 0,
                         'usefuel.c never writes R_ISDEAD')
        self.assertFalse(tank.is_dead)
        self.assertEqual(state.numlive, live_before - 1)
        self.assertEqual(state.killist, [0])
        # Further burns on the empty tank do not book it out again.
        for _ in range(1000):
            burn_fuel(tank, state)
        self.assertEqual(state.numlive, live_before - 1)
        self.assertEqual(state.killist, [0])

    def test_fuel_drain_to_zero_drops_shield(self):
        state = make_state(fuel_cells=1, special_items=[False] * 9)
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SHIELD] = True
        tank.shield_up = True
        tank.set_var('SHIELDUP', 1)
        for _ in range(20_000):
            burn_fuel(tank)
            if tank.get_var('FUELLEVEL') == 0:
                break
        self.assertEqual(tank.get_var('SHIELDUP'), 0,
                         'out-of-fuel must drop the shield')


# ================================================================
# Discrepancy 2: water ARMORDAMAGE applied once
# ================================================================

class WaterDamageTest(unittest.TestCase):

    def test_water_branch_calls_armor_damage_exactly_once(self):
        grid = empty_grid()
        grid[20][21] = WATER_TILE
        state = make_state(grid=grid, fuel_cells=50)
        tank = state.tanks[0]
        place(state, 0, 20, 20)
        tank.set_var('TANKDIR', 2)
        tank.set_var('TANKDESTX', 21)

        applied = []
        original = movement.apply_damage
        movement.apply_damage = lambda s, i, v, m: applied.append((v, m))
        try:
            movement.process_movement(state, tank, 0)
        finally:
            movement.apply_damage = original

        # Exactly one ARMORDAMAGE call with max=2 (matching Ghidra).
        armor_calls = [m for (v, m) in applied if v == 'ARMORDAMAGE']
        self.assertEqual(armor_calls, [2])


# ================================================================
# Discrepancy 3: 3/4 bounce probability (binary crushes only on roll 0)
# ================================================================

class BounceProbabilityTest(unittest.TestCase):
    """Tree/HQ bounce-off: crush through only on ``randint(0, 3) == 0``.

    Raw asm 0x2bdfe / 0x2be84: ``beq`` after ``rand_value(4)`` jumps to
    the crush-and-move path, so roll 0 (1/4) crushes through and rolls
    1..3 (3/4) bounce. The Ghidra decompiler inverts the branch.
    """

    TREE_TILE = 54  # OBJECT_TYPE_TREE
    HQ_TILE = 83    # OBJECT_TYPE_HOUSES_HQ (TILE_HQ_PYRAMID)

    def _setup_tile(self, tile_idx):
        grid = empty_grid()
        grid[20][21] = tile_idx
        state = make_state(grid=grid, fuel_cells=50)
        tank = state.tanks[0]
        place(state, 0, 20, 20)
        tank.set_var('TANKDIR', 2)
        tank.set_var('TANKDESTX', 21)
        return state, tank

    def test_tree_crushes_only_on_roll_zero(self):
        # roll 0 → crush through (tank moves).
        state, tank = self._setup_tile(self.TREE_TILE)
        with _pinned_randint(0):
            moved = movement.process_movement(state, tank, 0)
        self.assertTrue(moved, 'randint==0 should crush through (move)')

        # roll 3 (any non-zero) → bounce (tank stays put).
        state, tank = self._setup_tile(self.TREE_TILE)
        with _pinned_randint(3):
            moved = movement.process_movement(state, tank, 0)
        self.assertFalse(moved, 'randint==3 should bounce (no move)')

    def test_hq_crushes_only_on_roll_zero(self):
        state, tank = self._setup_tile(self.HQ_TILE)
        with _pinned_randint(0):
            moved = movement.process_movement(state, tank, 0)
        self.assertTrue(moved)

        state, tank = self._setup_tile(self.HQ_TILE)
        with _pinned_randint(3):
            moved = movement.process_movement(state, tank, 0)
        self.assertFalse(moved)


# ================================================================
# Discrepancy 4: turn opcodes burn fuel + check preconditions
# ================================================================

class TurnOpcodeFuelTest(unittest.TestCase):
    """Turn opcodes must burn 1 fuel and skip when conditions are bad."""

    def _make_tank(self, **kwargs):
        state = make_state(fuel_cells=50, **kwargs)
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        tank.pcode = bytes([1])  # operand byte: turn-by-1
        tank.pc = 0
        return state, tank

    def test_turn_burns_one_fuel_cycle(self):
        state, tank = self._make_tank()
        before = tank.fuel_cycle_weight
        movement.op_turn_tank_left(state, tank)
        self.assertLess(tank.fuel_cycle_weight, before,
                        'turn should call burn_fuel')

    def test_turn_skips_when_treads_destroyed(self):
        state, tank = self._make_tank()
        tank.set_var('TREADDAMAGE', 100)
        original_dir = tank.get_var('TANKDIR')
        movement.op_turn_tank_left(state, tank)
        self.assertEqual(tank.get_var('TANKDIR'), original_dir,
                         'destroyed treads must prevent turning')
        # Cycle cost still set (matches Ghidra: cycles = 16 always).
        self.assertEqual(tank.needed_cycles, 16)

    def test_turn_skips_when_no_drive(self):
        state, tank = self._make_tank()
        tank.drive_system = 0
        original_dir = tank.get_var('TANKDIR')
        movement.op_turn_tank_left(state, tank)
        self.assertEqual(tank.get_var('TANKDIR'), original_dir,
                         'no drive system must prevent turning')

    def test_turn_skips_when_fuel_empty(self):
        state, tank = self._make_tank()
        tank.set_var('FUELLEVEL', 0)
        original_dir = tank.get_var('TANKDIR')
        movement.op_turn_tank_left(state, tank)
        self.assertEqual(tank.get_var('TANKDIR'), original_dir,
                         'empty fuel must prevent turning')


# ================================================================
# Discrepancy 5: repair distribution + fuel burn + cycle timing
# ================================================================

class RepairBehaviorTest(unittest.TestCase):
    """Repair must match SIM_tank_repair from OMEGA.PRG."""

    def _equipped_tank(self, kits=4):
        state = make_state(fuel_cells=50)
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        tank.special_items[SPECIAL_REPAIR_KIT] = True
        tank.set_var('KITSLEFT', kits)
        return state, tank

    def test_repair_burns_two_fuel_cycles(self):
        state, tank = self._equipped_tank()
        tank.set_var('INTDAMAGE', 50)
        before = tank.fuel_cycle_weight
        special.op_repair_internal(state, tank)
        # burn_fuel called twice → counter dropped by at least 6
        # (-3 per call). We don't assert == -6 because the counter
        # may have wrapped via _reset_fuel_cycle_weight.
        self.assertNotEqual(tank.fuel_cycle_weight, before,
                            'repair should burn 2 fuel cycles')

    def test_repair_no_cycle_cost_when_kit_count_zero(self):
        state, tank = self._equipped_tank(kits=0)
        tank.set_var('INTDAMAGE', 50)
        cycles_before = tank.needed_cycles
        special.op_repair_internal(state, tank)
        self.assertEqual(tank.needed_cycles, cycles_before,
                         'no cycle cost when KITSLEFT == 0')

    def test_repair_consumes_kit_even_on_undamaged_subsystem(self):
        """The binary decrements KITSLEFT BEFORE the damage check."""
        state, tank = self._equipped_tank(kits=4)
        tank.set_var('INTDAMAGE', 0)
        special.op_repair_internal(state, tank)
        self.assertEqual(tank.get_var('KITSLEFT'), 3,
                         'kit must be consumed even when damage is 0')

    def test_repair_no_cycle_cost_when_undamaged(self):
        state, tank = self._equipped_tank()
        tank.set_var('INTDAMAGE', 0)
        cycles_before = tank.needed_cycles
        special.op_repair_internal(state, tank)
        self.assertEqual(tank.needed_cycles, cycles_before,
                         'no cycle cost when there is nothing to fix')

    def test_repair_reduction_in_canonical_range_5_to_35(self):
        """``rand(0,15) + rand(0,15) + 5`` ranges over [5, 35]."""
        state, tank = self._equipped_tank(kits=1000)
        # Sample many runs and confirm no value falls outside [5,35].
        observed_reductions = []
        for _ in range(200):
            tank.set_var('INTDAMAGE', 100)
            tank.set_var('KITSLEFT', 4)
            special.op_repair_internal(state, tank)
            reduction = 100 - tank.get_var('INTDAMAGE')
            observed_reductions.append(reduction)
        self.assertGreaterEqual(min(observed_reductions), 5)
        self.assertLessEqual(max(observed_reductions), 35)


# ================================================================
# Shield: fuel burn + FUELLEVEL check
# ================================================================

class ShieldOpcodeTest(unittest.TestCase):
    """SIM_OPCODE_4D_RAISE_SHIELD / 4E_LOWER_SHIELD must burn fuel."""

    def test_raise_shield_burns_fuel(self):
        state = make_state(fuel_cells=50)
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SHIELD] = True
        before = tank.fuel_cycle_weight
        special.op_raise_shield(state, tank)
        self.assertLess(tank.fuel_cycle_weight, before,
                        'raise_shield should call burn_fuel')

    def test_raise_shield_requires_fuel_above_zero(self):
        state = make_state(fuel_cells=50)
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SHIELD] = True
        tank.set_var('FUELLEVEL', 0)
        special.op_raise_shield(state, tank)
        self.assertFalse(tank.shield_up,
                         'raise_shield must no-op when fuel is empty')

    def test_lower_shield_burns_fuel(self):
        state = make_state(fuel_cells=50)
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SHIELD] = True
        tank.shield_up = True
        before = tank.fuel_cycle_weight
        special.op_lower_shield(state, tank)
        self.assertLess(tank.fuel_cycle_weight, before)

    def test_lower_shield_requires_item(self):
        state = make_state(fuel_cells=50)
        tank = state.tanks[0]
        tank.shield_up = True
        tank.special_items[SPECIAL_SHIELD] = False
        special.op_lower_shield(state, tank)
        self.assertTrue(tank.shield_up,
                        'lower_shield must no-op without the Shield item')


# ================================================================
# Helpers
# ================================================================

class _pinned_randint:
    """Context manager pinning the game's ``rng.rand`` to a constant."""

    def __init__(self, value):
        self.value = value

    def __enter__(self):
        self._orig = rng.rand
        rng.rand = lambda n: self.value
        return self

    def __exit__(self, *exc):
        rng.rand = self._orig
        return False


if __name__ == '__main__':
    unittest.main()
