"""CLI wrapper for :mod:`omega_sim.tools.ccl.formatter`.

Usage::

    python -m omega_sim.tools.ccl_format_cli OGRE
    python -m omega_sim.tools.ccl_format_cli disk/USER/MYTANK.TN

Takes a tank name (``<name>.TN`` or ``<name>.TNK`` under ``disk/`` or
``disk/USER``) or an explicit path, lists its program the way the game
does (``shwcode.c``) through ``format_pcode``, and writes the CCL source
to stdout.

The program is the header's length (``ldtnk.c``) less the 4 zero bytes the
game appends when it writes a tank; nothing else is trimmed, so a final
operand of 0 stays. The output compiles back to the same bytes (the game
numbers user variables in first-use order, and so does the listing).

Typical invocation::

    python -m omega_sim.tools.ccl_format_cli OGRE > ogre.ccl
    python -m omega_sim.tools.ccl_compile_cli ogre.ccl -o OGRE2.TNK
"""

import argparse
import os
import sys

from omega_sim.data.file_readers import load_newsyn, load_tank
from omega_sim.tools.ccl.formatter import format_pcode
from omega_sim.tools.disasm import PcodeDisassembler


_DEFAULT_DISK = os.path.abspath(
    os.path.join(os.path.dirname(__file__), '..', '..', 'disk')
)


def _resolve_tank_path(ident: str, disk_path: str) -> str:
    """Turn a ``OGRE``-style name or explicit path into a ``.TN`` path.

    Mirrors the discovery rules other CLIs in this package use so
    an author can type ``ccl_format_cli OGRE`` and have it Just
    Work, while still letting ``ccl_format_cli path/to/foo.TN`` win
    when given an explicit file.
    """
    if os.path.isfile(ident):
        return ident
    for directory in (disk_path, os.path.join(disk_path, 'USER')):
        if not os.path.isdir(directory):
            continue
        for ext in ('.TN', '.TNK'):
            want = ident.upper() + ext
            for f in sorted(os.listdir(directory)):
                if f.upper() == want:
                    return os.path.join(directory, f)
    raise FileNotFoundError(
        f'cannot find {ident!r} as either a direct path or a tank '
        f'name under {disk_path}'
    )


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(
        prog='omega_sim.tools.ccl_format_cli',
        description='List a tank file (.TN/.TNK) as CCL source.',
    )
    ap.add_argument('tank',
                    help='Tank name (e.g. OGRE) or explicit path to a .TN file')
    ap.add_argument('--disk-path', default=_DEFAULT_DISK,
                    help='Path to OMEGA game disk (default: %(default)s)')
    ap.add_argument('--entry-label', default='ENTRY',
                    help='Name to use for the offset-0 label '
                         '(default: %(default)s)')
    args = ap.parse_args(argv)

    disk_path = os.path.abspath(args.disk_path)
    if not os.path.isdir(disk_path):
        print(f'error: disk path {disk_path!r} is not a directory',
              file=sys.stderr)
        return 2

    try:
        tank_path = _resolve_tank_path(args.tank, disk_path)
    except FileNotFoundError as exc:
        print(f'error: {exc}', file=sys.stderr)
        return 2

    newsyn_path = os.path.join(disk_path, 'NEW_SYN.DAT')
    if not os.path.isfile(newsyn_path):
        print(f'error: NEW_SYN.DAT not found at {newsyn_path!r}',
              file=sys.stderr)
        return 2

    try:
        tank = load_tank(tank_path, strict=False)
    except ValueError as exc:
        print(f'error: {exc}', file=sys.stderr)
        return 2
    for problem in tank.problems:
        print(f'warning: {tank_path}: {problem} (the game refuses this tank)',
              file=sys.stderr)
    newsyn = load_newsyn(newsyn_path)
    disasm = PcodeDisassembler(newsyn)

    # Only the game's 4-byte pad is dropped (authscr.c appends it).
    pcode = tank.pcode[:disasm.program_end(tank.pcode)]

    source = format_pcode(pcode, disasm, entry_label=args.entry_label)
    sys.stdout.write(source)
    return 0


if __name__ == '__main__':
    sys.exit(main())
