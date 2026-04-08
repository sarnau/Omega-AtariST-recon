"""Command-line entry point for the CCL p-code disassembler.

Usage::

    python -m omega_sim.tools.disasm_cli [--disk-path DIR] TANK_NAME

Loads ``TANK_NAME.TN`` (or ``.TNK``) from the disk directory, then prints
its full disassembly to stdout.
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
        tank = game.load_tank(args.tank)
    except FileNotFoundError as e:
        print(f'error: {e}', file=sys.stderr)
        return 2

    print(f'; {tank.name} ({len(tank.pcode)} bytes of p-code)')
    disasm = PcodeDisassembler(game.newsyn)
    try:
        for _offset, line in disasm.disassemble_all(tank.pcode, show_label=not args.no_labels):
            print(line)
    except IllegalOpcodeError as e:
        print(f'; disassembly stopped: {e}', file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
