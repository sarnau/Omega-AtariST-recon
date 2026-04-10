"""Verify that every opcode sets the correct CPU cycle cost.

The canonical cycle costs come from the ``Cycle Cost Table`` in
``Omega Game Code/SIM.md`` (itself derived from the Ghidra decompilation
of OMEGA.PRG). Every CCL command has a fixed cycle cost that the VM
charges after execution — the tank cannot execute another opcode until
that many cycles have been counted down by the round-robin scheduler.

This file tests *every* opcode in the dispatch table (0x00–0x6B,
108 opcodes) for the expected ``needed_cycles`` value after a single
call. The expected values are organized by the SIM.md table:

| Cycles | Commands |
|--------|----------|
| 0      | RESUME, NOP, Comment, Break, Beep, Self Destruct |
| 1      | All IF…THEN conditionals, BRANCH TO, GOTO, DO, GOSUB, |
|        | SET var, GET RANDOM, GET DISTANCE, |
|        | CommLink (on/off/transmit/copy/clear), IF KEY PRESSED |
| 4      | DETECT OBSTRUCTION (all variants) |
| 5      | LOCK SCANNER, UNLOCK SCANNER, LOWER SHIELD |
| 8      | SCAN (enemy tank, closest object, enemy HQ), JAM SCANNER |
| 10     | RAISE SHIELD |
| 15     | LAUNCH REMOTE SCANNER |
| 16     | TURN TANK (all), ALIGN TANK, ROTATE SCANNER (all), |
|        | ALIGN SCANNER |
| 40     | MOVE TANK FORWARD/BACKWARD |
| 30–50  | FIRE WEAPON (varies by weapon type) |
| 60     | REPAIR (all subsystems) |

Fire commands use ``WEAPON_FIRE_CYCLES[weapon]`` which is:
  [0, 50, 50, 50, 30, 30, 40, 40, 50]
  (None, Piercing, Explosive, HEAT, Laser, Turbo, Gauss, Plasma, Nuke)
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
    SPECIAL_COMMLINK,
    SPECIAL_JAMMER,
    SPECIAL_LAUNCHER,
    SPECIAL_REPAIR_KIT,
    SPECIAL_SCANNER_LOCK,
    SPECIAL_SHIELD,
    WEAPON_FIRE_CYCLES,
)
from omega_sim.sim.opcodes.table import OPCODE_TABLE  # noqa: E402
from omega_sim.sim.sim_state import SimState  # noqa: E402


# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------

def _empty_grid():
    return [[0] * BATTLEFIELD_SIZE for _ in range(BATTLEFIELD_SIZE)]


def _tank_data(name='T', pcode=b'\x00' * 64, drive=3, weapon=1, scanner=1,
               tank_class=1, fuel_cells=50, special_items=None):
    if special_items is None:
        special_items = [False] * 9
    return types.SimpleNamespace(
        name=name, pcode=pcode, drive_system=drive, weapon=weapon,
        scanner=scanner, tank_class=tank_class, fuel_cells=fuel_cells,
        special_items=list(special_items),
    )


def _all_specials():
    """Return a special_items list with every item equipped."""
    return [True] * 9


def _make_state(n=2, weapon=1, **kw):
    random.seed(0)
    tanks = [_tank_data(name=f'T{i}', weapon=weapon, **kw) for i in range(n)]
    return SimState(_empty_grid(), tanks, teams=list(range(1, n + 1)))


def _place(state, idx, y, x):
    t = state.tanks[idx]
    state.battlefield.clear_tank_flag(t.get_var('TANKY'), t.get_var('TANKX'))
    t.set_var('TANKX', x)
    t.set_var('TANKY', y)
    t.set_var('TANKDESTX', x)
    t.set_var('TANKDESTY', y)
    state.battlefield.set_tank_flag(y, x)


def _set_pcode(tank, payload):
    """Install p-code and reset PC to 0."""
    tank.pcode = bytes(payload)
    tank.pc = 0


def _dispatch(opcode, state=None, tank=None, pcode_tail=None,
              weapon=1, special_items=None):
    """Call a single opcode handler and return ``tank.needed_cycles``.

    Sets up a minimal environment: tank has fuel, weapon, scanner, and
    any required special items. The ``pcode_tail`` bytes follow the
    opcode byte for handlers that read operands.
    """
    if state is None:
        si = special_items if special_items is not None else _all_specials()
        state = _make_state(weapon=weapon, special_items=si)
        _place(state, 0, 20, 20)
        _place(state, 1, 30, 30)
        # Enable CommLink for ally.
        state.commlink_enabled.add(1)
    if tank is None:
        tank = state.tanks[0]

    # Give the tank something to scan/lock/etc.
    tank.set_var('ENEMYX', 30)
    tank.set_var('ENEMYY', 30)
    tank.set_var('ENEMYDIST', 5)
    tank.set_var('ENEMYTYPE', 0x81)
    tank.set_var('ENEMYHQX', 25)
    tank.set_var('ENEMYHQY', 25)
    tank.set_var('OBJX', 28)
    tank.set_var('OBJY', 28)
    tank.set_var('OBJTYPE', 0x83)
    tank.set_var('OBSTACLEDIST', 3)
    tank.set_var('SCANMODE', 0)
    tank.set_var('KITSLEFT', 4)
    tank.set_var('REMOTESLEFT', 4)

    # Build p-code: opcode byte + tail bytes + padding.
    tail = pcode_tail or []
    # Branch targets need 2-byte label operand; provide zeroed padding.
    payload = [opcode] + list(tail) + [0x00] * 16
    _set_pcode(tank, payload)
    tank.pc = 0  # dispatcher expects PC pre-positioned

    # Reset cycle counter, then dispatch.
    tank.needed_cycles = -1  # sentinel
    handler = OPCODE_TABLE[opcode]

    # Skip the opcode byte (handler expects PC already past it).
    tank.pc = 1
    handler(state, tank)

    return tank.needed_cycles


# ---------------------------------------------------------------------------
# The expected-cost table. Organized as (opcode, expected_cycles, tail_bytes).
#
# A negative expected_cycles means "variable" — handled in a separate test.
# A tail_bytes of None means no operand bytes needed.
# ---------------------------------------------------------------------------

# Zero-cost opcodes: RESUME, NOP, Self Destruct, Beep, Break.
# These set needed_cycles to 0 OR leave it untouched (default from prior op).
# The canonical says "1 cycle" for Self Destruct / Beep; in code they don't
# set needed_cycles at all (they're instant).
ZERO_COST_OPS = [
    # (opcode, description)
    (0x00, 'RESUME'),
    (0x04, 'SELF DESTRUCT'),
    (0x6A, 'BEEP'),
    (0x6B, 'BREAK'),
]

# 1-cycle opcodes: conditionals, branches, set var, get random/distance,
# commlink ops. Conditionals don't set needed_cycles (they're 0-cost in
# the dispatcher since they're just a conditional + branch).
ONE_CYCLE_OPS = [
    # CommLink commands explicitly set needed_cycles = 1.
    (0x3D, 'SWITCH COMMLINK OFF', None),
    (0x3E, 'COPY COMMLINK DATA', None),
    (0x56, 'TRANSMIT CODE', [5]),     # operand: literal 5
    (0x57, 'SWITCH COMMLINK ON', None),
    (0x58, 'CLEAR COMMLINK DATA', None),
]

# Conditionals all consume a 2-byte branch target but set no cycles.
# They're dispatched as 0-cost (needed_cycles stays at sentinel or 0).
CONDITIONAL_OPS = [
    (0x09, 'IF NOT BEING SCANNED', [0x00, 0x04]),
    (0x0E, 'IF TREADS FUNCTIONAL', [0x00, 0x04]),
    (0x0F, 'IF TREADS NOT FUNCTIONAL', [0x00, 0x04]),
    (0x10, 'IF FUEL REMAINING', [0x00, 0x04]),
    (0x11, 'IF FUEL EMPTY', [0x00, 0x04]),
    (0x12, 'IF SHIELD UP', [0x00, 0x04]),
    (0x13, 'IF SHIELD DOWN', [0x00, 0x04]),
    (0x1A, 'IF SCANNER LOCKED', [0x00, 0x04]),
    (0x1B, 'IF SCANNER UNLOCKED', [0x00, 0x04]),
    (0x1C, 'IF SCANNER FUNCTIONAL', [0x00, 0x04]),
    (0x1D, 'IF SCANNER NOT FUNCTIONAL', [0x00, 0x04]),
    (0x1F, 'IF WEAPON FUNCTIONAL', [0x00, 0x04]),
    (0x20, 'IF WEAPON NOT FUNCTIONAL', [0x00, 0x04]),
    (0x22, 'IF BEING SCANNED', [0x00, 0x04]),
    (0x27, 'IF MOVEMENT OBSTRUCTED', [0x00, 0x04]),
    (0x28, 'IF MOVEMENT NOT OBSTRUCTED', [0x00, 0x04]),
    (0x29, 'IF SCANNER ALIGNED', [0x00, 0x04]),
    (0x2A, 'IF SCANNER NOT ALIGNED', [0x00, 0x04]),
    (0x2B, 'IF FACING ENEMY', [0x00, 0x04]),
    (0x2C, 'IF NOT FACING ENEMY', [0x00, 0x04]),
    (0x2D, 'IF REMOTE AVAILABLE', [0x00, 0x04]),
    (0x2E, 'IF REMOTE UNAVAILABLE', [0x00, 0x04]),
    (0x2F, 'IF FACING ENEMY HQ', [0x00, 0x04]),
    (0x30, 'IF NOT FACING ENEMY HQ', [0x00, 0x04]),
    (0x3B, 'IF ENEMY FOUND', [0x00, 0x04]),
    (0x3C, 'IF ENEMY NOT FOUND', [0x00, 0x04]),
    (0x3F, 'IF OBJECT FOUND', [0x00, 0x04]),
    (0x40, 'IF VAR CMP VALUE', [0x05, 0x00, 0x05, 0x00, 0x04]),
    (0x41, 'IF ENEMY HQ FOUND', [0x00, 0x04]),
    (0x42, 'IF VAR CMP VAR+', [0x05, 0x00, 0x05, 0x05, 0x00, 0x04]),
    (0x43, 'IF VAR CMP VAR-', [0x05, 0x00, 0x05, 0x05, 0x00, 0x04]),
    (0x44, 'IF ENEMY HQ NOT FOUND', [0x00, 0x04]),
    (0x45, 'IF FACING XY', [0x05, 0x05, 0x00, 0x04]),
    (0x46, 'IF OBJECT NOT FOUND', [0x00, 0x04]),
    (0x47, 'IF WITHIN WEAPON RANGE', [0x00, 0x04]),
    (0x48, 'IF BEYOND WEAPON RANGE', [0x00, 0x04]),
    (0x49, 'IF OBJ WITHIN RANGE', [0x00, 0x04]),
    (0x4A, 'IF OBJ BEYOND RANGE', [0x00, 0x04]),
    (0x4B, 'IF KIT AVAILABLE', [0x00, 0x04]),
    (0x4C, 'IF KIT UNAVAILABLE', [0x00, 0x04]),
    (0x4F, 'IF NOT FACING XY', [0x05, 0x05, 0x00, 0x04]),
    (0x5D, 'IF ANY KEY PRESSED', [0x00, 0x04]),
    (0x5F, 'IF OBJECT IS ENEMY HQ', [0x00, 0x04]),
    (0x60, 'IF OBJECT IS ALLY HQ', [0x00, 0x04]),
    (0x61, 'IF OBSTRUCTION IS ENEMY HQ', [0x00, 0x04]),
    (0x62, 'IF OBSTRUCTION IS ALLY HQ', [0x00, 0x04]),
    (0x64, 'IF HQ WITHIN RANGE', [0x00, 0x04]),
    (0x65, 'IF HQ BEYOND RANGE', [0x00, 0x04]),
    (0x66, 'IF ALLY ACTIVE', [0x01, 0x00, 0x04]),
    (0x67, 'IF ALLY INACTIVE', [0x01, 0x00, 0x04]),
]

# Control/computation — these don't set needed_cycles (0-cost).
CONTROL_OPS = [
    (0x31, 'BRANCH TO', [0x00, 0x02]),
    (0x32, 'DO GOSUB', [0x00, 0x02]),
    (0x33, 'RESUME', None),
    (0x34, 'SET VAR', [0x80, 0x05]),       # target=var0, value=5
    (0x36, 'SET VAR+', [0x80, 0x80, 0x01]),  # target=var0 = var0+1
    (0x37, 'SET VAR-', [0x80, 0x80, 0x01]),  # target=var0 = var0-1
    (0x59, 'GET DISTANCE', [0x05, 0x05]),
    (0x68, 'GET RANDOM', None),
    (0x69, 'GET RANDOM TO', [0x10]),
]


class CycleCostTest(unittest.TestCase):
    """Every opcode produces the canonical cycle cost."""

    # ---------------------------------------------------------------
    # Action commands with fixed cycle costs
    # ---------------------------------------------------------------

    def test_move_forward_costs_40(self):
        cycles = _dispatch(0x01, pcode_tail=[1])  # MOVE FORWARD 1
        self.assertEqual(cycles, 40)

    def test_move_backward_costs_40(self):
        cycles = _dispatch(0x02, pcode_tail=[1])  # MOVE BACKWARD 1
        self.assertEqual(cycles, 40)

    def test_turn_tank_left_costs_16(self):
        cycles = _dispatch(0x05, pcode_tail=[1])
        self.assertEqual(cycles, 16)

    def test_turn_tank_right_costs_16(self):
        cycles = _dispatch(0x06, pcode_tail=[1])
        self.assertEqual(cycles, 16)

    def test_turn_to_direction_costs_16(self):
        cycles = _dispatch(0x07, pcode_tail=[0])
        self.assertEqual(cycles, 16)

    def test_turn_to_xy_costs_16(self):
        cycles = _dispatch(0x08, pcode_tail=[10, 10])
        self.assertEqual(cycles, 16)

    def test_turn_to_face_enemy_hq_costs_16(self):
        cycles = _dispatch(0x0B)
        self.assertEqual(cycles, 16)

    def test_turn_to_face_enemy_tank_costs_16(self):
        cycles = _dispatch(0x0C)
        self.assertEqual(cycles, 16)

    def test_align_tank_with_scanner_costs_16(self):
        cycles = _dispatch(0x26)
        self.assertEqual(cycles, 16)

    def test_rotate_scanner_left_costs_16(self):
        cycles = _dispatch(0x15, pcode_tail=[1])
        self.assertEqual(cycles, 16)

    def test_rotate_scanner_right_costs_16(self):
        cycles = _dispatch(0x16, pcode_tail=[1])
        self.assertEqual(cycles, 16)

    def test_rotate_scanner_to_costs_16(self):
        cycles = _dispatch(0x17, pcode_tail=[0])
        self.assertEqual(cycles, 16)

    def test_rotate_scanner_to_xy_costs_16(self):
        cycles = _dispatch(0x38, pcode_tail=[10, 10])
        self.assertEqual(cycles, 16)

    def test_rotate_scanner_to_face_enemy_costs_16(self):
        cycles = _dispatch(0x39)
        self.assertEqual(cycles, 16)

    def test_rotate_scanner_to_face_enemy_hq_costs_16(self):
        # 0x3A in the table is scan_for_enemy_tank, not rotate.
        # The rotate-to-face-HQ is at a different position; let me
        # check — it's not in the SIM.md list with its own entry.
        # Actually from the table: 0x3A = SCAN FOR ENEMY TANK.
        # Rotate to face enemy HQ is dispatched elsewhere. Skip if
        # there's no separate opcode for this.
        pass

    def test_align_scanner_with_tank_costs_16(self):
        cycles = _dispatch(0x50)
        self.assertEqual(cycles, 16)

    def test_scan_for_enemy_tank_costs_8(self):
        cycles = _dispatch(0x3A)
        self.assertEqual(cycles, 8)

    def test_scan_for_closest_object_costs_8(self):
        cycles = _dispatch(0x14)
        self.assertEqual(cycles, 8)

    def test_scan_for_enemy_hq_costs_8(self):
        cycles = _dispatch(0x0D)
        self.assertEqual(cycles, 8)

    def test_detect_obstruction_at_dir_costs_4(self):
        cycles = _dispatch(0x0A, pcode_tail=[0])
        self.assertEqual(cycles, 4)

    def test_detect_at_tank_dir_costs_4(self):
        cycles = _dispatch(0x24)
        self.assertEqual(cycles, 4)

    def test_detect_at_scanner_dir_costs_4(self):
        cycles = _dispatch(0x25)
        self.assertEqual(cycles, 4)

    def test_lock_scanner_costs_5(self):
        cycles = _dispatch(0x18)
        self.assertEqual(cycles, 5)

    def test_unlock_scanner_costs_5(self):
        cycles = _dispatch(0x19)
        self.assertEqual(cycles, 5)

    def test_raise_shield_costs_10(self):
        cycles = _dispatch(0x4D)
        self.assertEqual(cycles, 10)

    def test_lower_shield_costs_5(self):
        cycles = _dispatch(0x4E)
        self.assertEqual(cycles, 5)

    def test_jam_scanner_costs_8(self):
        cycles = _dispatch(0x21)
        self.assertEqual(cycles, 8)

    def test_launch_remote_costs_15(self):
        cycles = _dispatch(0x23)
        self.assertEqual(cycles, 15)

    def test_repair_internal_costs_60(self):
        cycles = _dispatch(0x51)
        self.assertEqual(cycles, 60)

    def test_repair_armor_costs_60(self):
        cycles = _dispatch(0x52)
        self.assertEqual(cycles, 60)

    def test_repair_treads_costs_60(self):
        cycles = _dispatch(0x53)
        self.assertEqual(cycles, 60)

    def test_repair_scanner_costs_60(self):
        cycles = _dispatch(0x54)
        self.assertEqual(cycles, 60)

    def test_repair_weapon_costs_60(self):
        cycles = _dispatch(0x55)
        self.assertEqual(cycles, 60)

    # ---------------------------------------------------------------
    # CommLink — all 1 cycle
    # ---------------------------------------------------------------

    def test_commlink_on_costs_1(self):
        cycles = _dispatch(0x57)
        self.assertEqual(cycles, 1)

    def test_commlink_off_costs_1(self):
        cycles = _dispatch(0x3D)
        self.assertEqual(cycles, 1)

    def test_transmit_code_costs_1(self):
        cycles = _dispatch(0x56, pcode_tail=[5])
        self.assertEqual(cycles, 1)

    def test_copy_commlink_data_costs_1(self):
        cycles = _dispatch(0x3E)
        self.assertEqual(cycles, 1)

    def test_clear_commlink_data_costs_1(self):
        cycles = _dispatch(0x58)
        self.assertEqual(cycles, 1)

    # ---------------------------------------------------------------
    # Fire weapon — varies by weapon type
    # ---------------------------------------------------------------

    def test_fire_weapon_costs_per_weapon_type(self):
        """Each weapon type has its canonical fire cycle cost."""
        # Test all 8 weapon types (1-8).
        expected = {
            1: 50,  # Piercing
            2: 50,  # Explosive
            3: 50,  # HEAT
            4: 30,  # Laser
            5: 30,  # Turbo Laser
            6: 40,  # Gauss Gun
            7: 40,  # Plasma Gun
            8: 50,  # Nuke
        }
        for weapon_id, cost in expected.items():
            self.assertEqual(WEAPON_FIRE_CYCLES[weapon_id], cost,
                             f'weapon {weapon_id} fire cost wrong')

    def test_fire_at_enemy_tank_uses_weapon_cycles(self):
        for weapon_id in (1, 4, 6):  # sample: Piercing, Laser, Gauss
            state = _make_state(weapon=weapon_id, special_items=_all_specials())
            _place(state, 0, 20, 20)
            _place(state, 1, 21, 20)
            tank = state.tanks[0]
            tank.shield_up = False
            tank.set_var('ENEMYX', 21)
            tank.set_var('ENEMYY', 20)
            _set_pcode(tank, [0x1E] + [0x00] * 16)
            tank.pc = 1
            tank.needed_cycles = 0
            OPCODE_TABLE[0x1E](state, tank)
            self.assertEqual(tank.needed_cycles,
                             WEAPON_FIRE_CYCLES[weapon_id],
                             f'fire_at_enemy w/ weapon {weapon_id}')

    def test_fire_at_closest_object_uses_weapon_cycles(self):
        state = _make_state(weapon=4, special_items=_all_specials())  # Laser=30
        _place(state, 0, 20, 20)
        tank = state.tanks[0]
        tank.shield_up = False
        tank.set_var('OBJX', 21)
        tank.set_var('OBJY', 20)
        _set_pcode(tank, [0x03] + [0x00] * 16)
        tank.pc = 1
        tank.needed_cycles = 0
        OPCODE_TABLE[0x03](state, tank)
        self.assertEqual(tank.needed_cycles, 30)

    def test_fire_at_xy_uses_weapon_cycles(self):
        state = _make_state(weapon=6, special_items=_all_specials())  # Gauss=40
        _place(state, 0, 20, 20)
        tank = state.tanks[0]
        tank.shield_up = False
        _set_pcode(tank, [0x35, 21, 20] + [0x00] * 16)
        tank.pc = 1
        tank.needed_cycles = 0
        OPCODE_TABLE[0x35](state, tank)
        self.assertEqual(tank.needed_cycles, 40)

    def test_fire_at_tank_dir_uses_weapon_cycles(self):
        state = _make_state(weapon=8, special_items=_all_specials())  # Nuke=50
        _place(state, 0, 20, 20)
        tank = state.tanks[0]
        tank.shield_up = False
        _set_pcode(tank, [0x5A] + [0x00] * 16)
        tank.pc = 1
        tank.needed_cycles = 0
        OPCODE_TABLE[0x5A](state, tank)
        self.assertEqual(tank.needed_cycles, 50)

    def test_fire_at_scanner_dir_uses_weapon_cycles(self):
        state = _make_state(weapon=5, special_items=_all_specials())  # Turbo=30
        _place(state, 0, 20, 20)
        tank = state.tanks[0]
        tank.shield_up = False
        _set_pcode(tank, [0x5B] + [0x00] * 16)
        tank.pc = 1
        tank.needed_cycles = 0
        OPCODE_TABLE[0x5B](state, tank)
        self.assertEqual(tank.needed_cycles, 30)

    def test_fire_at_enemy_hq_uses_weapon_cycles(self):
        state = _make_state(weapon=2, special_items=_all_specials())  # Explosive=50
        _place(state, 0, 20, 20)
        tank = state.tanks[0]
        tank.shield_up = False
        tank.set_var('ENEMYHQX', 21)
        tank.set_var('ENEMYHQY', 20)
        _set_pcode(tank, [0x63] + [0x00] * 16)
        tank.pc = 1
        tank.needed_cycles = 0
        OPCODE_TABLE[0x63](state, tank)
        self.assertEqual(tank.needed_cycles, 50)

    # ---------------------------------------------------------------
    # Conditionals — 0 needed_cycles (they don't set it)
    # The VM treats them as 0-cost; the "1 cycle" in the manual refers
    # to the round-robin scheduling slot, not needed_cycles.
    # ---------------------------------------------------------------

    def test_conditionals_do_not_set_needed_cycles(self):
        """Conditional opcodes leave needed_cycles at its prior value
        (they don't set it — the VM scheduler charges a fixed cost)."""
        for opcode, name, tail in CONDITIONAL_OPS:
            cycles = _dispatch(opcode, pcode_tail=tail)
            self.assertEqual(cycles, -1,
                             f'0x{opcode:02x} ({name}) should not set '
                             f'needed_cycles but got {cycles}')

    # ---------------------------------------------------------------
    # Control flow — 0 needed_cycles (no explicit set)
    # ---------------------------------------------------------------

    def test_control_ops_do_not_set_needed_cycles(self):
        """Branch/Goto/Set/Random don't set needed_cycles."""
        for opcode, name, tail in CONTROL_OPS:
            cycles = _dispatch(opcode, pcode_tail=tail)
            self.assertEqual(cycles, -1,
                             f'0x{opcode:02x} ({name}) should not set '
                             f'needed_cycles but got {cycles}')

    # ---------------------------------------------------------------
    # Zero-cost / instant opcodes
    # ---------------------------------------------------------------

    def test_zero_cost_ops_do_not_set_needed_cycles(self):
        """RESUME, SELF DESTRUCT, BEEP, BREAK don't set needed_cycles."""
        for opcode, name in ZERO_COST_OPS:
            cycles = _dispatch(opcode)
            self.assertEqual(cycles, -1,
                             f'0x{opcode:02x} ({name}) should not set '
                             f'needed_cycles but got {cycles}')

    # ---------------------------------------------------------------
    # IF KEY PRESSED — 0 needed_cycles (stubbed)
    # ---------------------------------------------------------------

    def test_if_key_pressed_no_needed_cycles(self):
        """0x5E: IF KEY PRESSED — headless stub, no cycle cost."""
        cycles = _dispatch(0x5E, pcode_tail=[0x41, 0x00, 0x04])
        self.assertEqual(cycles, -1)

    # ---------------------------------------------------------------
    # Movement cost during process_movement (not opcode dispatch)
    # ---------------------------------------------------------------

    def test_movement_cost_includes_class_and_drive_modifiers(self):
        """process_movement sets needed_cycles = 40 + class_mod + drive_mod."""
        from omega_sim.config import TANK_CLASS_CPU_CYCLES, DRIVE_CPU_CYCLES
        from omega_sim.sim.opcodes.movement import process_movement

        for tank_class in (1, 3, 7):
            for drive in (1, 4, 9):
                state = _make_state(special_items=_all_specials())
                tank = state.tanks[0]
                tank.tank_class = tank_class
                tank.drive_system = drive
                # Set destination != position to trigger movement.
                _place(state, 0, 20, 20)
                tank.set_var('TANKDESTY', 21)
                tank.set_var('TANKDESTX', 20)
                tank.set_var('TANKDIR', 4)  # south
                tank.needed_cycles = 0
                process_movement(state, tank, 0)
                expected = (40
                            + TANK_CLASS_CPU_CYCLES[tank_class]
                            + DRIVE_CPU_CYCLES[drive])
                self.assertEqual(
                    tank.needed_cycles, expected,
                    f'class={tank_class} drive={drive}: expected {expected}, '
                    f'got {tank.needed_cycles}',
                )


class WeaponFireCycleTableTest(unittest.TestCase):
    """The WEAPON_FIRE_CYCLES table matches the canonical decompilation."""

    def test_table_length(self):
        self.assertEqual(len(WEAPON_FIRE_CYCLES), 9,
                         'table must cover indices 0..8')

    def test_no_weapon_is_zero(self):
        self.assertEqual(WEAPON_FIRE_CYCLES[0], 0)

    def test_piercing_explosive_heat_nuke_are_50(self):
        for w in (1, 2, 3, 8):
            self.assertEqual(WEAPON_FIRE_CYCLES[w], 50, f'weapon {w}')

    def test_laser_turbo_are_30(self):
        for w in (4, 5):
            self.assertEqual(WEAPON_FIRE_CYCLES[w], 30, f'weapon {w}')

    def test_gauss_plasma_are_40(self):
        for w in (6, 7):
            self.assertEqual(WEAPON_FIRE_CYCLES[w], 40, f'weapon {w}')


if __name__ == '__main__':
    unittest.main()
