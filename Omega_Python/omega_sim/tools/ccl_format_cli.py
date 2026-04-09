"""CLI wrapper for :mod:`omega_sim.tools.ccl.formatter`.

Usage::

    python -m omega_sim.tools.ccl_format_cli OGRE
    python -m omega_sim.tools.ccl_format_cli disk/USER/MYTANK.TN

Takes a tank name (looked up under ``disk/`` like the rest of the
CLIs) or an explicit path to a ``.TN`` file, runs the disassembler
over its p-code, pretty-prints the result through
``format_pcode``, and writes the canonical CCL source to stdout.

Round-trip guarantee: the output is itself valid CCL source. Pipe
it back through ``ccl_compile_cli`` and the resulting bytes match
the original file (modulo the 4-byte trailing zero pad that ``.TN``
files carry as file-level slack).

Typical invocation::

    python -m omega_sim.tools.ccl_format_cli OGRE > /tmp/ogre.ccl
    python -m omega_sim.tools.ccl_compile_cli /tmp/ogre.ccl
    cmp disk/OGRE.TN /tmp/ogre.TN    # identical except for the trailer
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
    for candidate in (
        os.path.join(disk_path, f'{ident.upper()}.TN'),
        os.path.join(disk_path, 'USER', f'{ident.upper()}.TN'),
    ):
        if os.path.isfile(candidate):
            return candidate
    raise FileNotFoundError(
        f'cannot find {ident!r} as either a direct path or a tank '
        f'name under {disk_path}'
    )


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(
        prog='omega_sim.tools.ccl_format_cli',
        description='Pretty-print a .TN file as canonical CCL source.',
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

    tank = load_tank(tank_path)
    newsyn = load_newsyn(newsyn_path)
    disasm = PcodeDisassembler(newsyn)

    # The trailing 0x00 pad in shipped .TN files decodes to spurious
    # RESUMEs in the formatter — see the .TN round-trip test for the
    # full explanation. Trim them off here so the pretty source ends
    # at the last real instruction.
    end = len(tank.pcode)
    while end > 0 and tank.pcode[end - 1] == 0x00:
        end -= 1
    pcode = tank.pcode[:end]

    source = format_pcode(pcode, disasm, entry_label=args.entry_label)
    sys.stdout.write(source)
    return 0


if __name__ == '__main__':
    sys.exit(main())
