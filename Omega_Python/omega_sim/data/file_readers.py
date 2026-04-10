"""File readers for OMEGA game data files.

Adapted from the verified reader scripts (Tile_reader.py, Tank_reader.py, etc.).
All file formats have been verified against the Ghidra binary and the game manual.
"""

import struct
import os

# PIL is only required by the TLB tile reader and the OMEGA.FON font
# reader. Lazy-import inside those code paths so the disassembler, the
# .SIM reader, and any other text-only tooling can run on a Python that
# does not have Pillow installed.


# ================================================================
# TLB Tile Library Reader (from Tile_reader.py)
# ================================================================

class OmegaTile:
    """A single tile from a TLB file."""
    def __init__(self, image, x_offset, y_offset, version):
        self.image = image
        self.x_offset = x_offset
        self.y_offset = y_offset
        self.version = version


class TLBReader:
    """Reads OMEGA TLB tile library files.

    TLB format (verified):
        Header: magic(4 "TLBR") + fileSize(4) + entryCount(2)
        Offset table: (entryCount+1) × 4 bytes, lower 16 bits significant
        Element data: 8-byte headers + pixel data in various formats (versions 0-10)
    """

    def __init__(self):
        self.color_table = None

    def setup_colors(self, colors):
        """Set the current color table from a version-10 palette entry."""
        self.color_table = []
        for cc in colors:
            col = list(cc) + [0xFF]
            self.color_table.append(tuple(col))
        self.color_table = tuple(self.color_table)

    def decompress_rle(self, data):
        buf = []
        offset = 0
        while offset < len(data):
            b = data[offset]
            offset += 1
            if offset == len(data):
                break
            if b & 0x80:
                count = (256 - b)
                while count >= 0:
                    buf.append(data[offset])
                    count -= 1
                offset += 1
            else:
                count = b
                while count >= 0:
                    buf.append(data[offset])
                    offset += 1
                    if offset == len(data):
                        break
                    count -= 1
        return bytes(buf)

    def process_entry(self, indent, index, entries, entry_count, blob_data, input_y, input_x, img):
        # Lazy PIL import — see module docstring.
        from PIL import Image, ImageDraw  # noqa: F401  (used by inner closures)
        entry_start = entries[index]
        if index + 1 < entry_count:
            data = blob_data[entry_start:entries[index + 1]]
        else:
            data = blob_data[entry_start:]
        height, y_offset, x_offset, width_in_bytes, version = struct.unpack('>hhhBB', data[:8])
        input_x -= x_offset
        data = data[8:]

        if version == 0 or version == 1:
            input_y -= y_offset
            plane_offset = width_in_bytes * height
            bits_per_pixel = 4
            if not img:
                img = Image.new('RGBA', (width_in_bytes * 8, height), color='white')
                input_y = 0
                input_x = 0
            draw = ImageDraw.Draw(img)
            for y in range(height):
                for x in range(width_in_bytes * 8):
                    xm = 1 << (7 - (x & 7))
                    col = 0
                    for plane in range(bits_per_pixel):
                        if data[y * width_in_bytes + (x >> 3) + plane * plane_offset] & xm:
                            col |= 1 << plane
                    draw.point([(x + input_x, y + input_y)], self.color_table[col])

        elif version == 2 or version == 3:
            input_y -= y_offset
            plane_offset = width_in_bytes * height
            bits_per_pixel = 5
            if not img:
                img = Image.new('RGBA', (width_in_bytes * 8, height), color='white')
                input_y = 0
                input_x = 0
            draw = ImageDraw.Draw(img)
            for y in range(height):
                for x in range(width_in_bytes * 8):
                    xm = 1 << (7 - (x & 7))
                    col = 0
                    for plane in range(bits_per_pixel):
                        if data[y * width_in_bytes + (x >> 3) + plane * plane_offset] & xm:
                            col |= 1 << plane
                    c = self.color_table[col >> 1]
                    if col & 1:
                        c = (c[0], c[1], c[2], 0x00)
                    draw.point([(x + input_x, y + input_y)], c)

        elif version == 5:
            input_y -= y_offset
            data = self.decompress_rle(data)
            expected_len = height * int(width_in_bytes * 8 / 2)
            if len(data) != expected_len:
                return None
            if not img:
                img = Image.new('RGBA', (width_in_bytes * 8, height), color='white')
                input_y = 0
                input_x = 0
            draw = ImageDraw.Draw(img)
            for y in range(height):
                for x in range(width_in_bytes * 8):
                    col = data[y * int(width_in_bytes * 8 / 2) + (x >> 1)]
                    if (x & 1) == 0:
                        col >>= 4
                    col &= 0xF
                    draw.point([(x + input_x, y + input_y)], self.color_table[col])

        elif version == 7:
            input_y -= y_offset
            img_offset, plane_size = struct.unpack('>hh', data[:4])
            plane_count = int((len(data) - 4 - img_offset) / plane_size)
            if not img:
                img = Image.new('RGBA', (width_in_bytes * 8, height), color='white')
                input_y = 0
                input_x = 0
            draw = ImageDraw.Draw(img)
            lines = []
            for plane in range(plane_count):
                compressed_data = data[4:4 + img_offset]
                plane_data = data[4 + img_offset + plane * plane_size:]
                p_offset = 0
                offset = 0
                line_count = 0
                new_line = True
                while offset < len(compressed_data):
                    if new_line:
                        new_line = False
                        output = []
                    b = compressed_data[offset]
                    offset += 1
                    if b == 0x00:
                        new_line = True
                        s = ''
                        for a in output:
                            s += ('0' * 8 + bin(a)[2:])[-8:]
                        while len(s) < width_in_bytes * 8:
                            s += '0'
                        while line_count >= len(lines):
                            lines.append(['', '', '', ''])
                        lines[line_count][plane] = s
                        line_count += 1
                        continue
                    clow6 = b & 0x3F
                    code_type = b >> 6
                    if code_type == 0:
                        for _ in range(b):
                            output.append(0x00)
                    elif code_type == 1:
                        for i in range(clow6):
                            output.append(plane_data[i + p_offset])
                        p_offset += clow6
                        offset += clow6
                    elif code_type == 2:
                        for i in range(clow6):
                            output.append(plane_data[p_offset])
                        p_offset += 1
                    elif code_type == 3:
                        for i in range(clow6):
                            if i + p_offset < len(plane_data):
                                output.append(plane_data[i + p_offset])
                            else:
                                output.append(0x00)
                        p_offset += clow6
            for y in range(len(lines)):
                for x in range(len(lines[y][0])):
                    col = 0
                    for plane in range(plane_count):
                        if lines[y][plane][x] == '1':
                            col |= 1 << plane
                    alpha = 255 if col != 0 else 0
                    c = self.color_table[col]
                    draw.point([(x + input_x, y + input_y)], (c[0], c[1], c[2], alpha))

        elif version == 9:
            element_count = y_offset >> 8
            y_offset &= 0xFF
            input_y -= y_offset
            for element in range(element_count):
                sub_index, y_offs, x_offs = struct.unpack('>BBH', data[element * 4:element * 4 + 4])
                self.process_entry(indent + 2, sub_index, entries, entry_count, blob_data,
                                   input_y + y_offs, input_x + x_offs, img)

        elif version == 10:
            col = {}
            for i in range(0, len(data), 4):
                col[data[i]] = (data[i + 1], data[i + 2], data[i + 3])
            colors = [col[k] for k in sorted(col)]
            return colors

        if img is not None:
            return OmegaTile(img, x_offset, y_offset, version)
        return None

    def load(self, filepath, tile_index=-1):
        """Load a TLB file and return a list of OmegaTile objects."""
        with open(filepath, 'rb') as fh:
            data = fh.read()
        magic, file_size, entry_count = struct.unpack('>4sLH', data[:10])
        if magic != b'TLBR':
            raise ValueError(f'Invalid TLB magic: {magic}')
        if entry_count & 0x8000:
            raise ValueError('Huffman-compressed TLB not supported')
        entry_count += 1
        offset = 10
        entries = list(struct.unpack('>%dI' % entry_count, data[offset:offset + entry_count * 4]))
        offset += entry_count * 4
        entries = [(e & 0xFFFF) + offset for e in entries]

        if tile_index >= 0:
            return self.process_entry(0, tile_index, entries, entry_count, data, 0, 0, None)

        result = []
        for i in range(entry_count - 1):
            tile = self.process_entry(0, i, entries, entry_count, data, 0, 0, None)
            result.append(tile)
        return result


# ================================================================
# Tank Reader (from Tank_reader.py)
# ================================================================

class TankData:
    """Authorized cybertank data loaded from a .TN file."""
    def __init__(self, name, tank_class, fuel_cells, drive_system, weapon, scanner,
                 special_items, pcode):
        self.name = name
        self.tank_class = tank_class
        self.fuel_cells = fuel_cells
        self.drive_system = drive_system
        self.weapon = weapon
        self.scanner = scanner
        self.special_items = special_items  # list of 9 bools
        self.pcode = pcode                  # bytes


def load_tank(filepath):
    """Load a .TN authorized tank file.

    Format (verified):
        0x00: 2 bytes password hash (zeroed for checksum)
        0x02: tankClass, fuelCells, driveSystem, weapon, scanner (5 bytes)
        0x07: 9 bytes special items (non-zero = equipped)
        0x10: 2 bytes fileSize (LITTLE ENDIAN — only exception in the game)
        0x12: 1 byte checksum
        0x13: 1 byte version (must be 1)
        0x14: 108 bytes padding
        0x80: p-code bytecode
    """
    with open(filepath, 'rb') as fh:
        data = bytearray(fh.read())
    name = os.path.splitext(os.path.basename(filepath))[0]

    # Verify checksum
    data[0] = 0
    data[1] = 0
    file_size = data[16] | (data[17] << 8)  # little-endian!
    if len(data) != file_size:
        print(f'Warning: {name} file size mismatch ({len(data)} != {file_size})')
    if (sum(data) & 0xFF) != 0:
        print(f'Warning: {name} bad checksum')
    if data[19] != 1:
        print(f'Warning: {name} wrong version ({data[19]})')

    tank_class = data[2]
    fuel_cells = data[3]
    drive_system = data[4]
    weapon = data[5]
    scanner = data[6]
    special_items = [data[7 + i] != 0 for i in range(9)]
    pcode = bytes(data[0x80:])

    return TankData(name, tank_class, fuel_cells, drive_system, weapon, scanner,
                    special_items, pcode)


# ================================================================
# Battlefield Map Reader (from Map_reader.py)
# ================================================================

def load_battlefield(filepath):
    """Load a .FL battlefield map file.

    Format: 4096 bytes = 64×64 grid, one byte per tile index (0-95).
    Row-major: byte at offset x + y*64 is tile at position (x, y).
    """
    with open(filepath, 'rb') as fh:
        data = fh.read()
    if len(data) != 4096:
        raise ValueError(f'Battlefield file wrong size: {len(data)} (expected 4096)')
    grid = [[0] * 64 for _ in range(64)]
    for y in range(64):
        for x in range(64):
            grid[y][x] = data[x + y * 64]
    return grid


# ================================================================
# Scanner Table Reader (from SCANTBL_DAT_reader.py)
# ================================================================

def load_scantbl(filepath):
    """Load SCANTBL.DAT scanner sweep lookup table.

    Format:
        0x00-0x4F: 40 big-endian 16-bit offsets (5 angles × 8 directions)
        0x50+: signed byte sequences, 4 bytes per step (leftDY, leftDX, rightDY, rightDX)
    """
    with open(filepath, 'rb') as fh:
        data = fh.read()
    offsets = struct.unpack('>40H', data[:80])
    scan_data = struct.unpack('>%db' % len(data[0x50:]), data[0x50:])
    return offsets, scan_data


# ================================================================
# Font Reader (from FON_Font_reader.py)
# ================================================================

def load_font(filepath):
    """Load OMEGA.FON bitmap font.

    Format: 2048 bytes = 128 characters × 16 bytes.
    Each character is 8×16 pixels mono bitmap.
    For color mode: use every other scanline (8×8 effective).
    """
    from PIL import Image, ImageDraw
    with open(filepath, 'rb') as fh:
        data = fh.read()
    glyphs = {}
    for char_idx in range(128):
        cd = data[char_idx * 16:(char_idx + 1) * 16]
        # Map character index to ASCII
        if char_idx < 0x60:
            ascii_code = char_idx + 0x20
        else:
            ascii_code = char_idx - 0x60
        # Create 8×8 bitmap (color mode: every other line)
        img = Image.new('RGBA', (8, 8), (0, 0, 0, 0))
        draw = ImageDraw.Draw(img)
        cy = 0
        for ci in range(1, 16, 2):
            for cx in range(8):
                if cd[ci] & (1 << (7 - cx)):
                    draw.point([(cx, cy)], (255, 255, 255, 255))
            cy += 1
        glyphs[ascii_code] = img
    return glyphs


# ================================================================
# Text Reader (from BTX_Text_reader.py)
# ================================================================

def load_btx(filepath):
    """Load a .BTX text message database.

    Format: magic "TEXT"(4) + fileSize(4) + entryCount(4) + offsets + strings.
    """
    with open(filepath, 'rb') as fh:
        data = fh.read()
    magic, file_size, entry_count = struct.unpack('>4sII', data[:12])
    if magic != b'TEXT':
        raise ValueError(f'Invalid BTX magic: {magic}')
    offsets = list(struct.unpack('>%dI' % entry_count, data[12:12 + entry_count * 4]))
    strings = []
    for i in range(entry_count):
        start = offsets[i]
        end = offsets[i + 1] if i + 1 < entry_count else len(data)
        strings.append(data[start:end].decode('ascii', errors='replace').rstrip('\x00'))
    return strings


# ================================================================
# Opcode Description Reader (from NEW_SYN_DAT_reader.py)
# ================================================================

def load_newsyn(filepath):
    """Load NEW_SYN.DAT opcode description table.

    Format: 0xDA bytes offset table (109 entries) + data table with token sequences.
    Returns list of 108 raw byte sequences (one per opcode).
    """
    with open(filepath, 'rb') as fh:
        data = fh.read()
    offset_table_size = 0xDA
    offsets = list(struct.unpack('>%dH' % (offset_table_size // 2), data[:offset_table_size]))
    data_table = data[offset_table_size:]
    opcodes = []
    for i in range(len(offsets) - 1):
        start = offsets[i]
        end = offsets[i + 1] if i + 1 < len(offsets) else len(data_table)
        opcodes.append(data_table[start:end])
    return opcodes


# ================================================================
# SYNTAX.DAT Parser-Table Reader
# ================================================================
#
# SYNTAX.DAT is the forward-direction counterpart of NEW_SYN.DAT: where
# NEW_SYN.DAT tells the disassembler how to display each opcode,
# SYNTAX.DAT is the actual CCL compiler parse table the original game
# used to turn source text into p-code. It is the authoritative grammar.
#
# File layout (1364 bytes total, verified against the game disk):
#
#     0x000..0x3B7   data table (952 bytes)
#     0x3B8..0x553   offset table (0x19C bytes = 206 big-endian shorts)
#
# Each entry in the offset table points into the data table at the
# start of one parser state. A state is a variable-length sequence of
# bytes that drive a simple walker: match the next CCL token against
# alternatives, branch to a new state offset, emit a p-code byte, etc.
# Special meta-tokens used inside a state:
#
#     0xAB <tok>     optional token (skip if missing)
#     0xAC           class: 8-direction constant (0..7)
#     0xAD           class: 64-wide battlefield coordinate (0..63)
#     0xAF           class: label reference (16-bit p-code offset)
#     0xB0           class: user-var NUMBER (single byte)
#     0xB1           class: assignable lvalue (variable name)
#     0xB2           class: variable rvalue
#     0xB3           class: condition (=, <>, <, <=, >, >=)
#     0xB4           class: key code for IF KEY PRESSED
#     0xB5           class: THEN-label (branch target inside IF)
#     0xEC <off>     XY pair follow-up (expect a second coordinate)
#     0xED <off>     skip (no-op transition for parser bookkeeping)
#     0xEE <byte>    emit the given byte into the p-code output stream
#     0xFA <tok>     required token (error if missing)
#
# This module only *reads* the file and slices it into per-state byte
# blobs. The SYNTAX.DAT-driven state machine in
# ``omega_sim/tools/ccl/compiler.py`` interprets those blobs during
# compilation.
#
# Ported from ``Scripts/SYNTAX_DAT_reader.py`` which documents the same
# layout and is the reference implementation.


class SyntaxTable:
    """Parsed SYNTAX.DAT parser table.

    Attributes
    ----------
    states : list[bytes]
        206 per-state byte sequences, indexed by state number. Each
        entry is the raw slice of the data table between consecutive
        offset-table entries.
    raw : bytes
        Full file bytes, preserved so a caller that wants to reason
        about absolute offsets (e.g. when debugging the walker) still
        has them.
    """

    SIZE = 0x554              # 1364 bytes, full file
    DATA_TABLE_SIZE = 0x3B8   # 952 bytes of state payload
    OFFSET_TABLE_SIZE = 0x19C # 412 bytes = 206 BE shorts
    STATE_COUNT = OFFSET_TABLE_SIZE // 2  # 206

    def __init__(self, states, raw):
        self.states = states
        self.raw = raw

    def __len__(self):
        return len(self.states)

    def __getitem__(self, index):
        return self.states[index]


def load_syntax(filepath):
    """Load SYNTAX.DAT and return a :class:`SyntaxTable`.

    The split between data table and offset table is fixed by the
    file's original on-disk layout (see the module-level comment). We
    validate the file size up-front because SYNTAX.DAT has no header
    or magic number — a truncated or padded file would otherwise slice
    cleanly and produce subtly wrong states.
    """
    with open(filepath, 'rb') as fh:
        data = fh.read()
    if len(data) != SyntaxTable.SIZE:
        raise ValueError(
            f'{filepath}: SYNTAX.DAT wrong size {len(data)} '
            f'(expected {SyntaxTable.SIZE})'
        )
    data_table = data[:SyntaxTable.DATA_TABLE_SIZE]
    offsets = list(struct.unpack(
        '>%dH' % SyntaxTable.STATE_COUNT,
        data[SyntaxTable.DATA_TABLE_SIZE:],
    ))
    states = []
    for i, start in enumerate(offsets):
        if i + 1 < len(offsets):
            end = offsets[i + 1]
        else:
            end = SyntaxTable.DATA_TABLE_SIZE
        if not (0 <= start <= end <= SyntaxTable.DATA_TABLE_SIZE):
            raise ValueError(
                f'{filepath}: state {i} has invalid offset range '
                f'[{start}, {end}]'
            )
        states.append(bytes(data_table[start:end]))
    return SyntaxTable(states=states, raw=bytes(data))


# ================================================================
# .SIM Simulation Configuration Reader
# ================================================================

class SimConfig:
    """Battle configuration loaded from a .SIM file.

    Attributes
    ----------
    number_of_tanks : int
        Number of cybertanks in the battle (1–15).
    number_of_battles : int
        Number of battles to run.
    tank_names : list[str]
        15 tank filenames (without extension), padded with empty strings
        for unused slots.
    tank_teams : list[tuple[int, int]]
        15 ``(team, order)`` tuples. ``team`` is the low nibble (1 or 2),
        ``order`` is the high nibble.
    battlefield_name : str
        Battlefield filename without extension.
    tank_rankings : list[list[int]]
        15×7 cumulative ranking grid (raw bytes, semantics defined by the
        original game's ranking system).
    name : str
        Source filename (without extension) of the .SIM file, or ``''``
        if the config wasn't loaded from disk. Used by the scoreboard
        formatter as the lineup title; ``file_readers.load_sim`` fills
        this in from ``os.path.basename`` automatically.
    """

    def __init__(self, number_of_tanks, number_of_battles, tank_names,
                 tank_teams, battlefield_name, tank_rankings, name=''):
        self.number_of_tanks = number_of_tanks
        self.number_of_battles = number_of_battles
        self.tank_names = tank_names
        self.tank_teams = tank_teams
        self.battlefield_name = battlefield_name
        self.tank_rankings = tank_rankings
        self.name = name

    def active_tank_names(self):
        """Return only the names of the tanks actually in the battle."""
        return [n for n in self.tank_names[:self.number_of_tanks] if n]

    def __repr__(self):
        return (f'SimConfig(tanks={self.number_of_tanks}, '
                f'battles={self.number_of_battles}, '
                f'battlefield={self.battlefield_name!r}, '
                f'active={self.active_tank_names()})')


def load_sim(filepath):
    """Load a .SIM simulation configuration file.

    Verified against the original ORIENTAT.SIM on the user disk. The
    layout below differs slightly from the FILEFORMATS.md table, which
    documents tankTeams at 0x89 and battlefield at 0x98 — those would
    overlap the last two name bytes (15 × 9 = 135 ends at 0x8B), so the
    real on-disk offsets are:

    ::

        Offset  Size  Field
        0x00    2     numberOfTanks    (little-endian)
        0x02    2     numberOfBattles  (little-endian)
        0x04    135   tankNames        (15 × 9 bytes, null-padded ASCII)
        0x8B    15    tankTeams        (low nibble = team, high nibble = order)
        0x9A    9     battlefield_name (null-padded ASCII)
        0xA3    4     padding
        0xA7    105   tankRankings     (15 × 7 bytes)
        0x10C   4     trailing padding

    Total: 272 bytes (0x110). The leading shorts are little-endian — note
    that this is the **second** known little-endian field in OMEGA (the
    first being .TN's fileSize at offset 0x10).
    """
    with open(filepath, 'rb') as fh:
        data = fh.read()
    if len(data) != 272:
        raise ValueError(f'.SIM file wrong size: {len(data)} (expected 272)')

    number_of_tanks, number_of_battles = struct.unpack('<HH', data[0:4])

    tank_names = []
    for i in range(15):
        raw = data[4 + i * 9:4 + (i + 1) * 9]
        name = raw.split(b'\x00', 1)[0].decode('ascii', errors='replace')
        tank_names.append(name)

    tank_teams = []
    for i in range(15):
        b = data[0x8B + i]
        tank_teams.append((b & 0x0F, (b >> 4) & 0x0F))

    battlefield_raw = data[0x9A:0x9A + 9]
    battlefield_name = battlefield_raw.split(b'\x00', 1)[0].decode('ascii', errors='replace')

    tank_rankings = []
    for i in range(15):
        row = list(data[0xA7 + i * 7:0xA7 + (i + 1) * 7])
        tank_rankings.append(row)

    # Derive a short lineup name from the source filename so downstream
    # scoreboards have something nicer than "(unnamed)" to print. Strip
    # the ``.SIM`` suffix and uppercase to match the convention used
    # elsewhere ("ORIENTAT.SIM" → "ORIENTAT").
    sim_name = os.path.splitext(os.path.basename(filepath))[0].upper()

    return SimConfig(number_of_tanks, number_of_battles, tank_names,
                     tank_teams, battlefield_name, tank_rankings,
                     name=sim_name)


def save_sim(filepath, sim):
    """Write a ``SimConfig`` back to a 272-byte ``.SIM`` file.

    Inverse of :func:`load_sim`. Used after updating
    ``sim.tank_rankings`` to persist cumulative tournament results
    back to the user disk, matching the original game's behavior of
    writing updated stats after each battle series.
    """
    buf = bytearray(272)

    struct.pack_into('<HH', buf, 0,
                     sim.number_of_tanks, sim.number_of_battles)

    for i in range(15):
        name = sim.tank_names[i] if i < len(sim.tank_names) else ''
        encoded = name.encode('ascii')[:9]
        buf[4 + i * 9:4 + i * 9 + len(encoded)] = encoded

    for i in range(15):
        if i < len(sim.tank_teams):
            team, order = sim.tank_teams[i]
        else:
            team, order = 0, 0
        buf[0x8B + i] = (team & 0x0F) | ((order & 0x0F) << 4)

    bf = sim.battlefield_name.encode('ascii')[:9]
    buf[0x9A:0x9A + len(bf)] = bf

    for i in range(15):
        row = sim.tank_rankings[i] if i < len(sim.tank_rankings) else [0] * 7
        for j in range(7):
            buf[0xA7 + i * 7 + j] = row[j] if j < len(row) else 0

    with open(filepath, 'wb') as fh:
        fh.write(buf)
