"""Regression for the op_set_var operand-order bug.

The byte stream for ``UserVar5 = UserVar5 + 1`` (opcode 0x36) is:

    0x36 (opcode)
    0x85 (target var index, with bit 7 set)
    0x85 (source var, with bit 7 set)
    0x01 (literal value)

The earlier handler read these in the wrong order, treating the target
as a value and the value as a target index. The result was that
``UserVar5 += 1`` actually did ``UserVar1 = UserVar5 + UserVar5``,
so UserVar5 never incremented and OGRE's scan-search loop ran forever
without ever moving the tank. Live runtime symptom: tanks stand still
on the battlefield.
"""

import os
import random
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import load_battlefield, load_tank  # noqa: E402
from omega_sim.sim.opcodes.control import (  # noqa: E402
    op_set_var, op_set_var_minus, op_set_var_plus,
)
from omega_sim.sim.sim_state import SimState  # noqa: E402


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


def _splice_pcode(tank, *operand_bytes):
    """Replace the tank's p-code with the given operand bytes (no
    leading opcode — the test invokes the handler directly) and reset
    the PC to 0."""
    tank.pcode = bytes(operand_bytes)
    tank.pc = 0


class SetVarOrderTest(unittest.TestCase):

    def test_set_var_writes_to_target_not_source(self):
        # Encoding: ``UserVar5 = UserVar3``
        #   target_byte=0x85 (var index 5)
        #   source_byte=0x83 (var index 3)
        state = _state()
        tank = state.tanks[0]
        # Use indices into the user-var range (< 0x30) so we don't
        # collide with system vars.
        tank.user_vars[5] = 0
        tank.user_vars[3] = 17
        _splice_pcode(tank, 0x85, 0x83)
        op_set_var(state, tank)
        self.assertEqual(tank.user_vars[5], 17,
                         'target UserVar5 should now hold 17')
        self.assertEqual(tank.user_vars[3], 17,
                         'source UserVar3 should be unchanged')

    def test_set_var_literal_value(self):
        state = _state()
        tank = state.tanks[0]
        tank.user_vars[2] = 0
        # target=0x82, value=42 (literal, bit 7 clear)
        _splice_pcode(tank, 0x82, 42)
        op_set_var(state, tank)
        self.assertEqual(tank.user_vars[2], 42)

    def test_set_var_plus_increments_correct_var(self):
        # The exact bug from OGRE: ``UserVar5 = UserVar5 + 1``
        state = _state()
        tank = state.tanks[0]
        tank.user_vars[5] = 3
        tank.user_vars[1] = 99  # adjacent var that should NOT change
        _splice_pcode(tank, 0x85, 0x85, 0x01)
        op_set_var_plus(state, tank)
        self.assertEqual(tank.user_vars[5], 4,
                         'UserVar5 should be incremented from 3 to 4')
        self.assertEqual(tank.user_vars[1], 99,
                         'UserVar1 should be unaffected by Set UserVar5 += 1')

    def test_set_var_plus_var_to_var(self):
        # ``UserVar7 = UserVar3 + UserVar5``
        state = _state()
        tank = state.tanks[0]
        tank.user_vars[7] = 0
        tank.user_vars[3] = 10
        tank.user_vars[5] = 20
        _splice_pcode(tank, 0x87, 0x83, 0x85)
        op_set_var_plus(state, tank)
        self.assertEqual(tank.user_vars[7], 30)
        self.assertEqual(tank.user_vars[3], 10)
        self.assertEqual(tank.user_vars[5], 20)

    def test_set_var_minus_clamps_at_zero(self):
        # ``UserVar5 = UserVar5 - 10`` when UserVar5 == 3 → 0
        state = _state()
        tank = state.tanks[0]
        tank.user_vars[5] = 3
        _splice_pcode(tank, 0x85, 0x85, 0x0a)
        op_set_var_minus(state, tank)
        self.assertEqual(tank.user_vars[5], 0)

    def test_set_var_minus_normal(self):
        # ``UserVar7 = UserVar7 - 5`` when UserVar7 == 30 → 25
        state = _state()
        tank = state.tanks[0]
        tank.user_vars[7] = 30
        _splice_pcode(tank, 0x87, 0x87, 0x05)
        op_set_var_minus(state, tank)
        self.assertEqual(tank.user_vars[7], 25)


class OgreScanLoopTerminatesTest(unittest.TestCase):
    """End-to-end check: OGRE's scan-search loop must terminate so
    the tank actually moves once it stops finding enemies."""

    def test_ogre_eventually_moves(self):
        from omega_sim.data.game_data import GameData
        from omega_sim.sim.vm import run_one_tick

        random.seed(42)
        game = GameData(DISK, load_assets=False)
        state = SimState(
            game.load_battlefield('AUSTIN'),
            [game.load_tank('OGRE'), game.load_tank('EIDOLON')],
            teams=[1, 2],
            scan_table=game.scantbl,
        )
        # Place them close enough that combat will resolve.
        ogre, eid = state.tanks
        state.battlefield.clear_tank_flag(ogre.get_var('TANKY'),
                                          ogre.get_var('TANKX'))
        state.battlefield.clear_tank_flag(eid.get_var('TANKY'),
                                          eid.get_var('TANKX'))
        for tank, (y, x) in [(ogre, (30, 30)), (eid, (35, 35))]:
            tank.set_var('TANKX', x)
            tank.set_var('TANKY', y)
            tank.set_var('TANKDESTX', x)
            tank.set_var('TANKDESTY', y)
            state.battlefield.set_tank_flag(y, x)

        moves = 0
        last = (ogre.get_var('TANKX'), ogre.get_var('TANKY'),
                eid.get_var('TANKX'), eid.get_var('TANKY'))
        for _ in range(800):
            run_one_tick(state)
            cur = (ogre.get_var('TANKX'), ogre.get_var('TANKY'),
                   eid.get_var('TANKX'), eid.get_var('TANKY'))
            if cur != last:
                moves += 1
                last = cur

        self.assertGreater(moves, 0,
                           'at least one tank must change position '
                           'within 800 ticks once they can scan each other')


if __name__ == '__main__':
    unittest.main()
