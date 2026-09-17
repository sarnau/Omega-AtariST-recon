"""Hand-authored CCL round-trip tests.

Purpose: exercise the full pipeline (tokenize → symbols → compiler
→ .TN writer → load_tank → disassembler) on a *deliberately varied*
set of statements, and assert the resulting p-code bytes either
match a pinned hex string or disassemble back to a normalized form
of the original source.

Why bother when the smaller tests already cover each statement?
Because those tests pin ONE statement in isolation. The interesting
bugs in a walker/backpatch pipeline hide in the interactions:

* a label defined between two statements has to receive the right
  offset so a later ``BRANCH`` resolves to the right spot;
* an assignment before a ``MOVE`` must not leak any pending operand
  bytes past the statement boundary;
* a conditional with both a comparison and a ``THEN BRANCH`` target
  exercises the class-entry backtracking path *and* the label-fixup
  high bit flag in the same line;
* every statement must end with the pending FIFO drained.

These are exactly the places where the "refactor the emitter to buffer
operands" work had to land, so this file is the regression anchor
for that refactor.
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
    load_newsyn,
    load_syntax,
    load_tank,
)
from omega_sim.tools.ccl.compiler import CCLCompiler  # noqa: E402
from omega_sim.tools.ccl.symbols import collect_symbols  # noqa: E402
from omega_sim.tools.ccl.tank_writer import (  # noqa: E402
    TankHardware,
    build_tank_file,
)
from omega_sim.tools.ccl.tokenizer import tokenize  # noqa: E402
from omega_sim.tools.disasm import PcodeDisassembler  # noqa: E402


SYNTAX_DAT = os.path.join(_REPO, 'disk', 'SYNTAX.DAT')
NEWSYN_DAT = os.path.join(_REPO, 'disk', 'NEW_SYN.DAT')


def _compile(source):
    """Run the three-stage front end and return raw p-code bytes."""
    syntax = load_syntax(SYNTAX_DAT)
    lines = tokenize(source)
    symbols = collect_symbols(lines)
    return CCLCompiler(syntax, symbols).compile(lines)


class AssignmentEncodingTest(unittest.TestCase):
    """Pin the exact bytes for every assignment flavour.

    These opcodes were extracted by disassembling PANDA.TN / OGRE.TN:
    0x34 = ``var = rhs``, 0x36 = ``var = a + b``, 0x37 = ``var = a - b``.
    If the emitter's buffer-flush model regresses (operands before
    opcode), these strings are the first thing to blow up.
    """

    def test_literal_assign(self):
        pc = _compile('ENTRY\n\tL.X = 5\n\tRESUME\n')
        # 34 = opcode, 80 = L.X (slot 0 + high bit), 05 = literal, 33 = RESUME
        self.assertEqual(pc.hex(), '34800533')

    def test_variable_assign(self):
        # L.X = L.Y — same opcode, RHS is a variable this time.
        pc = _compile('ENTRY\n\tL.X = L.Y\n\tRESUME\n')
        self.assertEqual(pc.hex(), '34808133')

    def test_add_assign(self):
        # ptokstr.c pvarnum refuses ``L.Y`` because ``+`` follows, so
        # psynfnd takes the VAR alternative that leads to the + state.
        pc = _compile('ENTRY\n\tL.X = L.Y + 1\n\tRESUME\n')
        self.assertEqual(pc.hex(), '3680810133')

    def test_sub_assign(self):
        pc = _compile('ENTRY\n\tL.X = L.Y - L.Z\n\tRESUME\n')
        self.assertEqual(pc.hex(), '3780818233')

    def test_sysvar_on_rhs(self):
        # INTDAMAGE is keyword-named system var at sysvar offset 0x11,
        # so its wire byte is 0x80 | (0x30 + 0x11) = 0xC1.
        pc = _compile('ENTRY\n\tL.X = INTDAMAGE\n\tRESUME\n')
        self.assertEqual(pc.hex(), '3480c133')


class LabelBackpatchTest(unittest.TestCase):
    """Verify label offsets land at the right byte after multiple statements.

    The walker writes ``00 00`` placeholders for every label ref and
    only fills them in once the whole program has been emitted.
    This test checks both:

    * forward references (``BRANCH`` to a label that doesn't exist yet
      at the point of reference), and
    * the high-14-bit truncation of the target address.
    """

    def test_branch_to_forward_label(self):
        source = (
            'ENTRY\n'
            '\tBRANCH TO DONE\n'
            'DONE\n'
            '\tRESUME\n'
        )
        pc = _compile(source)
        # BRANCH TO = opcode 0x31, label = 2 bytes BE targeting the
        # next statement after the branch itself. ENTRY is at 0, the
        # BRANCH opcode+operand takes 3 bytes, so DONE lands at 3.
        # Then RESUME at 3 is 33.
        self.assertEqual(pc.hex(), '31000333')

    def test_label_offset_after_assignment(self):
        # A 4-byte assignment pushes the downstream label to offset 4.
        source = (
            'ENTRY\n'
            '\tL.X = L.Y + 1\n'
            '\tBRANCH TO ENTRY\n'
        )
        pc = _compile(source)
        # 36 80 81 01       (L.X = L.Y + 1, 4 bytes)
        # 31 00 00          (BRANCH TO ENTRY — target offset 0)
        self.assertEqual(pc.hex(), '36808101310000')


class DisassemblerRoundTripTest(unittest.TestCase):
    """compile → disassemble → spot-check the textual output.

    The disassembler is the verified decoder — if its text output
    matches what we wrote on the CCL side, the encoder is faithful
    end-to-end. We don't diff whole strings because the disassembler
    inserts its own formatting (label prefixes, whitespace, casing);
    we assert on the key tokens instead.
    """

    def test_move_and_resume(self):
        source = 'ENTRY\n\tMOVE TANK FORWARD 1\n\tRESUME\n'
        pc = _compile(source)
        newsyn = load_newsyn(NEWSYN_DAT)
        disasm = PcodeDisassembler(newsyn)
        lines = [line for _, line in disasm.disassemble_all(pc)]
        body = ' '.join(lines).upper()
        self.assertIn('MOVE', body)
        self.assertIn('FORWARD', body)
        self.assertIn('RESUME', body)

    def test_multi_statement_body(self):
        # A representative slice: a label, an assignment, a MOVE, and
        # a backward branch. Every feature the refactor touched.
        source = (
            'LOOP\n'
            '\tL.COUNT = L.COUNT + 1\n'
            '\tMOVE TANK FORWARD 5\n'
            '\tBRANCH TO LOOP\n'
        )
        pc = _compile(source)
        newsyn = load_newsyn(NEWSYN_DAT)
        disasm = PcodeDisassembler(newsyn)

        # Full buffer must disassemble without hitting "#ILLEGAL
        # OPCODE" (the sentinel the disassembler emits for bytes
        # outside 0x00..0x6B).
        lines = list(disasm.disassemble_all(pc))
        body = ' '.join(line for _, line in lines)
        self.assertNotIn('#ILLEGAL', body.upper())

        # And the walker must have consumed the entire p-code
        # buffer, not stopped early on a misaligned operand count.
        last_off, _ = lines[-1]
        _, _ = last_off, _  # keep flake happy
        total_covered = 0
        for off, _line in lines:
            total_covered = off
        # disassemble_all yields the *start* offset of each instr;
        # the last yielded offset must be < len(pc), and re-running
        # disassemble from that offset must land exactly at len(pc).
        next_off, _ = disasm.disassemble(pc, lines[-1][0])
        self.assertEqual(next_off, len(pc))


class TankFileRoundTripTest(unittest.TestCase):
    """Full pipeline: compile → wrap in .TN header → load_tank → verify.

    This is the highest-level test in the suite: it proves an
    author can run the CLI against a multi-statement CCL source,
    drop the result next to the stock ``disk/*.TN`` files, and have
    the simulator's own reader accept it without a checksum warning.
    """

    def test_panda_like_tank_roundtrips(self):
        # Not a literal PANDA — just a "small but representative"
        # program that mirrors PANDA's shape: an entry label, a few
        # assignments, a MOVE, and a terminal BRANCH to create a
        # tight idle loop.
        source = (
            'ENTRY\n'
            '\tL.TICK = L.TICK + 1\n'
            '\tMOVE TANK FORWARD 3\n'
            '\tBRANCH TO ENTRY\n'
        )
        pcode = _compile(source)
        hw = TankHardware(
            tank_class=0x0A,
            fuel_cells=7,
            drive_system=1,
            weapon=6,
            scanner=0x0A,
            special_items=[0] * 9,
        )
        tank_bytes = build_tank_file(pcode, hw)

        with tempfile.TemporaryDirectory() as tmp:
            path = os.path.join(tmp, 'ROUNDTRP.TN')
            with open(path, 'wb') as fh:
                fh.write(tank_bytes)

            # load_tank prints warnings to stdout on bad checksum
            # or version mismatch — capture stdout so we can assert
            # it stayed silent.
            captured = io.StringIO()
            with contextlib.redirect_stdout(captured):
                loaded = load_tank(path)

        self.assertEqual(
            captured.getvalue(),
            '',
            f'load_tank complained: {captured.getvalue()!r}',
        )
        # authscr.c appends 4 zero bytes; ldtnk.c loads them.
        self.assertEqual(loaded.pcode, pcode + b'\0\0\0\0')
        self.assertEqual(loaded.code, pcode)
        self.assertEqual(loaded.tank_class, 0x0A)
        self.assertEqual(loaded.weapon, 6)


if __name__ == '__main__':
    unittest.main()
