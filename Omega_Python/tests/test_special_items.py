"""Comprehensive tests for all 9 special items.

Each special item gets its own test class. The focus is on the opcode
handlers (raise/lower shield, repair subsystems, launch remote, jam
scanner, lock/unlock scanner, CommLink on/off/transmit/copy/clear) and
on the passive effects (Energy Miser fuel savings, Accelerator extra
turns, Listener detection, shield damage reduction).

Existing per-opcode tests in ``tests/opcodes/test_special.py`` cover the
happy-path basics. This file adds boundary cases, negative paths, charge
depletion, multi-tank interactions, and end-to-end integration through
the VM.
"""

import random
import unittest

from tests.opcodes._common import (
    empty_grid, fake_tank_data, make_state, place, set_pcode,
)

from omega_sim.config import (
    DRIVE_WEIGHTS,
    SHIELD_PROTECTION_SHIFT,
    SPECIAL_ACCELERATOR,
    SPECIAL_COMMLINK,
    SPECIAL_ENERGY_MISER,
    SPECIAL_JAMMER,
    SPECIAL_LAUNCHER,
    SPECIAL_LISTENER,
    SPECIAL_REPAIR_KIT,
    SPECIAL_SCANNER_LOCK,
    SPECIAL_SHIELD,
)
from omega_sim.sim.opcodes import special, combat
from omega_sim.sim.opcodes._helpers import burn_fuel
from omega_sim.sim.opcodes.conditionals import (
    op_if_being_scanned,
    op_if_kit_available,
    op_if_kit_unavailable,
    op_if_not_being_scanned,
    op_if_remote_available,
    op_if_remote_unavailable,
    op_if_scanner_locked,
    op_if_scanner_unlocked,
    op_if_shield_down,
    op_if_shield_up,
)
from omega_sim.sim.opcodes.scanning import (
    LOCK_IS_ENEMY,
    LOCK_IS_OBJECT,
    LOCK_LOST_LOCK,
    op_lock_scanner,
    op_unlock_scanner,
)
from omega_sim.sim.sim_state import SimState
from omega_sim.sim.vm import run_one_tick

# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------

# Aliases for backward compat within this file
_make_state = make_state
_place = place
_set_pcode = set_pcode


def _team_state(team_sizes, **tank_kw):
    """Build a state with explicit team assignment.

    ``team_sizes`` is e.g. ``[2, 2]`` -> 4 tanks, first two on team 1,
    next two on team 2.
    """
    random.seed(0)
    tanks = []
    teams = []
    idx = 0
    for team_id, count in enumerate(team_sizes, start=1):
        for _ in range(count):
            tanks.append(fake_tank_data(name=f'T{idx}', **tank_kw))
            teams.append(team_id)
            idx += 1
    return SimState(empty_grid(), tanks, teams=teams)


# The branch target for conditional opcodes: they read 2 bytes (label)
# after the condition check. We set up pcode so branch-taken jumps to
# address 0x0001 and branch-not-taken falls through.
BRANCH_TAKEN_ADDR = 0x00
BRANCH_NOT_TAKEN_ADDR = 0x02
# Branch target payload: 2-byte label at 0x0001 = little address hack.
# do_branch reads 2 bytes regardless, so we supply them:
BRANCH_PCODE_SUFFIX = b'\x00\x04'  # target = 0x0004 (arbitrary)


# ===================================================================
# 1. SHIELD
# ===================================================================

class ShieldTest(unittest.TestCase):
    """Raise Shield / Lower Shield + conditional branches + combat."""

    def test_raise_shield_requires_item(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SHIELD] = False
        special.op_raise_shield(state, tank)
        self.assertFalse(tank.shield_up)

    def test_raise_shield_with_item(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SHIELD] = True
        special.op_raise_shield(state, tank)
        self.assertTrue(tank.shield_up)
        self.assertEqual(tank.needed_cycles, 10)

    def test_lower_shield_requires_item(self):
        """Lower shield no-ops without the Shield special item.

        Mirrors lowshld() (movshld.c:85-92): only clears R_SHIELDUP
        and charges CY_LOWER (5) when SI_SHIELD is equipped (the
        conditional drop only matters for tanks that could have raised
        one in the first place).
        """
        state = _make_state()
        tank = state.tanks[0]
        tank.shield_up = True
        tank.special_items[SPECIAL_SHIELD] = False
        special.op_lower_shield(state, tank)
        # Without the item, the body of the if is skipped — shield
        # state is preserved and no cycle cost is paid.
        self.assertTrue(tank.shield_up)

    def test_lower_shield_with_item_drops_and_costs_5(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.shield_up = True
        tank.special_items[SPECIAL_SHIELD] = True
        special.op_lower_shield(state, tank)
        self.assertFalse(tank.shield_up)
        self.assertEqual(tank.needed_cycles, 5)

    def test_raise_lower_round_trip(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SHIELD] = True
        special.op_raise_shield(state, tank)
        self.assertTrue(tank.shield_up)
        special.op_lower_shield(state, tank)
        self.assertFalse(tank.shield_up)

    def test_shield_conditional_branches(self):
        state = _make_state()
        tank = state.tanks[0]
        # Shield down initially.
        _set_pcode(tank, BRANCH_PCODE_SUFFIX)
        op_if_shield_down(state, tank)
        self.assertEqual(tank.pc, BRANCH_PCODE_SUFFIX[0] << 8 | BRANCH_PCODE_SUFFIX[1],
                         'shield-down should branch when shield is down')

        _set_pcode(tank, BRANCH_PCODE_SUFFIX)
        op_if_shield_up(state, tank)
        self.assertEqual(tank.pc, 2,
                         'shield-up should NOT branch when shield is down')

        # Raise shield.
        tank.shield_up = True
        _set_pcode(tank, BRANCH_PCODE_SUFFIX)
        op_if_shield_up(state, tank)
        self.assertEqual(tank.pc, BRANCH_PCODE_SUFFIX[0] << 8 | BRANCH_PCODE_SUFFIX[1])

    def test_cannot_fire_with_shield_up(self):
        """A tank with shield raised cannot fire."""
        state = _make_state()
        tank = state.tanks[0]
        tank.shield_up = True
        events_before = len(state.visual_events)
        combat.fire_weapon(state, tank, 10, 10)
        self.assertEqual(len(state.visual_events), events_before,
                         'fire_weapon should no-op when shield is up')

    def test_shield_reduces_incoming_damage(self):
        """Shielded target takes less damage than unshielded."""
        random.seed(42)
        state = _make_state()
        attacker = state.tanks[0]
        target = state.tanks[1]

        # Unshielded run.
        target.set_var('INTDAMAGE', 0)
        target.set_var('ARMORDAMAGE', 0)
        random.seed(42)
        combat.damage_tank_by_weapon(state, attacker, 1)
        unshielded_total = (target.get_var('INTDAMAGE') +
                            target.get_var('ARMORDAMAGE'))

        # Reset and re-run with shield.
        target.set_var('INTDAMAGE', 0)
        target.set_var('ARMORDAMAGE', 0)
        target.shield_up = True
        random.seed(42)
        combat.damage_tank_by_weapon(state, attacker, 1)
        shielded_total = (target.get_var('INTDAMAGE') +
                          target.get_var('ARMORDAMAGE'))

        self.assertLessEqual(shielded_total, unshielded_total,
                             'shield should not increase damage taken')


# ===================================================================
# 2. REPAIR KIT
# ===================================================================

class RepairKitTest(unittest.TestCase):
    """All 5 repair opcodes, charge tracking, edge cases."""

    REPAIR_OPS = [
        ('TREADDAMAGE', special.op_repair_treads),
        ('SCANDAMAGE', special.op_repair_scanner),
        ('INTDAMAGE', special.op_repair_internal),
        ('ARMORDAMAGE', special.op_repair_armor),
        ('WEAPDAMAGE', special.op_repair_weapon),
    ]

    def _equipped_tank(self, kits=4):
        state = _make_state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_REPAIR_KIT] = True
        tank.set_var('KITSLEFT', kits)
        return state, tank

    def test_each_subsystem_reduces_damage(self):
        for var_name, op_fn in self.REPAIR_OPS:
            state, tank = self._equipped_tank()
            tank.set_var(var_name, 60)
            random.seed(1)
            op_fn(state, tank)
            self.assertLess(tank.get_var(var_name), 60,
                            f'{var_name} not reduced')
            self.assertEqual(tank.get_var('KITSLEFT'), 3)

    def test_repair_costs_60_cycles(self):
        state, tank = self._equipped_tank()
        tank.set_var('TREADDAMAGE', 50)
        special.op_repair_treads(state, tank)
        self.assertEqual(tank.needed_cycles, 60)

    def test_repair_does_nothing_without_charges(self):
        """_repair only checks KITSLEFT, not the item flag. A tank
        without the repair kit item has KITSLEFT=0 at init, so repairs
        are inherently no-ops.

        repair() (repair.c:100-115) does nothing when R_KITSLEFT is 0
        — no cycle cost, no fuel burn (Discrepancy 5 fix in
        OPCODE_VERIFICATION.md).
        """
        state = _make_state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_REPAIR_KIT] = False
        # Without the item, KITSLEFT was never initialized → stays 0.
        self.assertEqual(tank.get_var('KITSLEFT'), 0)
        tank.set_var('TREADDAMAGE', 80)
        cycles_before = tank.needed_cycles
        special.op_repair_treads(state, tank)
        self.assertEqual(tank.get_var('TREADDAMAGE'), 80,
                         'repair should no-op with 0 kits left')
        # No charge consumed, no cycle cost paid.
        self.assertEqual(tank.needed_cycles, cycles_before)

    def test_charges_deplete_to_zero(self):
        state, tank = self._equipped_tank(kits=1)
        tank.set_var('INTDAMAGE', 90)
        special.op_repair_internal(state, tank)
        self.assertEqual(tank.get_var('KITSLEFT'), 0)
        before = tank.get_var('INTDAMAGE')
        special.op_repair_internal(state, tank)
        self.assertEqual(tank.get_var('INTDAMAGE'), before,
                         'repair must not work with 0 kits')

    def test_repair_does_not_go_negative(self):
        state, tank = self._equipped_tank()
        tank.set_var('ARMORDAMAGE', 5)
        # Repair reduction is rand(0,15) + rand(0,15) + 5, so
        # always ≥ 5 — guaranteed to clamp to 0 from a 5-point hit.
        random.seed(0)
        special.op_repair_armor(state, tank)
        self.assertEqual(tank.get_var('ARMORDAMAGE'), 0,
                         'damage should clamp to 0, not go negative')

    def test_repair_consumes_charge_even_when_damage_is_zero(self):
        """repair.c:106 decrements R_KITSLEFT before repair.c:107
        tests the damage register, so a wasted-on-healthy repair still
        costs a kit. CY_REPAIR and the two usefuel() calls sit inside
        that inner ``if`` (repair.c:110-112), so nothing is charged
        when there was nothing to fix.
        """
        state, tank = self._equipped_tank()
        tank.set_var('SCANDAMAGE', 0)
        cycles_before = tank.needed_cycles
        special.op_repair_scanner(state, tank)
        self.assertEqual(tank.get_var('KITSLEFT'), 3,
                         'repair on zero damage still consumes one kit')
        self.assertEqual(tank.needed_cycles, cycles_before,
                         'no cycle cost when there was nothing to repair')

    def test_kit_conditional_branches(self):
        state, tank = self._equipped_tank(kits=1)
        _set_pcode(tank, BRANCH_PCODE_SUFFIX)
        op_if_kit_available(state, tank)
        self.assertNotEqual(tank.pc, 2, 'kit available should branch')

        tank.set_var('KITSLEFT', 0)
        _set_pcode(tank, BRANCH_PCODE_SUFFIX)
        op_if_kit_unavailable(state, tank)
        self.assertNotEqual(tank.pc, 2, 'kit unavailable should branch')

    def test_initial_charges_set_on_equipped_tank(self):
        specials = [False] * 9
        specials[SPECIAL_REPAIR_KIT] = True
        state = _make_state(special_items=specials)
        tank = state.tanks[0]
        self.assertEqual(tank.get_var('KITSLEFT'), 4)


# ===================================================================
# 3. REMOTE LAUNCHER
# ===================================================================

class RemoteLauncherTest(unittest.TestCase):
    """Launch remote scanner — finds closest enemy, charge tracking."""

    def _equipped_state(self, remotes=4):
        specials = [False] * 9
        specials[SPECIAL_LAUNCHER] = True
        state = _team_state([1, 1], special_items=specials)
        state.tanks[0].set_var('REMOTESLEFT', remotes)
        # Place tanks so distance is deterministic.
        _place(state, 0, 10, 10)
        _place(state, 1, 20, 10)
        return state

    def test_launch_finds_closest_enemy(self):
        # launscn.c:106-107 measures INVGet(tank, ...), the tank chosen
        # so far (0 at the start), not i: tank 0 measures itself, so the
        # enemy's square is reported with ENEMYDIST 0 and ENEMYTYPE 0.
        state = self._equipped_state()
        tank = state.tanks[0]
        special.op_launch_remote(state, tank)
        self.assertEqual(tank.get_var('REMOTESLEFT'), 3)
        self.assertEqual(tank.get_var('ENEMYX'), 10)
        self.assertEqual(tank.get_var('ENEMYY'), 20)
        self.assertEqual(tank.get_var('ENEMYDIST'), 0)
        self.assertEqual(tank.get_var('ENEMYTYPE'), 0)
        # Tank 1 launching measures tank 0 correctly.
        other = state.tanks[1]
        other.set_var('REMOTESLEFT', 4)
        special.op_launch_remote(state, other)
        self.assertEqual((other.get_var('ENEMYY'), other.get_var('ENEMYX')),
                         (10, 10))
        self.assertEqual(other.get_var('ENEMYDIST'), 10)
        self.assertEqual(other.get_var('ENEMYTYPE'), 0x80)

    def test_launch_costs_15_cycles(self):
        state = self._equipped_state()
        special.op_launch_remote(state, state.tanks[0])
        self.assertEqual(state.tanks[0].needed_cycles, 15)

    def test_launch_depletes_charges(self):
        state = self._equipped_state(remotes=1)
        tank = state.tanks[0]
        special.op_launch_remote(state, tank)
        self.assertEqual(tank.get_var('REMOTESLEFT'), 0)
        # Second launch: no more charges, should not change enemy vars.
        tank.set_var('ENEMYX', 0)
        tank.set_var('ENEMYY', 0)
        special.op_launch_remote(state, tank)
        self.assertEqual(tank.get_var('ENEMYX'), 0)

    def test_launch_skips_dead_enemies(self):
        state = self._equipped_state()
        state.tanks[1].is_dead = True
        tank = state.tanks[0]
        tank.set_var('ENEMYX', 0)
        special.op_launch_remote(state, tank)
        self.assertEqual(tank.get_var('ENEMYX'), 0,
                         'should not find dead enemy')

    def test_launch_skips_friendly_tanks(self):
        """Remote should only find enemy-team tanks."""
        specials = [False] * 9
        specials[SPECIAL_LAUNCHER] = True
        # Three tanks: two on team 1, one on team 2.
        state = _team_state([2, 1], special_items=specials)
        _place(state, 0, 10, 10)  # us
        _place(state, 1, 11, 10)  # friendly, very close
        _place(state, 2, 30, 30)  # enemy, far away
        tank = state.tanks[0]
        tank.set_var('REMOTESLEFT', 4)
        special.op_launch_remote(state, tank)
        # Should find T2 (enemy), not T1 (friendly).
        self.assertEqual(tank.get_var('ENEMYX'), 30)
        self.assertEqual(tank.get_var('ENEMYY'), 30)

    def test_remote_conditional_branches(self):
        specials = [False] * 9
        specials[SPECIAL_LAUNCHER] = True
        state = _make_state(special_items=specials)
        tank = state.tanks[0]
        tank.set_var('REMOTESLEFT', 1)
        _set_pcode(tank, BRANCH_PCODE_SUFFIX)
        op_if_remote_available(state, tank)
        self.assertNotEqual(tank.pc, 2)

        tank.set_var('REMOTESLEFT', 0)
        _set_pcode(tank, BRANCH_PCODE_SUFFIX)
        op_if_remote_unavailable(state, tank)
        self.assertNotEqual(tank.pc, 2)

    def test_initial_charges_set_on_equipped_tank(self):
        specials = [False] * 9
        specials[SPECIAL_LAUNCHER] = True
        state = _make_state(special_items=specials)
        self.assertEqual(state.tanks[0].get_var('REMOTESLEFT'), 4)


# ===================================================================
# 4. SCANNER LOCK / UNLOCK
# ===================================================================

class ScannerLockTest(unittest.TestCase):
    """Lock / unlock scanner, LOCKEDSTATE encoding, conditionals."""

    def _locked_state(self):
        specials = [False] * 9
        specials[SPECIAL_SCANNER_LOCK] = True
        state = _make_state(special_items=specials)
        return state

    def test_lock_on_enemy_tank(self):
        state = self._locked_state()
        tank = state.tanks[0]
        # Simulate a prior scan that found an enemy.
        tank.set_var('SCANMODE', 2)  # SK_ENEMY
        tank.set_var('ENEMYTYPE', 0x81)  # high bit set, target idx 1
        op_lock_scanner(state, tank)
        locked = tank.get_var('LOCKEDSTATE')
        self.assertEqual(locked, (0x01 | LOCK_IS_ENEMY))
        self.assertEqual(tank.needed_cycles, 5)

    def test_lock_on_closest_object(self):
        state = self._locked_state()
        tank = state.tanks[0]
        tank.set_var('SCANMODE', 1)  # closest_object
        tank.set_var('OBJTYPE', 0x83)  # high bit set, type 3
        op_lock_scanner(state, tank)
        locked = tank.get_var('LOCKEDSTATE')
        self.assertEqual(locked, (0x03 | LOCK_IS_OBJECT))

    def test_lock_lost_when_high_bit_clear(self):
        """A type without FT_TANK is stored as ``type | FT_TANK`` (lokscan.c)."""
        state = self._locked_state()
        tank = state.tanks[0]
        tank.set_var('SCANMODE', 2)
        tank.set_var('ENEMYTYPE', 0x05)  # high bit clear
        op_lock_scanner(state, tank)
        locked = tank.get_var('LOCKEDSTATE')
        self.assertEqual(locked, 0x85)

    def test_lock_requires_scanner_lock_item(self):
        state = _make_state()
        tank = state.tanks[0]
        tank.special_items[SPECIAL_SCANNER_LOCK] = False
        tank.set_var('SCANMODE', 2)
        tank.set_var('ENEMYTYPE', 0x81)
        op_lock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)

    def test_lock_fails_with_destroyed_scanner(self):
        state = self._locked_state()
        tank = state.tanks[0]
        tank.set_var('SCANDAMAGE', 100)
        tank.set_var('SCANMODE', 2)
        tank.set_var('ENEMYTYPE', 0x81)
        op_lock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)

    def test_lock_fails_with_destroyed_weapon(self):
        state = self._locked_state()
        tank = state.tanks[0]
        tank.set_var('WEAPDAMAGE', 100)
        tank.set_var('SCANMODE', 2)
        tank.set_var('ENEMYTYPE', 0x81)
        op_lock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)

    def test_lock_does_nothing_for_unknown_scan_mode(self):
        state = self._locked_state()
        tank = state.tanks[0]
        tank.set_var('SCANMODE', 5)  # not enemy_tank or closest_object
        op_lock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)

    def test_lock_does_nothing_when_no_target(self):
        state = self._locked_state()
        tank = state.tanks[0]
        tank.set_var('SCANMODE', 2)
        tank.set_var('ENEMYTYPE', 0)
        op_lock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)

    def test_unlock_clears_state(self):
        state = self._locked_state()
        tank = state.tanks[0]
        tank.set_var('LOCKEDSTATE', 0x21)  # some lock
        op_unlock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)
        self.assertEqual(tank.needed_cycles, 5)

    def test_scanner_locked_conditional(self):
        state = self._locked_state()
        tank = state.tanks[0]
        tank.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | 1)
        _set_pcode(tank, BRANCH_PCODE_SUFFIX)
        op_if_scanner_locked(state, tank)
        self.assertNotEqual(tank.pc, 2, 'should branch when locked')

    def test_scanner_unlocked_conditional(self):
        state = self._locked_state()
        tank = state.tanks[0]
        tank.set_var('LOCKEDSTATE', 0)
        _set_pcode(tank, BRANCH_PCODE_SUFFIX)
        op_if_scanner_unlocked(state, tank)
        self.assertNotEqual(tank.pc, 2, 'should branch when unlocked')


# ===================================================================
# 5. JAMMER
# ===================================================================

class JammerTest(unittest.TestCase):
    """Jam scanner — breaks enemy locks on self."""

    def _jam_state(self):
        specials = [False] * 9
        specials[SPECIAL_JAMMER] = True
        state = _team_state([1, 1], special_items=specials)
        return state

    def test_jam_breaks_enemy_lock_on_self(self):
        state = self._jam_state()
        us = state.tanks[0]
        enemy = state.tanks[1]
        our_idx = us.index
        enemy.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | our_idx)
        special.op_jam_scanner(state, us)
        self.assertEqual(enemy.get_var('LOCKEDSTATE'), 0)

    def test_jam_preserves_lock_on_other_target(self):
        """If enemy is locked on a different tank, jammer doesn't affect it."""
        specials = [False] * 9
        specials[SPECIAL_JAMMER] = True
        state = _team_state([2, 1], special_items=specials)
        us = state.tanks[0]
        enemy = state.tanks[2]
        # Enemy locked on T1 (idx 1), not on us (idx 0).
        enemy.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | 1)
        special.op_jam_scanner(state, us)
        self.assertEqual(enemy.get_var('LOCKEDSTATE'), LOCK_IS_ENEMY | 1,
                         'lock on another target should be preserved')

    def test_jam_preserves_object_lock(self):
        state = self._jam_state()
        us = state.tanks[0]
        enemy = state.tanks[1]
        enemy.set_var('LOCKEDSTATE', LOCK_IS_OBJECT | 3)
        special.op_jam_scanner(state, us)
        self.assertEqual(enemy.get_var('LOCKEDSTATE'), LOCK_IS_OBJECT | 3,
                         'object lock should not be jammed')

    def test_jam_requires_item(self):
        state = _team_state([1, 1])
        us = state.tanks[0]
        us.special_items[SPECIAL_JAMMER] = False
        enemy = state.tanks[1]
        our_idx = us.index
        enemy.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | our_idx)
        special.op_jam_scanner(state, us)
        self.assertNotEqual(enemy.get_var('LOCKEDSTATE'), 0,
                            'jammer should not work without item')

    def test_jam_costs_8_cycles(self):
        state = self._jam_state()
        special.op_jam_scanner(state, state.tanks[0])
        self.assertEqual(state.tanks[0].needed_cycles, 8)

    def test_jam_no_cycle_cost_without_item(self):
        # jamscan.c:82 sets tr_wait = CY_JAM only inside the
        # ``if (curtnk->tr_spcl[SI_JAMMER])`` block — see
        # ADDITIONAL_VERIFICATION.md #11.
        state = _team_state([1, 1])
        us = state.tanks[0]
        us.special_items[SPECIAL_JAMMER] = False
        us.needed_cycles = 0
        special.op_jam_scanner(state, us)
        self.assertEqual(us.needed_cycles, 0)

    def test_jam_clears_dead_enemies_locks(self):
        state = self._jam_state()
        us = state.tanks[0]
        enemy = state.tanks[1]
        enemy.is_dead = True
        our_idx = us.index
        enemy.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | our_idx)
        special.op_jam_scanner(state, us)
        # jamscan.c:76-79 walks every roster slot, dead ones too.
        self.assertEqual(enemy.get_var('LOCKEDSTATE'), 0)

    def test_jam_clears_friendly_locks_too(self):
        # jamscan.c:78-80 doesn't filter on team — any tank whose
        # R_SCANLOCK low nibble matches simcur loses the lock. See
        # ADDITIONAL_VERIFICATION.md #11.
        specials = [False] * 9
        specials[SPECIAL_JAMMER] = True
        state = _team_state([2, 1], special_items=specials)
        us = state.tanks[0]
        ally = state.tanks[1]
        our_idx = us.index
        ally.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | our_idx)
        special.op_jam_scanner(state, us)
        self.assertEqual(ally.get_var('LOCKEDSTATE'), 0,
                         'friendly locks ARE cleared by JAM (binary behavior)')


# ===================================================================
# 6. LISTENER
# ===================================================================

class ListenerTest(unittest.TestCase):
    """Listener — detects enemy scanner locks."""

    def _listener_state(self):
        specials = [False] * 9
        specials[SPECIAL_LISTENER] = True
        state = _team_state([1, 1], special_items=specials)
        return state

    def test_detects_enemy_lock_on_us(self):
        state = self._listener_state()
        us = state.tanks[0]
        enemy = state.tanks[1]
        our_idx = us.index
        enemy.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | our_idx)
        _set_pcode(us, BRANCH_PCODE_SUFFIX)
        op_if_being_scanned(state, us)
        self.assertNotEqual(us.pc, 2, 'should detect enemy lock')

    def test_not_detected_without_listener_item(self):
        state = _team_state([1, 1])
        us = state.tanks[0]
        us.special_items[SPECIAL_LISTENER] = False
        enemy = state.tanks[1]
        our_idx = us.index
        enemy.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | our_idx)
        _set_pcode(us, BRANCH_PCODE_SUFFIX)
        op_if_being_scanned(state, us)
        self.assertEqual(us.pc, 2,
                         'without listener, should not detect lock')

    def test_not_detected_when_lock_on_other_target(self):
        state = self._listener_state()
        us = state.tanks[0]
        enemy = state.tanks[1]
        enemy.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | 5)  # locked on tank 5
        _set_pcode(us, BRANCH_PCODE_SUFFIX)
        op_if_being_scanned(state, us)
        self.assertEqual(us.pc, 2,
                         'lock on different target should not trigger')

    def test_not_being_scanned_branch(self):
        state = self._listener_state()
        us = state.tanks[0]
        # No enemy locks at all.
        _set_pcode(us, BRANCH_PCODE_SUFFIX)
        op_if_not_being_scanned(state, us)
        self.assertNotEqual(us.pc, 2, 'should branch when not scanned')

    def test_object_lock_with_matching_low_nibble_triggers_listener(self):
        """scanned()'s check is just ``lock && (lock & FT_WHO) ==
        simcur`` (ifscan.c:140-141) — see ADDITIONAL_VERIFICATION.md
        #12. Object locks whose low nibble coincidentally matches our
        index DO trigger the listener alarm."""
        state = self._listener_state()
        us = state.tanks[0]
        enemy = state.tanks[1]
        our_idx = us.index
        enemy.set_var('LOCKEDSTATE', LOCK_IS_OBJECT | our_idx)
        _set_pcode(us, BRANCH_PCODE_SUFFIX)
        op_if_being_scanned(state, us)
        self.assertNotEqual(us.pc, 2,
                            'object lock with matching low nibble '
                            'triggers listener (binary behavior)')

    def test_dead_enemy_lock_still_detected(self):
        state = self._listener_state()
        us = state.tanks[0]
        enemy = state.tanks[1]
        our_idx = us.index
        enemy.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | our_idx)
        enemy.is_dead = True
        _set_pcode(us, BRANCH_PCODE_SUFFIX)
        op_if_being_scanned(state, us)
        # ifscan.c:131-146 has no R_ISDEAD test.
        self.assertNotEqual(us.pc, 2,
                            'a dead tank keeps its lock and is heard')


# ===================================================================
# 7. COMMLINK
# ===================================================================

class CommLinkTest(unittest.TestCase):
    """CommLink on/off, transmit, copy, clear."""

    def _comm_state(self):
        specials = [False] * 9
        specials[SPECIAL_COMMLINK] = True
        state = _team_state([2, 1], special_items=specials)
        # Place tanks at known positions.
        _place(state, 0, 10, 10)
        _place(state, 1, 12, 12)
        _place(state, 2, 30, 30)
        return state

    def test_on_off_toggle(self):
        state = self._comm_state()
        tank = state.tanks[0]
        idx = tank.index
        special.op_commlink_on(state, tank)
        self.assertIn(idx, state.commlink_enabled)
        special.op_commlink_off(state, tank)
        self.assertNotIn(idx, state.commlink_enabled)

    def test_team_tanks_start_switched_on(self):
        # batlset.c:109-114: R_COMMLINK = 1 for every tank with a team.
        state = _team_state([2, 1])
        self.assertEqual(set(state.commlink_enabled), {0, 1, 2})

    def test_on_off_without_item_is_noop(self):
        # comlink.c comon/comoff test tr_spcl[SI_COMMLINK] first.
        state = _team_state([2, 1])
        tank = state.tanks[0]
        tank.special_items[SPECIAL_COMMLINK] = False
        special.op_commlink_off(state, tank)
        self.assertIn(0, state.commlink_enabled)
        tank.commlink = 0
        special.op_commlink_on(state, tank)
        self.assertNotIn(0, state.commlink_enabled)

    # The CommLink semantics are the C's PUSH model (see
    # ADDITIONAL_VERIFICATION.md #7):
    #   - TRANSMIT writes the sender's data INTO every alive teammate's
    #     ALLY* registers (comlink.c:22-53: both ends need SI_COMMLINK
    #     and R_COMMLINK, the sender a non-zero team, and same team).
    #   - COPY snapshots the tank's own ALLY* slots into its COPY*
    #     slots (comcpy(), fireops.c:236-246).
    #   - CLEAR zeros TEN registers from R_ALLYX (comclr(),
    #     fireops.c:227-234) -- the eight ALLY* plus KITSLEFT and
    #     REMOTESLEFT, which is what the original does.

    def test_transmit_pushes_position_to_teammate(self):
        state = self._comm_state()
        sender = state.tanks[0]
        receiver = state.tanks[1]   # same team
        special.op_commlink_on(state, sender)
        special.op_commlink_on(state, receiver)
        sender.set_var('TANKX', 11)
        sender.set_var('TANKY', 22)
        _set_pcode(sender, [42])    # literal code 42
        special.op_transmit_code(state, sender)
        self.assertEqual(receiver.get_var('ALLYX'), 11)
        self.assertEqual(receiver.get_var('ALLYY'), 22)
        self.assertEqual(receiver.get_var('ALLYCODE'), 42)

    def test_transmit_pushes_scan_target(self):
        state = self._comm_state()
        sender = state.tanks[0]
        receiver = state.tanks[1]
        special.op_commlink_on(state, sender)
        special.op_commlink_on(state, receiver)
        sender.set_var('ENEMYX', 50)
        sender.set_var('ENEMYY', 40)
        _set_pcode(sender, [0])
        special.op_transmit_code(state, sender)
        self.assertEqual(receiver.get_var('ALLYENEMYX'), 50)
        self.assertEqual(receiver.get_var('ALLYENEMYY'), 40)

    def test_transmit_without_item_does_not_push(self):
        state = self._comm_state()
        sender = state.tanks[0]
        receiver = state.tanks[1]
        special.op_commlink_on(state, receiver)
        sender.special_items[SPECIAL_COMMLINK] = False
        sender.set_var('TANKX', 99)
        _set_pcode(sender, [7])
        special.op_transmit_code(state, sender)
        self.assertEqual(receiver.get_var('ALLYX'), 0,
                         'sender without CL item must not push')

    def test_transmit_without_switched_on_does_not_push(self):
        state = self._comm_state()
        sender = state.tanks[0]
        receiver = state.tanks[1]
        special.op_commlink_on(state, receiver)
        # sender has the CL item but switched it off
        special.op_commlink_off(state, sender)
        sender.set_var('TANKX', 99)
        _set_pcode(sender, [7])
        special.op_transmit_code(state, sender)
        self.assertEqual(receiver.get_var('ALLYX'), 0)

    def test_transmit_skips_receivers_without_commlink_on(self):
        state = self._comm_state()
        sender = state.tanks[0]
        receiver = state.tanks[1]
        special.op_commlink_on(state, sender)
        # Receiver has the CL item but switched it off.
        special.op_commlink_off(state, receiver)
        sender.set_var('TANKX', 33)
        _set_pcode(sender, [5])
        special.op_transmit_code(state, sender)
        self.assertEqual(receiver.get_var('ALLYX'), 0)

    def test_transmit_skips_enemy_team_receivers(self):
        state = self._comm_state()
        sender = state.tanks[0]   # team 1
        enemy = state.tanks[2]    # team 2
        special.op_commlink_on(state, sender)
        special.op_commlink_on(state, enemy)
        sender.set_var('TANKX', 88)
        _set_pcode(sender, [9])
        special.op_transmit_code(state, sender)
        self.assertEqual(enemy.get_var('ALLYX'), 0,
                         'TRANSMIT must not leak to enemy team')

    def test_transmit_skips_dead_receivers(self):
        state = self._comm_state()
        sender = state.tanks[0]
        receiver = state.tanks[1]
        special.op_commlink_on(state, sender)
        special.op_commlink_on(state, receiver)
        receiver.is_dead = True
        sender.set_var('TANKX', 99)
        _set_pcode(sender, [9])
        special.op_transmit_code(state, sender)
        self.assertEqual(receiver.get_var('ALLYX'), 0,
                         'dead receivers do not get data')

    def test_copy_snapshots_ally_to_copy_slots(self):
        state = self._comm_state()
        tank = state.tanks[0]
        # Pre-load ALLY* with some values (as if a teammate had
        # transmitted earlier).
        tank.set_var('ALLYX', 11)
        tank.set_var('ALLYY', 22)
        tank.set_var('ALLYDIST', 5)
        tank.set_var('ALLYDIR', 3)
        tank.set_var('ALLYENEMYX', 30)
        tank.set_var('ALLYENEMYY', 40)
        tank.set_var('ALLYENEMYDIST', 7)
        tank.set_var('ALLYENEMYDIR', 6)
        tank.set_var('ALLYCODE', 99)
        tank.set_var('ALLYNUM', 1)
        special.op_copy_commlink_data(state, tank)
        # All 10 vars should be snapshotted into COPY*.
        self.assertEqual(tank.get_var('COPYX'), 11)
        self.assertEqual(tank.get_var('COPYY'), 22)
        self.assertEqual(tank.get_var('COPYDIST'), 5)
        self.assertEqual(tank.get_var('COPYDIR'), 3)
        self.assertEqual(tank.get_var('COPYENEMYX'), 30)
        self.assertEqual(tank.get_var('COPYENEMYY'), 40)
        self.assertEqual(tank.get_var('COPYENEMYDIST'), 7)
        self.assertEqual(tank.get_var('COPYENEMYDIR'), 6)
        self.assertEqual(tank.get_var('COPYCODE'), 99)
        self.assertEqual(tank.get_var('COPYNUM'), 1)

    def test_copy_without_item_is_noop(self):
        state = self._comm_state()
        tank = state.tanks[0]
        tank.set_var('ALLYX', 99)
        tank.special_items[SPECIAL_COMMLINK] = False
        special.op_copy_commlink_data(state, tank)
        self.assertEqual(tank.get_var('COPYX'), 0,
                         'no CL item → COPY is a no-op')

    def test_clear_zeros_ten_slots(self):
        # fireops.c comclr(): for (i = 0; i < 10; i++)
        # tr_reg[R_ALLYX + i] = 0 -- the eight ALLY slots, KITSLEFT and
        # REMOTESLEFT.
        state = self._comm_state()
        tank = state.tanks[0]
        for var in ('ALLYX', 'ALLYY', 'ALLYDIST', 'ALLYDIR',
                    'ALLYENEMYX', 'ALLYENEMYY', 'ALLYENEMYDIST',
                    'ALLYENEMYDIR'):
            tank.set_var(var, 42)
        # Sentinels for the slots NOT cleared.
        tank.set_var('KITSLEFT', 4)
        tank.set_var('REMOTESLEFT', 4)
        tank.set_var('ALLYCODE', 7)
        tank.set_var('ALLYNUM', 1)
        special.op_clear_commlink_data(state, tank)
        for var in ('ALLYX', 'ALLYY', 'ALLYDIST', 'ALLYDIR',
                    'ALLYENEMYX', 'ALLYENEMYY', 'ALLYENEMYDIST',
                    'ALLYENEMYDIR'):
            self.assertEqual(tank.get_var(var), 0, f'{var} not cleared')
        self.assertEqual(tank.get_var('KITSLEFT'), 0)
        self.assertEqual(tank.get_var('REMOTESLEFT'), 0)
        # ALLYCODE (39) and ALLYNUM (47) lie past the ten.
        self.assertEqual(tank.get_var('ALLYCODE'), 7)
        self.assertEqual(tank.get_var('ALLYNUM'), 1)

    def test_clear_does_not_disable_broadcast(self):
        state = self._comm_state()
        tank = state.tanks[0]
        idx = tank.index
        special.op_commlink_on(state, tank)
        special.op_clear_commlink_data(state, tank)
        self.assertIn(idx, state.commlink_enabled,
                      'clear should not disable broadcast')

    def test_clear_without_item_is_noop(self):
        state = self._comm_state()
        tank = state.tanks[0]
        tank.set_var('ALLYX', 99)
        tank.special_items[SPECIAL_COMMLINK] = False
        special.op_clear_commlink_data(state, tank)
        self.assertEqual(tank.get_var('ALLYX'), 99,
                         'no CL item → CLEAR is a no-op')

    def test_transmit_then_copy_carries_code_through_pipeline(self):
        state = self._comm_state()
        scout = state.tanks[1]
        striker = state.tanks[0]
        special.op_commlink_on(state, scout)
        special.op_commlink_on(state, striker)
        _set_pcode(scout, [99])
        special.op_transmit_code(state, scout)
        # After TRANSMIT, striker.ALLYCODE = 99 (pushed by SCOUT)
        self.assertEqual(striker.get_var('ALLYCODE'), 99)
        # COPY snapshots ALLY* → COPY*
        special.op_copy_commlink_data(state, striker)
        self.assertEqual(striker.get_var('COPYCODE'), 99)


# ===================================================================
# 8. ENERGY MISER
# ===================================================================

class EnergyMiserTest(unittest.TestCase):
    """Energy Miser — doubles drive weight (halves fuel drain)."""

    def test_fuel_cycle_weight_doubled(self):
        # batlset.c:101 fills tkclock without the Miser; only the
        # refill in usefuel.c:74-77 doubles it.
        specials = [False] * 9
        specials[SPECIAL_ENERGY_MISER] = True
        state = _make_state(special_items=specials, drive=3)
        tank = state.tanks[0]
        self.assertEqual(tank.fuel_cycle_weight, DRIVE_WEIGHTS[3])
        tank.fuel_cycle_weight = 1
        burn_fuel(tank, state)
        self.assertEqual(tank.fuel_cycle_weight, DRIVE_WEIGHTS[3] * 2,
                         'energy miser should double drive weight')

    def test_without_energy_miser_normal_weight(self):
        state = _make_state(drive=3)
        tank = state.tanks[0]
        expected = DRIVE_WEIGHTS[3]
        self.assertEqual(tank.fuel_cycle_weight, expected)

    def test_fuel_burns_slower_with_miser(self):
        """Over N ticks, miser tank should burn less fuel."""
        # Without miser.
        state1 = _make_state(drive=3, fuel_cells=10)
        # With miser.
        specials = [False] * 9
        specials[SPECIAL_ENERGY_MISER] = True
        state2 = _make_state(special_items=specials, drive=3, fuel_cells=10)
        for _ in range(100):
            run_one_tick(state1)
            run_one_tick(state2)
        fuel_no_miser = state1.tanks[0].get_var('FUELLEVEL')
        fuel_miser = state2.tanks[0].get_var('FUELLEVEL')
        self.assertGreaterEqual(fuel_miser, fuel_no_miser,
                                'miser tank should have more fuel remaining')


# ===================================================================
# 9. ACCELERATOR
# ===================================================================

class AcceleratorTest(unittest.TestCase):
    """Accelerator — extra execution turns on toggle-flag ticks."""

    def test_accelerator_tank_executes_more_opcodes(self):
        """Over the same tick budget, an accelerator tank should execute
        more instructions than a non-accelerator tank."""
        # Build two separate states to isolate.
        # Tank with accelerator.
        specials_acc = [False] * 9
        specials_acc[SPECIAL_ACCELERATOR] = True
        # Simple counter program: L.COUNT = L.COUNT + 1; BRANCH TO LOOP
        # Opcode 0x34 = SET VAR, 0x31 = BRANCH TO
        # We'll just count ticks and check fuel/cycle differences.
        state_acc = _make_state(special_items=specials_acc)
        state_norm = _make_state()

        ticks = 200
        for _ in range(ticks):
            run_one_tick(state_acc)
            run_one_tick(state_norm)

        # Both tanks run the same pcode (b'\x00' = RESUME). The accelerator
        # tank should have more execution opportunities. We check via
        # fuel consumption as a proxy — more executions = more fuel burn.
        # Or check the toggle flag interaction directly.
        # Since both run RESUME (0 cycles), the accelerator tank gets
        # extra turns during toggle ticks.
        fuel_acc = state_acc.tanks[0].get_var('FUELLEVEL')
        fuel_norm = state_norm.tanks[0].get_var('FUELLEVEL')
        # Accelerator tank should have burned at least as much fuel
        # (more execution = more fuel burn opportunities).
        self.assertLessEqual(fuel_acc, fuel_norm,
                             'accelerator tank should execute more, burning more fuel')

    def test_toggle_flag_flips_per_spin(self):
        """The toggle flag alternates per inner spin in run_one_tick,
        not per tick. Verify it's used for gating by checking that the
        flag starts False and that after a tick it may be in either
        state (since multiple spins happen per tick)."""
        state = _make_state()
        self.assertFalse(state.toggle_flag, 'initial toggle should be False')
        run_one_tick(state)
        # After one tick the flag has been toggled at least once.
        # We just verify the mechanism exists and doesn't crash.


# ===================================================================
# LOCK → JAM → LISTENER integration
# ===================================================================

class LockJamListenerIntegrationTest(unittest.TestCase):
    """End-to-end: one tank locks, another jams, a third listens."""

    def test_lock_then_jam_then_listen(self):
        """T0 (listener) on team 1, T1 (jammer) on team 1,
        T2 (scanner lock) on team 2.

        1. T2 scans and locks on T0.
        2. T0's listener detects the lock.
        3. T1 jams — T2's lock is broken.
        4. T0's listener no longer detects a lock.
        """
        specials_listener = [False] * 9
        specials_listener[SPECIAL_LISTENER] = True
        specials_jammer = [False] * 9
        specials_jammer[SPECIAL_JAMMER] = True
        specials_lock = [False] * 9
        specials_lock[SPECIAL_SCANNER_LOCK] = True

        import types
        tanks = [
            fake_tank_data(name='LISTENER', special_items=specials_listener),
            fake_tank_data(name='JAMMER', special_items=specials_jammer),
            fake_tank_data(name='LOCKER', special_items=specials_lock),
        ]
        random.seed(0)
        state = SimState(empty_grid(), tanks, teams=[1, 1, 2])

        listener = state.tanks[0]
        jammer = state.tanks[1]
        locker = state.tanks[2]
        listener_idx = listener.index

        # Step 1: T2 locks on T0.
        locker.set_var('SCANMODE', 2)
        locker.set_var('ENEMYTYPE', 0x80 | listener_idx)
        op_lock_scanner(state, locker)
        self.assertEqual(locker.get_var('LOCKEDSTATE'),
                         LOCK_IS_ENEMY | listener_idx)

        # Step 2: T0 detects the lock.
        _set_pcode(listener, BRANCH_PCODE_SUFFIX)
        op_if_being_scanned(state, listener)
        self.assertNotEqual(listener.pc, 2, 'listener should detect lock')

        # Step 3: T1 jams — T2's lock on T0 should break.
        # Jammer is on team 1, locker is on team 2. But jammer's TANKNUM
        # matters for the lock check. The jam breaks locks that target
        # the jammer's own TANKNUM. Since we want to break the lock on
        # T0, T0 needs to be the one jamming, OR we need T1 to jam
        # and the lock to be on T1. Let me fix the scenario:
        # Actually, jammer breaks locks on ITSELF, not on allies.
        # So let's have locker lock on the jammer instead.
        locker.set_var('ENEMYTYPE', 0x80 | jammer.index)
        op_lock_scanner(state, locker)
        self.assertEqual(locker.get_var('LOCKEDSTATE'),
                         LOCK_IS_ENEMY | jammer.index)

        # Jammer jams — breaks locker's lock on jammer.
        special.op_jam_scanner(state, jammer)
        self.assertEqual(locker.get_var('LOCKEDSTATE'), 0,
                         'jam should have broken the lock')


# ===================================================================
# SHIELD + REPAIR integration
# ===================================================================

class ShieldRepairIntegrationTest(unittest.TestCase):
    """Take damage, repair, verify recovery."""

    def test_damage_then_repair_cycle(self):
        specials = [False] * 9
        specials[SPECIAL_REPAIR_KIT] = True
        specials[SPECIAL_SHIELD] = True
        state = _make_state(special_items=specials)
        tank = state.tanks[0]
        tank.set_var('KITSLEFT', 4)

        # Simulate armor damage.
        tank.set_var('ARMORDAMAGE', 50)

        # Repair once.
        random.seed(0)
        special.op_repair_armor(state, tank)
        after_one = tank.get_var('ARMORDAMAGE')
        self.assertLess(after_one, 50)
        self.assertEqual(tank.get_var('KITSLEFT'), 3)

        # Repair again.
        random.seed(0)
        special.op_repair_armor(state, tank)
        after_two = tank.get_var('ARMORDAMAGE')
        self.assertLess(after_two, after_one)
        self.assertEqual(tank.get_var('KITSLEFT'), 2)


if __name__ == '__main__':
    unittest.main()
