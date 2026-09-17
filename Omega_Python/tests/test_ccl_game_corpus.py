"""Golden tests against the original game disk.

The original disk ships design sources (``RESOURCE/*.DSN``,
``USER/VIPER.DSN``) next to the ``.TNK`` files the game's own compiler
built from them, and a corpus of tanks. These tests pin:

1. **Compiling the designs** gives the shipped ``.TNK`` byte for byte
   (header, program, the 4 zero bytes, checksum). CONTROLL.TNK is the one
   known exception: its one-letter variables D and I are stored as 0x9F
   and 0xDC where a clean compile of CONTROLL.DSN gives 0x80 and 0x81;
   every other byte matches (an artifact of the original build, not a
   parser rule).
2. **Listing** every tank (the disk's and ``moretanks/``) gives the text
   of the game's ``shwcode.c``, re-implemented independently below
   (``LABL-%d`` labels, no optional words).
3. **Listing and compiling again** gives the original program for every
   shipped tank but CONTROLL (whose ENEMYHQDIST assignment the game's
   parser refuses), and for every ``moretanks/`` tank except the ones in
   ``ROUNDTRIP_EXCEPTIONS``.

The disk image lives outside the package; the tests skip without it.
"""

import os
import struct
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import (  # noqa: E402
    load_design, load_newsyn, load_syntax, load_tank, parse_symbols,
)
from omega_sim.tools.ccl.compiler import (  # noqa: E402
    CCLCompileError, compile_source,
)
from omega_sim.tools.ccl.formatter import format_pcode  # noqa: E402
from omega_sim.tools.ccl.keywords import KEYWORDS, VARWORD  # noqa: E402
from omega_sim.tools.ccl.tank_writer import (  # noqa: E402
    TankHardware, build_tank_file,
)
from omega_sim.tools.disasm import PcodeDisassembler  # noqa: E402

GAME = os.path.normpath(os.path.join(
    _REPO, '..', 'Disk Images', 'Omega (Atari ST)', 'Omega - Omega'))
MORETANKS = os.path.join(_REPO, 'moretanks')
DISK = os.path.join(_REPO, 'disk')

DESIGNS = ('ALPHA', 'BETA', 'BUSTER', 'CONTROLL', 'DINKY', 'DUCKY',
           'INTREPID', 'SENTRY', 'TEAMTANK', 'VIPER')

# moretanks/ files that cannot survive listing + compiling, and why.
ROUNDTRIP_EXCEPTIONS = {
    # opcode 0 (the pad's opcode) inside the program: the game lists it
    # as RESUME, which compiles to 0x33
    'arcturus.tnk': 'opcode 0', 'banshee.tnk': 'opcode 0',
    'chas1.tnk': 'opcode 0', 'electro.tnk': 'opcode 0',
    'inferno.tnk': 'opcode 0', 'inqust-2.tnk': 'opcode 0',
    'nucleo.tnk': 'opcode 0', 'ogreater.tnk': 'opcode 0',
    'warlord.tnk': 'opcode 0', 'werewolf.tnk': 'opcode 0',
    # the program's last statement is cut off by the stored length
    'predator.tnk': 'truncated',
    # a copy of CONTROLL: assigns to ENEMYHQDIST (register 0xDC)
    'controll.tnk': 'system variable assignment',
    # 94 labels + 19 variables: more than the 112-entry symbol table
    'rafkiss5.tnk': 'symbol table',
}


def _game_dir(*parts):
    return os.path.join(GAME, *parts)


def _tank_files():
    """The game disk's tanks, the package's copy of them, and moretanks/.

    ``disk/USER/*.TN`` are left out: they were built from the ``.CCL``
    files there by an earlier, wrong version of this package's compiler
    (no pad, inverted THEN flags), so they are not game output.
    """
    files = []
    for d in (GAME, _game_dir('RESOURCE'), _game_dir('USER'), MORETANKS,
              DISK, os.path.join(DISK, 'USER')):
        if os.path.isdir(d):
            for f in sorted(os.listdir(d)):
                if d == os.path.join(DISK, 'USER') and f.upper().endswith('.TN'):
                    continue
                if f.upper().endswith(('.TN', '.TNK')):
                    files.append(os.path.join(d, f))
    return files


class ShwcodeReference:
    """shwcode.c's listing of one statement (a test-run tank: UserVar%d,
    LABL-%d), written from the C independently of ``disasm.py``."""

    RELWORD = (6, 5, 3, 7, 8, 4)

    def __init__(self, newsyn_bytes):
        self.ofs = struct.unpack('>109H', newsyn_bytes[:218])
        self.txt = newsyn_bytes[218:]

    def shwvar(self, v):
        if not v & 128:
            return '%d' % v
        v &= 127
        if v < 48:
            return 'UserVar%d' % v
        if v - 48 < len(VARWORD):
            return KEYWORDS[VARWORD[v - 48]]
        return '?%d' % v

    def line(self, pc, i):
        op = pc[i]
        i += 1
        p, end = self.ofs[op], self.ofs[op + 1]
        out = ''
        first = True
        while p < end:
            b = self.txt[p]
            if not first and b != 0xAB:
                out += ' '
            else:
                first = False
            if b == 0xAB:
                p += 1
            elif b in (0xAC, 0xAD, 0xB0, 0xB1, 0xB2):
                out += self.shwvar(pc[i])
                i += 1
            elif b == 0xB3:
                out += KEYWORDS[self.RELWORD[pc[i]]]
                i += 1
            elif b == 0xB4:
                out += chr(pc[i] & 127)
                i += 1
            elif b in (0x98, 0xAF):
                if b == 0x98:
                    out += 'THEN %s ' % ('DO' if pc[i] & 128 else 'BRANCH TO')
                val = ((pc[i] << 8) + pc[i + 1]) & 0x3FFF
                i += 2
                out += 'LABL-%d' % val
            else:
                out += KEYWORDS[b]
            p += 1
        return out, i


@unittest.skipUnless(os.path.isdir(GAME), 'original disk image not available')
class DesignCompileTest(unittest.TestCase):
    """The game's own designs compile to the game's own tanks."""

    @classmethod
    def setUpClass(cls):
        cls.syntax = load_syntax(_game_dir('SYNTAX.DAT'))

    def _build(self, name):
        for d in ('RESOURCE', 'USER'):
            path = _game_dir(d, name + '.DSN')
            if os.path.isfile(path):
                break
        design = load_design(path)
        # ALPHA and BETA include capsules that live in USER/.
        compiler = compile_source(
            design.source, self.syntax,
            include_dirs=[os.path.dirname(path), _game_dir('USER'),
                          _game_dir('RESOURCE')])
        hardware = TankHardware(*design.parts,
                                special_items=list(design.specials))
        tank = build_tank_file(compiler.out, hardware)
        with open(os.path.join(os.path.dirname(path), name + '.TNK'), 'rb') as fh:
            original = fh.read()
        return compiler, tank, original

    def test_designs_compile_byte_identical(self):
        for name in DESIGNS:
            if name == 'CONTROLL':
                continue
            with self.subTest(design=name):
                compiler, tank, original = self._build(name)
                self.assertEqual(tank, original)
                self.assertEqual(compiler.warnings, [])

    def test_controll_differs_only_in_two_variables(self):
        compiler, tank, original = self._build('CONTROLL')
        self.assertEqual(len(tank), len(original))
        diffs = {(a, b) for a, b in zip(tank[128:], original[128:]) if a != b}
        self.assertEqual(diffs, {(0x80, 0x9F), (0x81, 0xDC)})

    def test_sym_file_layout(self):
        # wrtsym.c: variables by slot, labels by ascending offset, the last
        # offset is the program length with the pad.
        compiler, tank, _ = self._build('BUSTER')
        sym = parse_symbols(compiler.sym_file())
        self.assertEqual(len(sym.variables), compiler.numlbl)
        self.assertEqual(sym.offsets[-1], len(tank) - 128)
        self.assertEqual(sym.offsets, sorted(sym.offsets))
        self.assertEqual(sym.offsets[0], 0)
        for name, off in zip(sym.labels, sym.offsets):
            self.assertEqual(compiler.symbols.labels[name.lower()].offset, off)

    def test_verify_stops_after_the_capsule(self):
        # prserr.c parsprg: only authorizing goes back to the text after
        # the included capsule, so verifying ALPHA never reaches
        # "Include Destroy" and DESTROY stays undefined.
        design = load_design(_game_dir('RESOURCE', 'ALPHA.DSN'))
        with self.assertRaises(CCLCompileError) as cm:
            compile_source(design.source, self.syntax,
                           include_dirs=[_game_dir('USER')], authorize=False)
        self.assertIn('DESTROY', str(cm.exception))


@unittest.skipUnless(os.path.isdir(GAME), 'original disk image not available')
class ListingTest(unittest.TestCase):
    """PcodeDisassembler prints what shwcode.c prints."""

    def test_every_statement_of_every_tank(self):
        with open(_game_dir('NEW_SYN.DAT'), 'rb') as fh:
            ref = ShwcodeReference(fh.read())
        disasm = PcodeDisassembler(load_newsyn(_game_dir('NEW_SYN.DAT')),
                                   label_style='game')
        count = 0
        for path in _tank_files():
            pcode = load_tank(path, strict=False).pcode
            i = 0
            while i < len(pcode):
                self.assertLess(pcode[i], 108, path)
                try:
                    expected = ref.line(pcode, i)
                except IndexError:
                    break
                end, text = disasm.disassemble(pcode, i)
                self.assertEqual((text[1:], end), expected,
                                 f'{os.path.basename(path)} @ {i}')
                count += 1
                i = end
        self.assertGreater(count, 60000)


@unittest.skipUnless(os.path.isdir(GAME), 'original disk image not available')
class ListCompileRoundTripTest(unittest.TestCase):
    """format_pcode -> compile gives the original program."""

    @classmethod
    def setUpClass(cls):
        cls.syntax = load_syntax(_game_dir('SYNTAX.DAT'))
        cls.disasm = PcodeDisassembler(load_newsyn(_game_dir('NEW_SYN.DAT')))

    def _roundtrip(self, path):
        tank = load_tank(path, strict=False)
        source = format_pcode(tank.code, self.disasm)
        return tank, compile_source(source, self.syntax).out

    def test_shipped_tanks(self):
        files = [p for p in _tank_files() if not p.startswith(MORETANKS)]
        self.assertGreaterEqual(len(files), 30)
        for path in files:
            name = os.path.basename(path)
            with self.subTest(tank=path):
                if name.upper() == 'CONTROLL.TNK':
                    with self.assertRaises(CCLCompileError):
                        self._roundtrip(path)
                    continue
                tank, code = self._roundtrip(path)
                self.assertEqual(tank.problems, [])
                self.assertEqual(tank.pcode[-4:], b'\0\0\0\0')
                self.assertEqual(code, tank.code)

    @unittest.skipUnless(os.path.isdir(MORETANKS), 'moretanks/ not available')
    def test_moretanks(self):
        same = 0
        for path in _tank_files():
            if not path.startswith(MORETANKS):
                continue
            name = os.path.basename(path)
            reason = ROUNDTRIP_EXCEPTIONS.get(name)
            try:
                tank, code = self._roundtrip(path)
                ok = code == tank.code
            except CCLCompileError:
                tank, ok = load_tank(path, strict=False), False
            if reason is None:
                self.assertTrue(ok, name)
                same += 1
                continue
            self.assertFalse(ok, f'{name} now round-trips; drop the exception')
            if reason == 'opcode 0':
                starts = [off for off, _ in self.disasm.disassemble_all(tank.code)]
                self.assertIn(0, [tank.code[o] for o in starts], name)
        self.assertGreater(same, 350)


if __name__ == '__main__':
    unittest.main()
