"""Regression tests for the ``.TN`` file writer.

The one invariant that matters here: a file produced by
:func:`build_tank_file` must parse cleanly through
:func:`omega_sim.data.file_readers.load_tank` and come back with the
same p-code bytes we fed in, followed by the 4 zero bytes the game
appends (authscr.c). That exercises both halves of the
format — the header layout (hardware block, LE file size, checksum,
version, padding) and the p-code placement at 0x80 — against the
reader that every other part of the simulator already trusts.

We also pin the exact byte layout of a tiny known-good tank so that
an accidental offset shift in the writer shows up as a precise diff
rather than as a mysterious "load_tank says bad checksum" warning.
"""

import os
import sys
import tempfile
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import load_tank  # noqa: E402
from omega_sim.tools.ccl.tank_writer import (  # noqa: E402
    HEADER_SIZE,
    PAD,
    TankHardware,
    build_tank_file,
    check_credits,
    credits_for_clearance,
)


class BuildTankFileBasicsTest(unittest.TestCase):
    """authscr.c appends 4 zero bytes; prserr.c wrttnk writes the header."""

    def test_header_size_is_0x80_and_pad_appended(self):
        tank = build_tank_file(b'\x33', TankHardware())
        # 0x80 header + 1 byte of code + the game's 4 zero bytes.
        self.assertEqual(len(tank), HEADER_SIZE + 1 + 4)
        self.assertEqual(tank[-4:], PAD)

    def test_no_pad_on_request(self):
        tank = build_tank_file(b'\x33\0\0\0\0', TankHardware(), pad=False)
        self.assertEqual(len(tank), HEADER_SIZE + 5)

    def test_file_size_field_is_little_endian(self):
        # The length counts the header and the pad.
        tank = build_tank_file(b'\x33' * 0x34, TankHardware())
        total = HEADER_SIZE + 0x34 + 4
        self.assertEqual(tank[0x10], total & 0xFF)
        self.assertEqual(tank[0x11], (total >> 8) & 0xFF)

    def test_version_is_one(self):
        tank = build_tank_file(b'\x33', TankHardware())
        self.assertEqual(tank[0x13], 1)

    def test_padding_is_zero(self):
        tank = build_tank_file(b'\x33', TankHardware())
        self.assertEqual(tank[0x14:0x80], bytes(0x80 - 0x14))

    def test_checksum_closes_to_zero(self):
        # ldtnk.c: bytes 2..end sum to 0 mod 256.
        tank = build_tank_file(b'\x01\x02\x03\x04', TankHardware())
        self.assertEqual(sum(tank[2:]) & 0xFF, 0)

    def test_empty_program_refused(self):
        # authscr.c: pcend <= pcbase is ER_NOAI.
        with self.assertRaises(ValueError):
            build_tank_file(b'', TankHardware())

    def test_hardware_block_at_correct_offsets(self):
        hw = TankHardware(
            tank_class=0x0A, fuel_cells=7, drive_system=1,
            weapon=6, scanner=0x0A,
            special_items=[1, 0, 0, 0, 0, 0, 0, 0, 9],
        )
        tank = build_tank_file(b'\x33', hw)
        self.assertEqual(tank[0x02], 0x0A)
        self.assertEqual(tank[0x03], 7)
        self.assertEqual(tank[0x04], 1)
        self.assertEqual(tank[0x05], 6)
        self.assertEqual(tank[0x06], 0x0A)
        self.assertEqual(tank[0x07], 1)  # first special slot
        self.assertEqual(tank[0x0F], 9)  # last special slot

    def test_pcode_placed_at_0x80(self):
        body = b'\x01\x01\x33'
        tank = build_tank_file(body, TankHardware())
        self.assertEqual(tank[0x80:], body + PAD)

    def test_too_large_raises(self):
        max_body = bytes(0x10000 - HEADER_SIZE - 1 - 4)
        build_tank_file(b'\x33' + max_body[1:], TankHardware())
        with self.assertRaises(ValueError):
            build_tank_file(b'\x33' + max_body, TankHardware())

    def test_special_items_must_be_nine_entries(self):
        with self.assertRaises(ValueError):
            TankHardware(special_items=[0] * 8)

    def test_part_ranges(self):
        # dsgscr.c pt_cnt: class/drive/scanner 0..10, fuel 0..7, weapon 0..8
        TankHardware(10, 7, 10, 8, 10).check_parts()
        for bad in ((11, 7, 1, 1, 1), (1, 8, 1, 1, 1), (1, 1, 11, 1, 1),
                    (1, 1, 1, 9, 1), (1, 1, 1, 1, 11)):
            with self.assertRaises(ValueError):
                TankHardware(*bad).check_parts()

    def test_credit_check(self):
        # authscr.c crdchk: all parts needed, cost within the budget.
        cheap = TankHardware(1, 1, 1, 1, 1)
        self.assertEqual(cheap.cost(), 200 + 20 + 150 + 175 + 100)
        check_credits(cheap, 1)
        with self.assertRaises(ValueError):
            check_credits(TankHardware(0, 1, 1, 1, 1), 10)
        dear = TankHardware(10, 7, 10, 8, 10, special_items=[1] * 9)
        self.assertEqual(credits_for_clearance(10), 15000)
        self.assertEqual(credits_for_clearance(12), 15000)
        self.assertEqual(dear.cost(), 7600 + 6875)
        check_credits(dear, 12)
        with self.assertRaises(ValueError):
            check_credits(dear, 9)


class RoundTripThroughLoadTankTest(unittest.TestCase):
    """build_tank_file → load_tank must recover identical p-code & hardware.

    We route through an actual temp file because ``load_tank`` reads
    from disk. This also double-confirms there's nothing weird about
    our output bytes that would trip the reader's checksum warning.
    """

    def test_round_trip(self):
        body = bytes([0x01, 0x01, 0x33, 0x65, 0x42, 0x00])
        hw = TankHardware(
            tank_class=0x0A, fuel_cells=5, drive_system=2,
            weapon=3, scanner=4,
            special_items=[0, 1, 0, 1, 0, 0, 0, 0, 0],
        )
        tank_bytes = build_tank_file(body, hw)

        with tempfile.TemporaryDirectory() as tmp:
            path = os.path.join(tmp, 'TESTTANK.TN')
            with open(path, 'wb') as fh:
                fh.write(tank_bytes)

            # load_tank prints warnings to stdout on bad checksum or
            # wrong version — capture stdout so we can assert it stayed
            # silent (i.e. our writer produced a clean file).
            import io
            import contextlib
            captured = io.StringIO()
            with contextlib.redirect_stdout(captured):
                loaded = load_tank(path)

        self.assertEqual(captured.getvalue(), '',
                         f'load_tank complained: {captured.getvalue()!r}')
        self.assertEqual(loaded.pcode, body + PAD)
        self.assertEqual(loaded.code, body)
        self.assertEqual(loaded.tank_class, 0x0A)
        self.assertEqual(loaded.fuel_cells, 5)
        self.assertEqual(loaded.drive_system, 2)
        self.assertEqual(loaded.weapon, 3)
        self.assertEqual(loaded.scanner, 4)
        # load_tank converts special_items to a list of booleans.
        self.assertEqual(
            loaded.special_items,
            [False, True, False, True, False, False, False, False, False],
        )


if __name__ == '__main__':
    unittest.main()
