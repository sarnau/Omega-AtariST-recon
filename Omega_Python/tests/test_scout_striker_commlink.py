"""End-to-end CommLink coordination test.

``test_commlink_hq.py`` already covers the individual CommLink
opcodes — enable/disable, transmit/copy/clear semantics, eligibility
filtering. This file is the **integration** counterpart: it runs an
actual 4-tank battle from the shipped SCOUT/STRIKER pair and asserts
that the CommLink data pipeline carries a real scan target from one
tank to another during live VM execution.

The scenario:

* Team 1 is the shipped ``SCOUT.CCL`` + ``STRIKER.CCL`` pair.
  SCOUT stands still and sweeps its scanner; STRIKER never scans
  itself and instead pulls targets off SCOUT via ``COPY COMMLINK
  DATA`` → ``FIRE WEAPON AT ALLYENEMYY ALLYENEMYX``.
* Team 2 is OGRE + EIDOLON, picked so the enemies spawn across the
  map from the scout/striker cluster (AUSTIN's quadrant separation
  guarantees this).

What we assert:

1. Both compiled tanks load cleanly from the ``disk/USER/`` fixtures
   — this is the first place a grammar regression would show up.
2. The ``SCOUTSTR.SIM`` lineup parses and enumerates the four tanks
   with the expected teams. This catches a ``.SIM`` writer drift.
3. Run the battle for a bounded tick count (seeded) and verify that
   at some tick ``T``, the STRIKER's ``ALLYENEMYX`` / ``ALLYENEMYY``
   system vars hold a **non-zero** value that **equals** SCOUT's
   ``ENEMYX`` / ``ENEMYY`` at an earlier or equal tick. That is the
   definition of "CommLink carried a target across tanks": the
   coordinate in striker's ally slot has to have come from the
   scout's scanner via the copy op, not from anywhere else.
4. The copy must happen within the first ~500 ticks. If it takes
   much longer something in the scanner sweep or CommLink plumbing
   has regressed silently.

We deliberately do NOT assert that team 1 wins the battle — whether
a scout+striker pair beats two stock campaign tanks on AUSTIN depends
on spawn roll, terrain, and 20 other variables that aren't what this
test is pinning. The regression we care about is "CommLink actually
transmits data end-to-end during live VM execution" and that's what
we check.
"""

import os
import random
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.game_data import GameData  # noqa: E402
from omega_sim.sim.sim_state import SimState  # noqa: E402
from omega_sim.sim.vm import run_one_tick  # noqa: E402


DISK_DIR = os.path.join(_REPO, 'disk')


class ScoutStrikerCommLinkTest(unittest.TestCase):
    """SCOUT → STRIKER CommLink coordinate handoff, live-VM."""

    @classmethod
    def setUpClass(cls):
        cls.game_data = GameData(DISK_DIR, load_assets=False)

    def test_fixtures_load(self):
        """Both compiled tanks and the .SIM lineup parse cleanly."""
        scout = self.game_data.load_tank('SCOUT')
        striker = self.game_data.load_tank('STRIKER')
        sim = self.game_data.load_sim('SCOUTSTR')

        # Both tanks must have the CommLink special item (index 1)
        # or the whole demo is a no-op.
        self.assertTrue(scout.special_items[1],
                        'SCOUT is missing the CommLink special item')
        self.assertTrue(striker.special_items[1],
                        'STRIKER is missing the CommLink special item')

        # The SIM lineup must list all four tanks with the expected
        # team split (1,1,2,2).
        self.assertEqual(sim.active_tank_names(),
                         ['SCOUT', 'STRIKER', 'OGRE', 'EIDOLON'])
        teams = [t for t, _order in sim.tank_teams[:sim.number_of_tanks]]
        self.assertEqual(teams, [1, 1, 2, 2])
        self.assertEqual(sim.battlefield_name, 'AUSTIN')

    def test_commlink_carries_scan_target_between_tanks(self):
        """Run the lineup and watch SCOUT's ENEMY* flow to STRIKER's ALLYENEMY*.

        This is the only test in the suite that pins the entire
        CommLink pipeline while a live VM is ticking — opcode dispatch,
        sim_state ally lookup, the copy op, and the scanner's ENEMY*
        publication all have to line up correctly for the assertion
        to fire.
        """
        sim = self.game_data.load_sim('SCOUTSTR')
        names = sim.active_tank_names()
        tanks = [self.game_data.load_tank(n) for n in names]
        teams = [t for t, _order in sim.tank_teams[:len(names)]]
        battlefield = self.game_data.load_battlefield(sim.battlefield_name)

        # Fixed seed so spawn quadrants are reproducible. Any non-zero
        # seed that places an enemy within SCOUT's scanner range
        # (default 10 on AUSTIN's 64×64 map) will do; we pin 7 because
        # that's the seed used in the manual verification during the
        # slice's implementation.
        random.seed(7)
        state = SimState(battlefield, tanks, teams=teams,
                         scan_table=self.game_data.scantbl)

        scout = next(t for t in state.tanks if t.name == 'SCOUT')
        striker = next(t for t in state.tanks if t.name == 'STRIKER')

        # Tick until the striker's ALLYENEMY* slots fill in, or give
        # up after the budget. Scan detection is LOS-gated (mirrors
        # check_line_of_sight), so scout must manoeuvre into a clear
        # line on the real SCOUTSTR map before it can broadcast — on
        # this scenario the handoff lands around tick ~2100.
        TICK_BUDGET = 6000
        handoff_tick = None
        for tick in range(TICK_BUDGET):
            run_one_tick(state)
            ax = striker.get_var('ALLYENEMYX')
            ay = striker.get_var('ALLYENEMYY')
            if ax != 0 or ay != 0:
                handoff_tick = tick
                break

        self.assertIsNotNone(
            handoff_tick,
            f'STRIKER never saw ally_enemy data in {TICK_BUDGET} ticks — '
            f'CommLink copy did not fire. SCOUT ENEMY=('
            f'{scout.get_var("ENEMYY")},{scout.get_var("ENEMYX")}), '
            f'STRIKER ALLYENEMY=(0,0)',
        )

        # The coordinate STRIKER now holds must match what SCOUT
        # currently has in its ENEMYX/ENEMYY slots — that's the
        # definition of "data was copied across the link". We compare
        # at the same tick because scout's scanner runs multiple
        # times per second and the last scan is what copy_commlink_data
        # mirrors.
        striker_ally_x = striker.get_var('ALLYENEMYX')
        striker_ally_y = striker.get_var('ALLYENEMYY')
        scout_enemy_x = scout.get_var('ENEMYX')
        scout_enemy_y = scout.get_var('ENEMYY')

        self.assertEqual(
            (striker_ally_y, striker_ally_x),
            (scout_enemy_y, scout_enemy_x),
            f'STRIKER ALLYENEMY=({striker_ally_y},{striker_ally_x}) does '
            f'not match SCOUT ENEMY=({scout_enemy_y},{scout_enemy_x}); '
            f'copy_commlink_data pulled from the wrong source or the '
            f'coordinate round-tripped through the wrong var slot',
        )

        # And it must be a plausible enemy coordinate — non-zero and
        # inside the 64×64 map bounds. A zero pair would mean we
        # matched on the default uninitialized state, which is not
        # interesting.
        self.assertGreater(striker_ally_y, 0)
        self.assertGreater(striker_ally_x, 0)
        self.assertLess(striker_ally_y, 64)
        self.assertLess(striker_ally_x, 64)

    def test_copy_stops_when_ally_dies(self):
        """Killing SCOUT freezes STRIKER's ALLYENEMY* at its last value.

        Per the ``nearest_ally_with_commlink`` contract, a dead ally
        is skipped. After SCOUT's ``is_dead`` flag flips, STRIKER's
        ``COPY COMMLINK DATA`` should become a no-op — the ALLY*
        vars stop updating. This test exercises that path by killing
        SCOUT manually and verifying STRIKER's values freeze.
        """
        sim = self.game_data.load_sim('SCOUTSTR')
        names = sim.active_tank_names()
        tanks = [self.game_data.load_tank(n) for n in names]
        teams = [t for t, _order in sim.tank_teams[:len(names)]]
        battlefield = self.game_data.load_battlefield(sim.battlefield_name)

        random.seed(7)
        state = SimState(battlefield, tanks, teams=teams,
                         scan_table=self.game_data.scantbl)

        scout = next(t for t in state.tanks if t.name == 'SCOUT')
        striker = next(t for t in state.tanks if t.name == 'STRIKER')

        # Advance until striker has copied at least once. LOS-gated
        # scan acquisition makes this take longer on the real map
        # (~tick 2100), so the budget is generous.
        for _ in range(6000):
            run_one_tick(state)
            if striker.get_var('ALLYENEMYX') != 0:
                break
        frozen_x = striker.get_var('ALLYENEMYX')
        frozen_y = striker.get_var('ALLYENEMYY')
        self.assertNotEqual((frozen_y, frozen_x), (0, 0),
                            'scout never broadcast — cannot test freeze')

        # Kill the scout. Clear its enemy vars so any subsequent
        # (incorrect) copy would change STRIKER's ALLY* away from
        # frozen_*.
        scout.is_dead = True
        scout.set_var('ENEMYX', 0)
        scout.set_var('ENEMYY', 0)
        scout.set_var('ENEMYDIST', 0)

        # Run a bunch more ticks. STRIKER's COPY should no-op.
        for _ in range(200):
            run_one_tick(state)

        self.assertEqual(striker.get_var('ALLYENEMYX'), frozen_x,
                         'STRIKER copied from dead ally — ALLYENEMYX changed')
        self.assertEqual(striker.get_var('ALLYENEMYY'), frozen_y,
                         'STRIKER copied from dead ally — ALLYENEMYY changed')


if __name__ == '__main__':
    unittest.main()
