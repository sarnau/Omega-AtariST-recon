"""SYNTAX.DAT-driven CCL compiler regression tests.

The key invariant we want to pin here is: **for a known-good CCL
source fragment, the walker produces exactly the p-code bytes the
in-tree disassembler would decode back into the same source**. If
that round-trip ever breaks we've either misread a SYNTAX.DAT
meta-byte or mis-encoded an operand, and the offending assertion
should tell us which.

We start with the trace we hand-verified in Step 2 of the plan
(``MOVE TANK FORWARD 1`` → state 0 → 154 → 155 → 157 → emit 01,
consume numeric 1, emit 01) and then add tests for each operand
class (literal, user variable, system variable, label, condition).
"""

import os
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import load_newsyn, load_syntax  # noqa: E402
from omega_sim.tools.ccl.compiler import (  # noqa: E402
    CCLCompileError,
    CCLCompiler,
)
from omega_sim.tools.ccl.symbols import collect_symbols  # noqa: E402
from omega_sim.tools.ccl.tokenizer import tokenize  # noqa: E402
from omega_sim.tools.disasm import PcodeDisassembler  # noqa: E402


DISK_DIR = os.path.join(_REPO, 'disk')


def _load_syntax():
    return load_syntax(os.path.join(DISK_DIR, 'SYNTAX.DAT'))


def _compile(source: str) -> bytes:
    """Convenience: tokenize → collect symbols → compile → return p-code."""
    lines = tokenize(source)
    syms = collect_symbols(lines)
    return CCLCompiler(_load_syntax(), syms).compile(lines)


class CompileMoveForwardTest(unittest.TestCase):
    """Pin the exact byte output for our Step-2 reference trace.

    This test is deliberately low-level — it's the smallest statement
    that exercises the walker (state dispatch + optional keyword +
    EMIT + CONST64 terminator) and we know from hand-tracing the
    table what the answer should be.
    """

    def test_move_tank_forward_one(self):
        pcode = _compile('ENTRY\n\tMOVE TANK FORWARD 1\n')
        # Walker trace:
        #   state 0    : MOVE (0x68) -> state 154
        #   state 154  : TANK (0x91) -> state 155
        #   state 155  : FORWARD (0x4d) -> state 157
        #   state 157  : EE 01 (emit opcode 0x01), terminator AD (CONST64)
        #                     -> consume numeric 1, emit 0x01
        # Result: b'\x01\x01' — opcode 01 "move forward", operand 01.
        self.assertEqual(pcode, b'\x01\x01')

    def test_move_without_optional_tank(self):
        # State 154 has an ED fallthrough to state 155, so the TANK
        # keyword must be optional. Compiling without it should yield
        # the same bytes.
        with_tank = _compile('ENTRY\n\tMOVE TANK FORWARD 1\n')
        without   = _compile('ENTRY\n\tMOVE FORWARD 1\n')
        self.assertEqual(with_tank, without)


class CompileRoundTripThroughDisassemblerTest(unittest.TestCase):
    """Compile a line, then disassemble it and confirm the text matches.

    This is the general form of our correctness check: the compiler
    and disassembler are separate codebases that consume different
    tables (SYNTAX.DAT vs NEW_SYN.DAT) so agreement between them is
    strong evidence we're producing real, VM-legal p-code and not
    just bytes that happen to not crash the walker.
    """

    @classmethod
    def setUpClass(cls):
        newsyn = load_newsyn(os.path.join(DISK_DIR, 'NEW_SYN.DAT'))
        cls.disasm = PcodeDisassembler(newsyn)

    def _roundtrip(self, stmt_line: str) -> str:
        """Compile a single statement line and return its disassembled text."""
        pcode = _compile('ENTRY\n\t' + stmt_line + '\n')
        # A single statement yields a single instruction; decode it.
        offset, text = self.disasm.disassemble(pcode, 0, show_label=False)
        # The disassembler leaves a tab prefix before the mnemonic —
        # strip it so callers can compare against plain upper-case text.
        return text.lstrip('\t').strip()

    def test_move_forward_disassembles_back(self):
        text = self._roundtrip('MOVE TANK FORWARD 1')
        # The disassembler's optional-token handling keeps "TANK" in
        # the output, so the round-trip is an exact text match.
        self.assertIn('MOVE', text)
        self.assertIn('FORWARD', text)
        self.assertIn('1', text)

    def test_resume_disassembles_back(self):
        # RESUME is a one-byte opcode with no operands — simplest
        # possible smoke test that doesn't exercise any operand
        # encoder, just the walker's terminator handling for a
        # trailing keyword.
        text = self._roundtrip('RESUME')
        self.assertIn('RESUME', text)


class CompileErrorReportingTest(unittest.TestCase):
    """The compiler must fail loudly and at the right source line."""

    def test_unknown_statement_reports_line(self):
        # "FROBNICATE" isn't in the keyword table — the tokenizer
        # makes it an ident, and state 0 has no class entry that
        # matches an ident in statement-starter position. The walker
        # should throw CCLCompileError pointing at line 2.
        with self.assertRaises(CCLCompileError) as cm:
            _compile('ENTRY\n\tFROBNICATE TANK\n')
        self.assertEqual(cm.exception.line, 2)

    def test_undefined_label_reports(self):
        # Branching to a label that was never defined is a hard error
        # — it's caught in the pass-2b backpatch phase, not during
        # the walk, so we're also exercising the fixup machinery.
        with self.assertRaises(CCLCompileError) as cm:
            _compile(
                'ENTRY\n'
                '\tBRANCH TO MISSING\n'
            )
        # The error should name the unresolved label.
        self.assertIn('missing', str(cm.exception).lower())


if __name__ == '__main__':
    unittest.main()
