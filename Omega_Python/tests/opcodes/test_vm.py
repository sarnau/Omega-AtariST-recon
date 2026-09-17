"""Branches inside ``run_one_tick`` and ``scanner_lock_calculation``."""

import unittest

from tests.opcodes._common import make_state, place

from omega_sim.sim.opcodes.scanning import LOCK_IS_OBJECT
from omega_sim.sim.vm import run_one_tick, scanner_lock_calculation


class VMCoverageTest(unittest.TestCase):
    def test_object_lock_returns_false_without_updating(self):
        # LOCKEDSTATE high nibble == 8 (object lock) → no-op, returns False.
        state = make_state()
        tank = state.tanks[0]
        tank.set_var('LOCKEDSTATE', LOCK_IS_OBJECT | 5)
        self.assertFalse(scanner_lock_calculation(state, tank))

    def test_lock_drops_when_target_index_out_of_range(self):
        # 0x2F encodes target index 15, which doesn't exist in a 2-tank
        # battle → drop the lock.
        # (INVGet would stop the game with an Error(); the port treats
        # it as a lost lock, unlscn()).
        state = make_state(n=2)
        tank = state.tanks[0]
        tank.special_items[3] = True     # SI_LOCK
        tank.set_var('ENEMYTYPE', 0x8F)
        tank.set_var('LOCKEDSTATE', 0x20 | 15)
        self.assertFalse(scanner_lock_calculation(state, tank))
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)

    def test_lock_drops_when_los_blocked_by_other_tank(self):
        # Three tanks: locker, target, third tank ON the line.
        state = make_state(n=3)
        place(state, 0, 30, 30)
        place(state, 1, 30, 36)   # target
        place(state, 2, 30, 33)   # blocker (different team)
        locker = state.tanks[0]
        locker.set_var('ENEMYTYPE', 1 | 0x80)
        locker.set_var('LOCKEDSTATE', 0x20 | 1)
        # unlscn() (trnface.c:106-112) only acts with the Scanner Lock
        # item: without it the lock byte stays.
        self.assertFalse(scanner_lock_calculation(state, locker))
        self.assertEqual(locker.get_var('LOCKEDSTATE'), 0x21)
        locker.special_items[3] = True   # SI_LOCK
        locker.needed_cycles = 40
        result = scanner_lock_calculation(state, locker)
        self.assertFalse(result)
        self.assertEqual(locker.get_var('LOCKEDSTATE'), 0)
        # CY_LOCK overwrites the wait the opcode left.
        self.assertEqual(locker.needed_cycles, 5)

    def test_lock_with_target_at_same_square_returns_true(self):
        # Degenerate case: target shares the locker's tile, so the LOS
        # walker's first calc_line_to_destination returns the same point
        # and breaks immediately. LOS is "clear" and we still refresh
        # ENEMYX/ENEMYY.
        state = make_state(n=2)
        place(state, 0, 30, 30)
        place(state, 1, 40, 40)
        locker = state.tanks[0]
        target = state.tanks[1]
        # Force the target's reported coordinates onto the locker's
        # square without touching tile flags.
        target.set_var('TANKX', 30)
        target.set_var('TANKY', 30)
        locker.set_var('ENEMYTYPE', 1 | 0x80)
        locker.set_var('LOCKEDSTATE', 0x20 | 1)
        result = scanner_lock_calculation(state, locker)
        self.assertTrue(result)
        self.assertEqual(locker.get_var('ENEMYX'), 30)
        self.assertEqual(locker.get_var('ENEMYY'), 30)

    def test_run_one_tick_swallows_opcode_handler_exception(self):
        # An invalid opcode (0xFF, outside the 0..0x6B table) is
        # reported and skipped: simexec.c:150-157 stores tr_pc one past
        # the bad byte and executes nothing.
        state = make_state()
        bad = state.tanks[0]
        bad.pcode = bytes([0xFF, 0x00])
        bad.pc = 0
        run_one_tick(state)  # must not raise
        self.assertEqual(bad.pc, 1)

    def test_run_one_tick_swallows_handler_internal_exception(self):
        # Stub a valid opcode slot to raise — the run loop should
        # catch and continue, NOT propagate the exception.
        from omega_sim.sim.opcodes.table import OPCODE_TABLE
        original = OPCODE_TABLE[0x00]
        boom_called = [False]

        def boom(state, tank):
            boom_called[0] = True
            raise RuntimeError('synthetic')

        OPCODE_TABLE[0x00] = boom
        try:
            state = make_state()
            run_one_tick(state)
            self.assertTrue(boom_called[0])
        finally:
            OPCODE_TABLE[0x00] = original

    def test_run_one_tick_burns_fuel_for_shield(self):
        # When a tank has shield_up at the top of the loop, run_one_tick
        # must burn fuel for it (separate from the per-opcode burn).
        state = make_state()
        tank = state.tanks[0]
        tank.shield_up = True
        tank.set_var('FUELLEVEL', 100)
        before = tank.get_var('FUELLEVEL')
        # Force the burn to actually decrement on the very first call.
        tank.fuel_cycle_weight = 1
        run_one_tick(state)
        self.assertLess(tank.get_var('FUELLEVEL'), before)


if __name__ == '__main__':
    unittest.main()
