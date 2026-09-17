"""Authorized-tank file writer (``.TNK``, and ``.TN`` for O.S.I. tanks).

What the game does when it authorizes a design (``authscr.c`` authvfy):

1. ``crdchk`` -- every one of the five parts must be chosen (non-zero) and
   the parts and special items must fit the budget (clearance x 1000
   credits, 15000 from clearance 10 on), priced with ``dsgscr.c`` parts[].
2. ``parsprg`` -- compile (:class:`~omega_sim.tools.ccl.compiler.CCLCompiler`).
   No code at all is ER_NOAI.
3. Append FOUR ZERO BYTES to the program (opcode 0 behaves like RESUME,
   so running off the end returns or restarts).
4. ``wrttnk`` (prserr.c) -- the 128-byte header, then the program with
   the pad; then ``wrtsym`` writes ``<name>.SYM``.

Header layout (prserr.c wrttnk, ldtnk.c):

::

    offset  size  field
    ------  ----  ---------------------------------------------------------
    0x00    2     password, zero when written (not in the checksum)
    0x02    5     parts: tank class, fuel cells, drive, weapon, scanner
    0x07    9     special items (non-zero = fitted)
    0x10    2     length including the header, LITTLE-endian
    0x12    1     checksum: bytes 2..end sum to 0 mod 256
    0x13    1     version, 1
    0x14    108   zero
    0x80    ...   program + 4 zero bytes

The game loads user tanks as ``<name>.TNK`` and needs the ``.SYM`` beside
it for test runs and evaluations (``simstrt.c``).
"""

from dataclasses import dataclass, field
from typing import List


HEADER_SIZE = 0x80
PAD = b'\0\0\0\0'

# dsgscr.c parts[]: the live entries (pt_cnt) and costs of each row, in
# cybpart[] order (tnkrec.h PART_CLASS..PART_SCANNER), then PART_SPECIAL.
PART_COUNTS = (11, 8, 11, 9, 11)
PART_COSTS = (
    (0, 200, 350, 500, 650, 750, 825, 975, 1100, 1500, 2000),   # tank class
    (0, 20, 60, 100, 140, 180, 250, 300, 0, 0, 0),              # fuel cells
    (0, 150, 275, 400, 525, 700, 900, 1200, 1500, 2000, 2500),  # drive
    (0, 175, 250, 475, 675, 750, 900, 1300, 1800, 0, 0),        # weapon
    (0, 100, 150, 225, 300, 375, 500, 650, 750, 850, 1000),     # scanner
)
SPECIAL_COSTS = (250, 325, 375, 450, 500, 750, 800, 1450, 1975)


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

    @property
    def parts(self):
        return (self.tank_class, self.fuel_cells, self.drive_system,
                self.weapon, self.scanner)

    def check_parts(self) -> None:
        """Refuse part numbers the design screen cannot produce
        (``dsgscr.c`` pt_cnt: class/drive/scanner 0..10, fuel 0..7,
        weapon 0..8). The game indexes its tables with them unchecked."""
        names = ('tank_class', 'fuel_cells', 'drive_system', 'weapon', 'scanner')
        for name, value, count in zip(names, self.parts, PART_COUNTS):
            if not 0 <= value < count:
                raise ValueError(f'{name}={value} out of range (0..{count - 1})')

    def cost(self) -> int:
        """What the chassis costs (``authscr.c`` crdchk)."""
        self.check_parts()
        total = sum(PART_COSTS[i][p] for i, p in enumerate(self.parts))
        total += sum(c for c, s in zip(SPECIAL_COSTS, self.special_items) if s)
        return total


def credits_for_clearance(clearance: int) -> int:
    """``authscr.c`` crdchk: 1000 credits per clearance level, 15000 from 10."""
    return 15000 if clearance >= 10 else clearance * 1000


def check_credits(hardware: TankHardware, clearance: int) -> None:
    """``authscr.c`` crdchk: ER_NOCHASSIS / ER_BUDGET as ValueError."""
    if not all(hardware.parts):
        raise ValueError("You are missing one or more items from your tank's "
                         "chassis.  Please complete your tank before "
                         "authorizing it.")
    if hardware.cost() > credits_for_clearance(clearance):
        raise ValueError("The cost of your tank's chassis exceeds your "
                         "available budget.  Please reduce the size of your "
                         "chassis.")


def build_tank_file(pcode: bytes, hardware: TankHardware, *, pad: bool = True) -> bytes:
    """Return the tank file bytes for compiled ``pcode``.

    ``pcode`` is what :meth:`CCLCompiler.compile` returns; the game's
    4 zero bytes are appended here (``authscr.c``) unless ``pad`` is
    False (for a program that already carries them). An empty program is
    ER_NOAI.
    """
    body = bytes(pcode) + (PAD if pad else b'')
    if not pcode:
        raise ValueError('Your tank must be given intelligence before it can '
                         'be authorized.')
    total_size = HEADER_SIZE + len(body)
    if total_size >= 0x10000:
        raise ValueError(f'tank file too large: {total_size} bytes (max 65535)')

    buf = bytearray(HEADER_SIZE)
    buf[0x02:0x07] = bytes(hardware.parts)
    buf[0x07:0x10] = bytes(hardware.special_items)
    buf[0x10] = total_size & 0xFF
    buf[0x11] = (total_size >> 8) & 0xFF
    buf[0x13] = 1
    full = buf + bytearray(body)
    # wrttnk sums the whole header with hdr[18] = 0 (hdr[0..1] are zero).
    full[0x12] = (-(sum(full) & 0xFF)) & 0xFF
    assert sum(full[2:]) & 0xFF == 0, 'checksum calculation failed'
    return bytes(full)
