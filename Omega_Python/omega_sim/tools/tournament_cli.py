"""CLI entry point for the round-robin tournament runner.

Usage::

    python -m omega_sim.tools.tournament_cli OGRE EIDOLON PANDA MIRAGE \\
        --rounds 4 --seed 42 --matrix

Or run every campaign tank against every other::

    python -m omega_sim.tools.tournament_cli --all --rounds 2

Prints a live per-match progress line, then a ranking table (and
optionally a full pairwise win matrix) at the end.
"""

import argparse
import glob
import os
import sys

from omega_sim.data.game_data import GameData
from omega_sim.tools.battle import DEFAULT_MAX_TICKS
from omega_sim.tools.tournament import (
    format_matrix, format_ranking_table, run_tournament,
)


_DEFAULT_DISK = os.path.abspath(
    os.path.join(os.path.dirname(__file__), '..', '..', 'disk')
)


def _discover_campaign_tanks(disk_path: str):
    """Return the list of .TN names (no extension) in ``disk_path``."""
    paths = sorted(glob.glob(os.path.join(disk_path, '*.TN')))
    return [os.path.splitext(os.path.basename(p))[0] for p in paths]


def main(argv=None):
    ap = argparse.ArgumentParser(
        prog='omega_sim.tools.tournament_cli',
        description='Run a round-robin OMEGA tournament over N tanks.',
    )
    ap.add_argument('tanks', nargs='*',
                    help='Tank names (>=2). Case-insensitive. '
                         'Omit with --all to run every campaign tank.')
    ap.add_argument('--all', action='store_true',
                    help='Use every .TN tank in the disk directory')
    ap.add_argument('--disk-path', default=_DEFAULT_DISK,
                    help='Path to OMEGA game disk (default: %(default)s)')
    ap.add_argument('--battlefield', default='AUSTIN',
                    help='Battlefield name (default: %(default)s)')
    ap.add_argument('--rounds', type=int, default=2,
                    help='Matches per pair (default: 2 — home + away)')
    ap.add_argument('--max-ticks', type=int, default=DEFAULT_MAX_TICKS,
                    help='Per-match tick budget (default: %(default)s)')
    ap.add_argument('--seed', type=int, default=42,
                    help='RNG seed (each match uses seed+match_index)')
    ap.add_argument('--quiet', action='store_true',
                    help='Suppress per-match progress output')
    ap.add_argument('--matrix', action='store_true',
                    help='Print the win matrix after the ranking')
    args = ap.parse_args(argv)

    disk_path = os.path.abspath(args.disk_path)
    if not os.path.isdir(disk_path):
        ap.error(f'disk path {disk_path!r} is not a directory')

    if args.all:
        if args.tanks:
            ap.error('--all is mutually exclusive with explicit tank names')
        tank_names = _discover_campaign_tanks(disk_path)
    else:
        tank_names = [t.upper() for t in args.tanks]

    if len(tank_names) < 2:
        ap.error('need at least 2 tanks (got %d)' % len(tank_names))

    gd = GameData(disk_path, load_assets=False)

    print(f'Tournament: {len(tank_names)} tanks × {args.rounds} round(s) '
          f'on {args.battlefield}  (seed={args.seed})')

    def progress(n, total, a, b, result):
        if args.quiet:
            return
        if result.timed_out and result.winner_team <= 0:
            tag = 'TIMEOUT'
        elif result.winner_team == -1:
            tag = 'DRAW'
        else:
            winner_name = a if result.winner_team == 1 else b
            tag = f'WIN {winner_name}'
        print(f'[{n:3d}/{total}] {a:<12} vs {b:<12} {tag:<14} '
              f'ticks={result.ticks}', flush=True)

    result = run_tournament(
        gd, tank_names,
        battlefield_name=args.battlefield,
        rounds=args.rounds,
        max_ticks=args.max_ticks,
        seed=args.seed,
        progress=progress,
    )

    print()
    print(format_ranking_table(result))
    if args.matrix:
        print()
        print('Win matrix (row beat column):')
        print(format_matrix(result, tank_names))
    return 0


if __name__ == '__main__':
    sys.exit(main())
