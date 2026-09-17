"""End-to-end tests for the ``ccl_compile_cli`` entry point.

These tests run the CLI as a library (``main([...])``) rather than
via ``subprocess`` so we get clean stack traces on failure. They
cover the three outcomes a user can hit:

* happy path — a well-formed source file compiles, a ``.TNK`` and its
  ``.SYM`` land at the expected path (authscr.c), and ``load_tank``
  accepts the tank;
* a source the game rejects exits non-zero and mentions the source line
  number in stderr;
* a program without any label compiles, as it does in the game.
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

from omega_sim.data.file_readers import load_tank  # noqa: E402
from omega_sim.tools import ccl_compile_cli  # noqa: E402


SYNTAX_DAT = os.path.join(_REPO, 'disk', 'SYNTAX.DAT')


def _run(argv):
    """Run the CLI, capturing stdout+stderr, and return (rc, out, err)."""
    out, err = io.StringIO(), io.StringIO()
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        rc = ccl_compile_cli.main(argv)
    return rc, out.getvalue(), err.getvalue()


class CompileCliHappyPathTest(unittest.TestCase):

    def test_move_forward_source_compiles(self):
        # Smallest CCL source that exercises the full pipeline:
        # one label + one statement that produces a known-good
        # two-byte p-code body.
        source = 'ENTRY\n\tMOVE TANK FORWARD 1\n\tRESUME\n'
        with tempfile.TemporaryDirectory() as tmp:
            src_path = os.path.join(tmp, 'TESTTANK.CCL')
            out_path = os.path.join(tmp, 'TESTTANK.TN')
            with open(src_path, 'w') as fh:
                fh.write(source)

            rc, out, err = _run([
                '--syntax-dat', SYNTAX_DAT,
                '-o', out_path,
                src_path,
            ])

            self.assertEqual(rc, 0, f'CLI failed: {err}')
            self.assertTrue(os.path.exists(out_path))

            # The written file must load cleanly through the same
            # reader the simulator uses.
            captured = io.StringIO()
            with contextlib.redirect_stdout(captured):
                loaded = load_tank(out_path)
            self.assertEqual(captured.getvalue(), '',
                             f'load_tank complained: {captured.getvalue()!r}')
            # The p-code must start with the MOVE FORWARD opcode-01 +
            # operand-01 pair pinned in the compiler tests, followed
            # by the RESUME opcode.
            self.assertEqual(loaded.pcode[:2], b'\x01\x01')

    def test_default_output_path_next_to_source(self):
        source = 'ENTRY\n\tRESUME\n'
        with tempfile.TemporaryDirectory() as tmp:
            src_path = os.path.join(tmp, 'FOO.CCL')
            with open(src_path, 'w') as fh:
                fh.write(source)

            rc, out, err = _run([
                '--syntax-dat', SYNTAX_DAT,
                src_path,
            ])

            self.assertEqual(rc, 0, f'CLI failed: {err}')
            # Default output: <name>.TNK and <name>.SYM, same directory.
            expected = os.path.join(tmp, 'FOO.TNK')
            self.assertTrue(os.path.exists(expected),
                            f'no file at expected path: {expected}')
            sym = os.path.join(tmp, 'FOO.SYM')
            with open(sym, 'rb') as fh:
                # wrtsym.c: 0 variables, 1 label (ENTRY at 0), offsets
                # 0 and 5 (RESUME + 4 zero bytes), then the name.
                self.assertEqual(fh.read(),
                                 bytes([0, 1, 0, 0, 0, 5])
                                 + b'ENTRY'.ljust(14, b'\0'))


class CompileCliErrorPathTest(unittest.TestCase):

    def test_syntax_error_reports_line_in_stderr(self):
        # "@" is a one-character name to the game, which MOVE does not
        # take: an error with the source path and the line number.
        source = 'ENTRY\n\tMOVE @ TANK\n'
        with tempfile.TemporaryDirectory() as tmp:
            src_path = os.path.join(tmp, 'BAD.CCL')
            with open(src_path, 'w') as fh:
                fh.write(source)
            rc, out, err = _run([
                '--syntax-dat', SYNTAX_DAT,
                src_path,
            ])
            self.assertNotEqual(rc, 0)
            self.assertIn('BAD.CCL', err)
            self.assertIn(':2:', err)  # line 2, tokenizer error

    def test_label_less_snippet_compiles(self):
        # The game's parser needs no label (prserr.c parsprg); a missing
        # START label becomes "START" in the .SYM (wrtsym.c).
        source = '\tRESUME\n'
        with tempfile.TemporaryDirectory() as tmp:
            src_path = os.path.join(tmp, 'SNIPPET.CCL')
            with open(src_path, 'w') as fh:
                fh.write(source)
            rc, out, err = _run([
                '--syntax-dat', SYNTAX_DAT,
                src_path,
            ])
            self.assertEqual(rc, 0, err)
            tank = load_tank(os.path.join(tmp, 'SNIPPET.TNK'))
            self.assertEqual(tank.pcode, b'\x33\0\0\0\0')
            with open(os.path.join(tmp, 'SNIPPET.SYM'), 'rb') as fh:
                self.assertEqual(fh.read(), bytes([0, 1, 0, 0, 0, 5])
                                 + b'START'.ljust(14, b'\0'))

    def test_empty_program_refused(self):
        # authscr.c: no code at all is ER_NOAI.
        with tempfile.TemporaryDirectory() as tmp:
            src_path = os.path.join(tmp, 'EMPTY.CCL')
            with open(src_path, 'w') as fh:
                fh.write('ENTRY\n')
            rc, out, err = _run(['--syntax-dat', SYNTAX_DAT, src_path])
            self.assertNotEqual(rc, 0)
            self.assertIn('intelligence', err)

    def test_bad_part_refused(self):
        with tempfile.TemporaryDirectory() as tmp:
            src_path = os.path.join(tmp, 'PARTS.CCL')
            with open(src_path, 'w') as fh:
                fh.write('\tRESUME\n')
            rc, out, err = _run(['--syntax-dat', SYNTAX_DAT,
                                 '--weapon', '9', src_path])
            self.assertEqual(rc, 2)
            self.assertIn('weapon', err)

    def test_include_from_source_directory(self):
        with tempfile.TemporaryDirectory() as tmp:
            with open(os.path.join(tmp, 'CAPS.CAP'), 'w') as fh:
                fh.write('\tRESUME\n')
            src_path = os.path.join(tmp, 'MAIN.CCL')
            with open(src_path, 'w') as fh:
                fh.write('\tBEEP\n\tINCLUDE CAPS\n\tBEEP\n')
            rc, out, err = _run(['--syntax-dat', SYNTAX_DAT, src_path])
            self.assertEqual(rc, 0, err)
            tank = load_tank(os.path.join(tmp, 'MAIN.TNK'))
            self.assertEqual(tank.code, b'\x6a\x33\x6a')   # BEEP RESUME BEEP

    def test_missing_source_reports_error(self):
        rc, out, err = _run([
            '--syntax-dat', SYNTAX_DAT,
            '/nonexistent/path/NOPE.CCL',
        ])
        self.assertEqual(rc, 2)
        self.assertIn('not found', err)

    def test_undefined_label_reports_line(self):
        source = 'ENTRY\n\tBRANCH TO MISSING\n'
        with tempfile.TemporaryDirectory() as tmp:
            src_path = os.path.join(tmp, 'BADLBL.CCL')
            with open(src_path, 'w') as fh:
                fh.write(source)
            rc, out, err = _run([
                '--syntax-dat', SYNTAX_DAT,
                src_path,
            ])
            self.assertNotEqual(rc, 0)
            self.assertIn('BADLBL.CCL', err)
            self.assertIn('missing', err.lower())


if __name__ == '__main__':
    unittest.main()
