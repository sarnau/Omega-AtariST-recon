"""File readers for OMEGA game data files.

Every layout here is the one the game's C code (``recon/omega``) reads and
writes; the C file that fixes each detail is named where it matters. The
verified stand-alone readers in ``Scripts/`` (Tile_reader.py,
Tank_reader.py, Map_reader.py, BTX_Text_reader.py, SYNTAX_DAT_reader.py,
NEW_SYN_DAT_reader.py) follow the same code.
"""

import os
import struct

# PIL is only required by the TLB tile reader and the OMEGA.FON font
# reader. Lazy-import inside those code paths so the disassembler, the
# .SIM reader, and any other text-only tooling can run on a Python that
# does not have Pillow installed.


# ================================================================
# TLB Tile Library Reader (port of Scripts/Tile_reader.py)
# ================================================================

# th_type (tile.h): the format in the low nibble, 0x80 for a one-plane body
TY_COPY = 0      # planes
TY_COPYB = 1     # planes, a byte at a time
TY_MASK = 2      # a mask plane, then the planes
TY_MASKB = 3     # the same, a byte at a time
TY_RLE = 5       # run-length rows
TY_PACKED = 7    # a packed header, then rleplot per plane
TY_COMP = 8      # composite, 4-byte records (type & TY_COMPMASK)
TY_COMPMASK = 10
TY_PALETTE = 10  # a 64-byte colour block
TY_COMP6 = 13    # composite, 6-byte records
TY_TALL = 14     # a masked body over a plain last 36 rows
TY_SPLIT = 15    # a masked top over a plain bottom
TY_KIND = 15
TY_MONO = 0x80

_NUMPLAN = 4     # numplan() in low resolution
_PIXSHFT = 3     # pixshft() in low resolution: a width byte is 8 pixels


class OmegaTile:
    """A single tile from a TLB file.

    ``image`` is an RGBA image covering every body the tile draws; pixels
    the tile does not draw are transparent. ``x_offset``/``y_offset`` are
    the tile's hot spot (th_xoff/th_yoff), ``version`` its th_type byte.
    """

    def __init__(self, image, x_offset, y_offset, version):
        self.image = image
        self.x_offset = x_offset
        self.y_offset = y_offset
        self.version = version


class _Canvas:
    """The ST screen a bitplane at a time; unwritten pixels stay transparent."""

    def __init__(self):
        self.pixels = {}
        self.bounds = None   # (top, left, bottom, right)

    def add_rect(self, y, x, height, width):
        if self.bounds is None:
            self.bounds = (y, x, y + height, x + width)
        else:
            top, left, bottom, right = self.bounds
            self.bounds = (min(top, y), min(left, x),
                           max(bottom, y + height), max(right, x + width))

    def plot_byte(self, y, x, plane, value, keep=0x00):
        # *dp = *dp & keep | value (bltbcpy/bltbmsk): a keep bit leaves the
        # screen alone.
        for bit in range(8):
            m = 0x80 >> bit
            if keep & m and not value & m:
                continue
            bits = self.pixels.setdefault((y, x + bit), [0, 0, 0, 0])
            bits[plane] = 1 if value & m else 0

    def image(self, color_table):
        from PIL import Image
        top, left, bottom, right = self.bounds
        img = Image.new('RGBA', (right - left, bottom - top), color=(0, 0, 0, 0))
        for (y, x), bits in self.pixels.items():
            if top <= y < bottom and left <= x < right:
                col = bits[0] | bits[1] << 1 | bits[2] << 2 | bits[3] << 3
                img.putpixel((x - left, y - top), color_table[col])
        return img


class TLBReader:
    """Reads OMEGA TLB tile library files the way the game draws them.

    Layout (tile.h, tload.c): magic ``TLBR``, a 32-bit file size, a 16-bit
    entry count (bit 15: Huffman packed), then ``count + 1`` 32-bit offsets
    relative to the end of the offset table. Each tile is an 8-byte header
    (``>hhhBB``: height, y offset, x offset, width in bytes, type) and a
    body drawn by Trender/Tdrawn (trender.c, tdrawn.c, tplane.c,
    rleplot.c).
    """

    def __init__(self):
        self.color_table = None

    def setup_colors(self, colors):
        """Set the current color table from a palette entry."""
        self.color_table = tuple(tuple(list(cc)[:3]) + (0xFF,) for cc in colors)

    # -- decoding helpers --------------------------------------------------

    @staticmethod
    def decompress_rle(data, offset, count):
        """unrle (gfxasm.s): PackBits runs until ``count`` bytes of
        control-plus-payload are used; the last run may write past it.
        Returns ``(bytes, new_offset)``."""
        buf = []
        while True:
            b = data[offset]
            offset += 1
            if b & 0x80:
                used = (256 - b) & 0xFF
                buf += [data[offset]] * (used + 1)
                offset += 1
            else:
                used = b
                buf += data[offset:offset + used + 1]
                offset += used + 1
            count -= used + 1
            if count <= 0:
                return buf, offset

    @staticmethod
    def _rleplot(canvas, plane, rows, width, data, mp, sp, in_y, in_x):
        # rleplot.c, unclipped.
        for y in range(rows):
            x = in_x
            w = width
            c = data[mp]
            mp += 1
            n = c & 0x3F
            while True:
                if c & 0x80:
                    if c & 0x40:   # 0xC0|n: n literal bytes
                        if n > w:
                            for i in range(w):
                                canvas.plot_byte(in_y + y, x + 8 * i, plane, data[sp + i])
                            sp += n
                            break
                        w -= n
                        for i in range(n):
                            canvas.plot_byte(in_y + y, x + 8 * i, plane, data[sp + i])
                        sp += n
                    else:          # 0x80|n: one byte n times
                        b = data[sp]
                        sp += 1
                        for i in range(min(n, w)):
                            canvas.plot_byte(in_y + y, x + 8 * i, plane, b)
                        if n > w:
                            break
                        w -= n
                else:
                    if c & 0x40:   # 0x40|n: n masked bytes
                        for i in range(min(n, w)):
                            b = data[mp + i]
                            canvas.plot_byte(in_y + y, x + 8 * i, plane,
                                             data[sp + i] & b, ~b & 0xFF)
                        mp += n
                        sp += n
                        if n > w:
                            break
                        w -= n
                    else:          # 0x00|n: skip n bytes; 0x00 ends the row
                        if not n:
                            mp -= 1
                            break
                        if n > w:
                            break
                        w -= n
                x += 8 * n
                c = data[mp]
                mp += 1
                n = c & 0x3F
            while True:  # run the opcodes out to the row's terminator
                c = data[mp]
                mp += 1
                if c & 0x80:
                    sp += (c & 0x3F) if c & 0x40 else 1
                elif c & 0x40:
                    mp += c & 0x3F
                    sp += c & 0x3F
                elif not c:
                    break
        return sp

    def _render_body(self, canvas, data, offset, rows, width, in_y, in_x, version):
        planes = 1 if version & TY_MONO else _NUMPLAN
        kind = version & TY_KIND
        if kind == TY_TALL:
            if rows > 36:
                self._render_body(canvas, data, offset, rows - 36, width,
                                  in_y, in_x, TY_MONO | TY_MASK)
            self._render_body(canvas, data, offset + 2 * width * (rows - 36),
                              36, width, in_y + rows - 36, in_x,
                              TY_MONO | TY_COPY)
            return True
        if kind == TY_SPLIT:
            if planes == 1:
                top = 42 if _PIXSHFT == 3 else 24
                size = 2 * width * (rows - top)
                mono = TY_MONO
            else:
                top = 24
                size = 5 * width * (rows - top)
                mono = 0
            if rows > top:
                self._render_body(canvas, data, offset, rows - top, width,
                                  in_y, in_x, TY_MASK + mono)
            self._render_body(canvas, data, offset + size, top, width,
                              in_y + rows - top, in_x, TY_COPY + mono)
            return True
        size = rows * width
        if kind in (TY_COPY, TY_COPYB):
            for plane in range(planes):
                for y in range(rows):
                    for x in range(width):
                        canvas.plot_byte(in_y + y, in_x + 8 * x, plane,
                                         data[offset + plane * size + y * width + x])
        elif kind in (TY_MASK, TY_MASKB):
            for plane in range(planes):
                for y in range(rows):
                    for x in range(width):
                        canvas.plot_byte(in_y + y, in_x + 8 * x, plane,
                                         data[offset + (plane + 1) * size + y * width + x],
                                         data[offset + y * width + x])
        elif kind == TY_RLE:
            n = width * planes
            for y in range(rows):
                row, offset = self.decompress_rle(data, offset, n)
                pixels = [[0] * width for _ in range(4)]
                for x in range(n >> 2):
                    lv = struct.unpack('>L', bytes(row[x * 4:x * 4 + 4]))[0]
                    for bit in range(32):
                        if lv & (1 << bit):
                            pixels[bit & 3][x] |= 1 << (bit >> 2)
                for plane in range(planes):
                    for x in range(width):
                        canvas.plot_byte(in_y + y, in_x + 8 * x, plane, pixels[plane][x])
        elif kind == TY_PACKED:
            img_offset, plane_size = struct.unpack('>HH', data[offset:offset + 4])
            rle = offset + 4
            sp = rle + img_offset
            for plane in range(planes):
                self._rleplot(canvas, plane, rows, width, data, rle, sp, in_y, in_x)
                sp += plane_size
        else:
            return False
        canvas.add_rect(in_y, in_x, rows, width * 8)
        return True

    def process_entry(self, index, entries, entry_count, blob, in_y, in_x, canvas):
        """Tdrawp (tdraw.c): draw tile ``index`` with its hot spot at
        ``(in_y, in_x)``. Returns a palette list for a TY_PALETTE entry
        drawn on its own, an :class:`OmegaTile` for a new canvas, else None."""
        if index + 1 >= entry_count:
            return None
        start = entries[index]
        header = blob[start:start + 8]
        height, y_offset, x_offset, width, version = struct.unpack('>hhhBB', header)
        body = start + 8
        kind = version & TY_KIND
        in_x -= x_offset
        if kind == TY_PALETTE and canvas is None:
            # setpal.c: 16 entries of an unused byte and R, G, B on 0..255;
            # the ST keeps 3 bits a gun (value / 36), scaled back to 0..255.
            data = blob[body:body + 64]
            return [tuple((c // 36) * 255 // 7 for c in data[i * 4 + 1:i * 4 + 4])
                    for i in range(16)]
        new_canvas = canvas is None
        if new_canvas:
            canvas = _Canvas()
        if kind == TY_COMP6 or (kind & TY_COMPMASK) == TY_COMP:
            count = (y_offset >> 8) & 0xFF
            in_y -= y_offset & 0xFF
            fmt = '>BBhh' if kind == TY_COMP6 else '>BBh'
            size = struct.calcsize(fmt)
            for element in range(count):
                rec = struct.unpack(fmt, blob[body + element * size:body + (element + 1) * size])
                self.process_entry(rec[0], entries, entry_count, blob,
                                   in_y + rec[-2], in_x + rec[-1], canvas)
        else:
            in_y -= y_offset
            if kind in (TY_COPY, TY_COPYB, TY_MASK, TY_MASKB, TY_RLE,
                        TY_PACKED, TY_TALL, TY_SPLIT):
                self._render_body(canvas, blob, body, height, width,
                                  in_y, in_x, version)
        if new_canvas and canvas.bounds is not None:
            if self.color_table is None:
                raise ValueError('TLBReader: no palette installed')
            return OmegaTile(canvas.image(self.color_table), x_offset, y_offset, version)
        return None

    def load(self, filepath, tile_index=-1):
        """Load a TLB file; return a list with one entry per tile (an
        :class:`OmegaTile`, a palette list, or None), or the one entry
        ``tile_index``."""
        with open(filepath, 'rb') as fh:
            data = fh.read()
        magic, _file_size, entry_count = struct.unpack('>4sLH', data[:10])
        if magic != b'TLBR':
            raise ValueError(f'Invalid TLB magic: {magic}')
        if entry_count & 0x8000:
            raise ValueError('Huffman-compressed TLB not supported')
        entry_count += 1
        offset = 10
        entries = list(struct.unpack('>%dI' % entry_count,
                                     data[offset:offset + entry_count * 4]))
        offset += entry_count * 4
        # toffset[] is LONG: full 32-bit offsets from the end of the table
        entries = [e + offset for e in entries]
        if tile_index >= 0:
            return self.process_entry(tile_index, entries, entry_count, data, 0, 0, None)
        return [self.process_entry(i, entries, entry_count, data, 0, 0, None)
                for i in range(entry_count - 1)]


# ================================================================
# Tank Reader (ldtnk.c)
# ================================================================

TANK_HEADER_SIZE = 128
TANK_VERSION = 1


class TankFileError(ValueError):
    """A tank file the game refuses to load (ldtnk.c)."""


class TankData:
    """Authorized cybertank data loaded from a .TN/.TNK file.

    ``pcode`` is exactly the program the game loads: the ``length - 128``
    bytes after the header, including the 4 zero bytes the game appends
    to every program it writes. Bytes past the stored length are not part
    of the tank.
    """

    def __init__(self, name, tank_class, fuel_cells, drive_system, weapon, scanner,
                 special_items, pcode, *, special_bytes=None, password=b'\0\0',
                 length=None, version=TANK_VERSION, checksum_ok=True,
                 problems=None, path=None):
        self.name = name
        self.tank_class = tank_class
        self.fuel_cells = fuel_cells
        self.drive_system = drive_system
        self.weapon = weapon
        self.scanner = scanner
        self.special_items = special_items  # list of 9 bools
        self.pcode = pcode                  # bytes
        self.special_bytes = (bytes(special_bytes) if special_bytes is not None
                              else bytes(1 if s else 0 for s in special_items))
        self.password = password
        self.length = length if length is not None else TANK_HEADER_SIZE + len(pcode)
        self.version = version
        self.checksum_ok = checksum_ok
        self.problems = list(problems or [])
        self.path = path

    @property
    def parts(self):
        """``tr_part[]`` order: class, fuel, drive, weapon, scanner."""
        return (self.tank_class, self.fuel_cells, self.drive_system,
                self.weapon, self.scanner)

    @property
    def code(self):
        """The program without the game's trailing 4-byte zero pad.

        This is the plain rule, right for every file the game wrote.  A
        file whose stored length stops inside the pad keeps fewer than
        four, and one whose last statement ends in a zero operand has
        more; telling those apart needs the statement widths, so use
        ``PcodeDisassembler.program_end`` when the file may not be the
        game's own output.
        """
        if len(self.pcode) >= 4 and self.pcode[-4:] == b'\0\0\0\0':
            return self.pcode[:-4]
        return self.pcode


def parse_tank(data, name='', *, strict=True, path=None):
    """Parse tank file bytes the way ``ldtnk.c`` loads them.

    The program is ``length - 128`` bytes (little-endian length at 16/17,
    counting the header). The game refuses the tank when the version byte
    (19) is not 1, when the file is shorter than the stored length, and
    when the sum of header bytes 2..127 and the program is not 0 mod 256.
    With ``strict`` those raise :class:`TankFileError`; otherwise they are
    listed in ``TankData.problems`` and as much as possible is loaded.
    """
    data = bytes(data)
    problems = []
    if len(data) < TANK_HEADER_SIZE:
        raise TankFileError(f'{name}: tank file shorter than its header '
                            f'({len(data)} bytes)')
    hdr = data[:TANK_HEADER_SIZE]
    length = hdr[16] | (hdr[17] << 8)
    plen = length - TANK_HEADER_SIZE
    version = hdr[19]
    if version != TANK_VERSION:
        problems.append(f'wrong version of tank file ({version})')
    if plen < 0:
        problems.append(f'stored length {length} is shorter than the header')
        plen = 0
    if len(data) < TANK_HEADER_SIZE + plen:
        problems.append(f'file is shorter than its stored length '
                        f'({len(data)} < {length})')
    pcode = data[TANK_HEADER_SIZE:TANK_HEADER_SIZE + plen]
    checksum = (sum(hdr[2:]) + sum(pcode)) & 0xFF
    checksum_ok = checksum == 0
    if not checksum_ok:
        problems.append('bad checksum')
    if strict and problems:
        raise TankFileError(f'{name}: ' + '; '.join(problems))
    special_bytes = hdr[7:16]
    return TankData(name, hdr[2], hdr[3], hdr[4], hdr[5], hdr[6],
                    [b != 0 for b in special_bytes], pcode,
                    special_bytes=special_bytes, password=hdr[0:2],
                    length=length, version=version, checksum_ok=checksum_ok,
                    problems=problems, path=path)


def load_tank(filepath, strict=True):
    """Load a .TN/.TNK authorized tank file (see :func:`parse_tank`).

    Header (prserr.c wrttnk, ldtnk.c):

    ======  ====  ====================================================
    0x00    2     password (left out of the checksum)
    0x02    5     parts: class, fuel cells, drive, weapon, scanner
    0x07    9     special items (non-zero = fitted)
    0x10    2     length including the header, LITTLE-endian
    0x12    1     checksum: bytes 2..end sum to 0 mod 256
    0x13    1     version, 1
    0x14    108   zero
    0x80    ...   program (length - 128 bytes, ending in 4 zero bytes)
    ======  ====  ====================================================
    """
    with open(filepath, 'rb') as fh:
        data = fh.read()
    name = os.path.splitext(os.path.basename(filepath))[0]
    return parse_tank(data, name, strict=strict, path=filepath)


# ================================================================
# Symbol file (.SYM, wrtsym.c / rdsym.c)
# ================================================================

class SymbolFile:
    """A ``.SYM`` file: ``numlbl`` variable names by slot and ``numvar``
    labels with their ascending offsets (the last offset is the program
    length).  The C's two names are transposed -- ``numlbl`` counts user
    variables and ``numvar`` labels; see ``rdsym.c``."""

    def __init__(self, variables, labels, offsets):
        self.variables = variables      # [name] by slot
        self.labels = labels            # [name] by offset order
        self.offsets = offsets          # len(labels) + 1 offsets

    def label_at(self, offset):
        """shwcode.c pcvar: the label whose range contains ``offset``."""
        for i in range(len(self.labels) + 1):
            if self.offsets[i] > offset:
                return self.labels[i - 1] if i > 0 else None
        return None


def parse_symbols(data):
    """Parse ``.SYM`` bytes (rdsym.c)."""
    nvar, nlab = data[0], data[1]
    offsets = list(struct.unpack('>%dh' % (nlab + 1), data[2:4 + nlab * 2]))
    pos = 4 + nlab * 2

    def name(i):
        raw = data[pos + i * 14:pos + (i + 1) * 14]
        return raw.split(b'\0', 1)[0].decode('ascii', 'replace')

    variables = [name(i) for i in range(nvar)]
    labels = [name(nvar + i) for i in range(nlab)]
    return SymbolFile(variables, labels, offsets)


# ================================================================
# Design file (.DSN, edcmds.c / commons.h struct cybdsgn)
# ================================================================

class DesignFile:
    """A tank design: 32-byte ``cybdsgn`` record, then the program text."""

    def __init__(self, name, parts, specials, password, source):
        self.name = name            # str
        self.parts = parts          # bytes(5): class, fuel, drive, weapon, scanner
        self.specials = specials    # bytes(9)
        self.password = password    # bytes(9)
        self.source = source        # bytes


def load_design(filepath):
    """Load a ``.DSN`` design: name[9], parts[5], specials[9], pass[9], text."""
    with open(filepath, 'rb') as fh:
        data = fh.read()
    if len(data) < 32:
        raise ValueError(f'{filepath}: design file shorter than 32 bytes')
    return DesignFile(data[:9].split(b'\0', 1)[0].decode('ascii', 'replace'),
                      data[9:14], data[14:23], data[23:32], data[32:])


# ================================================================
# Battlefield Map Reader (rdfld.c, ldfld.c, fldclr.c)
# ================================================================

MAP_SIZE = 64


def load_battlefield(filepath):
    """Load a .FL/.FLD battlefield map.

    The game reads 4096 bytes (a shorter file fails) and clears bit 7 of
    every square, the tank-occupancy flag (``fldclr``). Row-major:
    ``grid[y][x] = data[y * 64 + x]``.
    """
    with open(filepath, 'rb') as fh:
        data = fh.read(MAP_SIZE * MAP_SIZE)
    if len(data) != MAP_SIZE * MAP_SIZE:
        raise ValueError(f'Battlefield file wrong size: {len(data)} (expected 4096)')
    return [[data[x + y * MAP_SIZE] & 0x7F for x in range(MAP_SIZE)]
            for y in range(MAP_SIZE)]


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

    Format: 2048 bytes = 128 characters × 16 bytes, bit 7 the leftmost
    pixel. Colour screens use the odd rows (8×8). Glyph index = c - 32;
    control characters use glyphs 96 and up.
    """
    from PIL import Image, ImageDraw
    with open(filepath, 'rb') as fh:
        data = fh.read()
    glyphs = {}
    for char_idx in range(128):
        cd = data[char_idx * 16:(char_idx + 1) * 16]
        if char_idx < 0x60:
            ascii_code = char_idx + 0x20
        else:
            ascii_code = char_idx - 0x60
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
# Text Reader (text.h, btxtext.c)
# ================================================================

def load_btx(filepath):
    """Load a .BTX text message database.

    Header (text.h): ``th_magic`` "TEXT", ``th_reserved`` (LONG, where the
    last string ends), ``th_flags`` (WORD), ``th_count`` (WORD); then
    ``th_count`` 32-bit string offsets. String ``i`` runs to the next
    offset, the last one to ``th_reserved`` (btxtext.c).
    """
    with open(filepath, 'rb') as fh:
        data = fh.read()
    magic, text_end, _flags, entry_count = struct.unpack('>4sLHH', data[:12])
    if magic != b'TEXT':
        raise ValueError(f'Invalid BTX magic: {magic}')
    offsets = list(struct.unpack('>%dI' % entry_count, data[12:12 + entry_count * 4]))
    strings = []
    for i in range(entry_count):
        start = offsets[i]
        end = offsets[i + 1] if i + 1 < entry_count else text_end
        strings.append(data[start:end].decode('ascii', errors='replace').rstrip('\x00'))
    return strings


# ================================================================
# Opcode Description Reader (from NEW_SYN_DAT_reader.py)
# ================================================================

def load_newsyn(filepath):
    """Load NEW_SYN.DAT opcode description table.

    Format (syntax.h): 109 big-endian offsets (0xDA bytes; 108 opcodes and
    an end mark) followed by the text bytes. Returns the 108 per-opcode
    byte sequences.
    """
    with open(filepath, 'rb') as fh:
        data = fh.read()
    offset_table_size = 0xDA
    offsets = list(struct.unpack('>%dH' % (offset_table_size // 2), data[:offset_table_size]))
    data_table = data[offset_table_size:]
    return [data_table[offsets[i]:offsets[i + 1]] for i in range(len(offsets) - 1)]


# ================================================================
# SYNTAX.DAT Parser-Table Reader (prserr.c rdsyntx)
# ================================================================
#
# SYNTAX.DAT is the parse table of the game's compiler: 952 bytes of state
# data followed by 206 big-endian offsets (412 bytes). The offsets are 205
# states plus the end of the last one (pstep.c psynfnd reads ofs[i + 1]).
# The byte meanings (tokens.h SY_*) are documented in
# ``omega_sim/tools/ccl/compiler.py``.


class SyntaxTable:
    """Parsed SYNTAX.DAT parser table.

    Attributes
    ----------
    states : list[bytes]
        The 205 per-state byte sequences.
    offsets : list[int]
        The 206 offsets (205 state starts and the end of the last state).
    data : bytes
        The 952-byte state data.
    raw : bytes
        The whole file; the compiler walks this, as the game walks its
        in-memory copy.
    """

    SIZE = 0x554              # 1364 bytes, full file
    DATA_TABLE_SIZE = 0x3B8   # 952 bytes of state payload
    OFFSET_TABLE_SIZE = 0x19C # 412 bytes = 206 BE shorts
    OFFSET_COUNT = OFFSET_TABLE_SIZE // 2   # 206
    STATE_COUNT = OFFSET_COUNT - 1          # 205

    def __init__(self, states, raw, offsets=None):
        self.states = states
        self.raw = raw
        self.data = raw[:self.DATA_TABLE_SIZE]
        self.offsets = offsets if offsets is not None else list(struct.unpack(
            '>%dh' % self.OFFSET_COUNT, raw[self.DATA_TABLE_SIZE:self.SIZE]))

    def __len__(self):
        return len(self.states)

    def __getitem__(self, index):
        return self.states[index]


def load_syntax(filepath):
    """Load SYNTAX.DAT and return a :class:`SyntaxTable`."""
    with open(filepath, 'rb') as fh:
        data = fh.read()
    if len(data) != SyntaxTable.SIZE:
        raise ValueError(
            f'{filepath}: SYNTAX.DAT wrong size {len(data)} '
            f'(expected {SyntaxTable.SIZE})'
        )
    offsets = list(struct.unpack(
        '>%dh' % SyntaxTable.OFFSET_COUNT, data[SyntaxTable.DATA_TABLE_SIZE:]))
    states = []
    for i in range(SyntaxTable.STATE_COUNT):
        start, end = offsets[i], offsets[i + 1]
        if not (0 <= start <= end <= SyntaxTable.DATA_TABLE_SIZE):
            raise ValueError(
                f'{filepath}: state {i} has invalid offset range [{start}, {end}]')
        states.append(bytes(data[start:end]))
    return SyntaxTable(states=states, raw=bytes(data), offsets=offsets)


# ================================================================
# .SIM Simulation Configuration (commons.h struct simcpu)
# ================================================================

SIM_SIZE = 272
NTANK = 15
TM_TEAM = 0x0F      # commons.h: the team in the low nibble
TM_PLACE = 4        # ... the place in the team in the high nibble


class SimConfig:
    """The 272-byte simulation image (``struct simcpu``, commons.h).

    ======  ====  =================================================
    +0      1     numtank (signed byte)
    +1      1     pad
    +2      1     numbatl: battles fought so far (unsigned byte)
    +3      1     pad
    +4      135   tanknam: 15 x 9 names (the roster; [0] the primary)
    +139    15    tkteams: team in the low nibble, place in the high
    +154    9     fldname
    +163    2     strty: the two teams' HQ start rows (0 = none)
    +165    2     strtx: their start columns
    +167    105   tkranks: 15 x 7 times finished in each place
    ======  ====  =================================================

    Attributes
    ----------
    number_of_tanks : int
        numtank.
    number_of_battles : int
        numbatl -- the number of battles FOUGHT so far (``endbatl.c``
        increments it, ``savesim.c`` resets it). It is not the number of
        battles to run; the game asks for that in a dialog.
    tank_names : list[str]
        15 roster names (tank files ``<name>.TNK`` in the .SIM's directory).
    tank_teams : list[tuple[int, int]]
        15 ``(team, place)`` pairs: the byte's low nibble (0 none, 1, 2)
        and high nibble. ``savesim.c`` numbers the tanks of each team
        1, 2, ... in roster order when the .SIM is saved from the editor;
        the battle gives each tank ``TANKNUM = place`` (``batlset.c``).
    battlefield_name : str
        fldname (``<name>.FLD`` in the .SIM's directory).
    start_rows, start_cols : list[int]
        strty/strtx: the HQ squares of team 1 and team 2. A row of 0 means
        the team has no HQ (``simstrt.c`` places TR_HQ only for non-zero
        rows); ``batlset.c`` sets ALLYHQY/ALLYHQX from them.
    tank_rankings : list[list[int]]
        tkranks: per tank, how often it finished in places 1..7.
    name, path : str
        The file's base name and full path ('' when not loaded from disk).
    raw : bytes or None
        The 272 bytes this image was parsed from, kept so that
        :func:`sim_bytes` can write back the bytes no field of this class
        models -- the two pad bytes and whatever sits behind the NUL of
        each name field. The game keeps them for the same reason: rdsim.c
        reads the record whole and wrtsim.c writes it whole, and a
        ``strcpy`` into ``tanknam[i]`` leaves the rest of the nine bytes
        as they were.
    """

    def __init__(self, number_of_tanks, number_of_battles, tank_names,
                 tank_teams, battlefield_name, tank_rankings, name='',
                 start_rows=None, start_cols=None, path='', pad=(0, 0),
                 raw=None):
        self.number_of_tanks = number_of_tanks
        self.number_of_battles = number_of_battles
        self.tank_names = tank_names
        self.tank_teams = tank_teams
        self.battlefield_name = battlefield_name
        self.tank_rankings = tank_rankings
        self.name = name
        self.start_rows = list(start_rows) if start_rows is not None else [0, 0]
        self.start_cols = list(start_cols) if start_cols is not None else [0, 0]
        self.path = path
        self.pad = tuple(pad)
        self.raw = bytes(raw) if raw is not None else None

    def active_tank_names(self):
        """Return only the names of the tanks actually in the battle."""
        return [n for n in self.tank_names[:self.number_of_tanks] if n]

    def team_of(self, i):
        """TEAMOF(i): the team (0 none, 1, 2) of roster entry ``i``."""
        return self.tank_teams[i][0] if i < len(self.tank_teams) else 0

    def place_of(self, i):
        """PLACEOF(i): the high nibble -- the tank's TANKNUM in battle."""
        return self.tank_teams[i][1] if i < len(self.tank_teams) else 0

    def team_byte(self, i):
        team, place = self.tank_teams[i] if i < len(self.tank_teams) else (0, 0)
        return (team & 0x0F) | ((place & 0x0F) << TM_PLACE)

    def hq_square(self, team):
        """``(row, col)`` of team 1 or 2's HQ, or None when the row is 0."""
        row = self.start_rows[team - 1]
        if not row:
            return None
        return row, self.start_cols[team - 1]

    def __repr__(self):
        return (f'SimConfig(tanks={self.number_of_tanks}, '
                f'battles={self.number_of_battles}, '
                f'battlefield={self.battlefield_name!r}, '
                f'active={self.active_tank_names()})')


def parse_sim(data, name='', path=''):
    """Parse a 272-byte simulation image (rdsim.c/rdsim2.c: read as is)."""
    if len(data) != SIM_SIZE:
        raise ValueError(f'.SIM file wrong size: {len(data)} (expected {SIM_SIZE})')
    numtank = struct.unpack('b', data[0:1])[0]
    numbatl = data[2]

    def text(raw):
        return raw.split(b'\x00', 1)[0].decode('ascii', errors='replace')

    tank_names = [text(data[4 + i * 9:4 + (i + 1) * 9]) for i in range(NTANK)]
    tank_teams = [(data[139 + i] & TM_TEAM, data[139 + i] >> TM_PLACE)
                  for i in range(NTANK)]
    return SimConfig(numtank, numbatl, tank_names, tank_teams,
                     text(data[154:163]),
                     [list(data[167 + i * 7:167 + (i + 1) * 7]) for i in range(NTANK)],
                     name=name, start_rows=list(data[163:165]),
                     start_cols=list(data[165:167]), path=path,
                     pad=(data[1], data[3]), raw=bytes(data))


def load_sim(filepath):
    """Load a .SIM file as the battle reads it (bytes unchanged)."""
    with open(filepath, 'rb') as fh:
        data = fh.read()
    sim_name = os.path.splitext(os.path.basename(filepath))[0].upper()
    return parse_sim(data, name=sim_name, path=filepath)


def sim_bytes(sim):
    """The 272-byte image for ``sim`` (wrtsim.c writes it whole).

    Every field of ``struct simcpu`` is written from ``sim``; the bytes
    no field covers come from ``sim.raw`` when the image was loaded from
    a file, so writing an untouched ``SimConfig`` back reproduces the
    file byte for byte. A name is written as ``strcpy`` writes it: the
    characters, a NUL, and the rest of the nine bytes left alone.
    """
    raw = getattr(sim, 'raw', None)
    if raw is not None and len(raw) == SIM_SIZE:
        buf = bytearray(raw)
    else:
        buf = bytearray(SIM_SIZE)

    def put_str(offset, width, text):
        encoded = text.encode('ascii')[:width - 1]
        buf[offset:offset + len(encoded)] = encoded
        buf[offset + len(encoded)] = 0

    buf[0] = sim.number_of_tanks & 0xFF
    buf[2] = sim.number_of_battles & 0xFF
    pad = getattr(sim, 'pad', (0, 0))
    buf[1], buf[3] = pad[0] & 0xFF, pad[1] & 0xFF
    for i in range(NTANK):
        put_str(4 + i * 9, 9,
                sim.tank_names[i] if i < len(sim.tank_names) else '')
    for i in range(NTANK):
        if i < len(sim.tank_teams):
            team, place = sim.tank_teams[i]
        else:
            team, place = 0, 0
        buf[139 + i] = (team & 0x0F) | ((place & 0x0F) << TM_PLACE)
    put_str(154, 9, sim.battlefield_name)
    rows = list(getattr(sim, 'start_rows', [0, 0]))
    cols = list(getattr(sim, 'start_cols', [0, 0]))
    buf[163], buf[164] = rows[0] & 0xFF, rows[1] & 0xFF
    buf[165], buf[166] = cols[0] & 0xFF, cols[1] & 0xFF
    for i in range(NTANK):
        row = sim.tank_rankings[i] if i < len(sim.tank_rankings) else [0] * 7
        for j in range(7):
            buf[167 + i * 7 + j] = (row[j] if j < len(row) else 0) & 0xFF
    return bytes(buf)


def save_sim(filepath, sim):
    """Write ``sim`` back unchanged, as the game does after a battle series
    (wrtsim.c). Use :func:`prepare_sim_for_save` first to reproduce the
    editor's "save simulation" (savesim.c).

    ``sim.raw`` is refreshed with what was written, so the image on disk
    and the one in memory stay the same bytes.
    """
    data = sim_bytes(sim)
    with open(filepath, 'wb') as fh:
        fh.write(data)
    sim.raw = data
    return data


def mask_sim_places(sim):
    """loadsim.c: the editor drops the place nibbles when it opens a .SIM."""
    for i in range(min(max(sim.number_of_tanks, 0), NTANK)):
        sim.tank_teams[i] = (sim.tank_teams[i][0], 0)
    return sim


def prepare_sim_for_save(sim):
    """savesim.c: number each team's tanks 1, 2, ... in roster order (only
    team bytes that hold nothing but the team get a place), clear the
    rankings and the battle counter."""
    b = c = 1
    for i in range(min(max(sim.number_of_tanks, 0), NTANK)):
        byte = sim.team_byte(i)
        if byte == 1:
            byte |= b << TM_PLACE
            b += 1
        if byte == 2:
            byte |= c << TM_PLACE
            c += 1
        sim.tank_teams[i] = (byte & TM_TEAM, (byte >> TM_PLACE) & 0x0F)
    sim.tank_rankings = [[0] * 7 for _ in range(NTANK)]
    sim.number_of_battles = 0
    return sim


def finishing_places(numtank, kill_order):
    """endbatl.c: the tkranks column each roster entry scores in a battle.

    ``kill_order`` lists roster indices in the order the tanks died
    (``killist``: simkill.c, usefuel.c). A tank that did not die gets
    column 0; the j-th tank to die gets ``min(6, numtank - j - 1)``.
    """
    dead = list(kill_order)
    places = []
    for i in range(numtank):
        if i in dead:
            places.append(min(6, numtank - dead.index(i) - 1))
        else:
            places.append(0)
    return places


def record_battle(sim, kill_order):
    """endbatl.c: add one battle's places to ``tkranks`` and count it."""
    n = min(max(sim.number_of_tanks, 0), NTANK)
    for i, col in enumerate(finishing_places(n, kill_order)):
        sim.tank_rankings[i][col] += 1
    sim.number_of_battles = (sim.number_of_battles + 1) & 0xFF
    return sim
