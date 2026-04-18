"""Tests for the live P-code execution trace used by the renderers.

Covers:

1. ``LiveCodeTrace.hook`` populates per-tank ring buffers with
   decoded opcodes.
2. The ring buffer bounds at ``max_lines`` and drops the oldest
   entries when full (FIFO semantics).
3. ``clear`` resets buffers either globally or per-tank.
4. Illegal / truncated opcodes still produce a buffer entry (the
   overlay never swallows dispatches).
5. Integrating with the VM via ``state.trace_hook`` captures the
   real sequence of opcodes the dispatcher executes.
"""

import os
import sys
import types
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import load_newsyn  # noqa: E402
from omega_sim.render.code_trace import LiveCodeTrace  # noqa: E402
from omega_sim.sim.vm import run_one_tick  # noqa: E402
from tests.opcodes._common import (  # noqa: E402
    empty_grid, fake_tank_data, make_state, place, set_pcode,
)

NEWSYN_DAT = os.path.join(_REPO, 'disk', 'NEW_SYN.DAT')


def _fake_state(tick=0):
    return types.SimpleNamespace(tick_count=tick)


class LiveCodeTraceHookTest(unittest.TestCase):
    """Unit tests for the hook that feeds the ring buffer."""

    @classmethod
    def setUpClass(cls):
        cls.newsyn = load_newsyn(NEWSYN_DAT)

    def test_requires_newsyn(self):
        with self.assertRaises(ValueError):
            LiveCodeTrace(None)

    def test_hook_records_decoded_opcode(self):
        trace = LiveCodeTrace(self.newsyn)
        # 0x01 = Move (simplest single-byte opcode); synthesize a tank.
        tank = types.SimpleNamespace(name='T0', pcode=b'\x01\x00', pc=1)
        state = _fake_state(tick=42)

        trace.hook(state, tank, pc_before=0, opcode=0x01)

        lines = trace.get_lines('T0')
        self.assertEqual(len(lines), 1)
        tick, pc, text = lines[0]
        self.assertEqual(tick, 42)
        self.assertEqual(pc, 0)
        self.assertTrue(text)  # whatever the disassembler emits

    def test_ring_buffer_bounds(self):
        """Beyond ``max_lines`` entries, the oldest are dropped."""
        trace = LiveCodeTrace(self.newsyn, max_lines=3)
        tank = types.SimpleNamespace(name='T0', pcode=b'\x01' * 10, pc=0)
        state = _fake_state()

        for i in range(6):
            state.tick_count = i
            trace.hook(state, tank, pc_before=i, opcode=0x01)

        lines = trace.get_lines('T0')
        self.assertEqual(len(lines), 3)
        # Ticks 3, 4, 5 remain (0, 1, 2 dropped).
        self.assertEqual([t for t, _, _ in lines], [3, 4, 5])

    def test_per_tank_isolation(self):
        """Two tanks get independent buffers."""
        trace = LiveCodeTrace(self.newsyn)
        t1 = types.SimpleNamespace(name='A', pcode=b'\x01\x00', pc=1)
        t2 = types.SimpleNamespace(name='B', pcode=b'\x01\x00', pc=1)
        state = _fake_state()

        trace.hook(state, t1, pc_before=0, opcode=0x01)
        trace.hook(state, t2, pc_before=0, opcode=0x01)
        trace.hook(state, t1, pc_before=0, opcode=0x01)

        self.assertEqual(len(trace.get_lines('A')), 2)
        self.assertEqual(len(trace.get_lines('B')), 1)

    def test_unknown_tank_returns_empty_list(self):
        trace = LiveCodeTrace(self.newsyn)
        self.assertEqual(trace.get_lines('MISSING'), [])

    def test_clear_all(self):
        trace = LiveCodeTrace(self.newsyn)
        t1 = types.SimpleNamespace(name='A', pcode=b'\x01\x00', pc=1)
        t2 = types.SimpleNamespace(name='B', pcode=b'\x01\x00', pc=1)
        state = _fake_state()
        trace.hook(state, t1, pc_before=0, opcode=0x01)
        trace.hook(state, t2, pc_before=0, opcode=0x01)

        trace.clear()

        self.assertEqual(trace.get_lines('A'), [])
        self.assertEqual(trace.get_lines('B'), [])

    def test_clear_specific_tank(self):
        trace = LiveCodeTrace(self.newsyn)
        t1 = types.SimpleNamespace(name='A', pcode=b'\x01\x00', pc=1)
        t2 = types.SimpleNamespace(name='B', pcode=b'\x01\x00', pc=1)
        state = _fake_state()
        trace.hook(state, t1, pc_before=0, opcode=0x01)
        trace.hook(state, t2, pc_before=0, opcode=0x01)

        trace.clear('A')

        self.assertEqual(trace.get_lines('A'), [])
        self.assertEqual(len(trace.get_lines('B')), 1)

    def test_illegal_opcode_still_records(self):
        """A byte outside the valid range still produces a trace line."""
        trace = LiveCodeTrace(self.newsyn)
        # 0xFF is outside the opcode table — disassembler raises.
        tank = types.SimpleNamespace(name='T0', pcode=b'\xff', pc=1)
        state = _fake_state()
        trace.hook(state, tank, pc_before=0, opcode=0xFF)

        lines = trace.get_lines('T0')
        self.assertEqual(len(lines), 1)
        self.assertIn('ILLEGAL', lines[0][2])


class LiveCodeTraceVmIntegrationTest(unittest.TestCase):
    """Install the hook on a real SimState and drive run_one_tick."""

    @classmethod
    def setUpClass(cls):
        cls.newsyn = load_newsyn(NEWSYN_DAT)

    def test_run_one_tick_populates_trace(self):
        """After a few ticks, each active tank has buffered entries."""
        # 0x02 = Reverse / 0x01 = Move; either works as a one-byte op.
        # A longer program avoids hitting the pcode boundary.
        prog = bytes([0x01] * 16)
        state = make_state(
            grid=empty_grid(), n=2, pcode=prog, fuel_cells=50,
        )
        place(state, 0, 10, 10)
        place(state, 1, 50, 50)
        for t in state.tanks:
            set_pcode(t, prog)

        trace = LiveCodeTrace(self.newsyn, max_lines=8)
        state.trace_hook = trace.hook

        # Several ticks so we're sure the dispatcher fired.
        for _ in range(20):
            run_one_tick(state)

        # At least one tank should have recorded opcode dispatches.
        total = sum(len(trace.get_lines(t.name)) for t in state.tanks)
        self.assertGreater(total, 0)

        # Every recorded entry has a tick within the elapsed range.
        for t in state.tanks:
            for tick, pc, text in trace.get_lines(t.name):
                self.assertGreaterEqual(tick, 0)
                self.assertLessEqual(tick, state.tick_count)
                self.assertGreaterEqual(pc, 0)
                self.assertIsInstance(text, str)


if __name__ == '__main__':
    unittest.main()
