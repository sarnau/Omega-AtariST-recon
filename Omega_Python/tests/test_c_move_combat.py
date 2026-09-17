"""Movement and combat against the byte-identical C in recon/omega/.

Covers tnkmove.c (the step, collisions, every terrain class and the
order of the tnkhurt/rand calls), oprot.c/tnkturn.c/tnkrot.c (the turn
and rotate gates and R_DRAWDIR), dofire.c (gates, waits, the shot walk
and the hitfld on whatever square the shot ends on) and usefuel.c
hittnk/hitfld.
"""

import unittest

from tests.opcodes._common import empty_grid, fake_tank_data, set_pcode

from omega_sim.config import (
    TILE_BLAST, TILE_CRATER, TILE_DAMAGED_HQ, TILE_HQ_PYRAMID, TILE_STUMPS,
    TILE_TO_TYPE, TILE_WATER_DEEP,
)
from omega_sim.sim import rng
from omega_sim.sim.opcodes import combat, movement
from omega_sim.sim.opcodes._helpers import apply_damage
from omega_sim.sim.opcodes.scanning import (
    op_rotate_scanner_to, op_align_scanner_with_tank,
)
from omega_sim.sim.sim_state import SimState

TREE = 54       # terrtyp 4
HOUSE = 65      # terrtyp 5
WALL = 61       # terrtyp 6
WATER = 44      # terrtyp 2
BRIDGE = 90     # terrtyp 1
GROUND = 0      # terrtyp 0


class _record_rand:
    """Log the ``n`` of every rng.rand(n) call, answering ``fixed`` if set."""

    def __init__(self, fixed=None):
        self.fixed = fixed
        self.calls = []

    def __enter__(self):
        self._orig = rng.rand

        def fake(n):
            self.calls.append(n)
            if self.fixed is not None:
                return self.fixed if n > 1 else 0
            return self._orig(n)
        rng.rand = fake
        return self

    def __exit__(self, *exc):
        rng.rand = self._orig
        return False


def _state(grid=None, positions=((20, 20), (40, 40)), start_squares=None,
           **kw):
    grid = grid or empty_grid()
    tanks = [fake_tank_data(name=f'T{i}', **kw)
             for i in range(len(positions))]
    return SimState(grid, tanks, teams=[1, 2, 0][:len(positions)],
                    positions=list(positions), start_squares=start_squares)


def _aim(tank, dy, dx):
    tank.set_var('TANKDESTY', tank.get_var('TANKY') + dy)
    tank.set_var('TANKDESTX', tank.get_var('TANKX') + dx)


class TerrainStepTest(unittest.TestCase):
    """tnkmove.c:147-197, the terrain class switch."""

    def _step(self, code, fixed=None, **kw):
        grid = empty_grid()
        grid[20][21] = code
        state = _state(grid, **kw)
        tank = state.tanks[0]
        _aim(tank, 0, 1)
        with _record_rand(fixed) as rec:
            moved = movement.process_movement(state, tank, 0)
        return state, tank, moved, rec.calls

    def test_crushed_tree_becomes_stumps(self):
        # tnkmove.c:168: fldset(row, col, TR_STUMPS), TR_STUMPS = 80
        # (tile.h:89), class TT_DEBRIS -- not a wall.
        state, tank, moved, calls = self._step(TREE, fixed=0)
        self.assertTrue(moved)
        self.assertEqual(calls, [5, 2, 3, 4])   # tnkhurt x3, then rand(4)
        self.assertEqual(state.battlefield.get_tile(20, 21), TILE_STUMPS | 0x80)
        self.assertEqual(TILE_TO_TYPE[TILE_STUMPS], 3)
        self.assertEqual(state.battlefield.get_tile(20, 20), 0)
        self.assertEqual((tank.get_var('TANKY'), tank.get_var('TANKX')),
                         (20, 21))

    def test_tree_bounce_keeps_tree(self):
        # tnkmove.c:164-167: rand(4) != 0 clears the destination.
        state, tank, moved, calls = self._step(TREE, fixed=2)
        self.assertFalse(moved)
        self.assertEqual(calls, [5, 2, 3, 4])
        self.assertEqual(state.battlefield.get_tile(20, 21), TREE)
        self.assertEqual(tank.get_var('TANKDESTX'), 20)

    def test_crushed_house_becomes_crater(self):
        # tnkmove.c:185: fldset(row, col, TR_CRATER).
        state, tank, moved, calls = self._step(HOUSE, fixed=0)
        self.assertTrue(moved)
        self.assertEqual(calls, [3, 2, 2, 4])
        self.assertEqual(state.battlefield.get_tile(20, 21), TILE_CRATER | 0x80)

    def test_crushed_hq_becomes_crater_and_no_side_loses(self):
        # tnkmove.c:179-186: ``t == TR_HQ`` compares the terrain class,
        # so the HQ arm is dead code (the original's bug): 83 -> 79 and
        # tmlive is left alone.
        state, tank, moved, _ = self._step(
            TILE_HQ_PYRAMID, fixed=0, start_squares=((20, 21), (50, 50)))
        self.assertTrue(moved)
        self.assertEqual(state.battlefield.get_tile(20, 21), TILE_CRATER | 0x80)
        self.assertEqual(state.tmlive, [0, 1, 1])
        self.assertFalse(state.simover())
        # A later shot there finds a crater, not an HQ (usefuel.c hitfld).
        state.battlefield.grid[20][21] &= 0x7F
        state.hitfld(20, 21)
        self.assertEqual(state.tmlive, [0, 1, 1])

    def test_water(self):
        # tnkmove.c:152-158: a non-amphibious hull is hurt 2/25/4 and
        # still enters; amphib[class] hulls (class 2) are not hurt.
        state, tank, moved, calls = self._step(WATER)
        self.assertTrue(moved)
        self.assertEqual(calls, [2, 25, 4])
        state, tank, moved, calls = self._step(WATER, tank_class=2)
        self.assertTrue(moved)
        self.assertEqual(calls, [])
        self.assertEqual(tank.get_var('INTDAMAGE'), 0)

    def test_wall(self):
        # tnkmove.c:188-197: five registers, no move.
        state, tank, moved, calls = self._step(WALL)
        self.assertFalse(moved)
        self.assertEqual(calls, [9, 7, 6, 3, 3])
        self.assertEqual(tank.get_var('TANKDESTX'), 20)
        for reg in ('ARMORDAMAGE', 'INTDAMAGE', 'TREADDAMAGE',
                    'SCANDAMAGE', 'WEAPDAMAGE'):
            self.assertGreater(tank.get_var(reg), 0, reg)

    def test_debris_is_free_going(self):
        # tnkmove.c:149-151: TT_DEBRIS only makes a noise.
        state, tank, moved, calls = self._step(TILE_BLAST)
        self.assertTrue(moved)
        self.assertEqual(calls, [])


class StepTest(unittest.TestCase):

    def test_wait_and_fuel(self):
        # tnkmove.c:128-134: two usefuel(), stall reset, CY_MOVE +
        # mvcost[class] + cpuadj[drive]: 40 + 10 - 20 for class 2, drive 10.
        state = _state(tank_class=2, drive=10)
        tank = state.tanks[0]
        _aim(tank, -3, 0)
        state.stalltm = 99
        clock = tank.fuel_cycle_weight
        self.assertTrue(movement.process_movement(state, tank, 0))
        self.assertEqual(tank.needed_cycles, 30)
        self.assertEqual(state.stalltm, 0)
        self.assertEqual(tank.fuel_cycle_weight, clock - 6)
        self.assertEqual((tank.get_var('TANKY'), tank.get_var('TANKX')),
                         (19, 20))

    def test_gate_clears_destination(self):
        # tnkmove.c:123-127: no stall reset, no fuel, no wait.
        state = _state()
        tank = state.tanks[0]
        _aim(tank, 2, 2)
        tank.set_var('TREADDAMAGE', 100)
        state.stalltm = 7
        self.assertFalse(movement.process_movement(state, tank, 0))
        self.assertEqual(state.stalltm, 7)
        self.assertEqual(tank.needed_cycles, 0)
        self.assertEqual(tank.get_var('TANKDESTY'), 20)

    def test_collision_order_and_amounts(self):
        # tnkmove.c:135-146: mover 3/2/1, then the other tank 7/4/2.
        state = _state(positions=((20, 20), (21, 21)))
        a, b = state.tanks
        _aim(a, 1, 1)
        with _record_rand(fixed=0) as rec:
            self.assertFalse(movement.process_movement(state, a, 0))
        self.assertEqual(rec.calls, [3, 2, 1, 7, 4, 2])
        self.assertEqual([a.get_var(r) for r in
                          ('ARMORDAMAGE', 'INTDAMAGE', 'TREADDAMAGE')],
                         [1, 1, 1])
        self.assertEqual([b.get_var(r) for r in
                          ('ARMORDAMAGE', 'INTDAMAGE', 'TREADDAMAGE')],
                         [1, 1, 1])
        self.assertEqual(a.get_var('TANKDESTY'), 20)


class TurnRotateTest(unittest.TestCase):
    """oprot.c opturn/oprot, tnkturn.c, tnkrot.c."""

    def test_turn_writes_drawdir(self):
        state = _state()
        tank = state.tanks[0]
        set_pcode(tank, [10])            # TURN TO 10 -> 10 & 7
        movement.op_turn_to_direction(state, tank)
        self.assertEqual(tank.get_var('TANKDIR'), 2)
        self.assertEqual(tank.get_var('GUNDIR'), 2)
        self.assertEqual(tank.get_var('SCANDIR'), 0)
        self.assertEqual(tank.needed_cycles, 16)

    def test_rotate_writes_drawdir(self):
        state = _state()
        tank = state.tanks[0]
        set_pcode(tank, [5])
        op_rotate_scanner_to(state, tank)
        self.assertEqual(tank.get_var('SCANDIR'), 5)
        self.assertEqual(tank.get_var('GUNDIR'), 5)
        self.assertEqual(tank.get_var('TANKDIR'), 0)
        # ALIGN SCANNER WITH TANK is oprot(TANKDIR) (fireops.c algnscn).
        op_align_scanner_with_tank(state, tank)
        self.assertEqual((tank.get_var('SCANDIR'), tank.get_var('GUNDIR')),
                         (0, 0))

    def test_refused_turn_charges_wait_only(self):
        state = _state(drive=0)
        tank = state.tanks[0]
        clock = tank.fuel_cycle_weight
        set_pcode(tank, [3])
        movement.op_turn_to_direction(state, tank)
        self.assertEqual(tank.needed_cycles, 16)
        self.assertEqual(tank.get_var('TANKDIR'), 0)
        self.assertEqual(tank.get_var('GUNDIR'), 0)
        self.assertEqual(tank.fuel_cycle_weight, clock)

    def test_refused_rotate_charges_wait_only(self):
        state = _state(weapon=0)
        tank = state.tanks[0]
        set_pcode(tank, [3])
        op_rotate_scanner_to(state, tank)
        self.assertEqual(tank.needed_cycles, 16)
        self.assertEqual(tank.get_var('SCANDIR'), 0)


class ShotTerrainTest(unittest.TestCase):
    """dofire.c:112-124: the square the walk ends on is always hit."""

    def _fire(self, grid, ty, tx, **kw):
        state = _state(grid, **kw)
        tank = state.tanks[0]
        combat.fire_weapon(state, tank, ty, tx)
        return state, tank

    def test_open_ground_target_becomes_crater(self):
        state, _ = self._fire(empty_grid(), 20, 22)
        self.assertEqual(state.battlefield.get_tile(20, 22), TILE_CRATER)
        self.assertEqual(state.battlefield.get_tile(20, 21), GROUND)

    def test_out_of_range_shot_craters_fourth_square(self):
        state, _ = self._fire(empty_grid(), 20, 30)
        self.assertEqual(state.battlefield.get_tile(20, 24), TILE_CRATER)
        self.assertEqual(state.battlefield.get_tile(20, 30), GROUND)

    def test_bridge_falls_into_water(self):
        # hitfld: 90/91 -> 52; a bridge is TT_GROUND and does not stop
        # the shot, so it only falls when the walk ends on it.
        grid = empty_grid()
        grid[20][22] = BRIDGE
        grid[20][21] = BRIDGE
        state, _ = self._fire(grid, 20, 22)
        self.assertEqual(state.battlefield.get_tile(20, 22), TILE_WATER_DEEP)
        self.assertEqual(state.battlefield.get_tile(20, 21), BRIDGE)

    def test_water_and_walls_are_unhurt(self):
        grid = empty_grid()
        grid[20][22] = WATER
        state, _ = self._fire(grid, 20, 22)
        self.assertEqual(state.battlefield.get_tile(20, 22), WATER)
        grid = empty_grid()
        grid[20][22] = WALL
        grid[20][23] = TREE
        state, _ = self._fire(grid, 20, 23)
        self.assertEqual(state.battlefield.get_tile(20, 22), WALL)
        self.assertEqual(state.battlefield.get_tile(20, 23), TREE)

    def test_blocking_terrain_stops_and_craters(self):
        for code in (TREE, HOUSE, TILE_STUMPS, TILE_BLAST):
            grid = empty_grid()
            grid[20][21] = code
            state, _ = self._fire(grid, 20, 23)
            self.assertEqual(state.battlefield.get_tile(20, 21), TILE_CRATER,
                             code)
            self.assertEqual(state.battlefield.get_tile(20, 23), GROUND)

    def test_hq_shot_zeroes_that_side(self):
        state, _ = self._fire(empty_grid(), 20, 22,
                              start_squares=((20, 22), (50, 50)))
        self.assertEqual(state.battlefield.get_tile(20, 22), TILE_DAMAGED_HQ)
        self.assertEqual(state.tmlive, [0, 0, 1])

    def test_refused_shot_changes_nothing(self):
        # dofire.c:82-88: two usefuel(), then the gates; no stall reset,
        # no wait, no hit.
        state = _state(special_items=[False] * 7 + [True, False])
        tank = state.tanks[0]
        tank.shield_up = True
        state.stalltm = 5
        clock = tank.fuel_cycle_weight
        combat.fire_weapon(state, tank, 20, 22)
        self.assertEqual(state.battlefield.get_tile(20, 22), GROUND)
        self.assertEqual(state.stalltm, 5)
        self.assertEqual(tank.needed_cycles, 0)
        self.assertEqual(tank.fuel_cycle_weight, clock - 6)


class ShotTankTest(unittest.TestCase):
    """usefuel.c hittnk and dofire.c's waits."""

    def test_wait_per_weapon(self):
        # dofire.c:90-107 with tnkrec.h CY_SHELL/CY_BEAM/CY_GAUSS.
        want = {1: 50, 2: 50, 3: 50, 4: 30, 5: 30, 6: 40, 7: 40, 8: 50}
        for weapon, wait in want.items():
            state = _state(weapon=weapon)
            tank = state.tanks[0]
            combat.fire_weapon(state, tank, 20, 25)
            self.assertEqual(tank.needed_cycles, wait, weapon)

    def test_hit_order_and_register_mapping(self):
        # hitdmg rows go to hitreg = INT, ARMOR, TREAD, WEAP, SCAN.
        state = _state(positions=((20, 20), (20, 22)), weapon=7)
        a, b = state.tanks
        with _record_rand(fixed=0) as rec:
            combat.fire_weapon(state, a, 20, 22)
        self.assertEqual(rec.calls, [40, 23, 45, 61, 61])
        for reg in ('INTDAMAGE', 'ARMORDAMAGE', 'TREADDAMAGE',
                    'WEAPDAMAGE', 'SCANDAMAGE'):
            self.assertEqual(b.get_var(reg), 1, reg)
        # The tank absorbed the shot: its square keeps its terrain.
        self.assertEqual(state.battlefield.get_tile(20, 22), 0x80)

    def test_shield_shift_before_class_shift(self):
        # dmg >>= shldsft[wpn] (usefuel.c:122), then tnkhurt shifts by
        # clsred[class - 1]; class 4 has 2. Gauss column of hitdmg
        # (operand.c:279) is 15, 56, 15, 15, 61: 15 >> 1 >> 2 = 1,
        # 56 >> 1 >> 2 = 7, 61 >> 1 >> 2 = 7.
        state = _state(positions=((20, 20), (20, 22)), weapon=6,
                       tank_class=4)
        a, b = state.tanks
        b.shield_up = True
        with _record_rand(fixed=0) as rec:
            combat.fire_weapon(state, a, 20, 22)
        self.assertEqual(rec.calls, [1, 7, 1, 1, 7])

    def test_nuke_has_no_area_effect(self):
        state = _state(positions=((20, 20), (20, 22), (20, 23)), weapon=8)
        combat.fire_weapon(state, state.tanks[0], 20, 22)
        self.assertEqual(state.tanks[2].get_var('INTDAMAGE'), 0)
        self.assertEqual(state.battlefield.get_tile(21, 22), GROUND)


class OutOfTableClassTest(unittest.TestCase):
    """operand.c's byte tables as laid out in the image (0x32cf2..).

    ldtnk.c accepts a hand-edited tank of class 11 (moretanks/bad.tnk);
    the C then reads the byte behind each table.
    """

    def test_class_11_moves_like_class_0(self):
        # tnkmove.c:133 mvcost[11] and :153 amphib[11] are pad bytes (0).
        grid = empty_grid()
        grid[20][21] = WATER
        state = _state(grid, tank_class=11)
        tank = state.tanks[0]
        _aim(tank, 0, 1)
        movement.process_movement(state, tank, 0)
        self.assertEqual(tank.needed_cycles, 40 + 0)     # drive 3: cpuadj 0
        self.assertGreater(tank.get_var('INTDAMAGE'), 0)   # not amphibious

    def test_class_edges_shift_by_neighbouring_bytes(self):
        # usefuel.c:95 clsred[class - 1]: class 11 reads amphib[0] (0),
        # class 0 the pad byte at 0x32d09 (0).
        for cls in (0, 11):
            state = _state(tank_class=cls)
            with _record_rand(fixed=0) as rec:
                apply_damage(state, 0, 'ARMORDAMAGE', 40)
            self.assertEqual(rec.calls, [40], cls)


if __name__ == '__main__':
    unittest.main()
