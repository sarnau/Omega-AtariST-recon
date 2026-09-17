"""The battle loop, setup, end and series against recon/omega.

simexec.c (passes, fast pass, stall timer), simctl.c simover(),
batlset.c / fldrnd.c / fldok.c (setup), endbatl.c (scoring),
rotscn.c opresum / repops.c opret / branch.c (the call stack),
operand.c opval/opset and asgops.c (registers), scnlock.c / lokscan.c /
trnface.c unlscn (the scanner lock), tnkdist.c.
"""

import unittest

from tests.opcodes._common import (
    empty_grid, fake_tank_data, make_state, place, set_pcode,
)

from omega_sim.config import STALL_MAX
from omega_sim.sim import rng
from omega_sim.sim.opcodes._helpers import read_var_or_value
from omega_sim.sim.opcodes.control import op_get_random_to
from omega_sim.sim.opcodes.scanning import op_lock_scanner
from omega_sim.sim.sim_state import InvalidBattlefield, SimState
from omega_sim.sim.vm import run_one_tick, scanner_lock_calculation
from omega_sim.tools.battle import run_headless_battle


SI_LOCK = 3
SI_ACCEL = 8


class _pinned_rand:
    def __init__(self, values):
        self.values = list(values)
        self.calls = []

    def __call__(self, n):
        self.calls.append(n)
        return self.values.pop(0) if self.values else 0

    def __enter__(self):
        self._orig = rng.rand
        rng.rand = self
        return self

    def __exit__(self, *exc):
        rng.rand = self._orig
        return False


def _state(n=2, teams=None, grid=None, positions=None, wins=None, **kw):
    tanks = [fake_tank_data(name=f'T{i}', **kw) for i in range(n)]
    return SimState(grid or empty_grid(), tanks, teams=teams,
                    positions=positions, wins=wins)


class PassTest(unittest.TestCase):
    """simexec.c:132-178."""

    def test_stall_timer_counts_passes(self):
        state = make_state()
        for t in state.tanks:
            t.needed_cycles = 5
        run_one_tick(state)
        # passes 1..5 count down, pass 6 runs (one tank each pass;
        # simflip skips both on odd passes, so 11 passes in all).
        self.assertEqual(state.stalltm, 11)
        self.assertEqual(state.tick_count, 1)

    def test_fast_pass_needs_accelerator_and_short_wait(self):
        # simexec.c:137-139: on the simflip pass a tank runs only with
        # SI_ACCEL and tr_wait <= CY_FASTPASS.
        state = make_state()
        a, b = state.tanks
        a.special_items[SI_ACCEL] = True
        set_pcode(a, [0x34, 0x80, 1] * 4)
        set_pcode(b, [0x34, 0x80, 1] * 4)
        state.toggle_flag = True
        a.needed_cycles = 0
        b.needed_cycles = 0
        run_one_tick(state)
        self.assertEqual((a.pc, b.pc), (3, 0))
        a.needed_cycles = 11
        state.toggle_flag = True
        run_one_tick(state)      # a skipped on the odd pass; both on the even
        self.assertEqual(a.needed_cycles, 10)

    def test_stall_reset_only_by_move_and_fire(self):
        state = make_state()
        state.stalltm = 100
        a = state.tanks[0]
        place(state, 0, 20, 20)
        set_pcode(a, [0x3A])            # SCAN FOR ENEMY
        state.tanks[1].needed_cycles = 50
        run_one_tick(state)
        self.assertGreater(state.stalltm, 100)
        a.set_var('TANKDESTY', 21)      # a move step resets it
        a.needed_cycles = 0
        run_one_tick(state)
        self.assertEqual(state.stalltm, 0)

    def test_stall_ends_the_battle_without_winners(self):
        state = make_state()
        state.stalltm = STALL_MAX - 1
        self.assertFalse(state.simover())
        state.stalltm = STALL_MAX
        self.assertTrue(state.simover())
        self.assertTrue(state.stalled)
        self.assertEqual(state.winners(), [])
        self.assertEqual(state.endbatl(), [0, 0])
        self.assertEqual([t.wins for t in state.tanks], [0, 0])

    def test_shield_burns_even_while_moving(self):
        state = make_state()
        a = state.tanks[0]
        a.set_var('SHIELDUP', 1)
        a.set_var('TANKDESTY', a.get_var('TANKY') + 1)
        clock = a.fuel_cycle_weight
        state.tanks[1].needed_cycles = 50
        run_one_tick(state)
        # shield (1) + move step (2) = 3 usefuel calls
        self.assertEqual(clock - a.fuel_cycle_weight, 9)


class CallStackTest(unittest.TestCase):

    def test_end_restarts_at_depth_zero(self):
        # rotscn.c opresum: simpc = tr_mem.
        state = make_state()
        a = state.tanks[0]
        set_pcode(a, [0x34, 0x80, 1, 0x00, 0x00])
        a.pc = 3
        run_one_tick(state)
        self.assertEqual(a.pc, 0)

    def test_end_returns_when_nested(self):
        state = make_state()
        a = state.tanks[0]
        set_pcode(a, [0x32, 0x00, 0x05, 0x34, 0x80, 0x00])
        run_one_tick(state)             # DO 5
        self.assertEqual((a.pc, a.call_stack), (5, [3]))
        a.needed_cycles = 0
        run_one_tick(state)             # byte 5: OP_END pops
        self.assertEqual((a.pc, a.call_stack), (3, []))

    def test_resume_is_nothing_at_depth_zero(self):
        # repops.c opret.
        state = make_state()
        a = state.tanks[0]
        set_pcode(a, [0x33, 0x00])
        run_one_tick(state)
        self.assertEqual(a.pc, 1)

    def test_ninth_call_drops_the_oldest(self):
        # branch.c opcall: memmove the stack down, push on top.
        state = make_state()
        a = state.tanks[0]
        set_pcode(a, [0x32, 0x00, 0x00])
        for _ in range(9):
            a.needed_cycles = 0
            state.tanks[1].needed_cycles = 50
            run_one_tick(state)
        self.assertEqual(len(a.call_stack), 8)


class RegisterTest(unittest.TestCase):
    """operand.c opval/opset, asgops.c."""

    def test_register_reads_are_signed(self):
        state = make_state()
        a = state.tanks[0]
        a.set_var('ENEMYTYPE', 0x81)
        set_pcode(a, [0x34, 0x80, 0x80 | (48 + 12)])     # V0 = ENEMYTYPE
        run_one_tick(state)
        self.assertEqual(a.user_vars[0], 0)
        a.needed_cycles = 0
        set_pcode(a, [0x36, 0x81, 0x80 | (48 + 12), 127])  # V1 = ET + 127
        run_one_tick(state)
        self.assertEqual(a.user_vars[1], 0)                # -127 + 127

    def test_setsub_goes_below_zero_before_the_clamp(self):
        state = make_state()
        a = state.tanks[0]
        a.user_vars[2] = 5
        set_pcode(a, [0x37, 0x80, 0x82, 9])
        run_one_tick(state)
        self.assertEqual(a.user_vars[0], 0)

    def test_random_to_a_negative_register_is_one(self):
        # fireops.c:358 rand(opval()): rand(n <= 1) is 0.
        state = make_state()
        a = state.tanks[0]
        a.set_var('OBJTYPE', 0x83)
        set_pcode(a, [0x80 | (48 + 8)])
        op_get_random_to(state, a)
        self.assertEqual(a.get_var('RANDOMNUM'), 1)

    def test_operand_register_space(self):
        # System operand n reaches tr_reg[n - 48]: 64 is R_COMMLINK,
        # 66.. are the user variables. A user operand 32..47 reads
        # past the register file into the program (tr_mem).
        state = make_state()
        a = state.tanks[0]
        a.user_vars[1] = 42
        set_pcode(a, [0x80 | (48 + 64), 0x80 | (48 + 67), 0x80 | 33, 0x55])
        self.assertEqual(read_var_or_value(a), 1)       # team tank: on
        self.assertEqual(read_var_or_value(a), 42)
        # tr_reg[66 + 33] = tr_mem[1] = 0xF3, a signed BYTE
        self.assertEqual(read_var_or_value(a), 0xF3 - 256)


class LockTest(unittest.TestCase):
    """lokscan.c, scnlock.c, trnface.c unlscn."""

    def _pair(self):
        state = make_state()
        a, b = state.tanks
        a.special_items[SI_LOCK] = True
        place(state, 0, 20, 20)
        place(state, 1, 20, 26)
        return state, a, b

    def test_object_scan_lock_follows_into_obj_registers(self):
        state, a, b = self._pair()
        a.set_var('SCANMODE', 1)
        a.set_var('OBJTYPE', 0x81)
        set_pcode(a, [0x00])
        op_lock_scanner(state, a)
        self.assertEqual(a.get_var('LOCKEDSTATE'), 0x11)
        place(state, 1, 25, 30)
        self.assertTrue(scanner_lock_calculation(state, a))
        self.assertEqual((a.get_var('OBJY'), a.get_var('OBJX')), (25, 30))
        self.assertEqual(a.get_var('SCANDIR'), 3)       # calcdir SE
        self.assertEqual(a.get_var('ENEMYX'), 0)

    def test_enemy_lock_follows_into_enemy_registers(self):
        state, a, b = self._pair()
        a.set_var('SCANMODE', 2)
        a.set_var('ENEMYTYPE', 0x81)
        op_lock_scanner(state, a)
        self.assertEqual(a.get_var('LOCKEDSTATE'), 0x21)
        self.assertEqual(a.needed_cycles, 5)
        self.assertTrue(scanner_lock_calculation(state, a))
        self.assertEqual((a.get_var('ENEMYY'), a.get_var('ENEMYX')), (20, 26))
        self.assertEqual(a.get_var('SCANDIR'), 2)

    def test_non_tank_lock_is_dropped_with_cy_lock(self):
        state, a, b = self._pair()
        a.set_var('LOCKEDSTATE', 0x84)
        a.needed_cycles = 50
        self.assertFalse(scanner_lock_calculation(state, a))
        self.assertEqual(a.get_var('LOCKEDSTATE'), 0)
        self.assertEqual(a.needed_cycles, 5)

    def test_dead_hit_target_drops_the_lock(self):
        state, a, b = self._pair()
        a.set_var('ENEMYTYPE', 0x81)
        a.set_var('LOCKEDSTATE', 0x21)
        b.set_var('ISDEAD', 1)
        self.assertFalse(scanner_lock_calculation(state, a))
        self.assertEqual(a.get_var('LOCKEDSTATE'), 0)

    def test_cleared_found_type_drops_the_lock(self):
        state, a, b = self._pair()
        a.set_var('ENEMYTYPE', 0)
        a.set_var('LOCKEDSTATE', 0x21)
        self.assertFalse(scanner_lock_calculation(state, a))
        self.assertEqual(a.get_var('LOCKEDSTATE'), 0)

    def test_lost_lock_overwrites_the_opcode_wait(self):
        # simexec.c:161-166 runs scnlock after the opcode.
        state, a, b = self._pair()
        a.set_var('ENEMYTYPE', 0x81)
        a.set_var('LOCKEDSTATE', 0x21)
        a.set_var('SCANANGLE', 1)
        b.set_var('ISDEAD', 1)
        set_pcode(a, [0x05, 1])          # TURN LEFT: CY_ROTATE (16)
        run_one_tick(state)
        self.assertEqual(a.needed_cycles, 5)

    def test_no_tracking_without_fuel(self):
        state, a, b = self._pair()
        a.set_var('ENEMYTYPE', 0x81)
        a.set_var('LOCKEDSTATE', 0x21)
        a.set_var('FUELLEVEL', 0)
        a.set_var('SCANANGLE', 1)
        set_pcode(a, [0x34, 0x80, 1])
        run_one_tick(state)
        self.assertEqual(a.get_var('ENEMYX'), 0)


class SetupTest(unittest.TestCase):
    """batlset.c:80-124."""

    def test_initial_registers(self):
        state = _state(teams=[1, 2], scanner=0, drive=5, weapon=6,
                       fuel_cells=4, special_items=[True, False, True,
                                                    False, False, False,
                                                    True, False, False])
        t = state.tanks[0]
        self.assertEqual(t.get_var('TANKDIR'), 0)
        self.assertEqual(t.get_var('SCANDIR'), 0)
        self.assertEqual(t.get_var('SCANANGLE'), 0)     # (0 - 1) % 3 + 1
        self.assertEqual(t.get_var('SCANRANGE'), 20)
        self.assertEqual(t.get_var('FUELLEVEL'), 40)
        self.assertEqual(t.fuel_cycle_weight, 159)       # no Miser doubling
        self.assertEqual(t.get_var('TANKWEAPON'), 6)
        self.assertEqual(t.get_var('KITSLEFT'), 4)
        self.assertEqual(t.get_var('REMOTESLEFT'), 4)
        self.assertEqual(t.get_var('TANKNUM'), 1)
        self.assertEqual((t.get_var('TANKDESTY'), t.get_var('TANKDESTX')),
                         (t.get_var('TANKY'), t.get_var('TANKX')))
        self.assertEqual(state.stalltm, 0)
        self.assertFalse(state.toggle_flag)
        self.assertEqual(state.numlive, 2)

    def test_scanner_parts(self):
        for part, angle, rng_ in ((1, 1, 20), (3, 3, 20), (4, 1, 35),
                                  (7, 1, 50), (9, 3, 50), (10, 4, 50)):
            t = _state(scanner=part).tanks[0]
            self.assertEqual((t.get_var('SCANANGLE'), t.get_var('SCANRANGE')),
                             (angle, rng_), part)

    def test_wins_are_carried(self):
        state = _state(wins=[3, 7])
        self.assertEqual([t.wins for t in state.tanks], [3, 7])

    def test_fixed_positions(self):
        state = _state(positions=[(10, 11), None], teams=[1, 2])
        t = state.tanks[0]
        self.assertEqual((t.get_var('TANKY'), t.get_var('TANKX')), (10, 11))
        self.assertTrue(state.battlefield.is_occupied_by_tank(10, 11))
        # POS_NONE (127) is "no fixed square"
        state = _state(positions=[(127, 0), (127, 0)])
        self.assertNotEqual(state.tanks[0].get_var('TANKY'), 127)


class PlacementTest(unittest.TestCase):
    """fldrnd.c, fldok.c."""

    def test_row_then_column_from_rand_62(self):
        with _pinned_rand([9, 19, 29, 39]) as r:
            state = _state()
        self.assertEqual(r.calls, [62, 62, 62, 62])
        self.assertEqual([(t.get_var('TANKY'), t.get_var('TANKX'))
                          for t in state.tanks], [(10, 20), (30, 40)])

    def test_refused_squares_are_skipped(self):
        grid = empty_grid()
        grid[1][1] = 44          # nostart (water)
        grid[2][2] = 61          # noenter (wall)
        grid[3][3] = 83          # noenter (HQ)
        grid[6][6] = 76          # trees: allowed
        tanks = [fake_tank_data(name=f'T{i}') for i in range(2)]
        with _pinned_rand([0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 4, 4, 5, 5]):
            state = SimState(grid, tanks, teams=[1, 2],
                             start_squares=((5, 5), (0, 0)))
        # (1,1) water, (2,2) wall, (3,3) HQ code, then (4,4); tank 1:
        # (5,5) occupied? no - (5,5) is fine: tank 0 is at (4,4) ...
        # (5,5) is team 1's start square, so (6,6) the trees.
        self.assertEqual([(t.get_var('TANKY'), t.get_var('TANKX'))
                          for t in state.tanks], [(4, 4), (6, 6)])

    def test_occupied_square_is_refused(self):
        with _pinned_rand([4, 4, 4, 4, 7, 8]):
            state = _state()
        self.assertEqual([(t.get_var('TANKY'), t.get_var('TANKX'))
                          for t in state.tanks], [(5, 5), (8, 9)])

    def test_fallback_scan_after_500_misses(self):
        grid = [[61] * 64 for _ in range(64)]
        grid[40][50] = 0
        grid[45][2] = 0
        tanks = [fake_tank_data(name=f'T{i}') for i in range(2)]
        state = SimState(grid, tanks)
        self.assertEqual([(t.get_var('TANKY'), t.get_var('TANKX'))
                          for t in state.tanks], [(40, 50), (45, 2)])

    def test_no_square_is_an_invalid_battlefield(self):
        grid = [[61] * 64 for _ in range(64)]
        grid[40][50] = 0
        tanks = [fake_tank_data(name=f'T{i}') for i in range(2)]
        with self.assertRaises(InvalidBattlefield):
            SimState(grid, tanks)


class EndTest(unittest.TestCase):
    """endbatl.c."""

    def test_placings_and_wins(self):
        state = _state(n=4)
        a, b, c, d = state.tanks
        # c runs dry first, then a is destroyed.
        c.set_var('FUELLEVEL', 0)
        state.book_out(c)
        a.set_var('ISDEAD', -1)
        state.book_out(a)
        state.book_out(d)       # d destroyed last
        d.set_var('ISDEAD', -1)
        self.assertTrue(state.simover())
        self.assertEqual(state.winners(), [1])
        self.assertEqual(state.endbatl(), [2, 0, 3, 1])
        self.assertEqual(b.wins, 1)
        # scoring twice does not pay twice
        state.endbatl()
        self.assertEqual(b.wins, 1)

    def test_place_capped_at_seventh(self):
        state = _state(n=10)
        for t in state.tanks[:9]:
            t.set_var('ISDEAD', -1)
            state.book_out(t)
        self.assertEqual(state.endbatl(), [6, 6, 6, 6, 5, 4, 3, 2, 1, 0])

    def test_headless_result(self):
        state = _state(n=2, teams=[1, 2])
        a, b = state.tanks
        set_pcode(a, [0x04])      # SELF DESTRUCT
        set_pcode(b, [0x34, 0x80, 1])
        result = run_headless_battle(state, max_ticks=10)
        self.assertFalse(result.timed_out)
        self.assertEqual(result.winners, [1])
        self.assertEqual(result.winner_team, 2)
        self.assertEqual(result.placings, [1, 0])
        self.assertTrue(result.outcomes[0].destroyed)
        self.assertFalse(result.outcomes[0].alive)
        self.assertEqual(result.outcomes[1].wins, 1)

    def test_out_of_fuel_tank_is_out_but_not_destroyed(self):
        state = _state(n=3)
        a = state.tanks[0]
        a.set_var('FUELLEVEL', 1)
        a.fuel_cycle_weight = 1
        a.set_var('SHIELDUP', 1)
        set_pcode(a, [0x34, 0x80, 1])
        for t in state.tanks[1:]:
            set_pcode(t, [0x34, 0x80, 1])
        run_one_tick(state)
        self.assertFalse(state.is_live(a))
        self.assertFalse(a.is_dead)
        result = run_headless_battle(state, max_ticks=3)
        self.assertTrue(result.timed_out)
        self.assertFalse(result.outcomes[0].alive)
        self.assertFalse(result.outcomes[0].destroyed)


if __name__ == '__main__':
    unittest.main()
