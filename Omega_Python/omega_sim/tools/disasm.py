"""CCL p-code disassembler.

Direct port of ``PcodeDisassembler`` from ``Scripts/Tank_reader.py``,
parameterized to take its data from a ``GameData`` instance instead of
reading ``NEW_SYN.DAT`` from a hardcoded path. The token table and the
system-variable name map are kept verbatim from the original.

Use it like::

    from omega_sim.data.game_data import GameData
    from omega_sim.tools.disasm import PcodeDisassembler

    game = GameData('/path/to/disk')
    tank = game.load_tank('OGRE')
    disasm = PcodeDisassembler(game.newsyn)
    offset = 0
    while offset < len(tank.pcode):
        offset, line = disasm.disassemble(tank.pcode, offset, show_label=True)
        print(line)
"""

import struct


# ================================================================
# DATA TABLES (verbatim from Scripts/Tank_reader.py)
# ================================================================

# System variables, indexed by their offset within the runtime variable
# bank (subtract 0x30 from the in-bytecode index to get this offset).
SYSTEM_VARIABLES = {
    0x00: '',
    0x01: 'SCANDIR',
    0x02: '',
    0x03: '',
    0x04: 'SCANDAMAGE',
    0x05: 'OBJX',
    0x06: 'OBJY',
    0x07: 'OBJDIST',
    0x08: 'OBJTYPE',
    0x09: 'ENEMYX',
    0x0a: 'ENEMYY',
    0x0b: 'ENEMYDIST',
    0x0c: '',
    0x0d: 'OBSTACLEX',
    0x0e: 'OBSTACLEY',
    0x0f: 'OBSTACLEDIST',
    0x10: 'OBSTACLETYPE',
    0x11: 'INTDAMAGE',
    0x12: 'FUELLEVEL',
    0x13: 'TANKDIR',
    0x14: '',
    0x15: '',
    0x16: 'TANKX',
    0x17: 'TANKY',
    0x18: 'TREADDAMAGE',
    0x19: 'ARMORDAMAGE',
    0x1a: 'TANKNUM',
    0x1b: '',
    0x1c: 'WEAPDAMAGE',
    0x1d: 'ALLYX',
    0x1e: 'ALLYY',
    0x1f: 'ALLYDIST',
    0x20: 'ALLYDIR',
    0x21: 'ALLYENEMYX',
    0x22: 'ALLYENEMYY',
    0x23: 'ALLYENEMYDIST',
    0x24: 'ALLYENEMYDIR',
    0x25: 'KITSLEFT',
    0x26: 'REMOTESLEFT',
    0x27: 'ALLYCODE',
    0x28: '',
    0x29: 'XYDIST',
    0x2a: 'ENEMYHQX',
    0x2b: 'ENEMYHQY',
    0x2c: 'ENEMYHQDIST',
    0x2d: 'RANDOMNUM',
    0x2e: 'COPYNUM',
    0x2f: 'ALLYNUM',
    0x30: 'COPYX',
    0x31: 'COPYY',
    0x32: 'COPYDIST',
    0x33: 'COPYDIR',
    0x34: 'COPYENEMYX',
    0x35: 'COPYENEMYY',
    0x36: 'COPYENEMYDIST',
    0x37: 'COPYENEMYDIR',
    0x38: 'COPYCODE',
    0x39: 'ALLYHQX',
    0x3a: 'ALLYHQY',
    0x3b: '',
}

# Token strings used by NEW_SYN.DAT entries. 0x00–0xAA are CCL words.
# 0xAB–0xB4 are special tokens whose semantics are interpreted by the
# disassembler loop below.
TOKEN_STRINGS = {
    0x00: '\t',
    0x01: '+',
    0x02: '-',
    0x03: '<',
    0x04: '<=',
    0x05: '<>',
    0x06: '=',
    0x07: '>',
    0x08: '>=',
    0x09: 'A',
    0x0a: 'ACTIVE',
    0x0b: 'ALIGN',
    0x0c: 'ALIGNED',
    0x0d: 'ALIGNMENT',
    0x0e: 'ALLY',
    0x0f: 'ALLYCODE',
    0x10: 'ALLYDIR',
    0x11: 'ALLYDIST',
    0x12: 'ALLYENEMYDIR',
    0x13: 'ALLYENEMYDIST',
    0x14: 'ALLYENEMYX',
    0x15: 'ALLYENEMYY',
    0x16: 'ALLYHQX',
    0x17: 'ALLYHQY',
    0x18: 'ALLYNUM',
    0x19: 'ALLYX',
    0x1a: 'ALLYY',
    0x1b: 'ANGLE',
    0x1c: 'ARE',
    0x1d: 'ARMOR',
    0x1e: 'ARMORDAMAGE',
    0x1f: 'AT',
    0x20: 'AVAILABLE',
    0x21: 'BACKWARD',
    0x22: 'BEEP',
    0x23: 'BEING',
    0x24: 'BEYOND',
    0x25: 'BRANCH',
    0x26: 'BREAK',
    0x27: 'CLEAR',
    0x28: 'CLOSEST',
    0x29: 'CODE',
    0x2a: 'COMMLINK',
    0x2b: 'CONDITIONAL',
    0x2c: 'COORDINATES',
    0x2d: 'COPY',
    0x2e: 'COPYCODE',
    0x2f: 'COPYDIR',
    0x30: 'COPYDIST',
    0x31: 'COPYENEMYDIR',
    0x32: 'COPYENEMYDIST',
    0x33: 'COPYENEMYX',
    0x34: 'COPYENEMYY',
    0x35: 'COPYNUM',
    0x36: 'COPYX',
    0x37: 'COPYY',
    0x38: 'DATA',
    0x39: 'DEFENSE',
    0x3a: 'DESTRUCT',
    0x3b: 'DETECT',
    0x3c: 'DIRECTION',
    0x3d: 'DISTANCE',
    0x3e: 'DO',
    0x3f: 'DOWN',
    0x40: 'EMPTY',
    0x41: 'ENEMY',
    0x42: 'ENEMYDIST',
    0x43: 'ENEMYHQDIST',
    0x44: 'ENEMYHQX',
    0x45: 'ENEMYHQY',
    0x46: 'ENEMYX',
    0x47: 'ENEMYY',
    0x48: 'ENTER',
    0x49: 'FACE',
    0x4a: 'FACING',
    0x4b: 'FIRE',
    0x4c: 'FOR',
    0x4d: 'FORWARD',
    0x4e: 'FOUND',
    0x4f: 'FROM',
    0x50: 'FUEL',
    0x51: 'FUELLEVEL',
    0x52: 'FUNCTIONAL',
    0x53: 'GET',
    0x54: 'GOSUB',
    0x55: 'GOTO',
    0x56: 'HQ',
    0x57: 'IF',
    0x58: 'INACTIVE',
    0x59: 'INCLUDE',
    0x5a: 'INTDAMAGE',
    0x5b: 'INTERNAL',
    0x5c: 'IS',
    0x5d: 'JAM',
    0x5e: 'KEY',
    0x5f: 'KIT',
    0x60: 'KITSLEFT',
    0x61: 'LABEL',
    0x62: 'LAST',
    0x63: 'LAUNCH',
    0x64: 'LEFT',
    0x65: 'LOCK',
    0x66: 'LOCKED',
    0x67: 'LOWER',
    0x68: 'MOVE',
    0x69: 'MOVEMENT',
    0x6a: 'NOT',
    0x6b: 'OBJDIST',
    0x6c: 'OBJECT',
    0x6d: 'OBJTYPE',
    0x6e: 'OBJX',
    0x6f: 'OBJY',
    0x70: 'OBSTACLEDIST',
    0x71: 'OBSTACLETYPE',
    0x72: 'OBSTACLEX',
    0x73: 'OBSTACLEY',
    0x74: 'OBSTRUCTED',
    0x75: 'OBSTRUCTION',
    0x76: 'OFF',
    0x77: 'ON',
    0x78: 'PRESSED',
    0x79: 'RAISE',
    0x7a: 'RANDOM',
    0x7b: 'RANDOMNUM',
    0x7c: 'RANGE',
    0x7d: 'REMAINING',
    0x7e: 'REMOTE',
    0x7f: 'REMOTESLEFT',
    0x80: 'REPAIR',
    0x81: 'RESULT',
    0x82: 'RESUME',
    0x83: 'RETURN',
    0x84: 'RIGHT',
    0x85: 'ROTATE',
    0x86: 'SCAN',
    0x87: 'SCANDAMAGE',
    0x88: 'SCANDIR',
    0x89: 'SCANNED',
    0x8a: 'SCANNER',
    0x8b: 'SEARCH',
    0x8c: 'SELF',
    0x8d: 'SHIELD',
    0x8e: 'SIGNAL',
    0x8f: 'SPECIAL',
    0x90: 'SWITCH',
    0x91: 'TANK',
    0x92: 'TANKDIR',
    0x93: 'TANKNUM',
    0x94: 'TANKX',
    0x95: 'TANKY',
    0x96: 'TEAM',
    0x97: 'THE',
    0x98: 'THEN',
    0x99: 'TO',
    0x9a: 'TRANSMIT',
    0x9b: 'TREADDAMAGE',
    0x9c: 'TREADS',
    0x9d: 'TURN',
    0x9e: 'UNAVAILABLE',
    0x9f: 'UNLOCK',
    0xa0: 'UNLOCKED',
    0xa1: 'UP',
    0xa2: 'USER',
    0xa3: 'VAR',
    0xa4: 'WAS',
    0xa5: 'WEAPDAMAGE',
    0xa6: 'WEAPON',
    0xa7: 'WITH',
    0xa8: 'WITHIN',
    0xa9: 'XY',
    0xaa: 'XYDIST',
    0xab: '{OPTIONAL}',
    0xac: '{CONST8}',
    0xad: '{CONST64}',
    0xae: '{$ae}',
    0xaf: '{LABEL}',
    0xb0: '{VARNUM}',
    0xb1: '{ASSIGNABLE}',
    0xb2: '{VAR}',
    0xb3: '{CONDITION}',
    0xb4: '{KEY}',
}


class IllegalOpcodeError(ValueError):
    """Raised when the disassembler encounters an opcode > 0x6B."""


class PcodeDisassembler:
    """Decode CCL p-code bytes into human-readable assembler text.

    Parameters
    ----------
    opcode_descriptions:
        List of bytes objects, one per opcode (108 entries). The
        ``GameData.newsyn`` attribute already provides this list — it
        is loaded by ``omega_sim.data.file_readers.load_newsyn()``.
    symbol_table:
        Optional ``.SYM`` file contents (raw bytes). When provided,
        labels and user variable names are resolved.
    """

    def __init__(self, opcode_descriptions, symbol_table=None):
        if opcode_descriptions is None:
            raise ValueError('opcode_descriptions is required')
        self.opcode_description = opcode_descriptions
        self.symbol_table = symbol_table

    # -------------------- symbol table helpers

    def _get_variable_name(self, var_offset):
        if self.symbol_table and var_offset < self.symbol_table[0]:
            sym_offset = 2 + (self.symbol_table[1] + 1) * 2
            raw = self.symbol_table[sym_offset + var_offset * 14:
                                    sym_offset + (var_offset + 1) * 14]
            return struct.unpack('14s', raw)[0].decode('utf8').replace('\x00', '')
        return 'UserVar%d' % var_offset

    def _find_label(self, label_offset):
        if not self.symbol_table:
            return None
        sym_strings_offset = 2 + (self.symbol_table[1] + 1) * 2
        label_offset_table = struct.unpack(
            '>%dh' % (self.symbol_table[1] + 1),
            self.symbol_table[2:sym_strings_offset],
        )
        for index in range(self.symbol_table[1] + 1):
            if label_offset_table[index] == label_offset:
                # skip variables (each name is 14 bytes)
                sym_strings_offset += self.symbol_table[0] * 14
                raw = self.symbol_table[sym_strings_offset + index * 14:
                                        sym_strings_offset + (index + 1) * 14]
                return struct.unpack('14s', raw)[0].decode('utf8').replace('\x00', '')
        return None

    # -------------------- main disassembly

    def disassemble(self, pcode, pcode_offset, *, show_label=False,
                    show_optional=True, show_optional_with_brackets=False):
        """Decode a single instruction.

        Returns ``(next_offset, text)`` where ``next_offset`` is the
        position immediately after the consumed instruction.
        """
        prefix = ''
        if show_label:
            label = self._find_label(pcode_offset) if self.symbol_table else None
            if label:
                prefix += '%s: ' % label
            else:
                prefix += 'L%04x: ' % pcode_offset

        opcode = pcode[pcode_offset]
        pcode_offset += 1
        if opcode >= len(self.opcode_description):
            raise IllegalOpcodeError('illegal opcode 0x%02x' % opcode)

        body = TOKEN_STRINGS[0]  # leading tab
        opcode_info = self.opcode_description[opcode]
        out = ''
        optional = False

        for token in opcode_info:
            if token <= 0xAA:  # last valid keyword token
                if optional:
                    optional = False
                    if show_optional:
                        if show_optional_with_brackets:
                            out += '[%s]' % TOKEN_STRINGS[token]
                        else:
                            out += '%s' % TOKEN_STRINGS[token]
                    else:
                        continue
                else:
                    out += '%s' % TOKEN_STRINGS[token]

            if token == 0x98:  # THEN — followed by branch target
                if pcode[pcode_offset] & 0x80:
                    out += ' BRANCH '
                else:
                    out += ' DO '
                token = 0xAF  # LABEL follows

            if token == 0xAB:  # optional marker
                optional = True
                continue

            if token in (0xAC, 0xAD, 0xB0, 0xB1, 0xB2):
                # CONST8, CONST64, VARNUM, ASSIGNABLE, VAR
                var = pcode[pcode_offset]
                pcode_offset += 1
                if var & 0x80:
                    var &= 0x7F
                    if var >= 0x30:
                        out += SYSTEM_VARIABLES[var - 0x30]
                    else:
                        out += self._get_variable_name(var)
                else:
                    out += '%d' % var
            elif token == 0xAF:  # LABEL
                label = (pcode[pcode_offset] << 8) | pcode[pcode_offset + 1]
                pcode_offset += 2
                label &= 0x3FFF
                resolved = self._find_label(label) if self.symbol_table else None
                if resolved:
                    out += resolved
                else:
                    out += 'L%04x' % label
            elif token == 0xB3:  # CONDITION
                cond_to_token = [6, 5, 3, 7, 8, 4]
                out += TOKEN_STRINGS[cond_to_token[pcode[pcode_offset]]]
                pcode_offset += 1
            elif token == 0xB4:  # KEY
                key = pcode[pcode_offset]
                if key < 32 or key > 126:
                    out += '#%02x' % key
                else:
                    out += '%c' % key
                pcode_offset += 1

            out += ' '

        return pcode_offset, prefix + body + out.rstrip()

    # -------------------- convenience

    def disassemble_all(self, pcode, *, show_label=True):
        """Yield ``(offset, line)`` tuples for an entire p-code buffer."""
        offset = 0
        while offset < len(pcode):
            start = offset
            offset, line = self.disassemble(pcode, offset, show_label=show_label)
            yield start, line
