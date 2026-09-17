"""Scanner lock auto-tracking tests.

Covers ``scanner_lock_calculation`` in ``omega_sim.sim.vm`` and the
canonical LOCKEDSTATE encoding produced by ``op_lock_scanner``. The
combination of the two is what makes a tank that fired
``Scan; Lock; Loop { FireAtEnemy }`` actually follow a moving target —
without auto-tracking, the locker would just keep shooting at where
the enemy used to be.

Reference: ``lokscan()`` (lokscan.c:98-130) for the R_SCANLOCK
encoding and ``scnlock()`` (scnlock.c:126-173) for the tracking pass.
"""

import os
import random
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.config import BATTLEFIELD_SIZE, SPECIAL_SCANNER_LOCK  # noqa: E402
from omega_sim.data.file_readers import load_tank  # noqa: E402
from omega_sim.sim.opcodes.scanning import (  # noqa: E402
    LOCK_IS_ENEMY, LOCK_IS_OBJECT, LOCK_LOST_LOCK, op_lock_scanner,
)
from omega_sim.sim.sim_state import SimState  # noqa: E402
from omega_sim.sim.vm import scanner_lock_calculation  # noqa: E402


DISK = os.path.join(_REPO, 'disk')


def _grid():
    return [[0] * BATTLEFIELD_SIZE for _ in range(BATTLEFIELD_SIZE)]


def _two_tanks():
    return [
        load_tank(os.path.join(DISK, 'OGRE.TN')),
        load_tank(os.path.join(DISK, 'EIDOLON.TN')),
    ]


def _place(state, tank, y, x):
    state.battlefield.clear_tank_flag(tank.get_var('TANKY'),
                                      tank.get_var('TANKX'))
    tank.set_var('TANKX', x)
    tank.set_var('TANKY', y)
    tank.set_var('TANKDESTX', x)
    tank.set_var('TANKDESTY', y)
    state.battlefield.set_tank_flag(y, x)


class LockEncodingTest(unittest.TestCase):

    def setUp(self):
        random.seed(0)
        self.state = SimState(_grid(), _two_tanks(), teams=[1, 2])
        self.attacker = self.state.tanks[0]
        self.target = self.state.tanks[1]
        # Make sure the attacker is allowed to lock.
        self.attacker.special_items[SPECIAL_SCANNER_LOCK] = True
        self.attacker.set_var('SCANDAMAGE', 0)
        self.attacker.set_var('WEAPDAMAGE', 0)

    def test_enemy_lock_encodes_index_in_low_nibble(self):
        # A fresh enemy_tank scan: R_SCANMODE = SK_ENEMY (2),
        # R_ENEMYTYPE = idx | FT_TANK, which lokscan.c:116-120 folds
        # to (idx & FT_WHO) | LK_ENEMY.
        self.attacker.set_var('SCANMODE', 2)
        self.attacker.set_var('ENEMYTYPE', 1 | 0x80)
        op_lock_scanner(self.state, self.attacker)
        locked = self.attacker.get_var('LOCKEDSTATE')
        self.assertEqual(locked & 0xF0, LOCK_IS_ENEMY)
        self.assertEqual(locked & 0x0F, 1)  # target index 1

    def test_object_lock_uses_object_high_nibble(self):
        # Simulate a closest_object scan that found a tile-flagged target.
        self.attacker.set_var('SCANMODE', 1)
        self.attacker.set_var('OBJTYPE', 5 | 0x80)
        op_lock_scanner(self.state, self.attacker)
        locked = self.attacker.get_var('LOCKEDSTATE')
        self.assertEqual(locked & 0xF0, LOCK_IS_OBJECT)

    def test_lock_skips_when_no_special_item(self):
        self.attacker.special_items[SPECIAL_SCANNER_LOCK] = False
        self.attacker.set_var('SCANMODE', 2)
        self.attacker.set_var('ENEMYTYPE', 1 | 0x80)
        op_lock_scanner(self.state, self.attacker)
        self.assertEqual(self.attacker.get_var('LOCKEDSTATE'), 0)

    def test_lock_skips_when_obstacle_scanmode(self):
        # lokscan.c: only SK_OBJECT/SK_ENEMY lock; SK_HQ (3) and the
        # obstacle modes 4..6 return.
        self.attacker.set_var('SCANMODE', 3)
        self.attacker.set_var('ENEMYTYPE', 1 | 0x80)
        op_lock_scanner(self.state, self.attacker)
        self.assertEqual(self.attacker.get_var('LOCKEDSTATE'), 0)


class AutoTrackTest(unittest.TestCase):

    def setUp(self):
        random.seed(0)
        self.state = SimState(_grid(), _two_tanks(), teams=[1, 2])
        self.attacker = self.state.tanks[0]
        self.target = self.state.tanks[1]
        self.attacker.special_items[SPECIAL_SCANNER_LOCK] = True
        # Place attacker and target with empty terrain between them.
        _place(self.state, self.attacker, 32, 32)
        _place(self.state, self.target, 32, 40)
        # Pretend the attacker just scanned + locked the target.
        self.attacker.set_var('ENEMYTYPE', 1 | 0x80)
        self.attacker.set_var('ENEMYX', 40)
        self.attacker.set_var('ENEMYY', 32)
        self.attacker.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | 1)

    def test_no_lock_returns_false(self):
        self.attacker.set_var('LOCKEDSTATE', 0)
        self.assertFalse(scanner_lock_calculation(self.state, self.attacker))

    def test_track_updates_enemy_position_when_target_moves(self):
        # Move the target. The locker still has the OLD ENEMYX/Y.
        _place(self.state, self.target, 28, 36)
        result = scanner_lock_calculation(self.state, self.attacker)
        self.assertTrue(result)
        self.assertEqual(self.attacker.get_var('ENEMYX'), 36)
        self.assertEqual(self.attacker.get_var('ENEMYY'), 28)

    def test_track_updates_scandir(self):
        _place(self.state, self.target, 32, 50)
        scanner_lock_calculation(self.state, self.attacker)
        # Target due east of attacker → SCANDIR = 2 (east) per DIR_DY/DIR_DX.
        # Just assert the direction is one that's broadly east-aligned.
        self.assertIn(self.attacker.get_var('SCANDIR'), (1, 2, 3))

    def test_dead_target_drops_lock(self):
        self.target.is_dead = True
        result = scanner_lock_calculation(self.state, self.attacker)
        self.assertFalse(result)
        self.assertEqual(self.attacker.get_var('LOCKEDSTATE'), 0)

    def test_lost_lock_marker_drops_lock(self):
        self.attacker.set_var('LOCKEDSTATE', LOCK_LOST_LOCK | 5)
        result = scanner_lock_calculation(self.state, self.attacker)
        self.assertFalse(result)
        self.assertEqual(self.attacker.get_var('LOCKEDSTATE'), 0)

    def test_los_blocked_by_tree_drops_lock(self):
        # Drop an LOS-blocking tile somewhere on the line between
        # (32,32) and (32,40). Pick a tile index whose TILE_TO_TYPE
        # entry is >= TREE so the LOS scan treats it as solid.
        from omega_sim.config import TILE_TO_TYPE, OBJECT_TYPE_TREE
        blocking_tile = next(i for i, t in enumerate(TILE_TO_TYPE)
                             if t >= OBJECT_TYPE_TREE)
        self.state.battlefield.grid[32][36] = blocking_tile
        result = scanner_lock_calculation(self.state, self.attacker)
        self.assertFalse(result)
        self.assertEqual(self.attacker.get_var('LOCKEDSTATE'), 0)


if __name__ == '__main__':
    unittest.main()
