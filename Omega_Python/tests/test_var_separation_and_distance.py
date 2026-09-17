"""Two related correctness fixes:

1. User variables and system variables must live in separate storage.
   opval() (operand.c:290-303) masks bit 7 off the operand and splits
   at VAR_SYS (48): below it the byte is user variable n,
   ``tr_reg[R_USER + n]``, from VAR_SYS on it is system register
   ``n - VAR_SYS``. So ``0x86`` means "user var 6" and must NOT touch
   system variable OBJY (sysvar slot 6).

2. Scanner distance variables must refresh every tick. Without it,
   ENEMYDIST stays at whatever the last scan opcode wrote, so a CCL
   script that loops waiting for the distance to change (the OGRE
   'wait for closer enemy' inner loop is the canonical example)
   never makes progress and the tank stands still. Mirrors
   ``tnkdist()`` (tnkdist.c:41-55), which walks ``distreg[]`` and
   rewrites each triple's Chebyshev range.
"""

import os
import random
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import (  # noqa: E402
    load_battlefield, load_scantbl, load_tank,
)
from omega_sim.sim.opcodes._helpers import read_var_or_value, write_var  # noqa: E402
from omega_sim.sim.sim_state import SimState  # noqa: E402
from omega_sim.sim.vm import update_scanner_distances, run_one_tick  # noqa: E402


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
# user / system variable separation
# ============================================================

class UserSystemVarSeparationTest(unittest.TestCase):

    def test_user_var_and_objy_are_distinct_storage(self):
        # OBJY is system var slot 6. UserVar6 (byte 0x86) must be
        # a separate cell.
        state = _state()
        tank = state.tanks[0]
        tank.set_var('OBJY', 42)
        tank.user_vars[6] = 99
        self.assertEqual(tank.get_var('OBJY'), 42)
        self.assertEqual(tank.user_vars[6], 99)

    def test_read_var_or_value_user_branch(self):
        state = _state()
        tank = state.tanks[0]
        tank.user_vars[6] = 17
        tank.set_var('OBJY', 42)
        # Splice ``0x86`` into pcode and read.
        tank.pcode = bytes([0x86])
        tank.pc = 0
        result = read_var_or_value(tank)
        self.assertEqual(result, 17,
                         'reading byte 0x86 should return UserVar6 (17), '
                         'not OBJY (42)')

    def test_read_var_or_value_system_branch(self):
        state = _state()
        tank = state.tanks[0]
        tank.user_vars[6] = 17
        tank.set_var('OBJY', 42)
        # OBJY's pcode encoding is 0x80 + (sysvar_idx + 0x30) where
        # sysvar_idx is OBJY's offset within the SYSVAR table (6 here).
        # So byte = 0x80 | 0x36 = 0xB6.
        tank.pcode = bytes([0xB6])
        tank.pc = 0
        result = read_var_or_value(tank)
        self.assertEqual(result, 42,
                         'reading byte 0xB6 should return OBJY (42), '
                         'not UserVar6 (17)')

    def test_write_var_user_branch(self):
        state = _state()
        tank = state.tanks[0]
        tank.set_var('OBJY', 42)
        tank.pcode = bytes([0x83])  # target = UserVar3
        tank.pc = 0
        write_var(tank, 88)
        self.assertEqual(tank.user_vars[3], 88)
        self.assertEqual(tank.get_var('OBJDIST'), 0,
                         'writing UserVar3 should not affect any sysvar')

    def test_write_var_system_byte_writes_user_var(self):
        # operand.c opset(): the target is always R_USER + (reg & 31).
        # 0xB3 is SCANANGLE's operand byte; 0xB3 & 31 = 19.
        state = _state()
        tank = state.tanks[0]
        tank.user_vars[3] = 88
        angle = tank.get_var('SCANANGLE')
        tank.pcode = bytes([0xB3])
        tank.pc = 0
        write_var(tank, 50)
        self.assertEqual(tank.get_var('SCANANGLE'), angle)
        self.assertEqual(tank.user_vars[19], 50)
        self.assertEqual(tank.user_vars[3], 88)


# ============================================================
# Per-tick scanner distance refresh
# ============================================================

class ScannerDistanceRefreshTest(unittest.TestCase):

    def test_enemydist_recomputes_when_tank_moves(self):
        state = _state()
        tank = state.tanks[0]
        # Place tank at (10, 10), pretend an enemy was scanned at (20, 20)
        tank.set_var('TANKX', 10)
        tank.set_var('TANKY', 10)
        tank.set_var('ENEMYX', 20)
        tank.set_var('ENEMYY', 20)
        tank.set_var('ENEMYDIST', 99)  # garbage stale value

        update_scanner_distances(tank)
        # Chebyshev distance from (10, 10) to (20, 20) is 10
        self.assertEqual(tank.get_var('ENEMYDIST'), 10)

        # Move the tank closer; ENEMYDIST should follow.
        tank.set_var('TANKX', 15)
        tank.set_var('TANKY', 15)
        update_scanner_distances(tank)
        self.assertEqual(tank.get_var('ENEMYDIST'), 5)

    def test_zero_x_means_no_target(self):
        # tnkdist.c:47: ``if (INVGet(t, distreg[i] - 2) != 0)`` -- the
        # X register decides. X 0 gives DIST 0; Y 0 does not.
        state = _state()
        tank = state.tanks[0]
        tank.set_var('TANKX', 10)
        tank.set_var('TANKY', 10)
        tank.set_var('ENEMYX', 0)
        tank.set_var('ENEMYY', 50)
        tank.set_var('ENEMYDIST', 99)
        update_scanner_distances(tank)
        self.assertEqual(tank.get_var('ENEMYDIST'), 0)
        tank.set_var('ENEMYX', 50)
        tank.set_var('ENEMYY', 0)
        update_scanner_distances(tank)
        self.assertEqual(tank.get_var('ENEMYDIST'), 40)

    def test_all_tracked_vars_refresh(self):
        # operand.c distreg[]: OBJ, ENEMY, OBSTACLE, ALLY, ALLYENEMY,
        # COPY, COPYENEMY, ENEMYHQ.
        triples = (
            ('OBJX', 'OBJY', 'OBJDIST'),
            ('OBSTACLEX', 'OBSTACLEY', 'OBSTACLEDIST'),
            ('ALLYX', 'ALLYY', 'ALLYDIST'),
            ('ALLYENEMYX', 'ALLYENEMYY', 'ALLYENEMYDIST'),
            ('ENEMYHQX', 'ENEMYHQY', 'ENEMYHQDIST'),
            ('COPYX', 'COPYY', 'COPYDIST'),
            ('COPYENEMYX', 'COPYENEMYY', 'COPYENEMYDIST'),
        )
        state = _state()
        tank = state.tanks[0]
        tank.set_var('TANKX', 30)
        tank.set_var('TANKY', 30)
        for x_var, y_var, dist_var in triples:
            tank.set_var(x_var, 35)
            tank.set_var(y_var, 32)
            tank.set_var(dist_var, 99)
        update_scanner_distances(tank)
        # Chebyshev (30,30)->(32,35) = max(2, 5) = 5
        for x_var, y_var, dist_var in triples:
            self.assertEqual(tank.get_var(dist_var), 5,
                             f'{dist_var} should refresh to 5')

    def test_run_one_tick_does_not_refresh_stale_dist_when_still(self):
        # simexec.c:166-171 only calls tnkdist() when scnlock() or
        # tnkmove() reported a change this pass. A tank sitting at its
        # destination waiting on CPU cycles does NOT get its DIST vars
        # refreshed.
        #
        # This is critical for OBSTACLEDIST: DETECT OBSTRUCTION writes
        # it to 0 when no obstacle is found in the probe range, but
        # OBSTACLEY/X still holds the last found obstacle's coords. An
        # unconditional per-tick refresh would overwrite the 0 with a
        # stale distance, making 'IF MOVEMENT IS OBSTRUCTED THEN ...'
        # always match and trapping the tank in an infinite fire-at-
        # obstruction loop. (EIDOLON hit this on seed 42, stuck at
        # (46, 48) firing NW at a phantom.)
        scantbl = load_scantbl(os.path.join(DISK, 'SCANTBL.DAT'))
        random.seed(0)
        grid = load_battlefield(os.path.join(DISK, 'AUSTIN.FL'))
        state = SimState(grid, _two_tanks(), teams=[1, 2],
                         scan_table=scantbl)
        tank = state.tanks[0]
        # Simulate 'DETECT OBSTRUCTION found nothing' + stale OBSTACLEY.
        tank.set_var('OBSTACLEX', 50)
        tank.set_var('OBSTACLEY', 50)
        tank.set_var('OBSTACLEDIST', 0)
        # Give the tank a long cycle wait so run_one_tick's spin loop
        # doesn't give it a chance to execute an opcode that would
        # move it.
        tank.needed_cycles = 1000
        for other in state.tanks[1:]:
            other.needed_cycles = 1000
        # With all tanks blocked on cycles, run_one_tick will spin
        # the round-robin and return without executing any opcodes.
        # The refresh should NOT fire — OBSTACLEDIST must stay 0.
        #
        # Note: run_one_tick's spin-until-action loop is bounded at
        # 4096 iterations, so 1000 cycles will get decremented on
        # each spin. We only care that OBSTACLEDIST stays 0.
        for _ in range(5):
            run_one_tick(state)
        self.assertEqual(tank.get_var('OBSTACLEDIST'), 0,
                         'per-tick refresh must not overwrite a '
                         'freshly-zeroed OBSTACLEDIST')


# ============================================================
# SCANTBL distance reports actual Chebyshev, not step counter
# ============================================================

class ScantblDistanceIsChebyshevTest(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.scantbl = load_scantbl(os.path.join(DISK, 'SCANTBL.DAT'))

    def test_diagonal_scan_reports_chebyshev_distance(self):
        # Place tank at (25, 25), enemy at (35, 35) — Chebyshev 10.
        # Scan SE with the SCANTBL cone.
        from omega_sim.sim.opcodes.scanning import do_scan
        random.seed(0)
        grid = load_battlefield(os.path.join(DISK, 'AUSTIN.FL'))
        state = SimState(grid, _two_tanks(), teams=[1, 2],
                         scan_table=self.scantbl)
        t1, t2 = state.tanks
        state.battlefield.clear_tank_flag(t1.get_var('TANKY'),
                                          t1.get_var('TANKX'))
        state.battlefield.clear_tank_flag(t2.get_var('TANKY'),
                                          t2.get_var('TANKX'))
        t1.set_var('TANKX', 25); t1.set_var('TANKY', 25)
        t2.set_var('TANKX', 35); t2.set_var('TANKY', 35)
        # Clear the bounding box so the scan has a clean line of sight.
        # Enemy detection is now LOS-gated (mirrors check_line_of_sight),
        # and the real AUSTIN map happens to have a tree at (31,31) on
        # this diagonal — without clearing it the enemy is (correctly)
        # hidden. This test is about distance reporting, not occlusion.
        for yy in range(25, 36):
            for xx in range(25, 36):
                state.battlefield.grid[yy][xx] = 0
        state.battlefield.set_tank_flag(25, 25)
        state.battlefield.set_tank_flag(35, 35)
        t1.set_var('SCANDIR', 3)        # SE
        t1.set_var('SCANANGLE', 4)      # 90 degrees
        t1.set_var('SCANRANGE', 50)
        t1.set_var('FUELLEVEL', 100)
        t1.set_var('SCANDAMAGE', 0)
        do_scan(state, t1, 'enemy_tank')
        self.assertEqual(t1.get_var('ENEMYDIST'), 10,
                         'ENEMYDIST should be the Chebyshev distance '
                         '(10) — not the SCANTBL step index')


if __name__ == '__main__':
    unittest.main()
