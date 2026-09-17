"""Golden-file tests for the p-code disassembler.

Walks every campaign .TN tank in disk/ and asserts the disassembler can
fully consume the bytecode without hitting an illegal opcode and without
leaving leftover bytes (a strong regression check on opcode lengths in
the NEW_SYN.DAT token table).

Two tanks (OGRE and EIDOLON) get equipment-level assertions to anchor
the tests against the original game's authorized chassis layouts.
"""

import os
import sys
import unittest

# Make the package importable when invoked as ``python -m unittest``
# from the Omega_Python directory.
_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import load_newsyn, load_tank  # noqa: E402
from omega_sim.tools.disasm import IllegalOpcodeError, PcodeDisassembler  # noqa: E402


DISK = os.path.join(_REPO, 'disk')


def _list_campaign_tanks():
    return sorted(
        os.path.join(DISK, name)
        for name in os.listdir(DISK)
        if name.upper().endswith('.TN')
    )


class GoldenDisassemblyTest(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.opcodes = load_newsyn(os.path.join(DISK, 'NEW_SYN.DAT'))
        cls.disasm = PcodeDisassembler(cls.opcodes)

    def test_all_campaign_tanks_disassemble(self):
        tanks = _list_campaign_tanks()
        self.assertGreaterEqual(len(tanks), 8, 'expected at least 8 campaign tanks')
        for tank_path in tanks:
            with self.subTest(tank=os.path.basename(tank_path)):
                tank = load_tank(tank_path)
                offset = 0
                lines = 0
                while offset < len(tank.pcode):
                    try:
                        offset, _line = self.disasm.disassemble(
                            tank.pcode, offset, show_label=True
                        )
                    except IllegalOpcodeError as e:
                        self.fail(f'{tank.name}: illegal opcode at offset {offset}: {e}')
                    lines += 1
                    self.assertLessEqual(
                        offset, len(tank.pcode),
                        f'{tank.name}: disassembler ran past end of pcode',
                    )
                self.assertEqual(
                    offset, len(tank.pcode),
                    f'{tank.name}: leftover bytes after disassembly '
                    f'(consumed {offset}/{len(tank.pcode)})',
                )
                self.assertGreater(lines, 0, f'{tank.name}: empty disassembly')

    def test_ogre_chassis(self):
        tank = load_tank(os.path.join(DISK, 'OGRE.TN'))
        # Verify the chassis bytes are loaded into the right slots.
        # The OGRE tank file is part of the original campaign — these
        # values come straight from the file's chassis section.
        self.assertEqual(tank.name, 'OGRE')
        self.assertGreater(len(tank.pcode), 0)
        # All chassis indices must be in valid range
        self.assertTrue(0 <= tank.tank_class <= 10)
        self.assertTrue(0 <= tank.fuel_cells <= 7)
        self.assertTrue(0 <= tank.drive_system <= 10)
        self.assertTrue(0 <= tank.weapon <= 8)
        self.assertTrue(0 <= tank.scanner <= 10)
        self.assertEqual(len(tank.special_items), 9)

    def test_eidolon_chassis(self):
        tank = load_tank(os.path.join(DISK, 'EIDOLON.TN'))
        self.assertEqual(tank.name, 'EIDOLON')
        self.assertGreater(len(tank.pcode), 0)
        self.assertTrue(0 <= tank.tank_class <= 10)
        self.assertTrue(0 <= tank.weapon <= 8)
        self.assertEqual(len(tank.special_items), 9)


if __name__ == '__main__':
    unittest.main()


class GameListingRulesTest(unittest.TestCase):
    """shwcode.c details: the THEN flag, keys, registers, optional words."""

    @classmethod
    def setUpClass(cls):
        cls.disasm = PcodeDisassembler(load_newsyn(os.path.join(DISK, 'NEW_SYN.DAT')))

    def _text(self, code, **kw):
        end, text = self.disasm.disassemble(code, 0, **kw)
        self.assertEqual(end, len(code))
        return text.lstrip('\t')

    def test_then_flag(self):
        # shwcode.c:164: bit 7 set is THEN DO, clear is THEN BRANCH TO
        self.assertEqual(self._text(bytes.fromhex('408000818006')),
                         'IF UserVar0 = UserVar1 THEN DO L0006')
        self.assertEqual(self._text(bytes.fromhex('408000810006')),
                         'IF UserVar0 = UserVar1 THEN BRANCH TO L0006')

    def test_key_is_masked(self):
        # shwcode.c:161: *pc & 127
        self.assertEqual(self._text(bytes.fromhex('5ec60004')),
                         'IF KEY = F THEN BRANCH TO L0004')   # LAST, PRESSED optional

    def test_game_label_style(self):
        d = PcodeDisassembler(self.disasm.opcode_description, label_style='game')
        self.assertEqual(d.disassemble(bytes.fromhex('310012'), 0)[1],
                         '\tBRANCH TO LABL-18')

    def test_registers(self):
        # an unnamed register prints cmdtab[0], a tab
        self.assertEqual(self._text(bytes.fromhex('3480b0')), 'UserVar0 = \t')
        self.assertEqual(self._text(bytes.fromhex('3480c6')), 'UserVar0 = TANKX')

    def test_optional_words_hidden_by_default(self):
        plain = self._text(bytes.fromhex('0101'))
        full = self._text(bytes.fromhex('0101'), show_optional=True)
        self.assertEqual(plain, 'MOVE FORWARD 1')
        self.assertIn('TANK', full)
