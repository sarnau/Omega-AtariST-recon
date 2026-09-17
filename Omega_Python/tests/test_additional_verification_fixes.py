"""Pin the second-pass verification fixes.

Each test anchors a specific Ghidra-vs-Python discrepancy that was
documented in ADDITIONAL_VERIFICATION.md and fixed in this slice. If
the Python implementation drifts back to its old (incorrect) form one
of these will start failing.

The seven issues addressed:

#7  CommLink architecture is PUSH not pull. TRANSMIT writes into
    teammates' ALLY* slots; COPY snapshots ALLY* → COPY*.
#8  GET RANDOM returns 1..99 (rand_value(99)+1; rand_value is [0,n-1]).
#9  GET RANDOM TO N returns 1..N (rand_value(N)+1).
#10 UNLOCK SCANNER requires the Scanner Lock special item.
#11 JAM SCANNER ignores team filter, clears own lock, and burns
    1 fuel cycle on every call.
#12 IF BEING SCANNED uses the binary's simple
    ``locked != 0 && (locked & 0xf) == self_idx`` check.
#13 TRANSMIT CODE is a no-op when the sender is on team 0 (FFA).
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
    SPECIAL_COMMLINK, SPECIAL_JAMMER, SPECIAL_LISTENER, SPECIAL_SCANNER_LOCK,
)
from omega_sim.sim.opcodes import scanning, special  # noqa: E402
from omega_sim.sim.opcodes.control import (  # noqa: E402
    op_get_random, op_get_random_to,
)
from tests.opcodes._common import (  # noqa: E402
    fake_tank_data, make_state, place, set_pcode,
)

LOCK_LOST_LOCK = 0x10
LOCK_IS_ENEMY = 0x20
LOCK_IS_OBJECT = 0x80


# ================================================================
# #8 / #9: GET RANDOM off-by-one
# ================================================================

class GetRandomFixTest(unittest.TestCase):
    """RANDOMNUM is 1-indexed (not 0-indexed) in the binary."""

    def setUp(self):
        self.state = make_state()
        self.tank = self.state.tanks[0]

    def test_get_random_range_is_1_to_99(self):
        """SIM_OPCODE_68 = rand_value(99)+1, and rand_value(n) is
        [0, n-1] (proven from the m68k at 0x25972), so RANDOMNUM is
        [1, 99] — the binary never produces 100."""
        seen_min = 1000
        seen_max = -1
        # The game's rand() (conftest seeds it) advances on every call.
        for s in range(500):
            op_get_random(self.state, self.tank)
            v = self.tank.get_var('RANDOMNUM')
            seen_min = min(seen_min, v)
            seen_max = max(seen_max, v)
        self.assertEqual(seen_min, 1, 'RANDOMNUM min should be 1, not 0')
        self.assertEqual(seen_max, 99, 'RANDOMNUM max should be 99, not 100')

    def test_get_random_to_range_is_1_to_n(self):
        """SIM_OPCODE_69 = rand_value(N)+1, so operand N produces
        values in [1, N] — not [1, N+1]."""
        set_pcode(self.tank, [10])
        seen_min = 1000
        seen_max = -1
        for s in range(500):
            self.tank.pc = 0
            op_get_random_to(self.state, self.tank)
            v = self.tank.get_var('RANDOMNUM')
            seen_min = min(seen_min, v)
            seen_max = max(seen_max, v)
        self.assertEqual(seen_min, 1, 'RANDOMNUM min should be 1, not 0')
        self.assertEqual(seen_max, 10, 'RANDOMNUM max should be N=10, not 11')

    def test_get_random_50_50_split_is_balanced(self):
        """Manual: ``If RANDOMNUM > 50`` is roughly 50/50.

        With RANDOMNUM in [1, 99] it is actually 49/50 (49 values > 50,
        50 values <= 50) — the original's one-short range. Still close
        enough to balanced for the assertion's ±20% slack."""
        gt_count = 0
        leq_count = 0
        for s in range(2000):
            op_get_random(self.state, self.tank)
            v = self.tank.get_var('RANDOMNUM')
            if v > 50:
                gt_count += 1
            else:
                leq_count += 1
        # Both halves should be in [800, 1200] — 50% with ±20% slack
        # to absorb sampling variance.
        self.assertGreater(gt_count, 800)
        self.assertGreater(leq_count, 800)


# ================================================================
# #10: UNLOCK SCANNER requires Scanner Lock item
# ================================================================

class UnlockScannerGateTest(unittest.TestCase):

    def _make(self, with_item=True):
        specials = [False] * 9
        specials[SPECIAL_SCANNER_LOCK] = with_item
        state = make_state(special_items=specials)
        tank = state.tanks[0]
        place(state, 0, 30, 30)
        tank.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | 1)
        return state, tank

    def test_unlock_clears_when_item_equipped(self):
        state, tank = self._make(with_item=True)
        scanning.op_unlock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), 0)
        self.assertEqual(tank.needed_cycles, 5)

    def test_unlock_no_op_without_item(self):
        state, tank = self._make(with_item=False)
        cycles_before = tank.needed_cycles
        scanning.op_unlock_scanner(state, tank)
        self.assertEqual(tank.get_var('LOCKEDSTATE'), LOCK_IS_ENEMY | 1,
                         'no item → lock must remain')
        self.assertEqual(tank.needed_cycles, cycles_before,
                         'no item → no cycle cost')


# ================================================================
# #11: JAM SCANNER fixes
# ================================================================

class JamScannerFixTest(unittest.TestCase):

    def _make_jammer(self, fuel=50):
        specials = [False] * 9
        specials[SPECIAL_JAMMER] = True
        state = make_state(special_items=specials, fuel_cells=fuel, n=3)
        for i in range(3):
            place(state, i, 30 + i * 5, 30)
        return state, state.tanks[0]

    def test_jam_clears_own_lock(self):
        state, jammer = self._make_jammer()
        jammer.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | 5)
        special.op_jam_scanner(state, jammer)
        self.assertEqual(jammer.get_var('LOCKEDSTATE'), 0,
                         'JAM must zero own lock too')

    def test_jam_clears_friendly_lock_with_matching_low_nibble(self):
        state, jammer = self._make_jammer()
        # The jammer is tank 0; put an ally (tank 1, same team in
        # make_state when n=3 it's per-tank teams 1,2,3).
        # Force friend onto same team as jammer.
        ally = state.tanks[1]
        ally.team = jammer.team
        self_idx = jammer.index
        ally.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | self_idx)
        special.op_jam_scanner(state, jammer)
        self.assertEqual(ally.get_var('LOCKEDSTATE'), 0,
                         'JAM does not filter on team — clears friendly')

    def test_jam_clears_object_lock_with_matching_low_nibble(self):
        state, jammer = self._make_jammer()
        other = state.tanks[1]
        self_idx = jammer.index
        # Object lock whose low nibble (tile-type) coincidentally
        # matches the jammer's index.
        other.set_var('LOCKEDSTATE', LOCK_IS_OBJECT | self_idx)
        special.op_jam_scanner(state, jammer)
        self.assertEqual(other.get_var('LOCKEDSTATE'), 0,
                         'JAM clears object locks with matching low nibble')

    def test_jam_burns_fuel(self):
        state, jammer = self._make_jammer()
        before = jammer.fuel_cycle_weight
        special.op_jam_scanner(state, jammer)
        self.assertLess(jammer.fuel_cycle_weight, before,
                        'JAM must call burn_fuel')

    def test_jam_no_cycles_without_item(self):
        state, jammer = self._make_jammer()
        jammer.special_items[SPECIAL_JAMMER] = False
        jammer.needed_cycles = 0
        special.op_jam_scanner(state, jammer)
        self.assertEqual(jammer.needed_cycles, 0,
                         'cycle cost only paid when item equipped')


# ================================================================
# #12: IF BEING SCANNED uses low-nibble-only filter
# ================================================================

class IfBeingScannedFixTest(unittest.TestCase):
    """Mirrors SIM_OPCODE_22_IF_BEING_SCANNED's simple low-nibble check."""

    def _make_listener(self):
        specials = [False] * 9
        specials[SPECIAL_LISTENER] = True
        state = make_state(special_items=specials, n=2)
        place(state, 0, 30, 30)
        place(state, 1, 40, 40)
        return state, state.tanks[0], state.tanks[1]

    def test_object_lock_with_matching_low_nibble_triggers(self):
        from omega_sim.sim.opcodes.conditionals import _is_being_scanned
        state, me, other = self._make_listener()
        self_idx = me.index
        other.set_var('LOCKEDSTATE', LOCK_IS_OBJECT | self_idx)
        self.assertTrue(_is_being_scanned(state, me))

    def test_friendly_lock_triggers(self):
        from omega_sim.sim.opcodes.conditionals import _is_being_scanned
        state, me, other = self._make_listener()
        other.team = me.team  # same team
        self_idx = me.index
        other.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | self_idx)
        self.assertTrue(_is_being_scanned(state, me),
                        'friendly locks now trigger (binary behavior)')

    def test_no_lock_does_not_trigger(self):
        from omega_sim.sim.opcodes.conditionals import _is_being_scanned
        state, me, other = self._make_listener()
        other.set_var('LOCKEDSTATE', 0)
        self.assertFalse(_is_being_scanned(state, me))

    def test_no_listener_means_blind(self):
        # ifscan.c scanned(): without SI_LISTENER found stays 0;
        # simthen.c notscan(): without it the answer is FALSE as well.
        from omega_sim.sim.opcodes.conditionals import (
            op_if_being_scanned, op_if_not_being_scanned,
        )
        state, me, other = self._make_listener()
        me.special_items[SPECIAL_LISTENER] = False
        self_idx = me.index
        other.set_var('LOCKEDSTATE', LOCK_IS_ENEMY | self_idx)
        for op in (op_if_being_scanned, op_if_not_being_scanned):
            me.pcode = bytes([0x00, 0x40])
            me.pc = 0
            op(state, me)
            self.assertEqual(me.pc, 2, op.__name__)


# ================================================================
# #7 + #13: CommLink push model + FFA gate
# ================================================================

class CommLinkPushModelTest(unittest.TestCase):
    """TRANSMIT pushes data; COPY snapshots ALLY* → COPY*."""

    def _team_state(self):
        specials = [False] * 9
        specials[SPECIAL_COMMLINK] = True
        # 4 tanks: two on team 1, two on team 2.
        from tests.opcodes._common import empty_grid
        random.seed(0)
        from omega_sim.sim.sim_state import SimState
        tanks = [fake_tank_data(name=f'T{i}', special_items=specials,
                                fuel_cells=10) for i in range(4)]
        state = SimState(empty_grid(), tanks, teams=[1, 1, 2, 2])
        for i in range(4):
            place(state, i, 10 + i * 5, 10)
        return state

    def test_transmit_pushes_to_same_team_only(self):
        state = self._team_state()
        sender = state.tanks[0]   # team 1
        ally = state.tanks[1]     # team 1
        enemy = state.tanks[2]    # team 2
        special.op_commlink_on(state, sender)
        special.op_commlink_on(state, ally)
        special.op_commlink_on(state, enemy)
        sender.set_var('TANKX', 7)
        sender.set_var('TANKY', 11)
        set_pcode(sender, [42])
        special.op_transmit_code(state, sender)
        # Ally received.
        self.assertEqual(ally.get_var('ALLYX'), 7)
        self.assertEqual(ally.get_var('ALLYY'), 11)
        self.assertEqual(ally.get_var('ALLYCODE'), 42)
        # Enemy did not.
        self.assertEqual(enemy.get_var('ALLYX'), 0)
        self.assertEqual(enemy.get_var('ALLYCODE'), 0)

    def test_transmit_in_ffa_is_noop(self):
        """Sender on team 0 (free-for-all) cannot TRANSMIT."""
        from tests.opcodes._common import empty_grid
        from omega_sim.sim.sim_state import SimState
        random.seed(0)
        specials = [False] * 9
        specials[SPECIAL_COMMLINK] = True
        tanks = [fake_tank_data(name=f'T{i}', special_items=specials,
                                fuel_cells=10) for i in range(2)]
        # teams=[0, 0] → SimState resolves to [1, 2] (unique-per-tank
        # FFA mapping). To actually trigger the team-0 gate inside
        # op_transmit_code we need the sender's tank.team == 0,
        # which only happens when SimState was given an explicit 0.
        # Easiest path: build the state and then force tank.team = 0
        # before the TRANSMIT call.
        state = SimState(empty_grid(), tanks, teams=[1, 2])
        place(state, 0, 10, 10)
        place(state, 1, 20, 20)
        sender = state.tanks[0]
        receiver = state.tanks[1]
        special.op_commlink_on(state, sender)
        special.op_commlink_on(state, receiver)
        sender.team = 0   # simulate FFA mode for the sender
        sender.set_var('TANKX', 99)
        set_pcode(sender, [9])
        special.op_transmit_code(state, sender)
        self.assertEqual(receiver.get_var('ALLYX'), 0,
                         'team-0 sender must not push')

    def test_transmit_overshares_enemy_hq(self):
        """When sender has ENEMYHQX != 0, the receiver gets it copied
        into its OWN ENEMYHQX/Y (not into ALLYENEMYHQ — there is no
        such slot). Mirrors the binary's overshare detail."""
        state = self._team_state()
        sender = state.tanks[0]
        receiver = state.tanks[1]
        special.op_commlink_on(state, sender)
        special.op_commlink_on(state, receiver)
        sender.set_var('ENEMYHQX', 50)
        sender.set_var('ENEMYHQY', 60)
        receiver.set_var('ENEMYHQX', 0)
        receiver.set_var('ENEMYHQY', 0)
        set_pcode(sender, [0])
        special.op_transmit_code(state, sender)
        self.assertEqual(receiver.get_var('ENEMYHQX'), 50)
        self.assertEqual(receiver.get_var('ENEMYHQY'), 60)

    def test_copy_is_a_pure_snapshot(self):
        """COPY just snapshots the receiver's ALLY* slots into COPY*.
        It does NOT look up an ally — that's the binary semantics."""
        state = self._team_state()
        tank = state.tanks[0]
        # Pre-load ALLY* manually (simulating an earlier TRANSMIT).
        tank.set_var('ALLYX', 7)
        tank.set_var('ALLYY', 11)
        tank.set_var('ALLYCODE', 99)
        # Now snapshot.
        special.op_copy_commlink_data(state, tank)
        self.assertEqual(tank.get_var('COPYX'), 7)
        self.assertEqual(tank.get_var('COPYY'), 11)
        self.assertEqual(tank.get_var('COPYCODE'), 99)

    def test_clear_also_zeroes_kits_and_remotes(self):
        """fireops.c comclr(): ten registers, 29..38, as the original."""
        state = self._team_state()
        tank = state.tanks[0]
        tank.set_var('KITSLEFT', 4)
        tank.set_var('REMOTESLEFT', 4)
        for v in ('ALLYX', 'ALLYY', 'ALLYDIST', 'ALLYDIR',
                  'ALLYENEMYX', 'ALLYENEMYY', 'ALLYENEMYDIST',
                  'ALLYENEMYDIR'):
            tank.set_var(v, 99)
        special.op_clear_commlink_data(state, tank)
        # The 8 ALLY* slots are zeroed.
        for v in ('ALLYX', 'ALLYY', 'ALLYDIST', 'ALLYDIR',
                  'ALLYENEMYX', 'ALLYENEMYY', 'ALLYENEMYDIST',
                  'ALLYENEMYDIR'):
            self.assertEqual(tank.get_var(v), 0)
        # R_KITSLEFT (37) and R_REMOTESLEFT (38) go with them.
        self.assertEqual(tank.get_var('KITSLEFT'), 0)
        self.assertEqual(tank.get_var('REMOTESLEFT'), 0)


if __name__ == '__main__':
    unittest.main()
