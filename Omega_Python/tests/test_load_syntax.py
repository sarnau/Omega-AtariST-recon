"""SYNTAX.DAT parse-table loader regression tests.

Pins the shape the CCL compiler's state machine will consume so any
future change to :func:`omega_sim.data.file_readers.load_syntax` that
silently drops or reorders bytes is caught here rather than surfacing
as a mysterious "cannot parse MOVE TANK" failure in the compiler.

The values below were read from the real game disk's SYNTAX.DAT. We
deliberately pin raw hex bytes for a handful of known states instead
of re-deriving them from structural rules — the file has no magic
number, so a corrupted copy would otherwise round-trip through the
loader invisibly.
"""

import os
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import SyntaxTable, load_syntax  # noqa: E402


DISK = os.path.join(_REPO, 'disk')
SYNTAX_PATH = os.path.join(DISK, 'SYNTAX.DAT')


class LoadSyntaxTest(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.table = load_syntax(SYNTAX_PATH)

    def test_file_size_matches_constant(self):
        self.assertEqual(len(self.table.raw), SyntaxTable.SIZE)
        self.assertEqual(SyntaxTable.SIZE, 0x554)  # 1364

    def test_state_count(self):
        """The offset table is 0x19C bytes of big-endian shorts."""
        self.assertEqual(len(self.table), 206)
        self.assertEqual(len(self.table.states), SyntaxTable.STATE_COUNT)

    def test_slices_cover_data_table_exactly(self):
        """No byte of the 952-byte data table is dropped or double-counted."""
        total = sum(len(s) for s in self.table.states)
        self.assertEqual(total, SyntaxTable.DATA_TABLE_SIZE)

    def test_state_0_starts_at_offset_0(self):
        """State 0 is the parser entry point; it must begin at byte 0."""
        # First 8 bytes of the file, copied from a real xxd of the
        # game disk's SYNTAX.DAT. If these drift, the loader has shifted.
        self.assertTrue(
            self.table[0].startswith(
                bytes.fromhex('0b01689a4b0e3b08')
            ),
            f'state 0 prefix mismatch: {self.table[0][:8].hex()}'
        )

    def test_last_state_is_single_byte_terminator(self):
        """State 205 is a single 0x00 byte in the real file.

        The reference parser (``Scripts/SYNTAX_DAT_reader.py``) has a
        special branch for "offset + 1 == len(entry)" which fires on
        this last state — meaning the original game's parser treats a
        lone byte as an accept/terminator marker rather than a
        (token, arg) pair. Pinning the length here makes sure we keep
        that edge case visible to the compiler.
        """
        self.assertEqual(len(self.table[205]), 1)
        self.assertEqual(self.table[205], b'\x00')

    def test_state_indexing_via_subscript(self):
        """``table[i]`` is a convenience wrapper for ``table.states[i]``."""
        for i in (0, 1, 100, 205):
            self.assertIs(self.table[i], self.table.states[i])

    def test_known_emit_states(self):
        """States 2 and 3 each begin with a p-code emit marker (0xEE).

        Confirmed via the reference script's output on the same file —
        lots of short states have the shape ``EE <opcode> FA <tok>
        <arg>...`` where 0xEE signals "emit this byte into the p-code
        stream" and 0xFA signals "the next CCL token must be the one
        at index <tok>". If these invariants change, our assumptions
        about what 0xEE means shift underneath the compiler.
        """
        self.assertEqual(self.table[2][0], 0xEE)
        self.assertEqual(self.table[3][0], 0xEE)

    def test_rejects_truncated_file(self):
        """A short file must raise instead of returning bogus slices."""
        import tempfile
        with tempfile.NamedTemporaryFile(
                suffix='.dat', delete=False) as f:
            f.write(self.table.raw[:100])  # truncate
            path = f.name
        try:
            with self.assertRaises(ValueError) as cm:
                load_syntax(path)
            self.assertIn('wrong size', str(cm.exception))
        finally:
            os.unlink(path)


if __name__ == '__main__':
    unittest.main()
