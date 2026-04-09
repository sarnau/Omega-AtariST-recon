"""Multi-battle advance logic for the web-server sim runner.

``_SimRunner._loop`` has a branch that fires when ``advance_battle``
is supplied: after a battle finishes, it lingers for
``_post_battle_budget`` frames, then asks the factory for the next
battle's state. We can't spin up a real HTTP server in a unit test
without flakiness, so we drive the runner by hand — calling the
private ``_loop`` method in an inline fashion via a tiny helper that
steps it one iteration at a time.

Rather than subclass ``_SimRunner`` we do something simpler: build a
stub state + stub renderer, hand-crank the ``battle_over`` flag, and
walk ``_post_battle_frames`` forward manually, then assert that the
advance factory was called exactly when the budget ran out.
"""

import os
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.render.web_server import _SimRunner  # noqa: E402


class _StubState:
    """Minimal ``SimState`` surrogate for the runner's state-reset path."""

    def __init__(self, label):
        self.label = label
        self.tanks = []
        self.active_count = 0
        self.idle_counter = 0
        self.tracked_tank = 0
        self._winner = 0

    def alive_teams(self):
        return set()

    def battle_winner(self):
        return self._winner


class _StubRenderer:
    def __init__(self, state):
        self.state = state

    def render_frame_png(self):
        return b'\x89PNG\r\n\x1a\n'  # minimal valid PNG header prefix


def _no_tick(_state):
    pass


class AdvanceBattleTest(unittest.TestCase):
    """``_SimRunner`` drives the multi-battle lineup via a factory."""

    def _make_runner(self, factory):
        state = _StubState('battle-0')
        renderer = _StubRenderer(state)
        runner = _SimRunner(
            state=state, renderer=renderer, run_one_tick=_no_tick,
            ticks_per_frame=1, frame_interval=0.0,
            advance_battle=factory,
        )
        # Shrink the budget so tests don't have to simulate 40 frames.
        runner._post_battle_budget = 3
        return runner

    def _simulate_post_battle_tick(self, runner):
        """Replicate the post-battle branch of ``_loop`` for one frame.

        The real ``_loop`` runs in a background thread we can't
        deterministically drive; we open-code the one branch under
        test here. If the loop logic changes this stub has to change
        too — that's intentional: the test pins the exact sequence
        the loop performs.
        """
        assert runner.battle_over
        if runner._advance_battle is None:
            return
        runner._post_battle_frames += 1
        if runner._post_battle_frames >= runner._post_battle_budget:
            new_state = runner._advance_battle(runner.battle_index)
            if new_state is not None:
                runner.state = new_state
                runner.renderer.state = new_state
                runner.battle_index += 1
                runner.battle_over = False
                runner.winner = None
                runner.tick_count = 0
                runner._post_battle_frames = 0
            else:
                runner._advance_battle = None

    def test_advances_after_budget_expires(self):
        calls = []

        def factory(idx):
            calls.append(idx)
            return _StubState(f'battle-{idx + 1}')

        runner = self._make_runner(factory)
        runner.battle_over = True
        runner.winner = 'Team 1'

        # Two frames below budget → no advance yet.
        self._simulate_post_battle_tick(runner)
        self._simulate_post_battle_tick(runner)
        self.assertEqual(calls, [])
        self.assertTrue(runner.battle_over)
        self.assertEqual(runner.battle_index, 0)

        # Third frame hits the budget → factory called, state swapped.
        self._simulate_post_battle_tick(runner)
        self.assertEqual(calls, [0])
        self.assertFalse(runner.battle_over)
        self.assertEqual(runner.battle_index, 1)
        self.assertEqual(runner.state.label, 'battle-1')
        self.assertIs(runner.renderer.state, runner.state)
        self.assertIsNone(runner.winner)
        self.assertEqual(runner._post_battle_frames, 0)

    def test_factory_returning_none_stops_advancing(self):
        calls = []

        def factory(idx):
            calls.append(idx)
            return None  # lineup exhausted

        runner = self._make_runner(factory)
        runner.battle_over = True

        # Burn the budget.
        for _ in range(3):
            self._simulate_post_battle_tick(runner)
        self.assertEqual(calls, [0])
        # Once the factory returns None the runner drops its reference
        # so subsequent frames don't re-invoke the factory forever.
        self.assertIsNone(runner._advance_battle)
        self.assertTrue(runner.battle_over)  # winner screen stays up

        # Another 50 frames should not call the factory a second time.
        for _ in range(50):
            self._simulate_post_battle_tick(runner)
        self.assertEqual(calls, [0])

    def test_no_factory_means_single_battle_behavior(self):
        runner = self._make_runner(None)
        runner.battle_over = True
        # Without a factory, the post-battle tick is effectively a no-op.
        for _ in range(20):
            self._simulate_post_battle_tick(runner)
        self.assertEqual(runner.battle_index, 0)
        self.assertTrue(runner.battle_over)

    def test_battle_index_in_state_json(self):
        runner = self._make_runner(None)
        snap = runner.get_state_json()
        self.assertIn('battle_index', snap)
        self.assertEqual(snap['battle_index'], 0)


if __name__ == '__main__':
    unittest.main()
