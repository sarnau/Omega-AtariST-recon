"""Print a summary of a cybertank: chassis, equipment, and a p-code
opcode histogram so you can see at a glance what a mystery .TN actually
does when you drop it on the battlefield.

Usage::

    python -m omega_sim.tools.inspect_cli OGRE
    python -m omega_sim.tools.inspect_cli EIDOLON --histogram

Pairs naturally with ``disasm_cli`` (which prints the full listing)
and with ``tournament_cli`` (which shows how the tank actually fares
against others).
"""

import argparse
import os
import sys
from collections import Counter

from omega_sim.config import (
    DRIVE_NAMES, SCANNER_NAMES, SPECIAL_NAMES,
    TANK_CLASS_NAMES, WEAPON_NAMES,
)
from omega_sim.data.game_data import GameData
from omega_sim.tools.disasm import IllegalOpcodeError, PcodeDisassembler


_DEFAULT_DISK = os.path.abspath(
    os.path.join(os.path.dirname(__file__), '..', '..', 'disk')
)


def _safe_name(table, idx):
    """Return ``table[idx]`` or a placeholder if it's out of range."""
    if 0 <= idx < len(table):
        return table[idx]
    return f'#{idx}'


def inspect_tank(game_data, tank_name, *, histogram=False, out=sys.stdout):
    """Write a tank summary to ``out``. Returns 0 on success, 2 on error."""
    try:
        tank = game_data.load_tank(tank_name, strict=False)
    except (FileNotFoundError, ValueError) as e:
        print(f'error: {e}', file=sys.stderr)
        return 2

    print(f'=== {tank.name} ===', file=out)
    print(f'  Class:    {_safe_name(TANK_CLASS_NAMES, tank.tank_class)} '
          f'(idx {tank.tank_class})', file=out)
    print(f'  Weapon:   {_safe_name(WEAPON_NAMES, tank.weapon)} '
          f'(idx {tank.weapon})', file=out)
    print(f'  Scanner:  {_safe_name(SCANNER_NAMES, tank.scanner)} '
          f'(idx {tank.scanner})', file=out)
    print(f'  Drive:    {_safe_name(DRIVE_NAMES, tank.drive_system)} '
          f'(idx {tank.drive_system})', file=out)
    print(f'  Fuel:     {tank.fuel_cells} cell(s)', file=out)

    equipped = [
        SPECIAL_NAMES[i]
        for i in range(len(SPECIAL_NAMES))
        if i < len(tank.special_items) and tank.special_items[i]
    ]
    print(f'  Specials: {", ".join(equipped) if equipped else "(none)"}',
          file=out)
    print(f'  P-code:   {len(tank.pcode)} byte(s)', file=out)
    for problem in tank.problems:
        print(f'  Warning:  {problem} (the game refuses this tank)', file=out)

    if not histogram:
        return 0

    if game_data.newsyn is None:
        print('error: NEW_SYN.DAT not available — cannot decode opcodes',
              file=sys.stderr)
        return 2

    disasm = PcodeDisassembler(game_data.newsyn)
    counts = Counter()
    mnemonics = {}
    offset = 0
    code = tank.pcode[:disasm.program_end(tank.pcode)]  # without the pad
    while offset < len(code):
        opcode_byte = code[offset]
        counts[opcode_byte] += 1
        try:
            new_offset, line = disasm.disassemble(code, offset)
        except (IllegalOpcodeError, IndexError):
            print(f'  ; disassembly stopped at {offset}: illegal opcode',
                  file=out)
            break
        # First uppercase word after the L#### label + tab is a
        # reasonable one-token mnemonic for the histogram.
        if opcode_byte not in mnemonics:
            body = line.split('\t', 1)[-1] if '\t' in line else line
            words = [w for w in body.split() if w]
            mnemonics[opcode_byte] = words[0] if words else '?'
        offset = new_offset

    print(file=out)
    print('  Opcode histogram (top 15):', file=out)
    for opcode_byte, n in counts.most_common(15):
        print(f'    0x{opcode_byte:02x}  {n:4d}  '
              f'{mnemonics.get(opcode_byte, "?")}', file=out)
    print(f'  Total opcodes: {sum(counts.values())} '
          f'({len(counts)} distinct)', file=out)
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(
        prog='omega_sim.tools.inspect_cli',
        description='Inspect a cybertank (chassis, equipment, opcode stats).',
    )
    ap.add_argument('tank', help='Tank name (case-insensitive)')
    ap.add_argument('--disk-path', default=_DEFAULT_DISK,
                    help='Path to OMEGA game disk (default: %(default)s)')
    ap.add_argument('--histogram', action='store_true',
                    help='Also print an opcode histogram from the p-code')
    args = ap.parse_args(argv)

    disk_path = os.path.abspath(args.disk_path)
    if not os.path.isdir(disk_path):
        print(f'error: disk path {disk_path!r} is not a directory',
              file=sys.stderr)
        return 2

    gd = GameData(disk_path, load_assets=False)
    return inspect_tank(gd, args.tank, histogram=args.histogram)


if __name__ == '__main__':
    sys.exit(main())
