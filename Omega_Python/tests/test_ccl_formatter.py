"""Tests for the canonical CCL formatter and its CLI wrapper.

The formatter (``omega_sim.tools.ccl.formatter.format_pcode``) takes
raw p-code, routes it through the disassembler, and rewrites the
output into the same shape a CCL author would hand-type: unreferenced
``L####`` noise stripped, referenced labels renamed to ``ENTRY`` /
``L1`` / ``L2`` / ..., and every branch token pointing at the new
names.

This file pins two properties:

1. **Round-trip soundness.** For every shipped ``.TN`` the formatter
   output recompiles back to the same bytes as the original (after
   trimming the file-level 0x00 pad). This is the strongest check we
   have — it proves the formatter's renaming never drops or corrupts
   a branch target, and it catches any future disasm / compiler drift
   that would otherwise silently desync the two sides.
2. **Cosmetic contract.** The formatter promises that:
   - offset 0 renders as the entry label (default ``ENTRY``),
   - exactly the referenced offsets get label lines,
   - referenced labels are numbered ``L1``, ``L2``, ... in walking
     order,
   - every referenced label appears both as a definition line and as
     the branch-target text (no dangling ``L00xx`` tokens left over).

The round-trip loop mirrors ``test_ccl_tn_roundtrip`` structurally so
any new ``.TN`` added to the corpus picks up both tests at once.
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
from omega_sim.tools.ccl.formatter import format_pcode  # noqa: E402
from omega_sim.tools.ccl.symbols import collect_symbols  # noqa: E402
from omega_sim.tools.ccl.tokenizer import tokenize  # noqa: E402
from omega_sim.tools.disasm import PcodeDisassembler  # noqa: E402


DISK_DIR = os.path.join(_REPO, 'disk')
SYNTAX_DAT = os.path.join(DISK_DIR, 'SYNTAX.DAT')
NEWSYN_DAT = os.path.join(DISK_DIR, 'NEW_SYN.DAT')

# Kept in lock-step with test_ccl_tn_roundtrip.SHIPPED_TANKS. If that
# list grows, the ``test_corpus_is_exhaustive`` check will remind us
# to update this tuple too.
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


def _trim_trailing_zeros(pcode: bytes) -> bytes:
    end = len(pcode)
    while end > 0 and pcode[end - 1] == 0x00:
        end -= 1
    return pcode[:end]


class FormatterRoundTripTest(unittest.TestCase):
    """Format each shipped ``.TN`` and recompile it back to the same bytes."""

    @classmethod
    def setUpClass(cls):
        cls.syntax = load_syntax(SYNTAX_DAT)
        cls.newsyn = load_newsyn(NEWSYN_DAT)
        cls.disasm = PcodeDisassembler(cls.newsyn)

    def _roundtrip(self, name: str) -> None:
        path = os.path.join(DISK_DIR, f'{name}.TN')
        tank = load_tank(path)
        original = _trim_trailing_zeros(tank.pcode)

        source = format_pcode(original, self.disasm)
        tokens = tokenize(source)
        symbols = collect_symbols(tokens)
        recompiled = CCLCompiler(self.syntax, symbols).compile(tokens)

        if recompiled != original:
            first_diff = None
            for i in range(min(len(original), len(recompiled))):
                if original[i] != recompiled[i]:
                    first_diff = i
                    break
            if first_diff is None:
                first_diff = min(len(original), len(recompiled))
            lo = max(0, first_diff - 4)
            hi = first_diff + 8
            self.fail(
                f'{name}.TN formatter roundtrip diff:\n'
                f'  orig len={len(original)} new len={len(recompiled)}\n'
                f'  first diff at 0x{first_diff:04x}\n'
                f'  orig[{lo:04x}:{hi:04x}]={original[lo:hi].hex()}\n'
                f'  new [{lo:04x}:{hi:04x}]={recompiled[lo:hi].hex()}'
            )

    def test_ogre(self):
        self._roundtrip('OGRE')

    def test_panda(self):
        self._roundtrip('PANDA')

    def test_buster(self):
        self._roundtrip('BUSTER')

    def test_dinky(self):
        self._roundtrip('DINKY')

    def test_eidolon(self):
        self._roundtrip('EIDOLON')

    def test_ducky(self):
        self._roundtrip('DUCKY')

    def test_intrepid(self):
        self._roundtrip('INTREPID')

    def test_mirage(self):
        self._roundtrip('MIRAGE')


class FormatterCosmeticsTest(unittest.TestCase):
    """Inspect formatter output directly, not just bytes-equal semantics."""

    @classmethod
    def setUpClass(cls):
        cls.newsyn = load_newsyn(NEWSYN_DAT)
        cls.disasm = PcodeDisassembler(cls.newsyn)

    def _format(self, name: str) -> str:
        path = os.path.join(DISK_DIR, f'{name}.TN')
        tank = load_tank(path)
        pcode = _trim_trailing_zeros(tank.pcode)
        return format_pcode(pcode, self.disasm)

    def test_entry_label_present(self):
        """The first non-blank line is the entry label at column 0."""
        source = self._format('DINKY')
        first = next(line for line in source.splitlines() if line.strip())
        self.assertEqual(first, 'ENTRY')

    def test_entry_label_configurable(self):
        """``entry_label=`` changes the offset-0 name and only that one."""
        path = os.path.join(DISK_DIR, 'DINKY.TN')
        pcode = _trim_trailing_zeros(load_tank(path).pcode)
        source = format_pcode(pcode, self.disasm, entry_label='START')
        first = next(line for line in source.splitlines() if line.strip())
        self.assertEqual(first, 'START')
        # The renamed entry label shouldn't break round-trip either.
        tokens = tokenize(source)
        symbols = collect_symbols(tokens)
        syntax = load_syntax(SYNTAX_DAT)
        recompiled = CCLCompiler(syntax, symbols).compile(tokens)
        self.assertEqual(recompiled, pcode)

    def test_no_unreferenced_loffset_labels(self):
        """No stray ``L####`` labels survive from the raw disasm output.

        The formatter's whole job is to strip offsets nothing branches
        to; any leftover four-hex-digit label means a rename lookup
        silently failed.
        """
        source = self._format('OGRE')
        label_re = re.compile(r'^L[0-9a-f]{4}$')
        for line in source.splitlines():
            self.assertFalse(
                label_re.match(line.strip()),
                f'unreferenced raw offset label survived: {line!r}',
            )

    def test_label_counter_is_dense(self):
        """Referenced labels are numbered L1, L2, ... with no gaps.

        The counter advances top-down in walking order, so the set of
        labels emitted for a program should equal {L1..Ln} for some n
        (plus the entry label). Gaps would mean we assigned a number
        but never emitted the matching line.
        """
        source = self._format('EIDOLON')
        labels = set()
        for line in source.splitlines():
            m = re.match(r'^(L\d+)$', line.strip())
            if m:
                labels.add(m.group(1))
        if not labels:
            return  # trivial program — nothing to check
        expected = {f'L{i}' for i in range(1, len(labels) + 1)}
        self.assertEqual(labels, expected)

    def test_every_branch_target_is_defined(self):
        """Every ``Ln`` token on the RHS has a matching column-0 definition."""
        source = self._format('PANDA')
        defined = set()
        referenced = set()
        ref_re = re.compile(r'\bL\d+\b')
        for line in source.splitlines():
            stripped = line.strip()
            if not stripped:
                continue
            if re.match(r'^L\d+$', stripped) or stripped == 'ENTRY':
                defined.add(stripped)
            else:
                referenced.update(ref_re.findall(stripped))
        # Entry is always defined; referenced set only cares about Ln
        # branch labels, which must be a subset of the defined ones.
        self.assertTrue(
            referenced.issubset(defined),
            f'undefined label references: {referenced - defined}',
        )


if __name__ == '__main__':
    unittest.main()
