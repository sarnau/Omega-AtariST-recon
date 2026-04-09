"""``.TN`` authorized-tank file writer.

Wraps a compiled p-code buffer (from :class:`CCLCompiler`) in the
128-byte header that Omega's runtime expects, computes the checksum,
and returns the full file bytes.

File format (verified against shipped PANDA.TN / EIDOLON.TN / etc.
via ``file_readers.load_tank``):

::

    offset  size  field
    ------  ----  ---------------------------------------------------------
    0x00    2     password hash (zeroed during checksum calc; 0x0000 in
                  the stock shipped tanks)
    0x02    1     tankClass
    0x03    1     fuelCells
    0x04    1     driveSystem
    0x05    1     weapon
    0x06    1     scanner
    0x07    9     special items (one byte each, non-zero = equipped)
    0x10    2     fileSize (LITTLE-endian — the ONLY little-endian field
                  in the entire game; everything else is big-endian)
    0x12    1     checksum (chosen so sum(bytes 0..end) & 0xFF == 0 after
                  the password hash has been zeroed)
    0x13    1     version (must be 1)
    0x14    108   zero padding to 0x80
    0x80    ...   p-code body (variable length)

I verified the header layout by inspecting ``disk/PANDA.TN``:

.. code-block:: text

    00 00 0a 07 01 06 0a 01 00 00 00 00 00 00 00 09  <- 0x00..0x0F
    df 01 66 01 00 00 00 00 00 00 00 00 00 00 00 00  <- 0x10..0x1F
    (zeros through 0x7F, then p-code)

``df 01`` at 0x10 is little-endian 0x01DF = 479 = the file length. ``66``
at 0x12 is the checksum; ``01`` at 0x13 is the version. Bytes 0x14..0x7F
are all zero in PANDA.TN, so that's what we write too.

The writer deliberately does NOT try to encode a tank name — the
original game derives that from the filename on disk. The capability
name from the first CCL label is useful for the CLI to pick the
output filename but has no in-file representation.
"""

from dataclasses import dataclass, field
from typing import List


HEADER_SIZE = 0x80


@dataclass
class TankHardware:
    """The six-byte equipment block at file offset 0x02.

    Every field is a single unsigned byte whose meaning comes from the
    in-game garage menus — see ``disk/CATALOG.BTX`` for the full
    descriptive strings. The defaults below mirror the stock PANDA
    loadout (tank class 0x0A, 7 fuel cells, drive 1, weapon 6, scanner
    0x0A) so that a newly authored ``.TN`` file behaves sensibly in
    the simulator even if the user hasn't picked a custom build.
    """

    tank_class: int = 0x0A
    fuel_cells: int = 7
    drive_system: int = 1
    weapon: int = 6
    scanner: int = 0x0A
    special_items: List[int] = field(
        default_factory=lambda: [0] * 9
    )

    def __post_init__(self) -> None:
        # Catch obvious programmer errors before we bake them into
        # a binary file that'll hit the real game.
        for field_name in ('tank_class', 'fuel_cells',
                           'drive_system', 'weapon', 'scanner'):
            value = getattr(self, field_name)
            if not (0 <= value <= 0xFF):
                raise ValueError(
                    f'{field_name}={value} out of byte range'
                )
        if len(self.special_items) != 9:
            raise ValueError(
                f'special_items must have exactly 9 entries, '
                f'got {len(self.special_items)}'
            )
        for i, s in enumerate(self.special_items):
            if not (0 <= s <= 0xFF):
                raise ValueError(
                    f'special_items[{i}]={s} out of byte range'
                )


def build_tank_file(pcode: bytes, hardware: TankHardware) -> bytes:
    """Return the full ``.TN`` file bytes for a compiled tank.

    The p-code buffer is copied verbatim at offset 0x80; the writer
    populates the 128-byte header and computes the checksum.

    Parameters
    ----------
    pcode:
        Raw p-code from :meth:`CCLCompiler.compile`. Must be short
        enough that the total file fits in a little-endian uint16
        (i.e. ``len(pcode) + 0x80 < 0x10000``).
    hardware:
        The tank's equipment configuration. Used to populate
        offsets 0x02..0x0F.
    """

    total_size = HEADER_SIZE + len(pcode)
    if total_size >= 0x10000:
        # The fileSize field is LE 16-bit. If we overflow it the
        # original loader will read a garbage length and refuse to
        # parse the file. Catch this before it becomes a mystery.
        raise ValueError(
            f'tank file too large: {total_size} bytes (max 65535)'
        )

    buf = bytearray(HEADER_SIZE)

    # 0x00..0x01 — password hash. Shipped tanks all leave this at
    # 0x0000 (PANDA.TN confirms) and the checksum algorithm zeroes
    # it anyway, so we just keep it at zero.
    buf[0x00] = 0
    buf[0x01] = 0

    # 0x02..0x06 — five-byte hardware block.
    buf[0x02] = hardware.tank_class
    buf[0x03] = hardware.fuel_cells
    buf[0x04] = hardware.drive_system
    buf[0x05] = hardware.weapon
    buf[0x06] = hardware.scanner

    # 0x07..0x0F — nine-byte special-items block.
    for i, s in enumerate(hardware.special_items):
        buf[0x07 + i] = s

    # 0x10..0x11 — LITTLE-endian file size. This is the only
    # little-endian field in the whole game so don't reach for a
    # big-endian ``struct.pack('>H', …)`` out of habit.
    buf[0x10] = total_size & 0xFF
    buf[0x11] = (total_size >> 8) & 0xFF

    # 0x12 — checksum placeholder (filled in below).
    buf[0x12] = 0

    # 0x13 — version. The loader in ``file_readers.load_tank`` refuses
    # anything other than ``1``; the shipped tanks all carry that.
    buf[0x13] = 1

    # 0x14..0x7F — zero padding. Already zero from the ``bytearray``
    # construction above; documenting for clarity.

    # Concatenate header + body so the checksum can see the whole file.
    full = buf + bytearray(pcode)

    # Checksum: the byte at 0x12 is whatever makes ``sum(all bytes) & 0xFF``
    # equal zero *with the password hash zeroed* — which it already is.
    # So we sum everything with 0x12 holding zero, then replace 0x12 with
    # the two's complement of that sum's low byte.
    running = sum(full) & 0xFF
    full[0x12] = (-running) & 0xFF

    # Sanity: this assertion is the whole reason we run the checksum
    # algorithm here. If it ever fires we've miscomputed the field.
    assert sum(full) & 0xFF == 0, 'checksum calculation failed'

    return bytes(full)
