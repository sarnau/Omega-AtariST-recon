"""Command-line entry point for the CCL → ``.TN`` compiler.

Usage::

    python -m omega_sim.tools.ccl_compile_cli [options] SOURCE.CCL

Reads a CCL source file, runs it through the full four-stage pipeline
(tokenize → pass-1 symbols → pass-2 SYNTAX.DAT walker → ``.TN`` writer),
and writes the resulting authorized-tank file next to the source.

Why this is a separate tool rather than a flag on ``main.py``: the
main simulator already has two invocation patterns (battle and
tournament) and lives in the hot path; grafting a compiler onto it
would drag in SYNTAX.DAT parsing for users who just want to run a
battle. A dedicated entry point keeps the boundaries clean and lets
the compiler evolve (say, adding a ``--disasm`` diagnostic flag)
without destabilizing the simulator CLI.

Typical usage::

    # Compile disk/USER/BEELINEH.CAP into disk/USER/BEELINEH.TN
    python -m omega_sim.tools.ccl_compile_cli disk/USER/BEELINEH.CAP

    # Custom output path and hardware configuration
    python -m omega_sim.tools.ccl_compile_cli -o out.TN \\
        --tank-class 10 --weapon 6 --scanner 10 disk/USER/MYTANK.CCL
"""

import argparse
import os
import sys

from omega_sim.data.file_readers import load_syntax
from omega_sim.tools.ccl.compiler import CCLCompileError, CCLCompiler
from omega_sim.tools.ccl.symbols import CCLSymbolError, collect_symbols
from omega_sim.tools.ccl.tank_writer import TankHardware, build_tank_file
from omega_sim.tools.ccl.tokenizer import CCLSyntaxError, tokenize


# Default disk-relative path to SYNTAX.DAT, same convention other CLI
# tools in this package use. Letting the caller override it makes the
# tool testable against the copy in a unit-test fixture directory.
_DEFAULT_DISK = os.path.abspath(
    os.path.join(os.path.dirname(__file__), '..', '..', 'disk')
)


def _build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog='omega_sim.tools.ccl_compile_cli',
        description='Compile a CCL source file into an authorized '
                    'OMEGA cybertank (.TN) file.',
    )
    parser.add_argument('source', help='Path to a .CCL or .CAP source file')
    parser.add_argument('-o', '--output',
                        help='Output .TN path (default: source with .TN '
                             'extension in the same directory)')
    parser.add_argument('--syntax-dat',
                        default=os.path.join(_DEFAULT_DISK, 'SYNTAX.DAT'),
                        help='Path to SYNTAX.DAT (default: %(default)s)')

    # Hardware configuration. Defaults mirror the stock PANDA loadout
    # so an author who just wants "any legal tank" gets something
    # playable without thinking about it.
    hw = parser.add_argument_group('tank hardware (optional)')
    hw.add_argument('--tank-class', type=int, default=0x0A)
    hw.add_argument('--fuel-cells', type=int, default=7)
    hw.add_argument('--drive-system', type=int, default=1)
    hw.add_argument('--weapon', type=int, default=6)
    hw.add_argument('--scanner', type=int, default=0x0A)
    hw.add_argument('--special-items', default='',
                    help='Comma-separated list of up to 9 integers '
                         '(0 = absent, non-zero = equipped). '
                         'Missing entries default to 0.')

    parser.add_argument('-v', '--verbose', action='store_true',
                        help='Print symbol-table summary and p-code byte count')
    parser.add_argument('--emit-map', action='store_true',
                        help='Also write a .MAP sidecar file listing the '
                             'p-code offset → source line mapping, for the '
                             'CCL debugger / trace overlay. The sidecar '
                             'lands next to the .TN with the same basename.')
    return parser


def _parse_special_items(spec: str) -> list:
    """Parse the ``--special-items`` CSV string into a 9-entry byte list.

    Empty strings produce all zeros. Shorter lists are right-padded
    with zeros so the writer's ``TankHardware`` validation is happy.
    """
    if not spec.strip():
        return [0] * 9
    parts = [p.strip() for p in spec.split(',')]
    if len(parts) > 9:
        raise ValueError('at most 9 special-items entries allowed')
    values = []
    for p in parts:
        if not p:
            values.append(0)
            continue
        try:
            values.append(int(p, 0))
        except ValueError:
            raise ValueError(
                f'special-items entry {p!r} is not an integer'
            )
    while len(values) < 9:
        values.append(0)
    return values


def main(argv=None) -> int:
    parser = _build_parser()
    args = parser.parse_args(argv)

    # --- load source ---------------------------------------------------------
    if not os.path.isfile(args.source):
        print(f'error: source {args.source!r} not found', file=sys.stderr)
        return 2
    with open(args.source, 'r') as fh:
        source_text = fh.read()

    # --- resolve output path -------------------------------------------------
    if args.output:
        output_path = args.output
    else:
        # Replace the source extension with .TN. We rely on splitext
        # rather than string-matching ``.CCL`` because shipped library
        # snippets use the ``.CAP`` extension, and an author might
        # pick something else entirely.
        base, _ = os.path.splitext(args.source)
        output_path = base + '.TN'

    # --- load the grammar table ---------------------------------------------
    try:
        syntax = load_syntax(args.syntax_dat)
    except (OSError, ValueError) as exc:
        print(f'error: cannot load SYNTAX.DAT: {exc}', file=sys.stderr)
        return 2

    # --- parse special items before doing any expensive work ----------------
    try:
        special_items = _parse_special_items(args.special_items)
    except ValueError as exc:
        print(f'error: {exc}', file=sys.stderr)
        return 2

    # --- pipeline ------------------------------------------------------------
    #
    # Each stage has its own exception type so we can give the user a
    # clang-style "file:line: message" pointer back at the offending
    # source location without burying them in Python tracebacks.
    try:
        lines = tokenize(source_text)
    except CCLSyntaxError as exc:
        print(f'{args.source}:{exc.line}:{exc.col}: {exc.args[0]}',
              file=sys.stderr)
        return 1

    try:
        symbols = collect_symbols(lines)
    except CCLSymbolError as exc:
        print(f'{args.source}:{exc.line}: {exc.args[0]}', file=sys.stderr)
        return 1

    compiler = CCLCompiler(syntax, symbols)
    try:
        pcode = compiler.compile(lines)
    except CCLCompileError as exc:
        print(f'{args.source}:{exc.line}: {exc.args[0]}', file=sys.stderr)
        return 1

    # --- require an entry label before we write a standalone .TN -----------
    #
    # Library snippets like IGNOREDA.CAP are perfectly valid CCL but
    # can't be turned into a standalone authorized tank because they
    # have no entry point. Refuse here with a clear message rather
    # than silently emitting a brain-dead .TN file.
    if symbols.entry_label is None:
        print(
            f'error: {args.source} has no entry label '
            f'(first column-0 identifier) — library snippets cannot '
            f'be compiled into standalone .TN files',
            file=sys.stderr,
        )
        return 1

    # --- wrap the p-code in a .TN file ---------------------------------------
    hardware = TankHardware(
        tank_class=args.tank_class,
        fuel_cells=args.fuel_cells,
        drive_system=args.drive_system,
        weapon=args.weapon,
        scanner=args.scanner,
        special_items=special_items,
    )
    try:
        tank_bytes = build_tank_file(pcode, hardware)
    except ValueError as exc:
        print(f'error: {exc}', file=sys.stderr)
        return 1

    with open(output_path, 'wb') as fh:
        fh.write(tank_bytes)

    # --- optional .MAP sidecar -----------------------------------------------
    #
    # The sidecar is a plain-text, two-column table of the form::
    #
    #     # source: path/to/SOURCE.CCL
    #     0000 2
    #     0003 3
    #     0005 5
    #
    # One record per emitted statement: the hex p-code offset where
    # the statement's opcode lands, and the 1-based source line the
    # statement came from. The header preserves the source path so
    # a debugger can resolve line text without needing it on the CLI.
    # Sorted-by-offset so a bisect lookup from a live ``pc`` value
    # finds the containing statement in O(log n).
    if args.emit_map:
        map_path = os.path.splitext(output_path)[0] + '.MAP'
        with open(map_path, 'w') as fh:
            fh.write(f'# source: {os.path.abspath(args.source)}\n')
            for off, lineno in compiler.line_map:
                fh.write(f'{off:04x} {lineno}\n')
        if args.verbose:
            print(f'wrote map   : {map_path} '
                  f'({len(compiler.line_map)} entries)')

    # --- diagnostic summary --------------------------------------------------
    if args.verbose:
        print(f'entry label : {symbols.entry_label.name}')
        print(f'labels      : {len(symbols.labels)}')
        print(f'variables   : {len(symbols.variables)}')
        print(f'p-code size : {len(pcode)} bytes')
        print(f'file size   : {len(tank_bytes)} bytes')
        print(f'wrote       : {output_path}')
    else:
        print(f'wrote {output_path} ({len(tank_bytes)} bytes)')

    return 0


if __name__ == '__main__':
    sys.exit(main())
