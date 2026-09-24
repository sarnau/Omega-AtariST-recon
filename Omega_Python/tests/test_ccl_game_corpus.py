"""Golden tests against the original game disk.

The original disk ships design sources (``RESOURCE/*.DSN``,
``USER/VIPER.DSN``) next to the ``.TNK`` files the game's own compiler
built from them, and a corpus of tanks. These tests pin:

1. **Compiling the designs** gives the shipped ``.TNK`` byte for byte
   (header, program, the 4 zero bytes, checksum). CONTROLL.TNK is the one
   exception, and it cannot be reconciled with CONTROLL.DSN: its
   one-letter variables D and I are stored as 0x9F and 0xDC where a clean
   compile of the shipped source gives 0x80 and 0x81. Every other byte
   matches, but neither stored byte is one this parser can emit --
   ``ptokstr.c`` pemit numbers user variables from 0 (``pvarset.c``
   resets numlbl at every parsinit) so the first one is always 0x80, and
   ``pasgvar`` takes only TC_NAME or a one-letter TC_VALUE, so no source
   text puts a system register in an assignment slot. The shipped
   CONTROLL.TNK is the same 406 bytes on the ST, Amiga and Macintosh
   disks: one master asset, built by something that is not this parser.
2. **Listing** every tank (the disk's and ``moretanks/``) gives the text
   of the game's ``shwcode.c``, re-implemented independently below
   (``LABL-%d`` labels, no optional words).
3. **Listing and compiling again** gives the original program for every
   shipped tank but CONTROLL (whose ENEMYHQDIST assignment the game's
   parser refuses), and for every ``moretanks/`` tank except the ones in
   ``ROUNDTRIP_EXCEPTIONS``.
4. **What the game's writer guarantees** (``NotGameOutputTest``): four
   pad bytes, user variables numbered 0..n-1, and nothing but a user
   variable in an assignment slot. Each exception above is pinned to the
   rule it breaks.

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
#
# Not one of them is a file the game's own authorize path could have
# written, so widening the tool to reproduce them would mean writing
# tanks the game never writes. ``NotGameOutputTest`` below checks every
# claim made here against the bytes.
#
# The common thread is the pad. ``authscr.c:162-165`` appends exactly
# four zero bytes to every program before ``prserr.c`` wrttnk stores
# ``128 + (pcend - pcbase)`` in hdr[16..17], and SYNTAX.DAT emits 107 of
# the 108 opcodes but never opcode 0 -- so a zero byte inside a tank the
# game wrote is always an operand or one of those four pad bytes, never a
# statement. Ten of the twelve below are the only tanks in the 404-file
# corpus whose program does not end in exactly four zero bytes; what is
# left of the pad lists as RESUME (rotscn.c opresum, OP_END) and compiles
# back to OP_RESUME 0x33 (repops.c opret, slot 51), so the bytes differ.
# chas1 has its whole pad and a stray zero byte at offset 0 instead, and
# controll fails a different rule again.
ROUNDTRIP_EXCEPTIONS = {
    # A zero byte where the program's first statement should be. The pad
    # and the stored length are both intact, and two branches target
    # offset 0, so something overwrote a one-byte statement. opresum at
    # depth 0 restarts at that byte, so the tank sits there forever.
    'chas1.tnk': 'opcode 0 at offset 0',
    # A copy of RESOURCE/CONTROLL.TNK, the one tank in the corpus the
    # parser could not have emitted: six assignments to a system register
    # (pargs.c parg -> ptokstr.c pasgvar takes TC_NAME only) and a single
    # user variable numbered 31 where pemit numbers from 0.
    'controll.tnk': 'system variable assignment',
}

# The other files NotGameOutputTest shows the game did not write -- seven
# with a length that stops inside the pad, three hex-edited to change the
# weapon -- do rebuild from their own listing: PcodeDisassembler.program_end
# finds the pad they actually carry, where counting four trailing zeros ate
# a statement's operand.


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


VAR_SYS = 48            # tnkrec.h: operand numbers from here are registers


def _walk(newsyn_bytes, pcode, start=0):
    """Yield ``(offset, end, opcode, [(operand_offset, syntax_byte)])``.

    NEW_SYN.DAT drives the walk exactly as ``shwcode.c`` does: 0xAC..0xB4
    take one operand byte, 0x98/0xAF a two-byte label.
    """
    ofs = struct.unpack('>109H', newsyn_bytes[:218])
    txt = newsyn_bytes[218:]
    i = start
    while i < len(pcode):
        begin, op = i, pcode[i]
        i += 1
        if op >= 108:
            return
        p, last = ofs[op], ofs[op + 1]
        operands = []
        while p < last:
            b = txt[p]
            if b in (0xAC, 0xAD, 0xB0, 0xB1, 0xB2, 0xB3, 0xB4):
                operands.append((i, b))
                i += 1
            elif b in (0x98, 0xAF):
                operands.append((i, b))
                i += 2
            p += 1
        if i > len(pcode):
            return
        yield begin, i, op, operands


def _program_symbols(newsyn_bytes, pcode, start=0):
    """``(branch targets, user variable numbers, assignment operands)``."""
    targets, uservars, assigns = set(), set(), []
    for _begin, _end, _op, operands in _walk(newsyn_bytes, pcode, start):
        for at, kind in operands:
            if kind in (0x98, 0xAF):
                targets.add(((pcode[at] << 8) + pcode[at + 1]) & 0x3FFF)
                continue
            if kind == 0xB1:
                assigns.append((at, pcode[at]))
            if kind in (0xAC, 0xAD, 0xB0, 0xB1, 0xB2) and pcode[at] & 0x80:
                var = pcode[at] & 0x7F
                if var < VAR_SYS:
                    uservars.add(var)
    return targets, uservars, assigns


def _code_end(newsyn_bytes, pcode, start=0):
    """Where the last statement with a non-zero opcode ends.

    Everything after it is the pad the game appends (authscr.c:162-165),
    since SYNTAX.DAT never emits opcode 0.
    """
    end = start
    for _begin, stmt_end, op, _operands in _walk(newsyn_bytes, pcode, start):
        if op == 0:
            break
        end = stmt_end
    return end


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
        with open(_game_dir('NEW_SYN.DAT'), 'rb') as fh:
            cls.newsyn_bytes = fh.read()

    def _roundtrip(self, path):
        tank = load_tank(path, strict=False)
        program = tank.pcode[:self.disasm.program_end(tank.pcode)]
        source = format_pcode(program, self.disasm)
        return tank, program, compile_source(source, self.syntax).out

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
                tank, program, code = self._roundtrip(path)
                self.assertEqual(tank.problems, [])
                self.assertEqual(tank.pcode[-4:], b'\0\0\0\0')
                self.assertEqual(program, tank.code)   # the game's own pad
                self.assertEqual(code, program)

    @unittest.skipUnless(os.path.isdir(MORETANKS), 'moretanks/ not available')
    def test_moretanks(self):
        same = 0
        for path in _tank_files():
            if not path.startswith(MORETANKS):
                continue
            name = os.path.basename(path)
            reason = ROUNDTRIP_EXCEPTIONS.get(name)
            try:
                tank, program, code = self._roundtrip(path)
                ok = code == program
            except CCLCompileError:
                tank, ok = load_tank(path, strict=False), False
            if reason is None:
                self.assertTrue(ok, name)
                same += 1
                continue
            self.assertFalse(ok, f'{name} now round-trips; drop the exception')
            if reason == 'system variable assignment':
                # pasgvar refuses the destination, so this one does not
                # even compile.
                with self.assertRaises(CCLCompileError):
                    self._roundtrip(path)
                continue
            # chas1 loses it on a zero byte the walk reaches inside the
            # program, which SYNTAX.DAT never emits.
            starts = [off for off, _end, _op, _ops
                      in _walk(self.newsyn_bytes, tank.pcode)]
            self.assertIn(0, [tank.pcode[o] for o in starts], name)
        # 373 files, 2 exceptions.
        self.assertEqual(same, 371)

    @unittest.skipUnless(os.path.isdir(MORETANKS), 'moretanks/ not available')
    def test_rafkiss5_sits_exactly_on_the_symbol_table_limit(self):
        """The listing may not invent a label the parser cannot hold.

        plabela.c MAXLABELS is 112, shared by labels and variables.
        rafkiss5 has 93 branch targets and 19 user variables -- exactly
        112 -- so the unreferenced ``ENTRY`` the formatter used to put at
        offset 0 was a 113th symbol and the program stopped recompiling.
        It is the game's own output in every other respect.
        """
        path = os.path.join(MORETANKS, 'rafkiss5.tnk')
        tank, program, code = self._roundtrip(path)
        self.assertEqual(code, program)
        targets, uservars, _assigns = _program_symbols(self.newsyn_bytes,
                                                       program)
        self.assertEqual((len(targets), len(uservars)), (93, 19))
        self.assertEqual(len(targets) + len(uservars), 112)
        self.assertNotIn(0, targets)        # nothing branches to offset 0


@unittest.skipUnless(os.path.isdir(GAME), 'original disk image not available')
class ProgramEndTest(unittest.TestCase):
    """PcodeDisassembler.program_end: where the game's pad begins.

    authscr.c:162-165 appends four zero bytes, and SYNTAX.DAT has no
    PCODE entry for opcode 0, so a zero the statement walk lands on with
    nothing but zeros after it is the pad.  Counting trailing zeros
    cannot do this: a program ending in BRANCH TO the start ends in a
    zero operand and then the pad.
    """

    @classmethod
    def setUpClass(cls):
        cls.disasm = PcodeDisassembler(load_newsyn(_game_dir('NEW_SYN.DAT')))

    def test_game_tank_has_a_four_byte_pad(self):
        tank = load_tank(_game_dir('OGRE.TN'))
        self.assertEqual(len(tank.pcode) - self.disasm.program_end(tank.pcode), 4)

    def test_branch_to_start_keeps_its_zero_operand(self):
        # BRANCH TO 0x0000 (opcode 49) and then the four pad bytes: six
        # trailing zeros, of which only four are the pad.
        pcode = bytes([49, 0, 0, 0, 0, 0, 0])
        self.assertEqual(self.disasm.program_end(pcode), 3)

    def test_short_length_keeps_the_pad_it_has(self):
        # predator.tnk stores a length that stops after two of the four,
        # so counting four would eat the BRANCH's operand.
        path = os.path.join(MORETANKS, 'predator.tnk')
        if not os.path.exists(path):
            self.skipTest('moretanks/ not available')
        tank = load_tank(path, strict=False)
        self.assertEqual(len(tank.pcode) - self.disasm.program_end(tank.pcode), 2)

    def test_zero_inside_the_program_is_not_a_pad(self):
        # chas1.tnk starts with one; the pad is still the four at the end.
        path = os.path.join(MORETANKS, 'chas1.tnk')
        if not os.path.exists(path):
            self.skipTest('moretanks/ not available')
        tank = load_tank(path, strict=False)
        end = self.disasm.program_end(tank.pcode)
        self.assertEqual(len(tank.pcode) - end, 4)
        self.assertEqual(tank.pcode[0], 0)


class NotGameOutputTest(unittest.TestCase):
    """What the game's authorize path guarantees, and who breaks it.

    Three rules, straight out of the C, hold for all 404 tanks in the
    corpus but the ones named in ``ROUNDTRIP_EXCEPTIONS``:

    * every program ends in exactly four zero bytes (authscr.c:162-165),
      and the stored length counts them (prserr.c wrttnk);
    * a program's user variables are numbered 0..n-1 (ptokstr.c pemit
      ``varmap[idx] = numlbl++``, reset by pvarset.c at every parsinit);
    * an assignment's destination is a user variable (pargs.c parg case
      SY_ASSIGN -> ptokstr.c pasgvar, which takes TC_NAME or a one-letter
      TC_VALUE and nothing else).
    """

    @classmethod
    def setUpClass(cls):
        with open(_game_dir('NEW_SYN.DAT'), 'rb') as fh:
            cls.newsyn = fh.read()
        with open(_game_dir('SYNTAX.DAT'), 'rb') as fh:
            cls.syntax_dat = fh.read()

    # ---------------------------------------------------------- the rules

    def test_syntax_dat_never_emits_opcode_zero(self):
        """SY_PCODE covers opcodes 1..107 and not 0.

        So a zero byte in a program the game wrote is an operand or one
        of the four pad bytes, never a statement. Slot 0 (rotscn.c
        opresum) exists only to be fallen into: RESUME as a statement
        compiles to slot 51 (repops.c opret).
        """
        syn = self.syntax_dat[:952]
        offsets = struct.unpack('>206H', self.syntax_dat[952:952 + 412])
        emitted = set()
        for i in range(len(offsets) - 1):
            a, b = offsets[i], offsets[i + 1]
            if not 0 <= a <= b <= len(syn):
                continue
            for p in range(a, b - 1, 2):
                if syn[p] == 0xEE:          # SY_PCODE
                    emitted.add(syn[p + 1])
                    break
        self.assertEqual(emitted, set(range(1, 108)))

    def test_every_program_ends_in_four_zero_bytes(self):
        """authscr.c:162-165, and the eleven files that do not.

        The pad is measured, not counted: walk the statements, stop at
        the first opcode 0, and see how much of the tank is left.
        """
        files = _tank_files()
        self.assertEqual(len(files), 404)
        odd = {}
        for path in files:
            pcode = load_tank(path, strict=False).pcode
            # chas1's zero byte is at offset 0, not in its pad; measuring
            # from 1 keeps this test about the pad alone.
            start = 1 if os.path.basename(path) == 'chas1.tnk' else 0
            pad = len(pcode) - _code_end(self.newsyn, pcode, start)
            if pad != 4:
                odd[os.path.basename(path)] = pad
        self.assertEqual(odd, {
            'arcturus.tnk': 2, 'banshee.tnk': 2, 'inqust-2.tnk': 2,
            'ogreater.tnk': 2, 'predator.tnk': 2, 'warlord.tnk': 2,
            'werewolf.tnk': 2,
            'electro.tnk': 3, 'inferno.tnk': 2, 'nucleo.tnk': 1,
        })

    def test_user_variables_are_numbered_from_zero(self):
        """ptokstr.c pemit numbers them on first emission, from 0.

        CONTROLL is the only tank in the corpus whose variable numbers
        are not ``0..n-1``: it uses one user variable and numbers it 31.
        """
        odd = {}
        for path in _tank_files():
            tank = load_tank(path, strict=False)
            _t, uservars, _a = _program_symbols(self.newsyn, tank.pcode)
            if uservars != set(range(len(uservars))):
                odd[os.path.basename(path).upper()] = sorted(uservars)
        self.assertEqual(odd, {'CONTROLL.TNK': [31]})

    def test_only_controll_assigns_to_a_system_register(self):
        """pasgvar refuses TC_SYSVAR, so every SY_ASSIGN byte is 0x80..0x9F."""
        odd = {}
        for path in _tank_files():
            tank = load_tank(path, strict=False)
            _t, _u, assigns = _program_symbols(self.newsyn, tank.pcode)
            bad = sorted({v for _at, v in assigns if not 0x80 <= v <= 0x9F})
            if bad:
                odd[os.path.basename(path).upper()] = bad
        self.assertEqual(odd, {'CONTROLL.TNK': [0xDC]})

    # ------------------------------------------------------ the exceptions

    def test_short_length_tanks_are_two_bytes_short(self):
        """Seven tanks whose hdr[16..17] omits the last 2 pad bytes.

        The pad is on disk; the stored length stops inside it, so
        ldtnk.c loads a program two bytes shorter than the one that was
        written. wrttnk cannot do that: it stores
        ``128 + (pcend - pcbase)`` after authscr has moved pcend past
        all four zeros.
        """
        for name in sorted(n for n, why in ROUNDTRIP_EXCEPTIONS.items()
                           if why == 'short length'):
            with self.subTest(tank=name):
                path = os.path.join(MORETANKS, name)
                with open(path, 'rb') as fh:
                    raw = fh.read()
                tank = load_tank(path, strict=False)
                end = _code_end(self.newsyn, tank.pcode)
                self.assertEqual(tank.length, 128 + end + 2)
                # The pad the length leaves out is there on disk. Five of
                # the seven carry all four bytes; werewolf keeps three
                # (its 0x1A file filler starts one byte early) and
                # inqust-2 and predator sit in an all-zero tail.
                want = 3 if name == 'werewolf.tnk' else 4
                self.assertEqual(raw[128 + end:128 + end + want],
                                 b'\0' * want, name)
                self.assertTrue(tank.checksum_ok)

    def test_the_three_patched_tanks_are_one_tank(self):
        """electro/inferno/nucleo: hdr[5] up, hdr[16] down, hdr[18] fixed.

        +1 on the weapon and -1 on the length low byte cancel in
        ldtnk.c's sum, so the checksum byte never had to be recomputed.
        The price is 1, 2 and 3 bytes of the pad. Same 1034-byte file,
        same program, same checksum byte.
        """
        raw = {}
        for name in ('electro.tnk', 'inferno.tnk', 'nucleo.tnk'):
            with open(os.path.join(MORETANKS, name), 'rb') as fh:
                raw[name] = fh.read()
        base = raw['electro.tnk']
        self.assertEqual({len(b) for b in raw.values()}, {1034})
        for name in ('inferno.tnk', 'nucleo.tnk'):
            other = raw[name]
            diff = [i for i in range(1034) if base[i] != other[i]]
            self.assertEqual(diff, [5, 16], name)      # weapon, length low
        self.assertEqual({b[18] for b in raw.values()}, {0xBD})
        self.assertEqual([raw[n][5] for n in
                          ('electro.tnk', 'inferno.tnk', 'nucleo.tnk')],
                         [6, 7, 8])
        self.assertEqual([load_tank(os.path.join(MORETANKS, n),
                                    strict=False).length
                          for n in ('electro.tnk', 'inferno.tnk',
                                    'nucleo.tnk')],
                         [1033, 1032, 1031])
        for name in raw:
            self.assertTrue(load_tank(os.path.join(MORETANKS, name),
                                      strict=False).checksum_ok, name)
        # the pad is all four bytes on disk, whatever the length says
        self.assertEqual(base[1030:1034], b'\0\0\0\0')

    def test_chas1_lost_its_first_statement(self):
        """chas1's header and pad are intact; program byte 0 is not.

        Two branches target offset 0, so a one-byte statement stood
        there. At run time the game reaches it and never leaves:
        opresum at depth 0 sets ``simpc = curtnk->tr_mem``, which is the
        zero byte again (rotscn.c).
        """
        path = os.path.join(MORETANKS, 'chas1.tnk')
        tank = load_tank(path, strict=False)
        self.assertTrue(tank.checksum_ok)
        self.assertEqual(tank.problems, [])
        self.assertEqual(tank.pcode[0], 0)
        self.assertEqual(tank.pcode[-4:], b'\0\0\0\0')
        # a correct length and a full pad: only the one byte is wrong
        self.assertEqual(tank.length, 128 + _code_end(self.newsyn,
                                                      tank.pcode, 1) + 4)
        targets, _u, _a = _program_symbols(self.newsyn, tank.pcode, 1)
        self.assertIn(0, targets)

    def test_controll_cannot_come_from_its_own_design(self):
        """The shipped .TNK and the shipped .DSN cannot be reconciled.

        Compiling CONTROLL.DSN reproduces all 406 bytes but the operands
        of D and I. Neither stored byte is reachable from any source
        text: 0x9F is user variable 31 where pemit would number the
        first variable 0, and 0xDC is ENEMYHQDIST in an assignment slot,
        which pasgvar refuses outright.

        The runtime is the other half of the story. opval reads 0xDC as
        ``tr_reg[0x5C - VAR_SYS]``, ENEMYHQDIST, but opset writes it to
        ``tr_reg[R_USER + (0xDC & 31)]``, user variable 28 -- so the six
        ``I = n`` statements and the five ``IF I = n`` tests do not talk
        to each other, and CONTROLL's repair routine never repairs.
        """
        path = _game_dir('RESOURCE', 'CONTROLL.TNK')
        tank = load_tank(path, strict=False)
        _t, uservars, assigns = _program_symbols(self.newsyn, tank.pcode)
        self.assertEqual(uservars, {31})
        self.assertEqual([v for _at, v in assigns if v == 0xDC], [0xDC] * 6)
        # ENEMYHQDIST: varword index 0xDC - 0x80 - VAR_SYS
        self.assertEqual(KEYWORDS[VARWORD[(0xDC & 0x7F) - VAR_SYS]],
                         'ENEMYHQDIST')
        # the same 406 bytes ship on every port, so it is one master asset
        with open(path, 'rb') as fh:
            shipped = fh.read()
        for other in (os.path.join(MORETANKS, 'controll.tnk'),
                      _game_dir('RESOURCE', 'CONTROLL.TNK')):
            if os.path.isfile(other):
                with open(other, 'rb') as fh:
                    self.assertEqual(fh.read(), shipped)


if __name__ == '__main__':
    unittest.main()
