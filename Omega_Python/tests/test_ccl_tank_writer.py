"""Regression tests for the ``.TN`` file writer.

The one invariant that matters here: a file produced by
:func:`build_tank_file` must parse cleanly through
:func:`omega_sim.data.file_readers.load_tank` and come back with the
same p-code bytes we fed in. That exercises both halves of the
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
    TankHardware,
    build_tank_file,
)


class BuildTankFileBasicsTest(unittest.TestCase):

    def test_header_size_is_0x80(self):
        tank = build_tank_file(b'\x33', TankHardware())
        # Header is 0x80 bytes + our 1-byte body = 0x81 total.
        self.assertEqual(len(tank), HEADER_SIZE + 1)

    def test_file_size_field_is_little_endian(self):
        # The ONE place in the whole format where LE is used —
        # pinning it here so nobody "fixes" it to big-endian.
        tank = build_tank_file(b'\x00' * 0x34, TankHardware())
        total = HEADER_SIZE + 0x34  # 0xB4
        self.assertEqual(tank[0x10], total & 0xFF)
        self.assertEqual(tank[0x11], (total >> 8) & 0xFF)

    def test_version_is_one(self):
        tank = build_tank_file(b'', TankHardware())
        self.assertEqual(tank[0x13], 1)

    def test_padding_is_zero(self):
        tank = build_tank_file(b'', TankHardware())
        self.assertEqual(tank[0x14:0x80], bytes(0x80 - 0x14))

    def test_checksum_closes_to_zero(self):
        # Entire file, including the checksum byte itself, must sum
        # to 0 mod 256 (with the 2-byte password hash held at zero).
        tank = build_tank_file(b'\x01\x02\x03\x04', TankHardware())
        self.assertEqual(sum(tank) & 0xFF, 0)

    def test_hardware_block_at_correct_offsets(self):
        hw = TankHardware(
            tank_class=0x0A, fuel_cells=7, drive_system=1,
            weapon=6, scanner=0x0A,
            special_items=[1, 0, 0, 0, 0, 0, 0, 0, 9],
        )
        tank = build_tank_file(b'', hw)
        self.assertEqual(tank[0x02], 0x0A)
        self.assertEqual(tank[0x03], 7)
        self.assertEqual(tank[0x04], 1)
        self.assertEqual(tank[0x05], 6)
        self.assertEqual(tank[0x06], 0x0A)
        self.assertEqual(tank[0x07], 1)  # first special slot
        self.assertEqual(tank[0x0F], 9)  # last special slot

    def test_pcode_placed_at_0x80(self):
        body = b'\x01\x01\x33'  # a tiny fake program
        tank = build_tank_file(body, TankHardware())
        self.assertEqual(tank[0x80:], body)

    def test_too_large_raises(self):
        # 0x10000 bytes minus the 0x80 header = 0xFF80 p-code bytes
        # is the absolute maximum. One byte more overflows the LE
        # uint16 file-size field and must be refused.
        max_body = bytes(0x10000 - HEADER_SIZE - 1)
        build_tank_file(max_body, TankHardware())  # should succeed
        with self.assertRaises(ValueError):
            build_tank_file(max_body + b'\x00' * 2, TankHardware())

    def test_special_items_must_be_nine_entries(self):
        with self.assertRaises(ValueError):
            TankHardware(special_items=[0] * 8)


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
        self.assertEqual(loaded.pcode, body)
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
