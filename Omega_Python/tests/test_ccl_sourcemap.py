"""Tests for the compiler's ``line_map`` and the ``SourceMap`` loader.

These two sit at either end of the debugger-overlay pipeline:

* ``CCLCompiler.line_map`` is a list of ``(pcode_offset, source_line)``
  pairs recorded while the compiler walks a program. It's what
  ``ccl_compile_cli --emit-map`` writes to the ``.MAP`` sidecar.
* ``SourceMap`` is the runtime consumer. It reads a ``.MAP`` sidecar
  plus the ``.CCL`` source it references and answers "given this
  live ``pc``, which source line is executing?" via ``lookup()``.

We pin four things:

1. The compiler emits a ``line_map`` entry at the start of every
   statement and the offsets are monotonically non-decreasing.
2. The first entry is always at offset 0 (the entry label doesn't
   emit bytes, so the first *statement* pins pc=0 to that statement's
   source line).
3. The round-trip through the ``.MAP`` file preserves every pair —
   write, reload, compare.
4. ``SourceMap.lookup`` uses ``bisect_right - 1`` semantics: a pc
   that lands anywhere inside a statement resolves to that
   statement's source line, not the next one.
"""

import os
import sys
import tempfile
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import load_syntax  # noqa: E402
from omega_sim.tools.ccl.compiler import CCLCompiler  # noqa: E402
from omega_sim.tools.ccl.sourcemap import SourceMap  # noqa: E402
from omega_sim.tools.ccl.symbols import collect_symbols  # noqa: E402
from omega_sim.tools.ccl.tokenizer import tokenize  # noqa: E402


DISK_DIR = os.path.join(_REPO, 'disk')
SYNTAX_DAT = os.path.join(DISK_DIR, 'SYNTAX.DAT')
WANDER_CCL = os.path.join(DISK_DIR, 'USER', 'WANDER.CCL')


def _compile(source: str):
    """Convenience wrapper — returns (pcode, line_map)."""
    syntax = load_syntax(SYNTAX_DAT)
    tokens = tokenize(source)
    symbols = collect_symbols(tokens)
    compiler = CCLCompiler(syntax, symbols)
    pcode = compiler.compile(tokens)
    return pcode, compiler.line_map


class CompilerLineMapTest(unittest.TestCase):
    """``CCLCompiler.line_map`` contract checks against WANDER.CCL."""

    @classmethod
    def setUpClass(cls):
        with open(WANDER_CCL, 'r') as fh:
            cls.source = fh.read()
        cls.pcode, cls.line_map = _compile(cls.source)

    def test_line_map_non_empty(self):
        self.assertTrue(
            self.line_map,
            'compiler emitted no line_map entries — --emit-map would '
            'write an empty sidecar',
        )

    def test_first_entry_is_offset_zero(self):
        """The first statement is pinned to pc=0.

        The entry label itself doesn't emit bytes, so the first real
        statement (``L.TICK = 0`` for WANDER) starts at offset 0.
        """
        first_off, _ = self.line_map[0]
        self.assertEqual(first_off, 0)

    def test_offsets_are_monotonic(self):
        """Statements are recorded in walking order — offsets never regress."""
        prev = -1
        for off, _ in self.line_map:
            self.assertGreaterEqual(off, prev)
            prev = off

    def test_offsets_are_within_pcode(self):
        """Every recorded offset addresses a byte inside the program."""
        end = len(self.pcode)
        for off, _ in self.line_map:
            self.assertLess(off, end)

    def test_source_lines_are_statement_lines(self):
        """Every recorded line number points at a real statement.

        A ``*`` comment, a blank line, or a bare label line should
        never appear in the map — only statement lines whose bytes
        the compiler actually emits.
        """
        src_lines = self.source.splitlines()
        for off, lineno in self.line_map:
            text = src_lines[lineno - 1].strip()
            self.assertTrue(text, f'line {lineno} is blank')
            self.assertFalse(
                text.startswith('*'),
                f'line {lineno} is a comment, shouldn\'t be in line_map',
            )
            # Pure label lines (``ENTRY``, ``LOOP``, ``TURN``) start
            # at column 0. Statement lines are indented with a tab or
            # spaces — that's how the tokenizer distinguishes them.
            raw = src_lines[lineno - 1]
            self.assertTrue(
                raw.startswith((' ', '\t')),
                f'line {lineno} is a label line, shouldn\'t be in line_map',
            )


class SourceMapLoaderTest(unittest.TestCase):
    """End-to-end .MAP sidecar serialization and lookup."""

    def setUp(self):
        with open(WANDER_CCL, 'r') as fh:
            self.source = fh.read()
        self.pcode, self.line_map = _compile(self.source)

    def _write_sidecar(self, tmpdir: str) -> str:
        """Mirror what ``ccl_compile_cli --emit-map`` writes."""
        map_path = os.path.join(tmpdir, 'WANDER.MAP')
        with open(map_path, 'w') as fh:
            fh.write(f'# source: {WANDER_CCL}\n')
            for off, lineno in self.line_map:
                fh.write(f'{off:04x} {lineno}\n')
        return map_path

    def test_roundtrip_entries(self):
        """Every (offset, line) pair survives write → load unchanged."""
        with tempfile.TemporaryDirectory() as tmp:
            path = self._write_sidecar(tmp)
            sm = SourceMap.load(path)
        self.assertEqual(sm.entries, self.line_map)
        self.assertEqual(sm.source_path, WANDER_CCL)

    def test_source_lines_loaded(self):
        """``source_lines`` mirrors the .CCL file with 1-based keys."""
        with tempfile.TemporaryDirectory() as tmp:
            path = self._write_sidecar(tmp)
            sm = SourceMap.load(path)
        src = self.source.splitlines()
        for i, text in enumerate(src, start=1):
            self.assertEqual(sm.source_lines[i], text)

    def test_lookup_exact_offset(self):
        """A pc equal to a recorded offset resolves to that statement."""
        with tempfile.TemporaryDirectory() as tmp:
            path = self._write_sidecar(tmp)
            sm = SourceMap.load(path)
        for off, lineno in self.line_map:
            result = sm.lookup(off)
            self.assertIsNotNone(result)
            line_no, text = result
            self.assertEqual(line_no, lineno)
            # Text is the raw CCL line, trimmed of the trailing newline.
            self.assertEqual(text, self.source.splitlines()[lineno - 1])

    def test_lookup_inside_statement(self):
        """A pc *between* two recorded offsets resolves to the earlier one.

        This is the bisect_right - 1 contract: the live VM can be
        partway through decoding a multi-byte instruction, and the
        lookup must still name the statement currently executing.
        """
        with tempfile.TemporaryDirectory() as tmp:
            path = self._write_sidecar(tmp)
            sm = SourceMap.load(path)
        if len(self.line_map) < 2:
            self.skipTest('need at least two entries for this test')
        (off0, line0), (off1, _line1) = self.line_map[0], self.line_map[1]
        if off1 - off0 < 2:
            self.skipTest('first statement is only 1 byte long')
        # Pick a pc that's inside the first statement but not at its start.
        mid = off0 + 1
        self.assertLess(mid, off1)
        result = sm.lookup(mid)
        self.assertIsNotNone(result)
        line_no, _text = result
        self.assertEqual(
            line_no, line0,
            'lookup inside statement resolved to wrong source line',
        )

    def test_lookup_past_last_entry(self):
        """A pc past the last entry resolves to the last statement."""
        with tempfile.TemporaryDirectory() as tmp:
            path = self._write_sidecar(tmp)
            sm = SourceMap.load(path)
        last_off, last_line = self.line_map[-1]
        result = sm.lookup(last_off + 100)
        self.assertIsNotNone(result)
        self.assertEqual(result[0], last_line)

    def test_missing_source_file_graceful(self):
        """Loading a .MAP whose .CCL is absent still works, just no text."""
        with tempfile.TemporaryDirectory() as tmp:
            map_path = os.path.join(tmp, 'GONE.MAP')
            with open(map_path, 'w') as fh:
                fh.write('# source: /nonexistent/path/GONE.CCL\n')
                fh.write('0000 1\n')
                fh.write('0003 2\n')
            sm = SourceMap.load(map_path)
        self.assertEqual(sm.source_lines, {})
        result = sm.lookup(0)
        self.assertIsNotNone(result)
        line_no, text = result
        self.assertEqual(line_no, 1)
        self.assertEqual(text, '')

    def test_malformed_entry_rejected(self):
        """A bad line in the .MAP raises a clear ValueError."""
        with tempfile.TemporaryDirectory() as tmp:
            map_path = os.path.join(tmp, 'BAD.MAP')
            with open(map_path, 'w') as fh:
                fh.write('0000 1 extra\n')
            with self.assertRaises(ValueError):
                SourceMap.load(map_path)


if __name__ == '__main__':
    unittest.main()
