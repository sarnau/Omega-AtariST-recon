"""Shipped ``.CAP`` corpus compilation test.

Walks every capability snippet under ``disk/USER/*.CAP`` through the
full CCL pipeline and asserts two things for the files the compiler
currently handles:

1. **Compiles without error.** The pipeline (tokenize → symbols →
   SYNTAX.DAT walker → p-code buffer) must reach the end of the
   file without raising any ``CCLSyntaxError`` / ``CCLSymbolError``
   / ``CCLCompileError``.

2. **Disassembles cleanly.** Round-tripping the output through
   :class:`omega_sim.tools.disasm.PcodeDisassembler` must not
   produce any ``#ILLEGAL OPCODE`` markers — the disassembler's
   way of saying "this byte isn't in 0x00..0x6B". That's the
   minimum VM-legality check: the bytes we wrote are at least
   in the opcode range the runtime understands.

All 20 shipped ``.CAP`` files compile cleanly as of the post-EMIT
class-terminal fix — the walker rule that once an opcode has been
emitted in the current state, a class-meta byte in the
``next_state`` slot (0xAC..0xB5) is a terminal consume rather than
a state dispatch. That one rule unblocked the whole ``IF <var>
<cmp> <rhs> THEN <label>`` family (states 38/39/100 with ``b0 b5``
or ``b4 b5``) *and* the ``GET DISTANCE TO <x> <y>`` case (state
29's ``ad ad``) in a single edit.

The partition is still kept (with an empty ``_KNOWN_BAD``) rather
than collapsed into a single list, because:

* any new ``.CAP`` someone drops into ``disk/USER/`` that hits a
  genuinely new grammar gap should have an obvious place to land;
* the partition-covers-all-files test is the canary that catches
  silent drift in either direction.
"""

import glob
import os
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import (  # noqa: E402
    load_newsyn,
    load_syntax,
)
from omega_sim.tools.ccl.compiler import (  # noqa: E402
    CCLCompileError,
    CCLCompiler,
)
from omega_sim.tools.ccl.symbols import (  # noqa: E402
    CCLSymbolError,
    collect_symbols,
)
from omega_sim.tools.ccl.tokenizer import (  # noqa: E402
    CCLSyntaxError,
    tokenize,
)
from omega_sim.tools.disasm import PcodeDisassembler  # noqa: E402


CAP_DIR = os.path.join(_REPO, 'disk', 'USER')
SYNTAX_DAT = os.path.join(_REPO, 'disk', 'SYNTAX.DAT')
NEWSYN_DAT = os.path.join(_REPO, 'disk', 'NEW_SYN.DAT')


# All 20 shipped .CAP files compile cleanly after the post-EMIT
# class-terminal rule landed (the fix that resolved the `ad ad` /
# `b0 b5` / `b4 b5` pairs in states 29, 38/39, and 100 — see the
# _walk docstring in compiler.py). _KNOWN_BAD is kept as an empty
# frozenset rather than deleted so future additions to the corpus
# that hit a new grammar gap have an obvious place to land without
# reshaping the test structure.
_KNOWN_GOOD = frozenset({
    'AVOIDOBS.CAP',
    'AVOIDWAT.CAP',
    'BEELINEH.CAP',
    'BERSERKA.CAP',
    'CENTERSE.CAP',
    'CLEAROBS.CAP',
    'CORNERSE.CAP',
    'DESTROY.CAP',
    'EDGESEAR.CAP',
    'IGNOREDA.CAP',
    'IGNOREWA.CAP',
    'KILLTANK.CAP',
    'NORMALAT.CAP',
    'PANIC.CAP',
    'RANDOMSE.CAP',
    'SEARCH.CAP',
    'SEEK.CAP',
    'SITSEARC.CAP',
    'TRACKENE.CAP',
    'WAITFORE.CAP',
})

_KNOWN_BAD = frozenset()


def _discover():
    """Return the sorted list of shipped ``.CAP`` basenames."""
    return sorted(
        os.path.basename(p) for p in glob.glob(os.path.join(CAP_DIR, '*.CAP'))
    )


def _compile_file(path, syntax):
    """Run the full front end on one file and return its p-code bytes."""
    with open(path, 'r') as fh:
        text = fh.read()
    lines = tokenize(text)
    symbols = collect_symbols(lines)
    return CCLCompiler(syntax, symbols).compile(lines)


class CapCorpusPartitionTest(unittest.TestCase):
    """The two frozensets above must exactly cover the shipped corpus."""

    def test_partition_covers_all_files(self):
        files = set(_discover())
        covered = _KNOWN_GOOD | _KNOWN_BAD
        missing = files - covered
        extra = covered - files
        self.assertFalse(
            missing,
            f'new .CAP file(s) not classified: {sorted(missing)}',
        )
        self.assertFalse(
            extra,
            f'classified file(s) no longer on disk: {sorted(extra)}',
        )

    def test_good_and_bad_are_disjoint(self):
        self.assertFalse(_KNOWN_GOOD & _KNOWN_BAD)


class CapCorpusGoodCompilesTest(unittest.TestCase):
    """Every ``_KNOWN_GOOD`` file compiles *and* disassembles cleanly."""

    @classmethod
    def setUpClass(cls):
        cls.syntax = load_syntax(SYNTAX_DAT)
        cls.newsyn = load_newsyn(NEWSYN_DAT)
        cls.disasm = PcodeDisassembler(cls.newsyn)

    def test_known_good_compile_and_vm_legal(self):
        failures = []
        for name in sorted(_KNOWN_GOOD):
            path = os.path.join(CAP_DIR, name)
            try:
                pcode = _compile_file(path, self.syntax)
            except (CCLSyntaxError, CCLSymbolError, CCLCompileError) as exc:
                failures.append(f'{name}: {type(exc).__name__}: {exc}')
                continue
            # Non-empty — an empty p-code buffer means something
            # dropped on the floor. Even 4-byte library snippets
            # have at least one opcode.
            if not pcode:
                failures.append(f'{name}: produced empty p-code')
                continue
            # Disassemble the entire buffer and look for the
            # "#ILLEGAL OPCODE" sentinel the decoder emits for
            # bytes outside 0x00..0x6B.
            text = ' '.join(
                line for _, line in self.disasm.disassemble_all(pcode)
            )
            if '#ILLEGAL' in text.upper():
                failures.append(
                    f'{name}: disassembler flagged illegal opcode: {text!r}'
                )
        self.assertFalse(
            failures,
            'known-good CCL files regressed:\n  ' + '\n  '.join(failures),
        )


class CapCorpusBadStillFailsTest(unittest.TestCase):
    """Pin the deferred files so we notice when one starts compiling.

    If a file moves from _KNOWN_BAD to passing, this test fires and
    tells the human to reclassify it. We deliberately *don't* fail
    the suite when the compiler error message changes — only when
    the file unexpectedly compiles, because that's the only signal
    worth waking up for.
    """

    @classmethod
    def setUpClass(cls):
        cls.syntax = load_syntax(SYNTAX_DAT)

    def test_known_bad_still_fail(self):
        unexpected_success = []
        for name in sorted(_KNOWN_BAD):
            path = os.path.join(CAP_DIR, name)
            try:
                _compile_file(path, self.syntax)
            except (CCLSyntaxError, CCLSymbolError, CCLCompileError):
                # Expected — still blocked on the grammar gap.
                continue
            unexpected_success.append(name)
        self.assertFalse(
            unexpected_success,
            'files moved off the known-bad list — please promote them '
            f'to _KNOWN_GOOD: {unexpected_success}',
        )


if __name__ == '__main__':
    unittest.main()
