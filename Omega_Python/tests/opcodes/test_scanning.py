"""Scanner short-circuits, lock encodings, and detect off-map break."""

import os
import unittest

from tests.opcodes._common import _REPO, make_state, place

from omega_sim.config import SPECIAL_SCANNER_LOCK
from omega_sim.sim.opcodes import scanning
from omega_sim.sim.opcodes.scanning import LOCK_IS_OBJECT


class ScanningCoverageTest(unittest.TestCase):
    def test_scan_skipped_when_scanner_destroyed(self):
        state = make_state()
        tank = state.tanks[0]
        tank.set_var('SCANDAMAGE', 100)
        scanning.do_scan(state, tank, 'enemy_tank')
        self.assertEqual(tank.get_var('ENEMYTYPE'), 0)

    def test_scan_skipped_when_no_fuel(self):
        state = make_state()
        tank = state.tanks[0]
        tank.set_var('FUELLEVEL', 0)
        scanning.do_scan(state, tank, 'enemy_tank')
        self.assertEqual(tank.get_var('ENEMYTYPE'), 0)

    def test_no_table_uses_the_shipped_scantbl(self):
        # rdscan.c: the game never scans without SCANTBL.DAT; a SimState
        # built without one walks the shipped copy.
        state = make_state()
        state.scan_table = None
        place(state, 0, 30, 30)
        place(state, 1, 30, 35)
        attacker = state.tanks[0]
        attacker.set_var('SCANDIR', 2)  # east
        scanning.do_scan(state, attacker, 'enemy_tank')
        self.assertEqual(attacker.get_var('ENEMYTYPE'), 0x81)
        self.assertEqual(attacker.get_var('ENEMYX'), 35)
        self.assertEqual(attacker.get_var('ENEMYDIST'), 5)

    def test_scantbl_path_with_shield_halves_range(self):
        # Real SCANTBL.DAT walk so the table-driven path runs the
        # ``if shield_up: scan_range //= 2`` line. Use the loaded
        # game data so the offsets/data are valid.
        from omega_sim.data.game_data import GameData
        gd = GameData(os.path.join(_REPO, 'disk'))
        state = make_state()
        state.scan_table = gd.scantbl
        tank = state.tanks[0]
        tank.shield_up = True
        tank.set_var('SCANANGLE', 1)
        tank.set_var('SCANRANGE', 20)
        tank.set_var('SCANDIR', 2)
        scanning.do_scan(state, tank, 'enemy_tank')

    def test_scantbl_zero_scan_range_returns_immediately(self):
        # SCANRANGE=1 with shield up halves to 0: no ray (doscan.c:99-106).
        from omega_sim.data.game_data import GameData
        gd = GameData(os.path.join(_REPO, 'disk'))
        state = make_state()
        state.scan_table = gd.scantbl
        tank = state.tanks[0]
        tank.shield_up = True
        tank.set_var('SCANANGLE', 1)
        tank.set_var('SCANRANGE', 1)
        tank.set_var('SCANDIR', 2)
        # No exception, no scan written.
        scanning.do_scan(state, tank, 'enemy_tank')

    def test_scan_for_enemy_hq_xy_dispatches_to_do_scan(self):
        # 0x6B reuses the enemy_hq do_scan with no operand difference;
        # just confirm it runs without crashing.
        state = make_state()
        tank = state.tanks[0]
        scanning.op_scan_for_enemy_hq_xy(state, tank)

    def test_rotate_scanner_to_face_enemy_hq_uses_hq_coords(self):
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        tank.set_var('ENEMYHQX', 30)
        tank.set_var('ENEMYHQY', 20)
        scanning.op_rotate_scanner_to_face_enemy_hq(state, tank)
        self.assertEqual(tank.get_var('SCANDIR'), 0)  # north

    def test_lock_skipped_when_scanner_destroyed(self):
        state = make_state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SCANNER_LOCK] = True
        tank.set_var('SCANDAMAGE', 100)
        tank.set_var('ENEMYTYPE', 1 | 0x80)
        scanning.op_lock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)

    def test_lock_skipped_when_weapon_destroyed(self):
        state = make_state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SCANNER_LOCK] = True
        tank.set_var('WEAPDAMAGE', 100)
        tank.set_var('ENEMYTYPE', 1 | 0x80)
        scanning.op_lock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)

    def test_lock_no_op_when_object_type_zero(self):
        state = make_state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SCANNER_LOCK] = True
        tank.set_var('SCANMODE', 1)
        tank.set_var('OBJTYPE', 0)
        scanning.op_lock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)

    def test_lock_no_op_when_enemy_type_zero(self):
        state = make_state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SCANNER_LOCK] = True
        tank.set_var('SCANMODE', 0)
        tank.set_var('ENEMYTYPE', 0)
        scanning.op_lock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)

    def test_lock_non_tank_enemy_type_gets_ft_tank(self):
        # lokscan.c:116-121: a found type without FT_TANK is stored as
        # ``type | FT_TANK``, the "not a tank" lock scnlock drops.
        state = make_state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SCANNER_LOCK] = True
        tank.set_var('SCANMODE', 2)          # SK_ENEMY
        tank.set_var('ENEMYTYPE', 0x05)      # bit 7 clear
        scanning.op_lock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0x85)

    def test_lock_object_scan_tank_gets_lk_object(self):
        # lokscan.c:107-111: FT_TANK | n from SCAN FOR OBJECT -> n | LK_OBJECT.
        state = make_state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SCANNER_LOCK] = True
        tank.set_var('SCANMODE', 1)          # SK_OBJECT
        tank.set_var('OBJTYPE', 5 | 0x80)
        scanning.op_lock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0x15)
        self.assertEqual(tank.get_var('LOCKEDSTATE') & 0xF0, LOCK_IS_OBJECT)

    def test_detect_breaks_at_battlefield_edge(self):
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 0, 0)        # corner
        tank.set_var('TANKDIR', 0)    # north → off-map immediately
        scanning._detect(state, tank, tank.get_var('TANKDIR'))
        self.assertEqual(tank.get_var('OBSTACLEDIST'), 0)


if __name__ == '__main__':
    unittest.main()
