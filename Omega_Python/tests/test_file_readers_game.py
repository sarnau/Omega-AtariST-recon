"""File readers against the game's C (recon/omega).

* ldtnk.c: a tank is the header's length; version, length and checksum
  are checked, and a bad one is refused.
* rdfld.c/fldclr.c: 4096 bytes, bit 7 cleared.
* text.h/btxtext.c: the BTX header and the end of the last string.
* setpal.c/trender.c/tdrawn.c: TLB palette scaling and composite tiles.
* rdsym.c: the .SYM layout.
"""

import os
import struct
import sys
import tempfile
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import (  # noqa: E402
    TankFileError, TLBReader, load_battlefield, load_btx, load_tank,
    parse_symbols, parse_tank,
)
from omega_sim.tools.ccl.tank_writer import (  # noqa: E402
    TankHardware, build_tank_file,
)

DISK = os.path.join(_REPO, 'disk')
MORETANKS = os.path.join(_REPO, 'moretanks')


def _write(tmp, name, data):
    path = os.path.join(tmp, name)
    with open(path, 'wb') as fh:
        fh.write(data)
    return path


class LoadTankTest(unittest.TestCase):

    def setUp(self):
        self.good = build_tank_file(b'\x33\x01\x05', TankHardware())

    def test_program_is_the_header_length(self):
        # bytes past the stored length (sector padding) are not loaded
        tank = parse_tank(self.good + b'\xff' * 20, 'T')
        self.assertEqual(tank.pcode, b'\x33\x01\x05\0\0\0\0')
        self.assertEqual(tank.code, b'\x33\x01\x05')
        self.assertEqual(tank.length, len(self.good))
        self.assertEqual(tank.parts, (0x0A, 7, 1, 6, 0x0A))

    def test_password_is_not_checksummed(self):
        data = bytearray(self.good)
        data[0:2] = b'\x12\x34'
        self.assertTrue(parse_tank(bytes(data), 'T').checksum_ok)

    def test_refusals(self):
        bad_sum = bytearray(self.good)
        bad_sum[0x81] ^= 1
        bad_version = bytearray(self.good)
        bad_version[0x13] = 2
        for data in (bytes(bad_sum), bytes(bad_version), self.good[:-1],
                     self.good[:100]):
            with self.assertRaises(TankFileError):
                parse_tank(data, 'T')
        lenient = parse_tank(bytes(bad_sum), 'T', strict=False)
        self.assertFalse(lenient.checksum_ok)
        self.assertEqual(lenient.problems, ['bad checksum'])

    def test_shipped_tanks_are_accepted(self):
        for name in os.listdir(DISK):
            if name.upper().endswith('.TN'):
                with self.subTest(tank=name):
                    tank = load_tank(os.path.join(DISK, name))
                    self.assertEqual(tank.pcode[-4:], b'\0\0\0\0')

    @unittest.skipUnless(os.path.isfile(os.path.join(MORETANKS, 'argotest.tnk')),
                         'moretanks/ not available')
    def test_bad_checksum_file_refused(self):
        with self.assertRaises(TankFileError):
            load_tank(os.path.join(MORETANKS, 'argotest.tnk'))
        self.assertFalse(
            load_tank(os.path.join(MORETANKS, 'argotest.tnk'), strict=False).checksum_ok)


class BattlefieldTest(unittest.TestCase):

    def test_bit7_cleared_and_extra_bytes_ignored(self):
        data = bytes([0x85]) + bytes(i & 0xFF for i in range(1, 4096)) + b'junk'
        with tempfile.TemporaryDirectory() as tmp:
            grid = load_battlefield(_write(tmp, 'X.FLD', data))
            self.assertEqual(grid[0][0], 0x05)
            self.assertEqual(grid[1][0], 64)
            self.assertEqual(grid[2][0], 128 & 0x7F)
            self.assertTrue(all(v < 128 for row in grid for v in row))
            with self.assertRaises(ValueError):
                load_battlefield(_write(tmp, 'Y.FLD', data[:4095]))


class BtxTest(unittest.TestCase):

    def test_header_and_last_string_end(self):
        # text.h: magic, th_reserved (end of the last string), th_flags,
        # th_count; the last string ends at th_reserved.
        strings = [b'ONE', b'TWO']
        base = 12 + 8
        body = strings[0] + strings[1]
        end = base + len(body)
        data = (struct.pack('>4sLHH', b'TEXT', end, 7, 2)
                + struct.pack('>2I', base, base + 3) + body + b'TRAILING')
        with tempfile.TemporaryDirectory() as tmp:
            self.assertEqual(load_btx(_write(tmp, 'T.BTX', data)), ['ONE', 'TWO'])

    def test_errors_btx(self):
        texts = load_btx(os.path.join(DISK, 'ERRORS.BTX'))
        self.assertEqual(len(texts), 24)
        self.assertTrue(texts[3].startswith('User Variables Exceeded.'))


class TlbTest(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        try:
            import PIL  # noqa: F401
        except ImportError:
            raise unittest.SkipTest('Pillow not installed')
        cls.reader = TLBReader()
        cls.palette = cls.reader.load(os.path.join(DISK, 'ALWAYS.TLB'), 0)
        cls.reader.setup_colors(cls.palette)

    def test_palette_is_three_bits_a_gun(self):
        # setpal.c: value / 36 is the ST level, shown here as level*255//7
        levels = {k * 255 // 7 for k in range(8)}
        self.assertEqual(len(self.palette), 16)
        for rgb in self.palette:
            self.assertTrue(set(rgb) <= levels, rgb)
        self.assertEqual(self.palette[0], (0, 0, 0))
        self.assertEqual(self.palette[1], (255, 255, 255))

    def test_every_always_tile_draws(self):
        tiles = self.reader.load(os.path.join(DISK, 'ALWAYS.TLB'))
        self.assertIsInstance(tiles[0], list)            # the palette
        for i, tile in enumerate(tiles[1:], start=1):
            self.assertIsNotNone(tile, i)
        # the full-screen composites the old reader could not draw
        self.assertEqual(tiles[41].image.size, (320, 200))

    def test_untouched_pixels_are_transparent(self):
        # masked tank sprites leave the background showing
        tiles = self.reader.load(os.path.join(DISK, 'TANKS.TLB'))
        extrema = [t.image.getchannel('A').getextrema() for t in tiles if t]
        self.assertIn((0, 255), extrema)


class SymbolFileTest(unittest.TestCase):

    def test_layout(self):
        # rdsym.c: [numlbl, numvar], (numvar+1) BE offsets, names 14 bytes
        # (numlbl counts user variables and numvar labels, not the reverse)
        data = (bytes([1, 2]) + struct.pack('>3h', 0, 5, 9)
                + b'COUNT'.ljust(14, b'\0') + b'START'.ljust(14, b'\0')
                + b'LOOP'.ljust(14, b'\0'))
        sym = parse_symbols(data)
        self.assertEqual(sym.variables, ['COUNT'])
        self.assertEqual(sym.labels, ['START', 'LOOP'])
        self.assertEqual(sym.offsets, [0, 5, 9])
        self.assertEqual(sym.label_at(0), 'START')
        self.assertEqual(sym.label_at(6), 'LOOP')


if __name__ == '__main__':
    unittest.main()
