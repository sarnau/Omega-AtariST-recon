"""Listener + Jammer special-item semantics.

Covers the two halves of the scanner counterintelligence loop:

* Listener (``SPECIAL_LISTENER``) — lets ``If Being Scanned`` /
  ``If Not Being Scanned`` observe whether any tank (dead ones too) holds a
  scanner lock on us. Without the Listener equipped the tank is
  blind to the lock.
* Jammer (``SPECIAL_JAMMER``) — ``Jam Scanner Signal`` forces every
  enemy lock targeted at us to drop. Locks on other targets and
  object locks are left alone.

Reference: Omega manual ii-22 (Listener, Jammer) and iii-22
(Jam Scanner Signal), plus the LOCKEDSTATE encoding in
``omega_sim/sim/opcodes/scanning/__init__.py``.
"""

import os
import random
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.config import (  # noqa: E402
    BATTLEFIELD_SIZE, SPECIAL_JAMMER, SPECIAL_LISTENER,
)
from omega_sim.data.file_readers import load_tank  # noqa: E402
from omega_sim.sim.opcodes.conditionals import (  # noqa: E402
    op_if_being_scanned, op_if_not_being_scanned,
)
from omega_sim.sim.opcodes.scanning import (  # noqa: E402
    LOCK_IS_ENEMY, LOCK_IS_OBJECT,
)
from omega_sim.sim.opcodes.special import op_jam_scanner  # noqa: E402
from omega_sim.sim.sim_state import SimState  # noqa: E402
from omega_sim.sim.tank import TankState  # noqa: E402


DISK = os.path.join(_REPO, 'disk')


def _grid():
    return [[0] * BATTLEFIELD_SIZE for _ in range(BATTLEFIELD_SIZE)]


def _two_tanks():
    return [
        load_tank(os.path.join(DISK, 'OGRE.TN')),
        load_tank(os.path.join(DISK, 'EIDOLON.TN')),
    ]


def _StubTank(idx, team, listener=False, jammer=False, locked_state=0):
    """A real TankState in roster slot ``idx`` (simcur)."""
    from tests.opcodes._common import fake_tank_data
    specials = [False] * 9
    specials[SPECIAL_LISTENER] = listener
    specials[SPECIAL_JAMMER] = jammer
    tank = TankState(fake_tank_data(name=f'T{idx}', special_items=specials),
                     idx, team=team)
    tank.set_var('LOCKEDSTATE', locked_state)
    tank.pcode = b''
    # usefuel.c:71 runs the fuel clock even on an empty tank; large
    # enough never to refill here.
    tank.fuel_cycle_weight = 1000
    return tank


class _StubState:
    def __init__(self, tanks):
        self.tanks = tanks


# ----------------------------------------------------------------------
# Listener
# ----------------------------------------------------------------------

class ListenerTest(unittest.TestCase):
    """``_is_being_scanned`` core predicate."""

    def _call(self, me, others):
        from omega_sim.sim.opcodes.conditionals import _is_being_scanned
        return _is_being_scanned(_StubState([me] + others), me)

    def test_no_lock_reports_clear(self):
        me = _StubTank(0, team=1, listener=True)
        enemy = _StubTank(1, team=2, locked_state=0)
        self.assertFalse(self._call(me, [enemy]))

    def test_enemy_lock_on_me_is_detected(self):
        me = _StubTank(0, team=1, listener=True)
        enemy = _StubTank(1, team=2, locked_state=LOCK_IS_ENEMY | 0)
        self.assertTrue(self._call(me, [enemy]))

    def test_enemy_lock_on_someone_else_is_not_me(self):
        me = _StubTank(0, team=1, listener=True)
        enemy = _StubTank(1, team=2, locked_state=LOCK_IS_ENEMY | 2)
        self.assertFalse(self._call(me, [enemy]))

    def test_object_lock_with_matching_low_nibble_counts(self):
        # SIM_OPCODE_22_IF_BEING_SCANNED filters JUST on
        # ``locked != 0 && (locked & 0xf) == self_idx`` — see
        # ADDITIONAL_VERIFICATION.md #12. Object locks (high bit
        # 0x80) whose low nibble (the tile-type byte) coincidentally
        # equals our tank index DO trigger the listener alarm. The
        # original binary makes no distinction between lock kinds
        # here.
        me = _StubTank(0, team=1, listener=True)
        enemy = _StubTank(1, team=2, locked_state=LOCK_IS_OBJECT | 0)
        self.assertTrue(self._call(me, [enemy]))

    def test_no_listener_means_blind(self):
        # ifscan.c scanned(): the walk only runs with SI_LISTENER.
        me = _StubTank(0, team=1, listener=False)
        enemy = _StubTank(1, team=2, locked_state=LOCK_IS_ENEMY | 0)
        me.pcode = bytes([0x00, 0x40])
        op_if_being_scanned(_StubState([me, enemy]), me)
        self.assertEqual(me.pc, 2)

    def test_friendly_lock_also_triggers_listener(self):
        # SIM_OPCODE_22_IF_BEING_SCANNED iterates ALL tanks, not just
        # enemies — see ADDITIONAL_VERIFICATION.md #12. A friendly
        # lock with the right low nibble triggers the alarm too.
        # (In practice this rarely matters: friendlies don't usually
        # lock onto each other.)
        me = _StubTank(0, team=1, listener=True)
        ally = _StubTank(1, team=1, locked_state=LOCK_IS_ENEMY | 0)
        self.assertTrue(self._call(me, [ally]))

    def test_dead_enemy_lock_still_counts(self):
        # ifscan.c:131-146 walks every roster slot with no R_ISDEAD
        # test, and nothing clears a dead tank's R_SCANLOCK.
        me = _StubTank(0, team=1, listener=True)
        enemy = _StubTank(1, team=2, locked_state=LOCK_IS_ENEMY | 0)
        enemy.is_dead = True
        self.assertTrue(self._call(me, [enemy]))

    def test_own_lock_counts(self):
        # No i != simcur test either: our own lock on tank 0 (us) names us.
        me = _StubTank(0, team=1, listener=True, locked_state=LOCK_IS_ENEMY | 0)
        self.assertTrue(self._call(me, []))


class ListenerOpcodeBranchTest(unittest.TestCase):
    """The two opcodes wrap ``_is_being_scanned`` in ``do_branch``.

    We verify the branching polarity by reading the post-call PC:
    ``do_branch`` either sets ``tank.pc`` to the 16-bit target encoded
    in the next two pcode bytes (branch taken) or leaves PC at
    ``start + 2`` (branch skipped). Using 0x00AB as the target keeps
    bit 15 clear so we avoid exercising the return-address stack.
    """

    _TARGET = 0x00AB
    _TARGET_BYTES = bytes([_TARGET >> 8, _TARGET & 0xFF])

    def _make(self, locked_state, listener=True):
        me = _StubTank(0, team=1, listener=listener)
        enemy = _StubTank(1, team=2, locked_state=locked_state)
        state = _StubState([me, enemy])
        me.pcode = self._TARGET_BYTES
        me.pc = 0
        return state, me

    def test_if_being_scanned_takes_branch_when_locked(self):
        state, me = self._make(LOCK_IS_ENEMY | 0)
        op_if_being_scanned(state, me)
        self.assertEqual(me.pc, self._TARGET)

    def test_if_not_being_scanned_takes_branch_when_clear(self):
        state, me = self._make(0)
        op_if_not_being_scanned(state, me)
        self.assertEqual(me.pc, self._TARGET)

    def test_if_being_scanned_skips_when_clear(self):
        state, me = self._make(0)
        op_if_being_scanned(state, me)
        self.assertEqual(me.pc, 2)


# ----------------------------------------------------------------------
# Jammer
# ----------------------------------------------------------------------

class JammerTest(unittest.TestCase):

    def test_jammer_clears_enemy_lock_on_me(self):
        me = _StubTank(0, team=1, jammer=True)
        enemy = _StubTank(1, team=2, locked_state=LOCK_IS_ENEMY | 0)
        op_jam_scanner(_StubState([me, enemy]), me)
        self.assertEqual(enemy.get_var('LOCKEDSTATE'), 0)
        self.assertEqual(me.needed_cycles, 8)

    def test_jammer_leaves_locks_on_other_tanks_alone(self):
        me = _StubTank(0, team=1, jammer=True)
        enemy = _StubTank(1, team=2, locked_state=LOCK_IS_ENEMY | 2)
        op_jam_scanner(_StubState([me, enemy]), me)
        self.assertEqual(enemy.get_var('LOCKEDSTATE'), LOCK_IS_ENEMY | 2)

    def test_jammer_clears_object_locks_too(self):
        # SIM_OPCODE_21 filters JUST on the low nibble — see
        # ADDITIONAL_VERIFICATION.md #11. An object lock whose low
        # nibble equals the jammer's tank index gets cleared along
        # with the enemy locks. Quirky, but matches the binary.
        me = _StubTank(0, team=1, jammer=True)
        enemy = _StubTank(1, team=2, locked_state=LOCK_IS_OBJECT | 0)
        op_jam_scanner(_StubState([me, enemy]), me)
        self.assertEqual(enemy.get_var('LOCKEDSTATE'), 0)

    def test_no_jammer_means_no_effect(self):
        me = _StubTank(0, team=1, jammer=False)
        enemy = _StubTank(1, team=2, locked_state=LOCK_IS_ENEMY | 0)
        op_jam_scanner(_StubState([me, enemy]), me)
        self.assertEqual(enemy.get_var('LOCKEDSTATE'), LOCK_IS_ENEMY | 0)

    def test_jammer_no_cycle_cost_without_equipment(self):
        # SIM_OPCODE_21 only sets needed_cycles INSIDE the
        # ``if (Jammer)`` block — fuel still burns from the
        # unconditional ``burn_fuel_cycle()`` at the top, but
        # ``needed_cycles`` stays at whatever it was. Earlier impl
        # paid the 8-cycle cost unconditionally; the binary doesn't.
        me = _StubTank(0, team=1, jammer=False)
        me.needed_cycles = 0
        op_jam_scanner(_StubState([me]), me)
        self.assertEqual(me.needed_cycles, 0)

    def test_jammer_clears_friendly_lock_too(self):
        # The binary doesn't filter on team — any tank whose
        # LOCKEDSTATE low nibble matches the jammer's index loses
        # the lock, including friendlies.
        me = _StubTank(0, team=1, jammer=True)
        ally = _StubTank(1, team=1, locked_state=LOCK_IS_ENEMY | 0)
        op_jam_scanner(_StubState([me, ally]), me)
        self.assertEqual(ally.get_var('LOCKEDSTATE'), 0)

    def test_jammer_clears_dead_tanks_lock(self):
        # jamscan.c:76-79 walks all numtank slots, dead ones too.
        me = _StubTank(0, team=1, jammer=True)
        enemy = _StubTank(1, team=2, locked_state=LOCK_IS_ENEMY | 0)
        enemy.is_dead = True
        op_jam_scanner(_StubState([me, enemy]), me)
        self.assertEqual(enemy.get_var('LOCKEDSTATE'), 0)

    def test_jammer_clears_own_lock(self):
        # SIM_OPCODE_21 ends with ``self.LOCKEDSTATE = 0``. A tank
        # with a held lock that calls JAM drops the lock as a side
        # effect — see ADDITIONAL_VERIFICATION.md #11.
        me = _StubTank(0, team=1, jammer=True, locked_state=LOCK_IS_ENEMY | 1)
        op_jam_scanner(_StubState([me]), me)
        self.assertEqual(me.get_var('LOCKEDSTATE'), 0)


# ----------------------------------------------------------------------
# End-to-end: lock then jam
# ----------------------------------------------------------------------

class LockThenJamIntegrationTest(unittest.TestCase):
    """Real SimState + real LOCKEDSTATE-producing opcodes.

    Builds an actual two-tank battle, uses the Listener predicate
    against a real scanner lock, then fires the jammer and confirms
    the listener alarm clears.
    """

    def setUp(self):
        random.seed(4)
        self.state = SimState(_grid(), _two_tanks(), teams=[1, 2])
        self.me = self.state.tanks[0]
        self.enemy = self.state.tanks[1]
        # Make sure the two tanks we need exist independently of
        # spawn randomness so the indices line up with TANKNUM.
        self.me.special_items[SPECIAL_LISTENER] = True
        self.me.special_items[SPECIAL_JAMMER] = True

    def test_listener_reports_after_enemy_locks(self):
        from omega_sim.sim.opcodes.conditionals import _is_being_scanned
        # Enemy has locked onto me (TANKNUM=0).
        self.enemy.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | 0)
        self.assertTrue(_is_being_scanned(self.state, self.me))

        op_jam_scanner(self.state, self.me)
        self.assertEqual(self.enemy.get_var('LOCKEDSTATE'), 0)
        self.assertFalse(_is_being_scanned(self.state, self.me))


if __name__ == '__main__':
    unittest.main()
