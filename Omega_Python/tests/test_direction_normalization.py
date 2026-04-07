"""Direction-typed system variables must always be normalized to [0, 7].

Regression for a live runtime crash where a tank script that did
``Set TankDir = N`` for N > 7 left a non-normalized value in TANKDIR,
which then caused ``DIR_NAMES[td]`` in the renderer's debug panel to
raise IndexError.
"""

import os
import random
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.config import DIR_DX, DIR_DY, DIR_NAMES  # noqa: E402
from omega_sim.data.file_readers import load_battlefield, load_tank  # noqa: E402
from omega_sim.sim.sim_state import SimState  # noqa: E402


DISK = os.path.join(_REPO, 'disk')


def _two_tanks():
    return [
        load_tank(os.path.join(DISK, 'OGRE.TN')),
        load_tank(os.path.join(DISK, 'EIDOLON.TN')),
    ]


class DirectionNormalizationTest(unittest.TestCase):

    def setUp(self):
        random.seed(0)
        grid = load_battlefield(os.path.join(DISK, 'AUSTIN.FL'))
        self.state = SimState(grid, _two_tanks(), teams=[1, 2])
        self.tank = self.state.tanks[0]

    def test_tankdir_normalized_on_set(self):
        for raw, normalized in [(0, 0), (7, 7), (8, 0), (42, 2),
                                (100, 4), (255, 7)]:
            with self.subTest(raw=raw):
                self.tank.set_var('TANKDIR', raw)
                self.assertEqual(self.tank.get_var('TANKDIR'), normalized)

    def test_scandir_normalized_on_set(self):
        for raw, normalized in [(0, 0), (8, 0), (42, 2), (100, 4)]:
            with self.subTest(raw=raw):
                self.tank.set_var('SCANDIR', raw)
                self.assertEqual(self.tank.get_var('SCANDIR'), normalized)

    def test_other_vars_unchanged(self):
        # Non-direction vars should still get the full byte clamp.
        self.tank.set_var('FUELLEVEL', 42)
        self.assertEqual(self.tank.get_var('FUELLEVEL'), 42)
        self.tank.set_var('ARMORDAMAGE', 100)
        self.assertEqual(self.tank.get_var('ARMORDAMAGE'), 100)
        # set_var clamps damage values to 0..100 in apply_damage; the
        # raw set_var path masks to 0xFF, but anything > 100 is set
        # exactly via the byte mask.
        self.tank.set_var('FUELLEVEL', 200)
        self.assertEqual(self.tank.get_var('FUELLEVEL'), 200)

    def test_dir_names_indexable_after_random_writes(self):
        # Whatever a CCL script writes into TANKDIR/SCANDIR, the
        # renderer must be able to index DIR_NAMES with the result.
        for raw in range(0, 256, 7):
            self.tank.set_var('TANKDIR', raw)
            self.tank.set_var('SCANDIR', raw)
            td = self.tank.get_var('TANKDIR')
            sd = self.tank.get_var('SCANDIR')
            # Both must be valid DIR_NAMES indices, with no extra mask.
            DIR_NAMES[td]
            DIR_NAMES[sd]
            DIR_DY[td]
            DIR_DX[sd]


if __name__ == '__main__':
    unittest.main()
