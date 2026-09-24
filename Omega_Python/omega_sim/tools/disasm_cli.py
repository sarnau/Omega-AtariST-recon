"""Command-line entry point for the CCL p-code disassembler.

Usage::

    python -m omega_sim.tools.disasm_cli [--disk-path DIR] TANK_NAME

Loads ``TANK_NAME.TN`` (or ``.TNK``) from the disk directory, then prints
its program as the game lists it (``shwcode.c``). The 4 zero bytes the
game appends to every program are not listed unless ``--with-pad``.
"""

import argparse
import os
import sys

from omega_sim.data.game_data import GameData
from omega_sim.tools.disasm import IllegalOpcodeError, PcodeDisassembler


_DEFAULT_DISK = os.path.join(os.path.dirname(__file__), '..', '..', 'disk')


def main(argv=None):
    parser = argparse.ArgumentParser(
        prog='omega_sim.tools.disasm_cli',
        description='Disassemble an authorized OMEGA cybertank (.TN) file.',
    )
    parser.add_argument('tank', help='Tank name (e.g. OGRE, EIDOLON) — case-insensitive')
    parser.add_argument('--disk-path', default=_DEFAULT_DISK,
                        help='Path to the OMEGA game disk directory (default: %(default)s)')
    parser.add_argument('--no-labels', action='store_true',
                        help='Hide L#### labels in front of each line')
    parser.add_argument('--game-labels', action='store_true',
                        help='Print branch targets as LABL-<n>, as the game does')
    parser.add_argument('--optional', action='store_true',
                        help='Also show optional words (the game never does)')
    parser.add_argument('--sym',
                        help='A .SYM file for variable and label names')
    parser.add_argument('--with-pad', action='store_true',
                        help="Also list the game's 4 trailing zero bytes")
    args = parser.parse_args(argv)

    disk_path = os.path.abspath(args.disk_path)
    if not os.path.isdir(disk_path):
        print(f'error: disk path {disk_path!r} is not a directory', file=sys.stderr)
        return 2

    game = GameData(disk_path, load_assets=False)
    if game.newsyn is None:
        print('error: NEW_SYN.DAT not found in disk path', file=sys.stderr)
        return 2

    try:
        tank = game.load_tank(args.tank, strict=False)
    except (FileNotFoundError, ValueError) as e:
        print(f'error: {e}', file=sys.stderr)
        return 2
    for problem in tank.problems:
        print(f'; warning: {problem} (the game refuses this tank)')

    symbols = None
    if args.sym:
        with open(args.sym, 'rb') as fh:
            symbols = fh.read()
    disasm = PcodeDisassembler(game.newsyn, symbols,
                               label_style='game' if args.game_labels else 'hex')
    pcode = (tank.pcode if args.with_pad
             else tank.pcode[:disasm.program_end(tank.pcode)])
    print(f'; {tank.name} ({len(pcode)} bytes of p-code)')
    try:
        for _offset, line in disasm.disassemble_all(
                pcode, show_label=not args.no_labels,
                show_optional=args.optional):
            print(line)
    except IllegalOpcodeError as e:
        print(f'; disassembly stopped: {e}', file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
