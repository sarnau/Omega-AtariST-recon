"""Tests for the SCANTBL.DAT-driven scanner sweep."""

import os
import random
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.config import (  # noqa: E402
    BATTLEFIELD_SIZE, SCANTBL_DIR_MAP, TILE_HQ_PYRAMID,
)
from omega_sim.data.file_readers import (  # noqa: E402
    load_battlefield, load_scantbl, load_tank,
)
from omega_sim.sim.opcodes.scanning import do_scan  # noqa: E402
from omega_sim.sim.sim_state import SimState  # noqa: E402


DISK = os.path.join(_REPO, 'disk')


def _make_grid():
    return [[0] * BATTLEFIELD_SIZE for _ in range(BATTLEFIELD_SIZE)]


def _load_two_tanks():
    return [
        load_tank(os.path.join(DISK, 'OGRE.TN')),
        load_tank(os.path.join(DISK, 'EIDOLON.TN')),
    ]


def _move_tank(state, tank, y, x):
    state.battlefield.clear_tank_flag(tank.get_var('TANKY'), tank.get_var('TANKX'))
    tank.set_var('TANKX', x)
    tank.set_var('TANKY', y)
    tank.set_var('TANKDESTX', x)
    tank.set_var('TANKDESTY', y)
    state.battlefield.set_tank_flag(y, x)


class ScantblBasicsTest(unittest.TestCase):

    def test_dir_map_is_a_permutation(self):
        # Sanity: SCANTBL_DIR_MAP must be a 0..7 permutation.
        self.assertEqual(sorted(SCANTBL_DIR_MAP), list(range(8)))

    def test_scantbl_loads(self):
        offsets, data = load_scantbl(os.path.join(DISK, 'SCANTBL.DAT'))
        self.assertEqual(len(offsets), 40)  # 5 angles × 8 directions
        self.assertGreater(len(data), 0)

    def test_simstate_accepts_scan_table(self):
        scantbl = load_scantbl(os.path.join(DISK, 'SCANTBL.DAT'))
        random.seed(0)
        state = SimState(_make_grid(), _load_two_tanks(), scan_table=scantbl)
        self.assertIs(state.scan_table, scantbl)

    def test_simstate_default_no_scan_table(self):
        random.seed(0)
        state = SimState(_make_grid(), _load_two_tanks())
        self.assertIsNone(state.scan_table)


class ScantblScanTest(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.scantbl = load_scantbl(os.path.join(DISK, 'SCANTBL.DAT'))

    def setUp(self):
        random.seed(123)

    def test_enemy_tank_scan_finds_enemy_in_cone(self):
        grid = _make_grid()
        state = SimState(grid, _load_two_tanks(), teams=[1, 2],
                         scan_table=self.scantbl)
        t1 = state.tanks[0]
        t2 = state.tanks[1]
        # Place t1 in upper-left, t2 directly east at distance 5
        _move_tank(state, t1, 10, 10)
        _move_tank(state, t2, 10, 15)
        t1.set_var('SCANDIR', 2)        # E
        t1.set_var('SCANANGLE', 4)      # widest (90°)
        t1.set_var('SCANRANGE', 50)
        t1.set_var('FUELLEVEL', 100)
        t1.set_var('SCANDAMAGE', 0)
        t1.set_var('ENEMYDIST', 0)
        t1.set_var('ENEMYX', 0)
        t1.set_var('ENEMYY', 0)

        do_scan(state, t1, 'enemy_tank')

        self.assertGreater(t1.get_var('ENEMYDIST'), 0,
                           f'expected to find enemy, got '
                           f'ENEMYDIST={t1.get_var("ENEMYDIST")}')
        self.assertEqual(t1.get_var('ENEMYX'), 15)
        self.assertEqual(t1.get_var('ENEMYY'), 10)

    def test_enemy_tank_scan_misses_enemy_outside_cone(self):
        grid = _make_grid()
        state = SimState(grid, _load_two_tanks(), teams=[1, 2],
                         scan_table=self.scantbl)
        t1 = state.tanks[0]
        t2 = state.tanks[1]
        # t1 looking E, t2 directly to the W (opposite direction)
        _move_tank(state, t1, 32, 32)
        _move_tank(state, t2, 32, 5)
        t1.set_var('SCANDIR', 2)        # E
        t1.set_var('SCANANGLE', 1)      # 30° (narrowest of valid scanners)
        t1.set_var('SCANRANGE', 35)
        t1.set_var('FUELLEVEL', 100)
        t1.set_var('SCANDAMAGE', 0)
        t1.set_var('ENEMYDIST', 0)

        do_scan(state, t1, 'enemy_tank')

        self.assertEqual(t1.get_var('ENEMYDIST'), 0,
                         'enemy was 180° away — must not be detected')

    def test_enemy_hq_scan_uses_table(self):
        grid = _make_grid()
        grid[10][20] = TILE_HQ_PYRAMID    # team-2-owned HQ
        grid[10][3] = TILE_HQ_PYRAMID     # adjacent to t1's spawn
        state = SimState(grid, _load_two_tanks(), teams=[1, 2],
                         scan_table=self.scantbl)
        t1 = state.tanks[0]
        t2 = state.tanks[1]
        _move_tank(state, t1, 10, 5)
        _move_tank(state, t2, 10, 22)
        # Re-run HQ ownership now that we moved both tanks
        state.hq_owners = {}
        state.team_hqs = {}
        state._assign_hq_ownership()

        t1.set_var('SCANDIR', 2)         # E
        t1.set_var('SCANANGLE', 4)       # 90°
        t1.set_var('SCANRANGE', 50)
        t1.set_var('FUELLEVEL', 100)
        t1.set_var('SCANDAMAGE', 0)
        t1.set_var('ENEMYHQX', 0)
        t1.set_var('ENEMYHQY', 0)
        t1.set_var('ENEMYHQDIST', 0)

        do_scan(state, t1, 'enemy_hq')

        self.assertGreater(t1.get_var('ENEMYHQDIST'), 0)
        self.assertEqual(t1.get_var('ENEMYHQX'), 20)
        self.assertEqual(t1.get_var('ENEMYHQY'), 10)


class ScantblNoRegressionTest(unittest.TestCase):
    """The 28-pair campaign smoke test from slice 4 must still pass
    when the scan table is wired in (i.e. SCANTBL doesn't break VM
    progression)."""

    def test_all_pairs_run_with_scan_table(self):
        import io
        from omega_sim.sim.vm import run_one_tick

        scantbl = load_scantbl(os.path.join(DISK, 'SCANTBL.DAT'))
        names = ['BUSTER', 'DINKY', 'DUCKY', 'EIDOLON',
                 'INTREPID', 'MIRAGE', 'OGRE', 'PANDA']
        pairs = [(a, b) for i, a in enumerate(names) for b in names[i + 1:]]
        grid = load_battlefield(os.path.join(DISK, 'AUSTIN.FL'))

        for name_a, name_b in pairs:
            with self.subTest(pair=f'{name_a} vs {name_b}'):
                random.seed(7)
                cap = io.StringIO()
                _old = sys.stdout
                sys.stdout = cap
                try:
                    state = SimState(
                        grid,
                        [load_tank(os.path.join(DISK, name_a + '.TN')),
                         load_tank(os.path.join(DISK, name_b + '.TN'))],
                        scan_table=scantbl,
                    )
                    for _ in range(150):
                        run_one_tick(state)
                finally:
                    sys.stdout = _old
                out = cap.getvalue()
                self.assertNotIn('Invalid opcode', out,
                                 f'{name_a} vs {name_b} VM error:\n{out}')


if __name__ == '__main__':
    unittest.main()
