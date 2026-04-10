"""Byte-for-byte round-trip of the shipped ``.TN`` corpus.

This is the strongest regression anchor the CCL compiler has: every
authorized cybertank Origin shipped with OMEGA in 1989 is disassembled
back to CCL source, fed through the full four-stage pipeline
(tokenize → symbols → compiler → raw p-code), and the resulting bytes
are compared to the original file byte-for-byte.

If the compiler ever drops an operand, mis-orders a buffer flush,
miscounts a label offset, or picks the wrong class-dispatch branch,
*at least one* of the shipped tanks will diff. And because these
files are the 1989 ground truth, any diff is a real compiler bug,
not a matter of opinion about formatting.

Why trim trailing 0x00 bytes before comparing? The ``.TN`` file
format allocates a fixed region for p-code starting at offset 0x80
and running to end-of-file; if a program's bytecode is shorter than
that region, the slack is left as zeros. ``load_tank`` returns the
entire region as ``pcode``, so every shipped tank ends in four
(sometimes more) literal ``00`` bytes that aren't part of the
program. The disassembler happens to decode 0x00 as "RESUME" because
opcode 0x00 shares a token template with opcode 0x33, which would
make the round-trip spuriously emit trailing RESUMEs and defeat the
whole point of the comparison. Trimming trailing zeros is the
semantically correct answer — the program ends at the last non-zero
byte, and the trailer is file-level padding. The round-trip asserts
on the trimmed prefix; the 4-byte tail is orthogonal and covered
separately by the ``.TN`` writer tests.

How the disasm → source normalization works:

* The disassembler emits one line per instruction prefixed with
  ``L####:`` (the four-hex-digit offset). We strip that prefix to
  get the indented statement text the CCL tokenizer expects.
* Any ``L####`` token that appears *inside* a statement (branch
  targets, GOSUB targets, THEN-labels) marks that offset as a
  referenced label — we emit a column-0 ``L####`` line at that
  offset so the symbol collector creates the label definition.
* Offset 0 is always emitted as a label even if nothing references
  it, because the CCL CLI refuses to compile a source without an
  entry label.

The five tanks with non-trivial body shapes (OGRE, PANDA, EIDOLON,
INTREPID, MIRAGE) cover every opcode family the walker has ever
had to deal with; BUSTER and DUCKY add asymmetric subroutine
layouts; DINKY is the smallest body and catches short-prologue
regressions. Together they stress every branch the ``.CAP`` corpus
already exercises *plus* the long-reach label targets that only
appear in full programs.
"""

import os
import re
import sys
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
from omega_sim.tools.ccl.tokenizer import tokenize  # noqa: E402
from omega_sim.tools.disasm import PcodeDisassembler  # noqa: E402


DISK_DIR = os.path.join(_REPO, 'disk')
SYNTAX_DAT = os.path.join(DISK_DIR, 'SYNTAX.DAT')
NEWSYN_DAT = os.path.join(DISK_DIR, 'NEW_SYN.DAT')

# Every shipped cybertank. If Origin ever ships a new .TN in an
# update (or we reverse-engineer one out of the tournament disks),
# add it here — the roundtrip is cheap (~20 ms per tank) and the
# regression value scales linearly with corpus size.
SHIPPED_TANKS = (
    'OGRE',
    'PANDA',
    'BUSTER',
    'DINKY',
    'EIDOLON',
    'DUCKY',
    'INTREPID',
    'MIRAGE',
)

# Pattern that matches the disassembler's label references inside
# statement text. Four lowercase hex digits after a capital ``L``,
# never anywhere else — this is the format the disasm writes.
_LABEL_REF_RE = re.compile(r'\bL[0-9a-f]{4}\b')


def _trim_trailing_zeros(pcode: bytes) -> bytes:
    """Strip the ``.TN`` file-level zero padding from a pcode buffer."""
    end = len(pcode)
    while end > 0 and pcode[end - 1] == 0x00:
        end -= 1
    return pcode[:end]


def _disasm_to_ccl_source(pcode: bytes, disasm: PcodeDisassembler) -> str:
    """Convert a p-code buffer into CCL source via the disassembler.

    Two passes: first collect every referenced label offset so we
    know which lines need a column-0 label definition; then emit the
    statement lines (with label definitions slotted in at their
    offsets) as a single newline-terminated source string.
    """
    entries = list(disasm.disassemble_all(pcode))

    referenced: set = set()
    for _, line in entries:
        # Everything after the first colon is the statement text —
        # the prefix ``L####:`` is noise we don't want to scan for
        # branch targets.
        stmt = line.split(':', 1)[1] if ':' in line else line
        for match in _LABEL_REF_RE.findall(stmt):
            referenced.add(match)

    # Offset 0 always becomes an entry label so the CCL CLI / symbol
    # collector is happy even if nothing branches to it.
    out_lines = []
    for off, line in entries:
        label = f'L{off:04x}'
        if label in referenced or off == 0:
            out_lines.append(label)
        stmt = line.split(':', 1)[1] if ':' in line else line
        out_lines.append(stmt.rstrip())

    return '\n'.join(out_lines) + '\n'


class TnCorpusRoundTripTest(unittest.TestCase):
    """Disassemble each shipped .TN and recompile it back to the same bytes."""

    @classmethod
    def setUpClass(cls):
        cls.syntax = load_syntax(SYNTAX_DAT)
        cls.newsyn = load_newsyn(NEWSYN_DAT)
        cls.disasm = PcodeDisassembler(cls.newsyn)

    def _roundtrip(self, name: str) -> None:
        path = os.path.join(DISK_DIR, f'{name}.TN')
        tank = load_tank(path)
        original = _trim_trailing_zeros(tank.pcode)

        source = _disasm_to_ccl_source(original, self.disasm)
        tokens = tokenize(source)
        symbols = collect_symbols(tokens)
        recompiled = CCLCompiler(self.syntax, symbols).compile(tokens)

        # We care about byte-for-byte equality. If this ever
        # regresses, the diff usually localizes to a handful of
        # bytes, so include the first-difference offset and a
        # small hex context window in the assertion message.
        if recompiled != original:
            first_diff = None
            for i in range(min(len(original), len(recompiled))):
                if original[i] != recompiled[i]:
                    first_diff = i
                    break
            if first_diff is None:
                # Same prefix, differing lengths.
                first_diff = min(len(original), len(recompiled))
            lo = max(0, first_diff - 4)
            hi = first_diff + 8
            self.fail(
                f'{name}.TN roundtrip diff:\n'
                f'  orig len={len(original)} new len={len(recompiled)}\n'
                f'  first diff at 0x{first_diff:04x}\n'
                f'  orig[{lo:04x}:{hi:04x}]={original[lo:hi].hex()}\n'
                f'  new [{lo:04x}:{hi:04x}]={recompiled[lo:hi].hex()}'
            )

    def test_ogre_roundtrips(self):
        self._roundtrip('OGRE')

    def test_panda_roundtrips(self):
        self._roundtrip('PANDA')

    def test_buster_roundtrips(self):
        self._roundtrip('BUSTER')

    def test_dinky_roundtrips(self):
        self._roundtrip('DINKY')

    def test_eidolon_roundtrips(self):
        self._roundtrip('EIDOLON')

    def test_ducky_roundtrips(self):
        self._roundtrip('DUCKY')

    def test_intrepid_roundtrips(self):
        self._roundtrip('INTREPID')

    def test_mirage_roundtrips(self):
        self._roundtrip('MIRAGE')

    def test_corpus_is_exhaustive(self):
        """Catch a new .TN dropped into ``disk/`` that isn't in the list."""
        on_disk = sorted(
            os.path.splitext(f)[0]
            for f in os.listdir(DISK_DIR)
            if f.endswith('.TN')
        )
        listed = sorted(SHIPPED_TANKS)
        self.assertEqual(
            on_disk, listed,
            'SHIPPED_TANKS is out of sync with disk/*.TN — please '
            'update the tuple and add a test_<name>_roundtrips method.'
        )


if __name__ == '__main__':
    unittest.main()
