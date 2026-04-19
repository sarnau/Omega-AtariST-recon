"""Comprehensive audit of every fuel-burning code path vs OMEGA.PRG.

This file pins the canonical fuel-burn behavior for every opcode and
primitive that touches ``SIM_tank_burn_fuel_cycle``. The audit covered:

| Opcode/Action | Cycles | Fuel | Precondition |
|---|---|---|---|
| MOVE FORWARD/BACKWARD (set dest) | 40 | 0 (per-step burns 2) | — |
| process_movement (per actual step) | 40+drv+cls | 2 | TREADDAMAGE<100, drive!=None |
| TURN (5 ops + ALIGN TANK W/ SCANNER) | 16 | 1 | TREADDAMAGE<100, drive!=None, FUEL>0 |
| ROTATE SCANNER (5 ops + ALIGN SCANNER W/ TANK) | 16 | 1 | WEAPDAMAGE<100, weapon!=None, FUEL>0 |
| FIRE WEAPON (8 ops via fire_weapon) | 30/40/50 | 2 | WEAPDAMAGE<100, weapon!=None, FUEL>0, !shield_up |
| SCAN sweep (4 ops via SIM_tank_scan) | 8 | 1 | scanner present, FUEL>0 (sweep modes) |
| DETECT/PROBE (3 ops via SIM_tank_scan probe mode) | 4 | 1 | always (MOS works without scanner) |
| LOCK SCANNER | 5 | 1 | scanner_lock item, scanner+weapon functional |
| UNLOCK SCANNER | 5 | 0 | scanner_lock item |
| JAM SCANNER | 8 | 1 | jammer item |
| RAISE SHIELD | 10 | 1 | shield item, FUEL>0 |
| LOWER SHIELD | 5 | 1 | shield item |
| REPAIR (5 ops) | 60 | 2 | KIT>0, damage>0 |
| LAUNCH REMOTE | 15 | 1 | launcher item, REMOTES>0 |
| Shield drain (per tick when up) | — | 1 | shield_up (in vm.py) |

Zero-fuel opcodes (verified by absence in Ghidra handlers):
- SELF DESTRUCT, BRANCH/GOSUB/RETURN, RESUME
- All variable assignment ops (SET, SET PLUS, SET MINUS)
- All conditional IF opcodes (43 total)
- GET RANDOM, GET RANDOM TO N, GET DISTANCE
- BEEP, BREAK, NOP
- COMMLINK ON/OFF, TRANSMIT CODE, COPY DATA, CLEAR DATA
"""

import os
import random
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.config import (  # noqa: E402
    SPECIAL_COMMLINK,
)
from omega_sim.sim.opcodes import scanning, special, control  # noqa: E402
from omega_sim.sim.opcodes._helpers import burn_fuel  # noqa: E402
from tests.opcodes._common import (  # noqa: E402
    fake_tank_data, make_state, place, set_pcode,
)


def _fuel_consumed(tank, action):
    """Run ``action(tank)`` and return how many burn_fuel calls fired.

    Counts indirectly via ``fuel_cycle_weight`` deltas. Each
    ``burn_fuel(tank)`` call decrements the counter by 3.
    """
    before = tank.fuel_cycle_weight
    action(tank)
    after = tank.fuel_cycle_weight
    return (before - after) // 3


# ================================================================
# SCANNER ROTATION — must burn 1 fuel + check WEAPDAMAGE/weapon/fuel
# ================================================================

class ScannerRotationFuelTest(unittest.TestCase):
    """Mirrors SIM_turn_scanner: cycle=16 always; fuel + dir set
    only when WEAPDAMAGE<100, weapon!=None, FUELLEVEL>0."""

    def _make(self, **kwargs):
        state = make_state(fuel_cells=50, **kwargs)
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        tank.set_var('SCANDIR', 0)
        tank.pcode = bytes([2])  # operand
        tank.pc = 0
        return state, tank

    def test_rotate_scanner_left_burns_one_fuel(self):
        state, tank = self._make()
        before = tank.fuel_cycle_weight
        scanning.op_rotate_scanner_left(state, tank)
        self.assertEqual(before - tank.fuel_cycle_weight, 3,
                         'rotate scanner must burn 1 fuel cycle')

    def test_rotate_scanner_right_burns_one_fuel(self):
        state, tank = self._make()
        before = tank.fuel_cycle_weight
        scanning.op_rotate_scanner_right(state, tank)
        self.assertEqual(before - tank.fuel_cycle_weight, 3)

    def test_rotate_scanner_to_burns_one_fuel(self):
        state, tank = self._make()
        before = tank.fuel_cycle_weight
        scanning.op_rotate_scanner_to(state, tank)
        self.assertEqual(before - tank.fuel_cycle_weight, 3)

    def test_align_scanner_with_tank_burns_one_fuel(self):
        state, tank = self._make()
        before = tank.fuel_cycle_weight
        scanning.op_align_scanner_with_tank(state, tank)
        self.assertEqual(before - tank.fuel_cycle_weight, 3)

    def test_rotate_scanner_skips_when_weapon_destroyed(self):
        state, tank = self._make()
        tank.set_var('WEAPDAMAGE', 100)
        original_dir = tank.get_var('SCANDIR')
        scanning.op_rotate_scanner_left(state, tank)
        self.assertEqual(tank.get_var('SCANDIR'), original_dir,
                         'destroyed weapon must prevent scanner rotation')
        # Cycle cost still set (matches Ghidra: cycles=16 always).
        self.assertEqual(tank.needed_cycles, 16)

    def test_rotate_scanner_skips_when_no_weapon(self):
        state, tank = self._make(weapon=0)
        original_dir = tank.get_var('SCANDIR')
        scanning.op_rotate_scanner_left(state, tank)
        self.assertEqual(tank.get_var('SCANDIR'), original_dir,
                         'no weapon mounted → no scanner rotation')

    def test_rotate_scanner_skips_when_fuel_empty(self):
        state, tank = self._make()
        tank.set_var('FUELLEVEL', 0)
        original_dir = tank.get_var('SCANDIR')
        scanning.op_rotate_scanner_left(state, tank)
        self.assertEqual(tank.get_var('SCANDIR'), original_dir,
                         'empty fuel → no scanner rotation')


# ================================================================
# Comprehensive fuel-burn-count assertions per opcode group
# ================================================================

class FuelBurnCountAudit(unittest.TestCase):
    """Pin the exact number of burn_fuel() calls per opcode."""

    def _setup(self, **kwargs):
        state = make_state(fuel_cells=50, **kwargs)
        place(state, 0, 30, 30)
        place(state, 1, 40, 40)
        return state

    def test_scan_burns_one_fuel(self):
        # SIM_tank_scan calls burn_fuel_cycle exactly once.
        state = self._setup()
        tank = state.tanks[0]
        burns = _fuel_consumed(tank, lambda t: scanning.do_scan(state, t, 'enemy_tank'))
        self.assertEqual(burns, 1)

    def test_scanner_rotate_burns_one_fuel(self):
        state = self._setup()
        tank = state.tanks[0]
        tank.pcode = bytes([2])
        tank.pc = 0
        burns = _fuel_consumed(tank,
                               lambda t: scanning.op_rotate_scanner_left(state, t))
        self.assertEqual(burns, 1)

    def test_lock_scanner_burns_one_fuel(self):
        # Lock burns 1 even when the lock fails (e.g. no special item).
        from omega_sim.config import SPECIAL_SCANNER_LOCK
        specials = [False] * 9
        specials[SPECIAL_SCANNER_LOCK] = True
        state = make_state(fuel_cells=50, special_items=specials)
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        burns = _fuel_consumed(tank, lambda t: scanning.op_lock_scanner(state, t))
        self.assertEqual(burns, 1)

    def test_unlock_scanner_no_fuel(self):
        # Unlock doesn't burn fuel.
        from omega_sim.config import SPECIAL_SCANNER_LOCK
        specials = [False] * 9
        specials[SPECIAL_SCANNER_LOCK] = True
        state = make_state(fuel_cells=50, special_items=specials)
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        burns = _fuel_consumed(tank, lambda t: scanning.op_unlock_scanner(state, t))
        self.assertEqual(burns, 0)

    def test_set_var_no_fuel(self):
        # Variable assignment is fuel-free.
        state = self._setup()
        tank = state.tanks[0]
        tank.pcode = bytes([0xB0, 5])  # target sysvar 0, value 5
        tank.pc = 0
        burns = _fuel_consumed(tank, lambda t: control.op_set_var(state, t))
        self.assertEqual(burns, 0)

    def test_get_random_no_fuel(self):
        state = self._setup()
        tank = state.tanks[0]
        burns = _fuel_consumed(tank, lambda t: control.op_get_random(state, t))
        self.assertEqual(burns, 0)

    def test_branch_no_fuel(self):
        state = self._setup()
        tank = state.tanks[0]
        tank.pcode = bytes([0, 0])
        tank.pc = 0
        burns = _fuel_consumed(tank, lambda t: control.op_branch_to(state, t))
        self.assertEqual(burns, 0)

    def test_self_destruct_no_fuel(self):
        state = self._setup()
        tank = state.tanks[0]
        burns = _fuel_consumed(tank, lambda t: control.op_self_destruct(state, t))
        self.assertEqual(burns, 0)

    def test_commlink_on_no_fuel(self):
        specials = [False] * 9
        specials[SPECIAL_COMMLINK] = True
        state = make_state(fuel_cells=50, special_items=specials)
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        burns = _fuel_consumed(tank, lambda t: special.op_commlink_on(state, t))
        self.assertEqual(burns, 0)

    def test_clear_commlink_data_no_fuel(self):
        specials = [False] * 9
        specials[SPECIAL_COMMLINK] = True
        state = make_state(fuel_cells=50, special_items=specials)
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        burns = _fuel_consumed(tank,
                               lambda t: special.op_clear_commlink_data(state, t))
        self.assertEqual(burns, 0)


if __name__ == '__main__':
    unittest.main()
