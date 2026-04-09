"""Pass-1 symbol-collector regression tests.

Pins the classification rules that ``collect_symbols`` has to obey
before we let the pass-2 compiler touch anything:

* The first :class:`LabelLine` in source order is the capability's
  entry point. Downstream the ``.TN`` writer stamps its name into
  the file header, so getting this wrong silently misnames the
  output file.
* Duplicate label definitions are a hard error (the original
  compiler has no facility for symbol shadowing).
* Variable slots are allocated in first-mention order. We pin this
  explicitly because the original compiler embeds slot indices
  directly into p-code at 0xB0/0xB1/0xB2 class markers — any slot
  renumbering would break byte-for-byte compatibility.
* An identifier that *matches* a known label is treated as a label
  reference, not a variable — so we never accidentally allocate a
  phantom variable slot for ``BL.SCAN`` just because it appears in
  ``BRANCH TO BL.SCAN``.

The BEELINEH.CAP end-to-end test pins the exact (label, variable)
partition for the richest shipped sample. If the tokenizer or the
classifier drifts, this test snaps.
"""

import os
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.tools.ccl.symbols import (  # noqa: E402
    CCLSymbolError,
    collect_symbols,
)
from omega_sim.tools.ccl.tokenizer import tokenize  # noqa: E402


USER_DIR = os.path.join(_REPO, 'disk', 'USER')


class SymbolCollectorBasicsTest(unittest.TestCase):

    def test_first_label_is_entry(self):
        src = 'FOO\nBAR\n\tMOVE TANK FORWARD 1\n'
        table = collect_symbols(tokenize(src))
        self.assertIsNotNone(table.entry_label)
        self.assertEqual(table.entry_label.name, 'FOO')
        self.assertTrue(table.labels['foo'].is_entry)
        self.assertFalse(table.labels['bar'].is_entry)

    def test_label_case_insensitive_keyed(self):
        src = 'Foo\n\tBRANCH TO foo\n'
        table = collect_symbols(tokenize(src))
        # Single label definition, no phantom variable for "foo" in
        # the branch target.
        self.assertEqual(len(table.labels), 1)
        self.assertEqual(len(table.variables), 0)

    def test_duplicate_label_raises(self):
        src = 'FOO\nBAR\nFOO\n'
        with self.assertRaises(CCLSymbolError) as cm:
            collect_symbols(tokenize(src))
        # The error should point at the *second* definition.
        self.assertEqual(cm.exception.line, 3)

    def test_variable_slots_allocated_in_first_mention_order(self):
        src = (
            'ENTRY\n'
            '\tL.FIRST? = 0\n'
            '\tL.SECOND = 5\n'
            '\tL.FIRST? = 1\n'      # re-mention, no new slot
            '\tL.THIRD = L.SECOND\n'
        )
        table = collect_symbols(tokenize(src))
        self.assertEqual(
            table.variable_names(),
            ['L.FIRST?', 'L.SECOND', 'L.THIRD'],
        )
        self.assertEqual(table.variables['l.first?'].slot, 0)
        self.assertEqual(table.variables['l.second'].slot, 1)
        self.assertEqual(table.variables['l.third'].slot, 2)

    def test_label_reference_is_not_a_variable(self):
        src = (
            'ENTRY\n'
            '\tBRANCH TO TARGET\n'   # forward reference
            'TARGET\n'
            '\tRESUME\n'
        )
        table = collect_symbols(tokenize(src))
        self.assertEqual(
            sorted(table.labels.keys()), ['entry', 'target']
        )
        self.assertEqual(table.variables, {})

    def test_offset_is_none_before_pass_two(self):
        # Pass 1 must NOT guess at label offsets — they're only known
        # once the compiler has laid out p-code. Leaving them at None
        # means an accidental early read blows up loudly.
        src = 'ENTRY\n\tRESUME\n'
        table = collect_symbols(tokenize(src))
        self.assertIsNone(table.labels['entry'].offset)


class SymbolCollectorBeelineTest(unittest.TestCase):
    """End-to-end pass-1 classification against real BEELINEH.CAP.

    Pins the exact label/variable partition. If anyone ever adds a
    new identifier type to the tokenizer this test will snap and
    force them to explicitly decide how it should be classified.
    """

    @classmethod
    def setUpClass(cls):
        path = os.path.join(USER_DIR, 'BEELINEH.CAP')
        with open(path, 'r') as fh:
            source = fh.read()
        cls.table = collect_symbols(tokenize(source))

    def test_entry_label_is_beeline(self):
        self.assertEqual(self.table.entry_label.name, 'BEELINE')

    def test_label_set(self):
        expected = {
            'BEELINE', 'BL.SCAN', 'BL.NOABORT', 'BL.WATER',
            'BL.MOVE', 'BL.RANGE', 'BL.LOST', 'BL.DAMAGE',
            'BL.RESUME',
        }
        self.assertEqual(
            {s.name for s in self.table.labels.values()}, expected
        )

    def test_variable_set(self):
        # BEELINEH.CAP's user variables, in first-mention order.
        # L.DAMAGE? appears on line 5, L.ENEMYLOST? on 6, L.INRANGE?
        # on 7, L.INTDMG on 8. L.ABORT first appears in the IF on
        # line 14. L.WATER first appears on line 34.
        expected_order = [
            'L.DAMAGE?', 'L.ENEMYLOST?', 'L.INRANGE?',
            'L.INTDMG', 'L.ABORT', 'L.WATER',
        ]
        self.assertEqual(self.table.variable_names(), expected_order)

    def test_no_label_appears_as_variable(self):
        label_keys = set(self.table.labels.keys())
        var_keys = set(self.table.variables.keys())
        self.assertEqual(label_keys & var_keys, set())


class SymbolCollectorAllCapFilesTest(unittest.TestCase):
    """Smoke-test pass 1 against every shipped .CAP file.

    We're only asserting that collection doesn't crash. A ``.CAP``
    file is allowed to have *zero* labels — several shipped files
    (``IGNOREDA.CAP``, ``IGNOREWA.CAP``, ``CLEAROBS.CAP`` …) are
    library snippets meant to be inlined from another capability
    and consist entirely of statement lines. Enforcing "must have
    an entry label" is the CLI's job when it's asked to emit a
    standalone ``.TN`` file, not pass-1's.
    """

    def test_every_cap_collects(self):
        import glob
        paths = sorted(glob.glob(os.path.join(USER_DIR, '*.CAP')))
        self.assertGreater(len(paths), 0)
        for path in paths:
            with self.subTest(cap=os.path.basename(path)):
                with open(path, 'r') as fh:
                    src = fh.read()
                # Should not raise.
                collect_symbols(tokenize(src))


if __name__ == '__main__':
    unittest.main()
