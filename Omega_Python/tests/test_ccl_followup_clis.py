"""CLI smoke tests for the CCL follow-up slice.

Covers two small entry points that the dedicated module tests don't
touch:

* ``ccl_compile_cli --emit-map`` — compiles a source and writes a
  ``.MAP`` sidecar next to the ``.TN``. We check the sidecar is
  well-formed (``# source:`` header + one ``offset line`` pair per
  statement) and that ``SourceMap.load`` accepts it.
* ``ccl_format_cli`` — loads a shipped ``.TN`` by name, formats its
  p-code as canonical CCL source, and writes to stdout. We check a
  representative tank (``DINKY``) produces non-empty output that
  starts with an ``ENTRY`` label and recompiles back to the same
  bytes the tank shipped with.

Both CLIs are driven in-process via ``main([...])`` so any crash
surfaces as a test failure with a real stack trace, not a subprocess
exit code we'd have to decode.
"""

import contextlib
import io
import os
import sys
import tempfile
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import (  # noqa: E402
    load_syntax,
    load_tank,
)
from omega_sim.tools import ccl_compile_cli, ccl_format_cli  # noqa: E402
from omega_sim.tools.ccl.compiler import CCLCompiler  # noqa: E402
from omega_sim.tools.ccl.sourcemap import SourceMap  # noqa: E402
from omega_sim.tools.ccl.symbols import collect_symbols  # noqa: E402
from omega_sim.tools.ccl.tokenizer import tokenize  # noqa: E402


DISK_DIR = os.path.join(_REPO, 'disk')
SYNTAX_DAT = os.path.join(DISK_DIR, 'SYNTAX.DAT')


def _capture(fn, argv):
    out, err = io.StringIO(), io.StringIO()
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        rc = fn(argv)
    return rc, out.getvalue(), err.getvalue()


class EmitMapCliTest(unittest.TestCase):
    """``ccl_compile_cli --emit-map`` writes a valid sidecar."""

    def test_emit_map_creates_valid_sidecar(self):
        source = (
            'ENTRY\n'
            '\tL.TICK = 0\n'
            'LOOP\n'
            '\tL.TICK = L.TICK + 1\n'
            '\tBRANCH TO LOOP\n'
        )
        with tempfile.TemporaryDirectory() as tmp:
            src_path = os.path.join(tmp, 'TICK.CCL')
            tn_path = os.path.join(tmp, 'TICK.TN')
            map_path = os.path.join(tmp, 'TICK.MAP')
            with open(src_path, 'w') as fh:
                fh.write(source)

            rc, _out, err = _capture(ccl_compile_cli.main, [
                '--syntax-dat', SYNTAX_DAT,
                '-o', tn_path,
                '--emit-map',
                src_path,
            ])
            self.assertEqual(rc, 0, f'CLI failed: {err}')
            self.assertTrue(os.path.isfile(map_path),
                            f'no .MAP sidecar at {map_path}')

            # Round-trip the sidecar through SourceMap.
            sm = SourceMap.load(map_path)
            self.assertEqual(sm.source_path, os.path.abspath(src_path))
            self.assertTrue(sm.entries,
                            'sidecar parsed to zero entries')

            # First entry should pin pc=0 to the first statement
            # (``L.TICK = 0``, line 2 of the source — line 1 is the
            # ``ENTRY`` label which emits no bytes).
            first_off, first_line = sm.entries[0]
            self.assertEqual(first_off, 0)
            self.assertEqual(first_line, 2)

            # And the .CCL source text should have been loaded.
            self.assertEqual(sm.source_lines[2], '\tL.TICK = 0')

    def test_no_emit_map_means_no_sidecar(self):
        """Default behavior is unchanged — the flag is strictly opt-in."""
        source = 'ENTRY\n\tRESUME\n'
        with tempfile.TemporaryDirectory() as tmp:
            src_path = os.path.join(tmp, 'NOMAP.CCL')
            with open(src_path, 'w') as fh:
                fh.write(source)
            rc, _out, err = _capture(ccl_compile_cli.main, [
                '--syntax-dat', SYNTAX_DAT,
                src_path,
            ])
            self.assertEqual(rc, 0, f'CLI failed: {err}')
            self.assertFalse(
                os.path.isfile(os.path.join(tmp, 'NOMAP.MAP')),
                'sidecar was written despite --emit-map being absent',
            )


class FormatCliTest(unittest.TestCase):
    """``ccl_format_cli`` turns a shipped .TN into canonical CCL source."""

    def test_format_dinky_by_name(self):
        """``ccl_format_cli DINKY`` finds the tank under ``disk/``."""
        rc, out, err = _capture(ccl_format_cli.main, [
            '--disk-path', DISK_DIR,
            'DINKY',
        ])
        self.assertEqual(rc, 0, f'CLI failed: {err}')
        self.assertTrue(out, 'CLI produced empty stdout')
        # First non-blank line is the entry label.
        first = next(line for line in out.splitlines() if line.strip())
        self.assertEqual(first, 'ENTRY')

    def test_format_output_recompiles_to_original(self):
        """Formatted source round-trips through the compiler."""
        rc, out, err = _capture(ccl_format_cli.main, [
            '--disk-path', DISK_DIR,
            'DINKY',
        ])
        self.assertEqual(rc, 0, f'CLI failed: {err}')
        original = load_tank(os.path.join(DISK_DIR, 'DINKY.TN')).pcode
        # Strip file-level zero pad before comparing (see
        # test_ccl_tn_roundtrip for the rationale).
        end = len(original)
        while end > 0 and original[end - 1] == 0x00:
            end -= 1
        trimmed = original[:end]

        syntax = load_syntax(SYNTAX_DAT)
        tokens = tokenize(out)
        symbols = collect_symbols(tokens)
        recompiled = CCLCompiler(syntax, symbols).compile(tokens)
        self.assertEqual(
            recompiled, trimmed,
            'ccl_format_cli output did not recompile to the original bytes',
        )

    def test_format_entry_label_override(self):
        """``--entry-label`` changes the offset-0 name only."""
        rc, out, err = _capture(ccl_format_cli.main, [
            '--disk-path', DISK_DIR,
            '--entry-label', 'MAIN',
            'DINKY',
        ])
        self.assertEqual(rc, 0, f'CLI failed: {err}')
        first = next(line for line in out.splitlines() if line.strip())
        self.assertEqual(first, 'MAIN')

    def test_format_missing_tank_exits_nonzero(self):
        rc, out, err = _capture(ccl_format_cli.main, [
            '--disk-path', DISK_DIR,
            'NOPE_DOES_NOT_EXIST',
        ])
        self.assertEqual(rc, 2)
        self.assertIn('cannot find', err)

    def test_format_bad_disk_path(self):
        rc, out, err = _capture(ccl_format_cli.main, [
            '--disk-path', '/nonexistent/disk/path',
            'DINKY',
        ])
        self.assertEqual(rc, 2)
        self.assertIn('not a directory', err)


if __name__ == '__main__':
    unittest.main()
