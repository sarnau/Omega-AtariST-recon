"""Tests for the VM tracer and the tank inspector CLI.

Verifies that:

* ``VmTracer`` captures non-empty disassembled lines when attached to
  a running ``SimState``.
* The ``tank_filter`` argument actually filters out other tanks.
* The dispatcher's trace-hook site (added to ``_run_tank_step``) has
  zero observable effect on runs that don't install a hook.
* The inspect CLI's ``inspect_tank`` emits the expected chassis /
  equipment summary, including the opcode histogram when asked.
"""

import io
import os
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.game_data import GameData  # noqa: E402
from omega_sim.tools.battle import build_state, run_headless_battle  # noqa: E402
from omega_sim.tools.inspect_cli import inspect_tank  # noqa: E402
from omega_sim.tools.trace import VmTracer  # noqa: E402


DISK = os.path.join(_REPO, 'disk')


class VmTracerTest(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.gd = GameData(DISK, load_assets=False)

    def _run_trace(self, max_ticks=50, **tracer_kwargs):
        state = build_state(
            self.gd, ['OGRE', 'EIDOLON'], 'AUSTIN',
            teams=[1, 2], seed=7,
        )
        tracer = VmTracer(self.gd.newsyn, **tracer_kwargs)
        state.trace_hook = tracer.hook
        run_headless_battle(state, max_ticks=max_ticks)
        return tracer

    def test_tracer_captures_opcodes(self):
        tracer = self._run_trace(max_ticks=50)
        self.assertGreater(
            len(tracer.lines), 0,
            'expected at least one opcode to be traced in 50 ticks',
        )
        for rec in tracer.lines:
            # VmTracer.lines grew from 4-tuples to 6-tuples when the
            # source-line overlay landed; we only care about the
            # original four here.
            tick, name, pc, text = rec[0], rec[1], rec[2], rec[3]
            self.assertIsInstance(tick, int)
            self.assertIn(name, ('OGRE', 'EIDOLON'))
            self.assertGreaterEqual(pc, 0)
            self.assertTrue(text, 'every trace line should be non-empty')

    def test_tank_filter_restricts_output(self):
        tracer = self._run_trace(max_ticks=50, tank_filter={'OGRE'})
        names = {rec[1] for rec in tracer.lines}
        self.assertEqual(names, {'OGRE'})

    def test_stream_output(self):
        buf = io.StringIO()
        tracer = self._run_trace(max_ticks=30, out=buf)
        output = buf.getvalue()
        self.assertTrue(output)
        self.assertEqual(
            output.count('\n'), len(tracer.lines),
            'one stream line per captured trace record',
        )

    def test_no_hook_means_no_observable_cost(self):
        """Running without a hook must produce identical tick counts
        to running with a hook that does nothing. This pins down that
        the dispatcher-level ``getattr`` check truly early-outs."""
        def run(with_hook):
            state = build_state(
                self.gd, ['OGRE', 'EIDOLON'], 'AUSTIN',
                teams=[1, 2], seed=7,
            )
            if with_hook:
                state.trace_hook = lambda *_args, **_kw: None
            run_headless_battle(state, max_ticks=100)
            return state.tick_count

        self.assertEqual(run(with_hook=False), run(with_hook=True))

    def test_requires_newsyn(self):
        with self.assertRaises(ValueError):
            VmTracer(None)


class InspectCliTest(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.gd = GameData(DISK, load_assets=False)

    def test_inspect_basic_summary(self):
        buf = io.StringIO()
        rc = inspect_tank(self.gd, 'OGRE', out=buf)
        self.assertEqual(rc, 0)
        text = buf.getvalue()
        self.assertIn('OGRE', text)
        self.assertIn('Class:', text)
        self.assertIn('Weapon:', text)
        self.assertIn('Drive:', text)
        self.assertIn('P-code:', text)

    def test_inspect_histogram_lists_opcodes(self):
        buf = io.StringIO()
        rc = inspect_tank(self.gd, 'EIDOLON', histogram=True, out=buf)
        self.assertEqual(rc, 0)
        text = buf.getvalue()
        self.assertIn('Opcode histogram', text)
        # At least one "0xNN  count  MNEMONIC" row should be present.
        self.assertRegex(text, r'0x[0-9a-f]{2}\s+\d+\s+\S+')

    def test_inspect_unknown_tank_returns_error(self):
        buf = io.StringIO()
        rc = inspect_tank(self.gd, 'DOES_NOT_EXIST', out=buf)
        self.assertEqual(rc, 2)


if __name__ == '__main__':
    unittest.main()
