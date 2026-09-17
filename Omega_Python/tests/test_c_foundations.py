"""Shared foundations against the byte-identical C in recon/omega/.

Covers the game's RNG (rand.c), the two heading functions (rand.c
dirto, cansee.c calcdir), tnkhurt (usefuel.c), usefuel's empty-tank
booking, SELF DESTRUCT (scnfor.c selfdst), the simexec skip on
R_ISDEAD and the end-of-pass kill sweep (simkill.c, explode.c,
fldset.c).
"""

import unittest

from tests.opcodes._common import empty_grid, make_state, place, set_pcode

from omega_sim.config import TILE_BLAST
from omega_sim.sim import rng
from omega_sim.sim.opcodes._helpers import (
    apply_damage, burn_fuel, calcdir, dirto,
)
from omega_sim.sim.opcodes.conditionals import _is_facing
from omega_sim.sim.opcodes.control import op_self_destruct
from omega_sim.sim.vm import run_one_tick


class _pinned_rand:
    def __init__(self, fn):
        self.fn = fn

    def __enter__(self):
        self._orig = rng.rand
        rng.rand = self.fn

    def __exit__(self, *exc):
        rng.rand = self._orig
        return False


class RandTest(unittest.TestCase):
    """rand.c:114-125."""

    def test_sequence_matches_c(self):
        # Reference values from rand() compiled natively with a 32-bit
        # LONG and 16-bit WORD.
        rng.seed(0x123456)
        got = [rng.rand(n) for n in (99, 16, 4, 62, 1, 0, -5, 2, 61, 99)]
        self.assertEqual(got, [4, 8, 1, 50, 0, 0, 0, 0, 53, 56])
        self.assertEqual(rng.get_seed(), 3831865673)
        rng.seed(0)
        self.assertEqual([rng.rand(100) for _ in range(5)],
                         [0, 0, 72, 15, 43])

    def test_n_le_1_does_not_advance_seed(self):
        rng.seed(77)
        for n in (1, 0, -1, -300):
            self.assertEqual(rng.rand(n), 0)
        self.assertEqual(rng.get_seed(), 77)

    def test_lcg_step(self):
        # rseed = rseed * 27941 + 1, 32-bit wrap.
        rng.seed(0xFFFFFFFF)
        rng.rand(2)
        self.assertEqual(rng.get_seed(), (0xFFFFFFFF * 27941 + 1) & 0xFFFFFFFF)

    def test_range(self):
        rng.seed(5)
        vals = {rng.rand(4) for _ in range(400)}
        self.assertEqual(vals, {0, 1, 2, 3})


class HeadingTest(unittest.TestCase):

    def test_dirto_signs_only(self):
        # rand.c:81-103; row decreasing is north, north answers 8.
        y, x = 10, 10
        cases = {
            (5, 10): 8, (5, 20): 1, (10, 20): 2, (11, 30): 3,
            (20, 10): 4, (11, 0): 5, (10, 3): 6, (0, 9): 7,
            (10, 10): -1,
        }
        for (ty, tx), want in cases.items():
            self.assertEqual(dirto(y, x, ty, tx), want, (ty, tx))

    def test_calcdir_signs_only(self):
        # cansee.c:202-226.
        r, c = 10, 10
        cases = {
            (5, 10): 0, (5, 20): 1, (10, 20): 2, (11, 30): 3,
            (20, 10): 4, (11, 0): 5, (10, 3): 6, (0, 9): 7,
            (10, 10): 0,
        }
        for (r2, c2), want in cases.items():
            self.assertEqual(calcdir(r, c, r2, c2), want, (r2, c2))

    def test_due_east_south_west_are_not_diagonals(self):
        # The old dot-product helper answered NE/SE/SW here.
        self.assertEqual(dirto(10, 10, 10, 11), 2)
        self.assertEqual(dirto(10, 10, 30, 10), 4)
        self.assertEqual(dirto(10, 10, 10, 1), 6)

    def test_facing_own_square_is_northwest(self):
        # simthen.c:196: (dirto(...) & DIR_MASK) == R_TANKDIR; -1 & 7 = 7.
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 20, 20)
        tank.set_var('TANKDIR', 7)
        self.assertTrue(_is_facing(tank, 20, 20))
        tank.set_var('TANKDIR', 0)
        self.assertFalse(_is_facing(tank, 20, 20))
        self.assertTrue(_is_facing(tank, 3, 20))  # dirto 8 -> N


class TnkhurtTest(unittest.TestCase):
    """usefuel.c:88-101."""

    def _tank(self, cls):
        state = make_state(tank_class=cls)
        return state, state.tanks[0]

    def test_clsred_indexed_by_class_minus_one(self):
        # clsred = {0,0,0,2,0,2,1,2,1,1}; rand pinned to n-1 gives amt.
        want = {1: 40, 2: 40, 3: 40, 4: 10, 5: 40,
                6: 10, 7: 20, 8: 10, 9: 20, 10: 20}
        with _pinned_rand(lambda n: max(0, n - 1)):
            for cls, dmg in want.items():
                state, tank = self._tank(cls)
                apply_damage(state, 0, 'TREADDAMAGE', 40)
                self.assertEqual(tank.get_var('TREADDAMAGE'), dmg, cls)

    def test_roll_is_rand_amt_plus_one(self):
        seen = []
        state, tank = self._tank(1)
        with _pinned_rand(lambda n: seen.append(n) or 0):
            apply_damage(state, 0, 'ARMORDAMAGE', 1)
            apply_damage(state, 0, 'ARMORDAMAGE', 23)
        self.assertEqual(seen, [1, 23])
        self.assertEqual(tank.get_var('ARMORDAMAGE'), 2)

    def test_damage_one_always_adds_one(self):
        state, tank = self._tank(1)
        for _ in range(50):
            apply_damage(state, 0, 'SCANDAMAGE', 1)
        self.assertEqual(tank.get_var('SCANDAMAGE'), 50)

    def test_death_only_for_armor_or_internals(self):
        state, tank = self._tank(1)
        tank.set_var('TREADDAMAGE', 99)
        apply_damage(state, 0, 'TREADDAMAGE', 5)
        self.assertEqual(tank.get_var('TREADDAMAGE'), 100)
        self.assertEqual(tank.get_var('ISDEAD'), 0)
        tank.set_var('INTDAMAGE', 99)
        apply_damage(state, 0, 'INTDAMAGE', 5)
        self.assertEqual(tank.get_var('ISDEAD'), 1)

    def test_dead_gone_is_not_revived(self):
        # ``&& !INVGet(tank, R_ISDEAD)``: a DEAD_GONE tank stays -1.
        state, tank = self._tank(1)
        tank.set_var('ISDEAD', -1)
        tank.set_var('ARMORDAMAGE', 100)
        apply_damage(state, 0, 'ARMORDAMAGE', 5)
        self.assertEqual(tank.dead_state, -1)


class EmptyTankTest(unittest.TestCase):
    """usefuel.c:79-84: running dry is not death."""

    def _drain(self, state, tank):
        tank.set_var('FUELLEVEL', 1)
        tank.fuel_cycle_weight = 1
        burn_fuel(tank, state)

    def test_booking(self):
        state = make_state(n=3)
        tank = state.tanks[1]
        tank.set_var('SHIELDUP', 1)
        self._drain(state, tank)
        self.assertEqual(tank.get_var('FUELLEVEL'), 0)
        self.assertEqual(tank.get_var('SHIELDUP'), 0)
        self.assertEqual(tank.get_var('ISDEAD'), 0)
        self.assertEqual(state.numlive, 2)
        self.assertEqual(state.killist, [1])
        # three TEAM_NONE tanks share tmlive[0]
        self.assertEqual(tank.c_team, 0)
        self.assertEqual(state.tmlive[0], 2)

    def test_empty_tank_stays_on_map_and_runs(self):
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 20, 20)
        self._drain(state, tank)
        set_pcode(tank, [0x34, 0x80, 7])      # SET V0 = 7
        run_one_tick(state)
        self.assertEqual(tank.user_vars[0], 7)
        self.assertTrue(state.battlefield.is_occupied_by_tank(20, 20))
        self.assertEqual(state.find_tank_at(20, 20), 0)
        self.assertEqual(state.battlefield.get_tile_index(20, 20), 0)

    def test_killed_later_is_not_booked_twice(self):
        # simkill.c:98: booking only ``if (tr_reg[R_FUELLEVEL])``.
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 20, 20)
        self._drain(state, tank)
        tank.set_var('ISDEAD', 1)
        run_one_tick(state)
        self.assertEqual(tank.dead_state, -1)
        self.assertEqual(state.killist, [0])
        self.assertEqual(state.numlive, 1)
        self.assertEqual(state.battlefield.get_tile(20, 20), TILE_BLAST)


class DeathSweepTest(unittest.TestCase):
    """simexec.c:137, simkill.c, explode.c, fldset.c."""

    def test_self_destruct_is_only_dead_hit(self):
        # scnfor.c selfdst.
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 20, 20)
        op_self_destruct(state, tank)
        self.assertEqual(tank.get_var('ISDEAD'), 1)
        self.assertTrue(state.battlefield.is_occupied_by_tank(20, 20))
        self.assertEqual(state.find_tank_at(20, 20), 0)  # tnkhere finds it
        tank.set_var('ISDEAD', -1)
        op_self_destruct(state, tank)
        self.assertEqual(tank.dead_state, -1)

    def test_self_destruct_is_swept_at_end_of_pass(self):
        state = make_state()
        tank = state.tanks[0]
        place(state, 0, 20, 20)
        set_pcode(tank, [0x04])
        run_one_tick(state)
        self.assertEqual(tank.dead_state, -1)
        self.assertEqual(state.battlefield.get_tile(20, 20), TILE_BLAST)
        self.assertEqual(state.find_tank_at(20, 20), -1)
        self.assertEqual(state.numlive, 1)
        self.assertEqual(state.killist, [0])
        self.assertEqual(state.tmlive[tank.c_team], 0)

    def test_dead_hit_tank_does_not_run_later_in_the_pass(self):
        # Tank 0 destroys tank 1 (SELF DESTRUCT stands in for the hit);
        # tank 1 must not run its SET in the same pass.
        state = make_state()
        place(state, 0, 20, 20)
        place(state, 1, 30, 30)
        a, b = state.tanks
        set_pcode(a, [0x34, 0x80, 1])
        set_pcode(b, [0x34, 0x80, 9])
        b.set_var('ISDEAD', 1)
        run_one_tick(state)
        self.assertEqual(a.user_vars[0], 1)
        self.assertEqual(b.user_vars[0], 0)
        self.assertEqual(b.dead_state, -1)
        self.assertEqual(b.pc, 0)

    def test_wreck_not_laid_on_water(self):
        # explode.c: TR_BLAST unless terrtyp is TT_WATER (2).
        grid = empty_grid()
        grid[20][20] = 44          # water
        state = make_state(grid=grid)
        place(state, 0, 20, 20)
        tank = state.tanks[0]
        set_pcode(tank, [0x04])
        run_one_tick(state)
        self.assertEqual(state.battlefield.get_tile(20, 20), 44)

    def test_wreck_replaces_other_terrain(self):
        grid = empty_grid()
        grid[20][20] = 76          # a tree class square
        state = make_state(grid=grid)
        place(state, 0, 20, 20)
        set_pcode(state.tanks[0], [0x04])
        run_one_tick(state)
        self.assertEqual(state.battlefield.get_tile(20, 20), TILE_BLAST)

    def test_live_tank_on_same_square_keeps_the_flag(self):
        # fldset.c: FM_TANK goes back if tnkat() still finds a tank.
        state = make_state()
        place(state, 0, 20, 20)
        place(state, 1, 20, 20)
        set_pcode(state.tanks[0], [0x04])
        run_one_tick(state)
        self.assertEqual(state.battlefield.get_tile(20, 20),
                         TILE_BLAST | 0x80)


if __name__ == '__main__':
    unittest.main()
