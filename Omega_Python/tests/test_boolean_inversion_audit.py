"""Regression tests for the 2026-05 Ghidra boolean-inversion audit.

Ghidra's m68k decompiler mis-renders functions whose return value is
used as a boolean — it drops or inverts the result. Three engine
behaviors were verified directly against the OMEGA.PRG raw assembly and
corrected here; this file pins them so the code can't drift back to the
decompiler-faithful (but binary-wrong) form.

1. Tree/HQ collision BOUNCES 3/4 of the time and crushes through only
   when ``rand_value(4) == 0`` (raw asm 0x2bdfe `beq crush`). The
   decompiler renders it `if (!collided) bounce` (1/4). Pinned in
   tests/opcodes/test_movement.py and test_ghidra_verification_fixes.py.

2. SCAN FOR ENEMY TANK / ENEMY HQ only reports a target with a CLEAR
   line of sight (``SIM_tank_check_line_of_sight`` at 0x28b90 returns
   TRUE when the ray reaches the target, FALSE when a tank or a tile of
   type >= TREE blocks it). The decompiler inverts the caller's branch
   (`!bVar6`), which would report only blocked targets.

3. FIRE WEAPON stops the projectile at tiles of type >= CRATER (the
   ``OBJECT_TYPE_CRATER - 1 < type`` idiom, asm-confirmed in both
   SIM_tank_fire_weapon and SIM_tank_scan). Craters provide cover.
"""

import os
import random
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.config import OBJECT_TYPE_CRATER, TILE_TO_TYPE  # noqa: E402

# A tile index whose object type is CRATER. Note TILE_CRATER (the index
# a *destroyed* tile becomes) maps to type NONE, so destroyed ground
# does not block fire — only natural crater terrain does. We pick a
# genuine CRATER-type tile here.
_CRATER_TILE = next(i for i, t in enumerate(TILE_TO_TYPE)
                    if t == OBJECT_TYPE_CRATER)
from omega_sim.data.file_readers import (  # noqa: E402
    load_battlefield, load_scantbl, load_tank,
)
from omega_sim.sim.opcodes import combat, scanning  # noqa: E402
from omega_sim.sim.opcodes.scanning._walk import line_of_sight_clear  # noqa: E402
from omega_sim.sim.sim_state import SimState  # noqa: E402

sys.path.insert(0, _HERE)
from opcodes._common import empty_grid, make_state, place  # noqa: E402

DISK = os.path.join(_REPO, 'disk')


# ================================================================
# check_line_of_sight (0x28b90): TRUE = clear, FALSE = blocked
# ================================================================

class LineOfSightHelperTest(unittest.TestCase):

    def _state(self, grid=None):
        return make_state(grid=grid or empty_grid())

    def test_clear_line_is_clear(self):
        s = self._state()
        self.assertTrue(line_of_sight_clear(s, 10, 10, 10, 15))
        self.assertTrue(line_of_sight_clear(s, 10, 10, 15, 15))

    def test_adjacent_target_is_clear(self):
        s = self._state()
        self.assertTrue(line_of_sight_clear(s, 10, 10, 10, 11))

    def test_tree_between_blocks(self):
        grid = empty_grid()
        grid[10][13] = 54  # tree (type >= TREE)
        s = self._state(grid)
        self.assertFalse(line_of_sight_clear(s, 10, 10, 10, 15))

    def test_blocker_beyond_target_does_not_block(self):
        # A tree past the target must not block the (shorter) ray.
        grid = empty_grid()
        grid[10][14] = 54  # tree beyond the (10,12) target
        s = self._state(grid)
        self.assertTrue(line_of_sight_clear(s, 10, 10, 10, 12))


# ================================================================
# SCAN FOR ENEMY is LOS-gated (decompiler inverts the branch)
# ================================================================

class ScanLineOfSightGateTest(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.scantbl = load_scantbl(os.path.join(DISK, 'SCANTBL.DAT'))

    def _scenario(self, tree=False):
        random.seed(0)
        grid = load_battlefield(os.path.join(DISK, 'AUSTIN.FL'))
        state = SimState(grid, [load_tank(os.path.join(DISK, 'OGRE.TN')),
                                load_tank(os.path.join(DISK, 'EIDOLON.TN'))],
                         teams=[1, 2], scan_table=self.scantbl)
        t1, t2 = state.tanks
        state.battlefield.clear_tank_flag(t1.get_var('TANKY'),
                                          t1.get_var('TANKX'))
        state.battlefield.clear_tank_flag(t2.get_var('TANKY'),
                                          t2.get_var('TANKX'))
        # Clear the bounding box so terrain doesn't interfere.
        for yy in range(25, 36):
            for xx in range(25, 36):
                state.battlefield.grid[yy][xx] = 0
        t1.set_var('TANKX', 25); t1.set_var('TANKY', 25)
        t2.set_var('TANKX', 35); t2.set_var('TANKY', 35)
        if tree:
            # Drop a tree squarely on the SE diagonal between them.
            state.battlefield.grid[30][30] = 54
        state.battlefield.set_tank_flag(25, 25)
        state.battlefield.set_tank_flag(35, 35)
        t1.set_var('SCANDIR', 3)       # SE
        t1.set_var('SCANANGLE', 4)     # 90 degrees
        t1.set_var('SCANRANGE', 50)
        t1.set_var('FUELLEVEL', 100)
        t1.set_var('SCANDAMAGE', 0)
        scanning.do_scan(state, t1, 'enemy_tank')
        return t1

    def test_enemy_found_with_clear_los(self):
        t1 = self._scenario(tree=False)
        self.assertNotEqual(t1.get_var('ENEMYTYPE'), 0,
                            'enemy in clear LOS must be detected')
        self.assertEqual(t1.get_var('ENEMYDIST'), 10)

    def test_enemy_hidden_behind_tree(self):
        t1 = self._scenario(tree=True)
        self.assertEqual(t1.get_var('ENEMYTYPE'), 0,
                         'enemy behind a tree must NOT be detected '
                         '(scan is LOS-gated)')


# ================================================================
# FIRE WEAPON stops at craters (type >= CRATER)
# ================================================================

class FireWeaponCraterCoverTest(unittest.TestCase):

    def test_crater_blocks_shot(self):
        # Attacker at (10,10) firing east at an enemy at (10,14), with a
        # crater at (10,12) in between. The shot must stop at the crater
        # and leave the enemy undamaged.
        grid = empty_grid()
        grid[10][12] = _CRATER_TILE
        state = make_state(grid=grid)
        attacker, enemy = state.tanks[0], state.tanks[1]
        place(state, 0, 10, 10)
        place(state, 1, 10, 14)
        attacker.set_var('FUELLEVEL', 100)
        attacker.set_var('WEAPDAMAGE', 0)
        before = enemy.get_var('ARMORDAMAGE')
        random.seed(0)
        combat.fire_weapon(state, attacker, 10, 14)
        self.assertEqual(enemy.get_var('ARMORDAMAGE'), before,
                         'crater should block the shot; enemy unharmed')

    def test_clear_shot_hits_enemy(self):
        # Same geometry but no crater: the shot reaches the enemy.
        grid = empty_grid()
        state = make_state(grid=grid)
        attacker, enemy = state.tanks[0], state.tanks[1]
        place(state, 0, 10, 10)
        place(state, 1, 10, 14)
        attacker.set_var('FUELLEVEL', 100)
        attacker.set_var('WEAPDAMAGE', 0)
        before = enemy.get_var('ARMORDAMAGE')
        random.seed(0)
        combat.fire_weapon(state, attacker, 10, 14)
        self.assertGreater(enemy.get_var('ARMORDAMAGE'), before,
                           'clear shot should damage the enemy')


if __name__ == '__main__':
    unittest.main()
