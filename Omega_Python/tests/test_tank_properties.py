"""Golden-value regression tests for the campaign tank chassis.

Locks down every byte the cybertank editor cared about — class, fuel
cells, drive system, weapon, scanner, and the 9 special-item flags —
for all eight tanks shipped on the original game disk. If a future
``.TN`` parser change misreads any of those fields the matching tank
test fails immediately, instead of the bug surfacing later as
"the simulation feels wrong".

Also exercises the ``DRIVE_WEIGHTS`` table by reading every drive's
canonical weight via :class:`TankState._reset_fuel_cycle_weight`
(which is what ``burn_fuel`` consults each tick) and checking the
Energy Miser doubling rule.

References:
- ``omega_sim/config.py``: TANK_CLASS_NAMES, WEAPON_NAMES,
  DRIVE_NAMES, SCANNER_NAMES, DRIVE_WEIGHTS, SCANNER_RANGES,
  SCANNER_ANGLES, SPECIAL_* indices.
- ``omega_sim/data/file_readers.py``: ``load_tank``.
- ``omega_sim/sim/tank.py:_reset_fuel_cycle_weight``: the burn-fuel
  weight reset path (decomp 13619-13624).
"""

import os
import random
import sys
import types
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.config import (  # noqa: E402
    BATTLEFIELD_SIZE,
    DRIVE_NAMES,
    DRIVE_WEIGHTS,
    SCANNER_ANGLES,
    SCANNER_NAMES,
    SCANNER_RANGES,
    SPECIAL_ACCELERATOR,
    SPECIAL_COMMLINK,
    SPECIAL_ENERGY_MISER,
    SPECIAL_JAMMER,
    SPECIAL_LAUNCHER,
    SPECIAL_LISTENER,
    SPECIAL_NAMES,
    SPECIAL_REPAIR_KIT,
    SPECIAL_SCANNER_LOCK,
    SPECIAL_SHIELD,
    TANK_CLASS_CAN_SWIM,
    TANK_CLASS_NAMES,
    WEAPON_NAMES,
)
from omega_sim.data.file_readers import load_tank  # noqa: E402
from omega_sim.sim.opcodes import movement  # noqa: E402
from omega_sim.sim.sim_state import SimState  # noqa: E402
from omega_sim.sim.tank import TankState  # noqa: E402
from omega_sim.sim.vm import run_one_tick  # noqa: E402


DISK = os.path.join(_REPO, 'disk')

# All special-item slot names indexed by SPECIAL_* constant.
_SPECIAL_BY_INDEX = {
    SPECIAL_ENERGY_MISER: 'Energy Miser',
    SPECIAL_COMMLINK: 'Comm-Link',
    SPECIAL_REPAIR_KIT: 'Repair Kit',
    SPECIAL_SCANNER_LOCK: 'Scanner Lock',
    SPECIAL_LISTENER: 'Listener',
    SPECIAL_JAMMER: 'Jammer',
    SPECIAL_LAUNCHER: 'Launcher',
    SPECIAL_SHIELD: 'Shield',
    SPECIAL_ACCELERATOR: 'Accelerator',
}


# Expected hardware loadouts for every campaign tank on the original
# game disk. Sourced by reading the bytes via load_tank() once and
# capturing the result; locked in here so any future regression in the
# .TN reader trips immediately.
#
# ``specials`` is the SET of equipped special-item names. Empty set
# means the chassis carries no specials at all (DINKY).
EXPECTED = {
    'BUSTER': dict(
        tank_class='Mercury',
        fuel_cells=3,
        drive='Light',
        weapon='Laser',
        scanner='35 Hm - 60°',
        specials={'Launcher'},
    ),
    'DINKY': dict(
        tank_class='Sherman M7',
        fuel_cells=3,
        drive='Light',
        weapon='Explosive',
        scanner='20 Hm - 45°',
        specials=set(),
    ),
    'DUCKY': dict(
        tank_class='Mercury',
        fuel_cells=7,
        drive='Dual-Turbo',
        weapon='Turbo Laser',
        scanner='50 Hm - 45°',
        specials={'Energy Miser'},
    ),
    'EIDOLON': dict(
        tank_class='Bentley',
        fuel_cells=7,
        drive='Light',
        weapon='Gauss Gun',
        scanner='50 Hm - 90°',
        specials={'Energy Miser', 'Scanner Lock', 'Launcher'},
    ),
    'INTREPID': dict(
        tank_class='Britannia',
        fuel_cells=7,
        drive='Light',
        weapon='Turbo Laser',
        scanner='50 Hm - 90°',
        specials={'Scanner Lock', 'Launcher'},
    ),
    'MIRAGE': dict(
        tank_class='Bentley',
        fuel_cells=6,
        drive='Dual-Turbo',
        weapon='Nuke',
        scanner='50 Hm - 90°',
        specials={'Energy Miser', 'Accelerator'},
    ),
    'OGRE': dict(
        tank_class='Bentley',
        fuel_cells=6,
        drive='Dual-Turbo',
        weapon='Nuke',
        scanner='50 Hm - 90°',
        specials={'Energy Miser', 'Scanner Lock', 'Launcher', 'Accelerator'},
    ),
    'PANDA': dict(
        tank_class='Bentley',
        fuel_cells=7,
        drive='Light',
        weapon='Gauss Gun',
        scanner='50 Hm - 90°',
        specials={'Energy Miser', 'Accelerator'},
    ),
}


def _equipped_special_names(tank_data):
    return {
        _SPECIAL_BY_INDEX[i]
        for i, equipped in enumerate(tank_data.special_items)
        if equipped
    }


class TankPropertyTest(unittest.TestCase):
    """One subtest per campaign tank locking down its full chassis."""

    def test_all_campaign_tanks_match_golden_loadout(self):
        for name, expected in EXPECTED.items():
            with self.subTest(tank=name):
                t = load_tank(os.path.join(DISK, f'{name}.TN'))
                self.assertEqual(t.name.upper(), name)
                self.assertEqual(
                    TANK_CLASS_NAMES[t.tank_class], expected['tank_class'],
                )
                self.assertEqual(t.fuel_cells, expected['fuel_cells'])
                self.assertEqual(DRIVE_NAMES[t.drive_system], expected['drive'])
                self.assertEqual(WEAPON_NAMES[t.weapon], expected['weapon'])
                self.assertEqual(SCANNER_NAMES[t.scanner], expected['scanner'])
                self.assertEqual(_equipped_special_names(t), expected['specials'])

    def test_special_item_flags_are_exactly_nine_booleans(self):
        # Every .TN must declare a 9-slot special-items vector — the
        # original cybertank editor only knows about nine specials.
        for name in EXPECTED:
            with self.subTest(tank=name):
                t = load_tank(os.path.join(DISK, f'{name}.TN'))
                self.assertEqual(len(t.special_items), 9)
                for v in t.special_items:
                    self.assertIsInstance(v, bool)

    def test_scanner_index_resolves_to_documented_range_and_angle(self):
        # The scanner index is what SIM_startup uses to seed SCANRANGE
        # and SCANANGLE — make sure every tank's scanner is reachable
        # from the SCANNER_RANGES / SCANNER_ANGLES tables.
        for name in EXPECTED:
            with self.subTest(tank=name):
                t = load_tank(os.path.join(DISK, f'{name}.TN'))
                self.assertGreater(t.scanner, 0)
                self.assertLess(t.scanner, len(SCANNER_RANGES))
                self.assertGreater(SCANNER_RANGES[t.scanner], 0)
                self.assertGreater(SCANNER_ANGLES[t.scanner], 0)

    def test_special_names_table_aligns_with_index_constants(self):
        # If someone reorders SPECIAL_NAMES the SPECIAL_* index
        # constants must move with it — otherwise tank loadouts get
        # silently scrambled.
        self.assertEqual(SPECIAL_NAMES[SPECIAL_ENERGY_MISER], 'Energy Miser')
        self.assertEqual(SPECIAL_NAMES[SPECIAL_COMMLINK], 'Comm-Link')
        self.assertEqual(SPECIAL_NAMES[SPECIAL_REPAIR_KIT], 'Repair Kit')
        self.assertEqual(SPECIAL_NAMES[SPECIAL_SCANNER_LOCK], 'Scanner Lock')
        self.assertEqual(SPECIAL_NAMES[SPECIAL_LISTENER], 'Listener')
        self.assertEqual(SPECIAL_NAMES[SPECIAL_JAMMER], 'Jammer')
        self.assertEqual(SPECIAL_NAMES[SPECIAL_LAUNCHER], 'Launcher')
        self.assertEqual(SPECIAL_NAMES[SPECIAL_SHIELD], 'Shield')
        self.assertEqual(SPECIAL_NAMES[SPECIAL_ACCELERATOR], 'Accelerator')


class DriveWeightsTableTest(unittest.TestCase):
    """Lock down DRIVE_WEIGHTS and the burn-fuel reset path that reads it."""

    # Captured from the original ``OMEGA.PRG`` decompilation
    # (SIM_tank_burn_fuel_cycle, decomp 13619-13624).
    EXPECTED_WEIGHTS = [0, 159, 116, 95, 116, 159, 95, 116, 159, 116, 159]

    def test_drive_weights_match_decompiled_table(self):
        self.assertEqual(DRIVE_WEIGHTS, self.EXPECTED_WEIGHTS)

    def test_drive_weights_length_matches_drive_names(self):
        self.assertEqual(len(DRIVE_WEIGHTS), len(DRIVE_NAMES))

    def test_drive_weight_zero_for_no_drive(self):
        self.assertEqual(DRIVE_WEIGHTS[0], 0)

    def _make_tank(self, drive_index, energy_miser=False):
        specials = [False] * 9
        specials[SPECIAL_ENERGY_MISER] = energy_miser
        data = types.SimpleNamespace(
            name='T', tank_class=1, fuel_cells=5,
            drive_system=drive_index, weapon=1, scanner=1,
            special_items=specials, pcode=b'\x00',
        )
        return TankState(data, tank_index=0, team=1)

    def test_reset_fuel_cycle_weight_returns_table_value(self):
        for idx, expected in enumerate(self.EXPECTED_WEIGHTS):
            with self.subTest(drive=DRIVE_NAMES[idx]):
                tank = self._make_tank(idx)
                self.assertEqual(tank._reset_fuel_cycle_weight(), expected)

    def test_energy_miser_doubles_the_weight(self):
        for idx, base in enumerate(self.EXPECTED_WEIGHTS):
            with self.subTest(drive=DRIVE_NAMES[idx]):
                tank = self._make_tank(idx, energy_miser=True)
                self.assertEqual(tank._reset_fuel_cycle_weight(), base * 2)

    def test_unknown_drive_returns_zero_weight(self):
        # Out-of-range drive indices fall through to the 0-weight path
        # rather than IndexError-ing — defensive against malformed .TN.
        tank = self._make_tank(99)
        self.assertEqual(tank._reset_fuel_cycle_weight(), 0)


class WaterTraversalTest(unittest.TestCase):
    """Verify amphibious vs land-only behavior class-by-class.

    Drives a single tank one step east into a water tile and checks
    that swimmers cross unharmed while non-swimmers take the canonical
    SIM_tank_process_move damage (ARMOR+2, INT+25, TREAD+4) per the
    Ghidra decompilation. The non-swimmer still ends up *on* the water
    tile — the original game punishes the trespass but doesn't refuse
    the move.
    """

    # Tile index 44 is water (OBJECT_TYPE_WATER); used by the existing
    # water test in test_opcode_coverage.
    WATER_TILE = 44

    # Per-class swim flag captured from the OMEGA.PRG decompilation
    # at cSimCPU_TankClassCanSwim (0x42d14). Locked here in the
    # readable name form so a future refactor of TANK_CLASS_NAMES or
    # the boolean table fails this test loudly.
    EXPECTED_SWIMMERS = {
        'Sherman M7',  # idx 2
        'Mercury',     # idx 5
        'M5 Turtle',   # idx 8
        'Britannia',   # idx 9
        'Bentley',     # idx 10
    }

    def _build_state_with_water(self, tank_class):
        grid = [[0] * BATTLEFIELD_SIZE for _ in range(BATTLEFIELD_SIZE)]
        grid[20][21] = self.WATER_TILE
        # Two-tank state so SimState helpers (alive_teams etc.) stay sane.
        tanks = [
            types.SimpleNamespace(
                name=f'C{tank_class}', tank_class=tank_class,
                fuel_cells=5, drive_system=2, weapon=1, scanner=1,
                special_items=[False] * 9, pcode=b'\x00',
            ),
            types.SimpleNamespace(
                name='OTHER', tank_class=1, fuel_cells=5,
                drive_system=2, weapon=1, scanner=1,
                special_items=[False] * 9, pcode=b'\x00',
            ),
        ]
        state = SimState(grid, tanks, teams=[1, 2])
        # Place the test tank just west of the water tile, scrubbing
        # whatever spawn slot SimState picked. Park the other tank far
        # enough away that it can't interact.
        a = state.tanks[0]
        b = state.tanks[1]
        state.battlefield.clear_tank_flag(a.get_var('TANKY'),
                                          a.get_var('TANKX'))
        state.battlefield.clear_tank_flag(b.get_var('TANKY'),
                                          b.get_var('TANKX'))
        a.set_var('TANKX', 20); a.set_var('TANKY', 20)
        a.set_var('TANKDIR', 2)         # east
        a.set_var('TANKDESTX', 21); a.set_var('TANKDESTY', 20)
        state.battlefield.set_tank_flag(20, 20)
        b.set_var('TANKX', 60); b.set_var('TANKY', 60)
        b.set_var('TANKDESTX', 60); b.set_var('TANKDESTY', 60)
        state.battlefield.set_tank_flag(60, 60)
        return state, a

    def test_can_swim_table_matches_decompiled_layout(self):
        self.assertEqual(
            TANK_CLASS_CAN_SWIM, [0, 0, 1, 0, 0, 1, 0, 0, 1, 1, 1],
        )
        self.assertEqual(len(TANK_CLASS_CAN_SWIM), len(TANK_CLASS_NAMES))
        # Slot 0 is the "no class" sentinel and must never be amphibious.
        self.assertEqual(TANK_CLASS_CAN_SWIM[0], 0)

    def test_can_swim_set_matches_expected_named_classes(self):
        actual = {
            TANK_CLASS_NAMES[i]
            for i, flag in enumerate(TANK_CLASS_CAN_SWIM)
            if flag and i > 0
        }
        self.assertEqual(actual, self.EXPECTED_SWIMMERS)

    def test_swimmer_classes_cross_water_unharmed(self):
        for idx in range(1, len(TANK_CLASS_NAMES)):
            if not TANK_CLASS_CAN_SWIM[idx]:
                continue
            with self.subTest(tank_class=TANK_CLASS_NAMES[idx]):
                state, tank = self._build_state_with_water(idx)
                moved = movement.process_movement(state, tank, 0)
                self.assertTrue(moved)
                self.assertEqual(tank.get_var('TANKX'), 21)
                self.assertEqual(tank.get_var('TANKY'), 20)
                # Water did not cause any subsystem damage.
                self.assertEqual(tank.get_var('ARMORDAMAGE'), 0)
                self.assertEqual(tank.get_var('INTDAMAGE'), 0)
                self.assertEqual(tank.get_var('TREADDAMAGE'), 0)

    # apply_damage rolls ``random.randint(0, effective_max) + 1``, so
    # to make per-class expected damage values deterministic we pin
    # the RNG to its upper bound for the duration of these tests.
    # Cleaned up in tearDown.
    def setUp(self):
        self._orig_randint = random.randint
        random.randint = lambda lo, hi: hi

    def tearDown(self):
        random.randint = self._orig_randint

    # Per-class expected (ARMOR, INT, TREAD) damage when stepping
    # into water with random.randint pinned high. Reduction comes
    # from TANK_CLASS_DAMAGE_REDUCTION (right-shift on the raw
    # 2/25/4 max), then apply_damage adds +1 to whatever the roll
    # returned. The canonical water branch calls
    # ``apply_damage(ARMORDAMAGE, 2)`` TWICE (omega.py L645-646),
    # so the armor column is twice what a single hit would deal.
    EXPECTED_NON_SWIMMER_DAMAGE = {
        1: (6, 26, 5),    # Cougar X    (reduction 0)
        3: (2, 7,  2),    # Olympia     (reduction 2: max>>2)
        4: (6, 26, 5),    # Bradley M4  (reduction 0)
        6: (4, 13, 3),    # Centaur     (reduction 1: max>>1)
        7: (2, 7,  2),    # Challenger  (reduction 2: max>>2)
    }

    def test_non_swimmer_classes_take_canonical_damage_in_water(self):
        # Damage values from SIM_tank_process_move's water branch:
        # ARMOR += 2, INT += 25, TREAD += 4 — passed through
        # apply_damage with the per-class right-shift reduction and
        # the canonical +1 fudge factor.
        for idx, (a, i, t) in self.EXPECTED_NON_SWIMMER_DAMAGE.items():
            with self.subTest(tank_class=TANK_CLASS_NAMES[idx]):
                state, tank = self._build_state_with_water(idx)
                moved = movement.process_movement(state, tank, 0)
                self.assertTrue(moved)
                self.assertEqual(tank.get_var('TANKX'), 21)
                self.assertEqual(tank.get_var('ARMORDAMAGE'), a)
                self.assertEqual(tank.get_var('INTDAMAGE'), i)
                self.assertEqual(tank.get_var('TREADDAMAGE'), t)

    def test_repeated_water_steps_destroy_a_non_swimmer(self):
        # 26 internal damage per step (capped 25 + 1) → INTDAMAGE
        # caps at 100 after four crossings, which is the threshold
        # the simulator treats as a destroyed subsystem (and the
        # implicit reason land-only chassis avoid lakes).
        state, tank = self._build_state_with_water(1)  # Cougar X
        for _ in range(4):
            tank.set_var('TANKX', 20)
            tank.set_var('TANKY', 20)
            tank.set_var('TANKDESTX', 21)
            tank.set_var('TANKDESTY', 20)
            state.battlefield.clear_tank_flag(20, 20)
            state.battlefield.clear_tank_flag(20, 21)
            state.battlefield.set_tank_flag(20, 20)
            # Refresh the water tile after the previous crossing's
            # set_tank_flag bit got OR'd in.
            state.battlefield.grid[20][21] = self.WATER_TILE
            movement.process_movement(state, tank, 0)
        self.assertGreaterEqual(tank.get_var('INTDAMAGE'), 100)
        self.assertEqual(tank.get_var('ISDEAD'), 1)


class WaterIntegrationTest(unittest.TestCase):
    """End-to-end ``run_one_tick`` water-traversal sanity checks.

    The ``WaterTraversalTest`` cases above poke ``process_movement``
    directly, which is great for pinning down damage formulas but
    bypasses the VM dispatcher, the per-tick CPU-cycle accounting,
    the fuel-burn cycle, and the round-robin in ``run_one_tick``.
    These tests run a hand-built p-code program (``Move Forward 5``)
    inside the real VM and assert that the chosen chassis crosses /
    doesn't cross water exactly the way the simulator's main loop
    drives it.

    P-code: opcode ``0x01`` is ``op_move_forward``; the operand is a
    literal byte (bit 7 clear) read by ``read_var_or_value``. So
    ``b'\\x01\\x05'`` means "move forward five hectometers", which
    will repeatedly fire and re-fire as the VM cycles back to PC=0.
    """

    WATER_TILE = 44
    MOVE_FORWARD_5 = b'\x01\x05'

    # Pin the RNG so apply_damage's ``randint(0, max) + 1`` becomes
    # deterministic — the non-swimmer must drown, not get lucky.
    def setUp(self):
        self._orig_randint = random.randint
        random.randint = lambda lo, hi: hi

    def tearDown(self):
        random.randint = self._orig_randint

    def _build(self, tank_class):
        grid = [[0] * BATTLEFIELD_SIZE for _ in range(BATTLEFIELD_SIZE)]
        # A 4-cell water strip due east of the spawn so the tank has
        # to drive *through* water on its way to the destination.
        for x in range(21, 25):
            grid[20][x] = self.WATER_TILE
        tanks = [
            types.SimpleNamespace(
                name='SUBJECT', tank_class=tank_class,
                fuel_cells=9, drive_system=2, weapon=1, scanner=1,
                special_items=[False] * 9, pcode=self.MOVE_FORWARD_5,
            ),
            types.SimpleNamespace(
                name='IDLE', tank_class=1, fuel_cells=9,
                drive_system=2, weapon=1, scanner=1,
                special_items=[False] * 9, pcode=b'\x00',  # nop
            ),
        ]
        state = SimState(grid, tanks, teams=[1, 2])
        subject = state.tanks[0]
        idle = state.tanks[1]

        # Re-park both tanks in known positions.
        state.battlefield.clear_tank_flag(subject.get_var('TANKY'),
                                          subject.get_var('TANKX'))
        state.battlefield.clear_tank_flag(idle.get_var('TANKY'),
                                          idle.get_var('TANKX'))
        subject.set_var('TANKX', 20); subject.set_var('TANKY', 20)
        subject.set_var('TANKDIR', 2)        # east
        subject.set_var('TANKDESTX', 20)
        subject.set_var('TANKDESTY', 20)
        state.battlefield.set_tank_flag(20, 20)

        idle.set_var('TANKX', 60); idle.set_var('TANKY', 60)
        idle.set_var('TANKDESTX', 60); idle.set_var('TANKDESTY', 60)
        state.battlefield.set_tank_flag(60, 60)
        return state, subject

    def _run_until_at_dest(self, state, subject, max_ticks=4000):
        for _ in range(max_ticks):
            run_one_tick(state)
            if subject.is_dead:
                return
            if (subject.get_var('TANKX') == subject.get_var('TANKDESTX')
                    and subject.get_var('TANKY') == subject.get_var('TANKDESTY')
                    and subject.get_var('TANKX') >= 25):
                return
        self.fail(f'tank did not reach destination after {max_ticks} ticks '
                  f'(pos={subject.get_var("TANKX")},{subject.get_var("TANKY")} '
                  f'dest={subject.get_var("TANKDESTX")},'
                  f'{subject.get_var("TANKDESTY")} '
                  f'dead={subject.is_dead})')

    def test_swimmer_crosses_real_water_strip_via_vm(self):
        # Bentley (10) is amphibious; running Move Forward 5 should
        # walk it across the 4-tile water strip with zero damage and
        # land it at x=25.
        state, subject = self._build(tank_class=10)
        self.assertTrue(TANK_CLASS_CAN_SWIM[subject.tank_class])
        self._run_until_at_dest(state, subject)

        self.assertFalse(subject.is_dead)
        self.assertEqual(subject.get_var('TANKX'), 25)
        self.assertEqual(subject.get_var('TANKY'), 20)
        self.assertEqual(subject.get_var('ARMORDAMAGE'), 0)
        self.assertEqual(subject.get_var('INTDAMAGE'), 0)
        self.assertEqual(subject.get_var('TREADDAMAGE'), 0)

    def test_non_swimmer_dies_in_real_water_strip_via_vm(self):
        # Cougar X (1) is land-only and the canonical 25 INT-damage
        # per water step kills it well before the strip ends. The VM
        # path must agree: by the time process_movement has hauled
        # the tank a few tiles east, ISDEAD must be set.
        state, subject = self._build(tank_class=1)
        self.assertFalse(TANK_CLASS_CAN_SWIM[subject.tank_class])
        self._run_until_at_dest(state, subject)

        self.assertTrue(subject.is_dead)
        # Killed by drowning, not by anything else: INTDAMAGE is the
        # subsystem the water branch hammers hardest.
        self.assertGreaterEqual(subject.get_var('INTDAMAGE'), 100)
        # Should never have made it across the full 4-tile strip.
        self.assertLess(subject.get_var('TANKX'), 25)


if __name__ == '__main__':
    unittest.main()
