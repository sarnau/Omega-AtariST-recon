"""CLI entry point for the VM step-tracer.

Usage::

    python -m omega_sim.tools.trace_cli --tank1 OGRE --tank2 EIDOLON \\
        --ticks 300 --only OGRE

Runs a short headless battle between two tanks and prints every CCL
instruction each one executes. Pair with ``--only NAME`` to watch a
single tank, or omit to see both interleaved.
"""

import argparse
import os
import sys

from omega_sim.data.game_data import GameData
from omega_sim.tools.battle import build_state, run_headless_battle
from omega_sim.tools.trace import VmTracer


_DEFAULT_DISK = os.path.abspath(
    os.path.join(os.path.dirname(__file__), '..', '..', 'disk')
)


def main(argv=None):
    ap = argparse.ArgumentParser(
        prog='omega_sim.tools.trace_cli',
        description='Print the CCL opcodes executed by each tank during '
                    'a short battle.',
    )
    ap.add_argument('--disk-path', default=_DEFAULT_DISK,
                    help='Path to OMEGA game disk (default: %(default)s)')
    ap.add_argument('--tank1', required=True, help='First tank name')
    ap.add_argument('--tank2', required=True, help='Second tank name')
    ap.add_argument('--battlefield', default='AUSTIN',
                    help='Battlefield name (default: %(default)s)')
    ap.add_argument('--ticks', type=int, default=200,
                    help='Max ticks to simulate (default: 200)')
    ap.add_argument('--seed', type=int, default=42,
                    help='RNG seed for reproducible traces')
    ap.add_argument('--only', action='append', default=None,
                    help='Limit trace to this tank name (repeatable)')
    args = ap.parse_args(argv)

    disk_path = os.path.abspath(args.disk_path)
    if not os.path.isdir(disk_path):
        print(f'error: disk path {disk_path!r} is not a directory',
              file=sys.stderr)
        return 2

    gd = GameData(disk_path, load_assets=False)
    if gd.newsyn is None:
        print('error: NEW_SYN.DAT not found', file=sys.stderr)
        return 2

    state = build_state(
        gd, [args.tank1.upper(), args.tank2.upper()],
        args.battlefield, teams=[1, 2], seed=args.seed,
    )

    tank_filter = None
    if args.only:
        tank_filter = {n.upper() for n in args.only}

    tracer = VmTracer(gd.newsyn, tank_filter=tank_filter, out=sys.stdout)
    state.trace_hook = tracer.hook

    result = run_headless_battle(state, max_ticks=args.ticks)

    print(file=sys.stderr)
    print(f'--- trace complete: {len(tracer.lines)} instruction(s), '
          f'{result.ticks} tick(s) ---', file=sys.stderr)
    if result.timed_out:
        print('--- battle timed out (no winner) ---', file=sys.stderr)
    elif result.winner_team > 0:
        print(f'--- team {result.winner_team} won ---', file=sys.stderr)
    elif result.winner_team == -1:
        print('--- draw ---', file=sys.stderr)
    return 0


if __name__ == '__main__':
    sys.exit(main())
