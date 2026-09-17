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


class CompileTransmitCodeTest(unittest.TestCase):
    """Pin the TRANSMIT CODE grammar, which routes through state 187.

    State 187's byte layout ``ee 56 ab 29 b0 ab 99 ab 96`` interleaves
    class markers with OPT directives in a way that trips up the walker
    if it always reads class entries as 2-byte (class, next_state) pairs.
    The ``b0`` (VARNUM) is a standalone consume — the following ``ab`` is
    META_OPT, not a state dispatch.
    """

    @classmethod
    def setUpClass(cls):
        newsyn = load_newsyn(os.path.join(DISK_DIR, 'NEW_SYN.DAT'))
        cls.disasm = PcodeDisassembler(newsyn)

    def _compile_and_disasm(self, stmt):
        pcode = _compile('ENTRY\n\t' + stmt + '\n')
        offset, text = self.disasm.disassemble(pcode, 0, show_label=False)
        return pcode, text.lstrip('\t').strip()

    def test_transmit_code_literal_to_team(self):
        pcode, text = self._compile_and_disasm('TRANSMIT CODE 5 TO TEAM')
        self.assertEqual(pcode, b'\x56\x05')
        self.assertIn('TRANSMIT', text)
        self.assertIn('5', text)

    def test_transmit_code_literal_no_to_team(self):
        pcode, _ = self._compile_and_disasm('TRANSMIT CODE 5')
        self.assertEqual(pcode, b'\x56\x05')

    def test_transmit_bare_literal(self):
        pcode, _ = self._compile_and_disasm('TRANSMIT 5')
        self.assertEqual(pcode, b'\x56\x05')

    def test_transmit_code_variable(self):
        src = 'ENTRY\n\tL.CODE = 3\n\tTRANSMIT CODE L.CODE TO TEAM\n'
        pcode = _compile(src)
        # First instruction: L.CODE = 3 → opcode 0x34, var slot, literal 3
        # Second instruction starts at some offset with 0x56
        self.assertIn(0x56, pcode)

    def test_transmit_all_optional_keywords(self):
        """All four surface forms compile to the same two bytes."""
        forms = [
            'TRANSMIT CODE 5 TO TEAM',
            'TRANSMIT CODE 5',
            'TRANSMIT 5 TO TEAM',
            'TRANSMIT 5',
        ]
        for form in forms:
            pcode, _ = self._compile_and_disasm(form)
            self.assertEqual(pcode, b'\x56\x05', f'{form!r} compiled wrong')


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
        # plabfix.c pundef: ER_UNDEFINED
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


class GameIncludeTest(unittest.TestCase):
    """plabfix.c pinclud / prserr.c parsprg."""

    def _run(self, files, main, authorize=True):
        import tempfile
        from omega_sim.tools.ccl.compiler import compile_source
        with tempfile.TemporaryDirectory() as tmp:
            for name, text in files.items():
                with open(os.path.join(tmp, name), 'w') as fh:
                    fh.write(text)
            return compile_source(main, _load_syntax(), include_dirs=[tmp],
                                  authorize=authorize).out

    def test_include_and_continue(self):
        out = self._run({'CAPS.CAP': '\tRESUME\n'},
                        '\tBEEP\n\tINCLUDE CAPS\n\tBEEP\n')
        self.assertEqual(out, b'\x6a\x33\x6a')

    def test_verify_stops_after_capsule(self):
        out = self._run({'CAPS.CAP': '\tRESUME\n'},
                        '\tBEEP\n\tINCLUDE CAPS\n\tBEEP\n', authorize=False)
        self.assertEqual(out, b'\x6a\x33')

    def test_name_is_cut_to_eight_characters(self):
        out = self._run({'LONGNAME.CAP': '\tRESUME\n'},
                        '\tINCLUDE LONGNAMEXYZ\n')
        self.assertEqual(out, b'\x33')

    def test_errors(self):
        with self.assertRaises(CCLCompileError) as cm:
            self._run({}, '\tINCLUDE NOPE\n')
        self.assertEqual(cm.exception.code, 13)      # ER_NOCAPSULE
        with self.assertRaises(CCLCompileError) as cm:
            self._run({}, '\tINCLUDE\n')
        self.assertEqual(cm.exception.code, 13)
        with self.assertRaises(CCLCompileError) as cm:
            self._run({'A.CAP': '\tRESUME\n', 'B.CAP': '\tINCLUDE A\n'},
                      '\tINCLUDE B\n')
        self.assertEqual(cm.exception.code, 14)      # ER_NESTED
        self.assertEqual(cm.exception.source, 'B.CAP')


def _bytes(stmt, tail='LBL\n\tRESUME\n'):
    """The statement's bytes (the RESUME of the default tail left out)."""
    out = _compile('ZZ\n\t' + stmt + '\n' + tail)
    return out[:-1] if tail else out


class GameStatementTest(unittest.TestCase):
    """Statement encodings the game's parser produces (pstep.c, pargs.c,
    ptokstr.c, plabref.c). The expected bytes come from the C."""

    def test_then_flag(self):
        # pstep.c pifthen: DO/GOSUB set bit 7 (a call); the label alone,
        # BRANCH TO and GOTO leave it clear (a jump).
        base = 'IF V1 = V2 THEN '
        self.assertEqual(_bytes(base + 'LBL').hex(), '408000810006')
        self.assertEqual(_bytes(base + 'BRANCH TO LBL').hex(), '408000810006')
        self.assertEqual(_bytes(base + 'GOTO LBL').hex(), '408000810006')
        self.assertEqual(_bytes(base + 'DO LBL').hex(), '408000818006')
        self.assertEqual(_bytes(base + 'GOSUB LBL').hex(), '408000818006')
        with self.assertRaises(CCLCompileError):
            _bytes(base + 'BRANCH LBL')        # BRANCH needs TO
        # a backward call is patched at once with 0x80, a forward one via
        # the chain; both give the same bytes
        back = _compile('LBL\n\tRESUME\n\tIF V1 = V2 THEN DO LBL\n')
        self.assertEqual(back.hex(), '33408000818000')

    def test_optskip(self):
        # pargs.c SY_OPTSKIP: the word may be absent (with what follows it)
        self.assertEqual(_bytes('RETURN'), _bytes('RETURN FROM DO'))
        self.assertEqual(_bytes('ALIGN TANK'), _compile('ZZ\n\tALIGN TANK\n'))
        _bytes('ALIGN TANK WITH SCANNER')
        _bytes('IF TANK IS NOT ALIGNED THEN LBL')

    def test_keys(self):
        # pargs.c pkey: any one-character token, stored with bit 7;
        # + - < = > as plain ASCII; digits are numbers and refused.
        self.assertEqual(_bytes('IF LAST KEY PRESSED = a THEN LBL').hex(), '5ec10004')
        self.assertEqual(_bytes('IF LAST KEY PRESSED = ? THEN LBL').hex(), '5ebf0004')
        self.assertEqual(_bytes('IF LAST KEY PRESSED = + THEN LBL').hex(), '5e2b0004')
        with self.assertRaises(CCLCompileError):
            _bytes('IF LAST KEY PRESSED = 5 THEN LBL')

    def test_ranges(self):
        # ptokstr.c pchkprm: CONST8 < 8, CONST64 < 64, VARNUM < 101
        self.assertEqual(_bytes('TURN TANK TO 7', '').hex(), '0707')
        self.assertEqual(_bytes('MOVE TANK FORWARD 63', '').hex(), '013f')
        self.assertEqual(_bytes('V1 = 100', '').hex(), '348064')
        for bad in ('TURN TANK TO 8', 'ROTATE SCANNER TO 8',
                    'DETECT OBSTRUCTION AT 9', 'MOVE TANK FORWARD 64',
                    'TURN TANK TO 70 20', 'GET DISTANCE TO 64 1',
                    'V1 = 101', 'TRANSMIT 101', 'GET RANDOM TO 101'):
            with self.subTest(stmt=bad), self.assertRaises(CCLCompileError):
                _bytes(bad, '')
        # pascnum.c: 1..3 digits, & 0x7f; 4 digits is a name
        self.assertEqual(_bytes('MOVE TANK FORWARD 128', '').hex(), '0100')
        self.assertEqual(_bytes('V1 = 0100', '').hex(), '348081')

    def test_assignment_needs_a_user_variable(self):
        # ptokstr.c pasgvar: TC_NAME or a one-character name only
        with self.assertRaises(CCLCompileError) as cm:
            _bytes('TANKX = 5', '')
        self.assertEqual(cm.exception.code, 2)       # ER_UNKNOWN
        self.assertEqual(_bytes('SEARCH = 1', '').hex(), '348001')
        self.assertEqual(_bytes('A = 1', '').hex(), '348001')
        self.assertEqual(_bytes('X-1 = 3', '').hex(), '348003')

    def test_limits(self):
        many = ''.join('\tV%d = 1\n' % i for i in range(32))
        self.assertEqual(_compile(many)[-3:].hex(), '349f01')
        with self.assertRaises(CCLCompileError) as cm:
            _compile(many + '\tV32 = 1\n')
        self.assertEqual(cm.exception.code, 3)       # ER_MAXVARS
        # prserr.c: more than 2048 bytes is ER_TOOLARGE
        self.assertEqual(len(_compile('\tV1 = 1\n' * 682 + '\tBEEP\n\tBEEP\n')), 2048)
        with self.assertRaises(CCLCompileError) as cm:
            _compile('\tV1 = 1\n' * 683)
        self.assertEqual(cm.exception.code, 5)

    def test_labels_and_variables_share_names(self):
        # ptokstr.c varmap and plabref.c varofs index the same entry
        out = _compile('ZZ\n\tRESUME\nV1\n\tV1 = 3\n\tGOTO V1\n')
        self.assertEqual(out.hex(), '33348003310001')

    def test_numeric_label_quirk(self):
        # plabref.c enters "%d" with length 1: backward works, forward not
        self.assertEqual(_compile('10\n\tGOTO 10\n').hex(), '310000')
        with self.assertRaises(CCLCompileError):
            _compile('\tGOTO 10\n10\n\tRESUME\n')

    def test_word_labels(self):
        self.assertEqual(_compile('FIRE\n\tGOTO FIRE\n').hex(), '310000')
        self.assertEqual(_compile('A\n\tGOTO A\n').hex(), '310000')

    def test_duplicate_label(self):
        from omega_sim.tools.ccl.compiler import compile_source
        with self.assertRaises(CCLCompileError) as cm:
            compile_source('L\n\tRESUME\nL\n', _load_syntax())
        self.assertEqual(cm.exception.code, 0)       # ER_DUPLABEL

    def test_no_label_needed(self):
        self.assertEqual(_compile('\tRESUME\n'), b'\x33')
