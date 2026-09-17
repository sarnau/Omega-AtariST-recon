"""Three more correctness fixes from live runtime debugging:

1. op_if_movement_obstructed reads OBSTACLEDIST == 1 (obstrct(),
   ifobstr.c:143-146), not its own neighbor check.
2. burn_fuel uses the per-tank weight counter (usefuel.c:73-77):
   weight -= CLK_STEP (3) each call, fuel only decrements when the
   weight runs out, then reloads from cpuspd[] (doubled for the
   Energy Miser).
3. run_one_tick spins the round-robin until at least one tank
   actually executes an opcode (simexec.c:133-144).
"""

import os
import random
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.config import DRIVE_WEIGHTS, SPECIAL_ENERGY_MISER  # noqa: E402
from omega_sim.data.file_readers import load_battlefield, load_tank  # noqa: E402
from omega_sim.sim.opcodes._helpers import burn_fuel, do_branch  # noqa: E402
from omega_sim.sim.opcodes.conditionals import (  # noqa: E402
    op_if_movement_not_obstructed, op_if_movement_obstructed,
)
from omega_sim.sim.sim_state import SimState  # noqa: E402
from omega_sim.sim.vm import run_one_tick  # noqa: E402


DISK = os.path.join(_REPO, 'disk')


def _two_tanks():
    return [
        load_tank(os.path.join(DISK, 'OGRE.TN')),
        load_tank(os.path.join(DISK, 'EIDOLON.TN')),
    ]


def _state():
    random.seed(0)
    grid = load_battlefield(os.path.join(DISK, 'AUSTIN.FL'))
    return SimState(grid, _two_tanks(), teams=[1, 2])


# ============================================================
# op_if_movement_obstructed reads OBSTACLEDIST == 1
# ============================================================

class MovementObstructedFromVarTest(unittest.TestCase):

    def test_obstructed_when_obstacledist_is_1(self):
        state = _state()
        tank = state.tanks[0]
        tank.set_var('OBSTACLEDIST', 1)
        # 2-byte branch target (no jump): pcode is just the operand
        tank.pcode = bytes([0x00, 0x00, 0x00])
        tank.pc = 0
        op_if_movement_obstructed(state, tank)
        # Branch was taken — pc moved to the (zero) target
        self.assertEqual(tank.pc, 0)

    def test_not_obstructed_when_obstacledist_is_0(self):
        state = _state()
        tank = state.tanks[0]
        tank.set_var('OBSTACLEDIST', 0)
        tank.pcode = bytes([0x00, 0x00, 0x99])  # sentinel byte at pc=2
        tank.pc = 0
        op_if_movement_obstructed(state, tank)
        # Branch NOT taken — pc advanced past the 2-byte target operand
        self.assertEqual(tank.pc, 2)

    def test_not_obstructed_when_obstacledist_is_2(self):
        # OBSTACLEDIST > 1 means the obstacle is far enough that the
        # next move is fine — script should NOT branch.
        state = _state()
        tank = state.tanks[0]
        tank.set_var('OBSTACLEDIST', 2)
        tank.pcode = bytes([0x00, 0x00, 0x99])
        tank.pc = 0
        op_if_movement_obstructed(state, tank)
        self.assertEqual(tank.pc, 2)

    def test_not_obstructed_inverse(self):
        state = _state()
        tank = state.tanks[0]
        tank.set_var('OBSTACLEDIST', 1)
        tank.pcode = bytes([0x00, 0x00, 0x99])
        tank.pc = 0
        op_if_movement_not_obstructed(state, tank)
        # Branch NOT taken
        self.assertEqual(tank.pc, 2)


# ============================================================
# burn_fuel uses per-tank weight counter
# ============================================================

class BurnFuelWeightCounterTest(unittest.TestCase):

    def setUp(self):
        random.seed(0)
        self.state = _state()
        self.tank = self.state.tanks[0]

    def test_fuel_does_not_drop_on_first_call(self):
        before = self.tank.get_var('FUELLEVEL')
        burn_fuel(self.tank)
        # Single call decrements weight by 3, but the weight starts
        # at >= 95 for any drive system, so fuel should NOT change.
        self.assertEqual(self.tank.get_var('FUELLEVEL'), before)

    def test_fuel_drops_only_after_weight_reaches_zero(self):
        # Calling N times where N == ceil(initial_weight / 3) should
        # result in exactly one fuel decrement.
        initial_weight = self.tank.fuel_cycle_weight
        before = self.tank.get_var('FUELLEVEL')
        n_calls = (initial_weight // 3) + 1
        for _ in range(n_calls):
            burn_fuel(self.tank)
        self.assertEqual(self.tank.get_var('FUELLEVEL'), before - 1)

    def test_weight_resets_after_decrement(self):
        # After exactly enough calls to push the weight to zero, fuel
        # decrements once and the weight resets to the table value.
        # initial=318: after call 106, weight goes 318 -> 0 then resets
        # to 318, so we expect weight==318 and fuel==before-1.
        initial_weight = self.tank.fuel_cycle_weight
        before = self.tank.get_var('FUELLEVEL')
        n_calls = initial_weight // 3   # exact number to reach 0
        for _ in range(n_calls):
            burn_fuel(self.tank)
        self.assertEqual(self.tank.fuel_cycle_weight,
                         self.tank._reset_fuel_cycle_weight(),
                         'weight should be back at the reset value')
        self.assertEqual(self.tank.get_var('FUELLEVEL'), before - 1,
                         'fuel should have decremented exactly once')

    def test_energy_miser_doubles_weight(self):
        # An Energy Miser tank should burn fuel at half the rate.
        self.tank.special_items[SPECIAL_ENERGY_MISER] = True
        # Re-initialize the counter
        self.tank.fuel_cycle_weight = self.tank._reset_fuel_cycle_weight()
        base_weight = DRIVE_WEIGHTS[self.tank.drive_system]
        self.assertEqual(self.tank.fuel_cycle_weight, base_weight * 2)


# ============================================================
# run_one_tick spins until at least one tank acts
# ============================================================

class RunOneTickSpinsTest(unittest.TestCase):

    def test_run_one_tick_advances_simulation_even_when_cycles_pending(self):
        # Force every tank into a multi-cycle wait state. A single
        # run_one_tick call should still produce at least one
        # opcode execution because of the spin-until-action loop.
        state = _state()
        for t in state.tanks:
            t.needed_cycles = 30
        initial_cycles = [t.needed_cycles for t in state.tanks]
        run_one_tick(state)
        final_cycles = [t.needed_cycles for t in state.tanks]
        # At least one tank should have a different cycle count or
        # have executed an opcode (PC advanced).
        any_progress = any(
            f != i for f, i in zip(final_cycles, initial_cycles)
        )
        self.assertTrue(any_progress,
                        'run_one_tick must spin the round-robin to '
                        'make some progress per call')

    def test_run_one_tick_terminates_when_all_dead(self):
        state = _state()
        for t in state.tanks:
            t.is_dead = True
        # Should return promptly (no infinite spin)
        run_one_tick(state)


if __name__ == '__main__':
    unittest.main()
