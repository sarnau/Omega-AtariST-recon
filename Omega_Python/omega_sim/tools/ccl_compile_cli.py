"""Command-line entry point for the CCL compiler.

Usage::

    python -m omega_sim.tools.ccl_compile_cli [options] SOURCE

Compiles a CCL source (``.CCL``/``.CAP`` text, or a ``.DSN`` design whose
parts are then taken from the design) the way the game authorizes a tank
(``authscr.c``): parse, append the 4 zero bytes, write ``<name>.TNK`` and
then ``<name>.SYM`` beside it. The game loads user tanks as ``.TNK`` and
refuses a test run or evaluation without the ``.SYM``.

``INCLUDE`` capsules are looked up in the source's directory and in every
``--include-dir``.

Typical usage::

    python -m omega_sim.tools.ccl_compile_cli disk/USER/MYTANK.CCL
    python -m omega_sim.tools.ccl_compile_cli -o out.TNK \\
        --tank-class 10 --weapon 6 --scanner 10 disk/USER/MYTANK.CCL
"""

import argparse
import os
import sys

from omega_sim.data.file_readers import load_design, load_syntax
from omega_sim.tools.ccl.compiler import CCLCompileError, CCLCompiler
from omega_sim.tools.ccl.symbols import CCLSymbolError, collect_symbols
from omega_sim.tools.ccl.tank_writer import (
    TankHardware, build_tank_file, check_credits,
)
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
                    'OMEGA cybertank (.TNK + .SYM).',
    )
    parser.add_argument('source',
                        help='Path to a .CCL/.CAP source or a .DSN design')
    parser.add_argument('-o', '--output',
                        help='Output tank path (default: the source with a '
                             '.TNK extension). The .SYM goes beside it.')
    parser.add_argument('--no-sym', action='store_true',
                        help='Do not write the .SYM file')
    parser.add_argument('--include-dir', action='append', default=[],
                        help='Extra directory searched for INCLUDE capsules')
    parser.add_argument('--clearance', type=int, default=None,
                        help='Check the chassis against this clearance '
                             "level's budget, as the game does (crdchk)")
    parser.add_argument('--syntax-dat',
                        default=os.path.join(_DEFAULT_DISK, 'SYNTAX.DAT'),
                        help='Path to SYNTAX.DAT (default: %(default)s)')

    # Hardware configuration. Defaults mirror the stock PANDA loadout
    # so an author who just wants "any legal tank" gets something
    # playable without thinking about it.
    hw = parser.add_argument_group(
        'tank hardware (optional; a .DSN supplies its own)')
    hw.add_argument('--tank-class', type=int, default=None)
    hw.add_argument('--fuel-cells', type=int, default=None)
    hw.add_argument('--drive-system', type=int, default=None)
    hw.add_argument('--weapon', type=int, default=None)
    hw.add_argument('--scanner', type=int, default=None)
    hw.add_argument('--special-items', default=None,
                    help='Comma-separated list of up to 9 integers '
                         '(0 = absent, non-zero = equipped). '
                         'Missing entries default to 0.')

    parser.add_argument('-v', '--verbose', action='store_true',
                        help='Print symbol-table summary and p-code byte count')
    parser.add_argument('--emit-map', action='store_true',
                        help='Also write a .MAP sidecar file listing the '
                             'p-code offset → source line mapping, for the '
                             'CCL debugger / trace overlay. The sidecar '
                             'lands next to the tank with the same basename.')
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


_DEFAULT_HARDWARE = TankHardware()


def _hardware(args, design) -> TankHardware:
    """The chassis: the design's, then the defaults, overridden by flags."""
    if design is not None:
        parts = list(design.parts)
        specials = list(design.specials)
    else:
        parts = list(_DEFAULT_HARDWARE.parts)
        specials = list(_DEFAULT_HARDWARE.special_items)
    for i, value in enumerate((args.tank_class, args.fuel_cells,
                               args.drive_system, args.weapon, args.scanner)):
        if value is not None:
            parts[i] = value
    if args.special_items is not None:
        specials = _parse_special_items(args.special_items)
    hardware = TankHardware(*parts, special_items=specials)
    hardware.check_parts()
    return hardware


def main(argv=None) -> int:
    parser = _build_parser()
    args = parser.parse_args(argv)

    # --- load source ---------------------------------------------------------
    if not os.path.isfile(args.source):
        print(f'error: source {args.source!r} not found', file=sys.stderr)
        return 2
    design = None
    if args.source.upper().endswith('.DSN'):
        try:
            design = load_design(args.source)
        except ValueError as exc:
            print(f'error: {exc}', file=sys.stderr)
            return 2
        source_text = design.source
    else:
        with open(args.source, 'rb') as fh:
            source_text = fh.read()

    # --- resolve output path -------------------------------------------------
    if args.output:
        output_path = args.output
    else:
        base, _ = os.path.splitext(args.source)
        output_path = base + '.TNK'

    # --- load the grammar table ---------------------------------------------
    try:
        syntax = load_syntax(args.syntax_dat)
    except (OSError, ValueError) as exc:
        print(f'error: cannot load SYNTAX.DAT: {exc}', file=sys.stderr)
        return 2

    try:
        hardware = _hardware(args, design)
        if args.clearance is not None:
            check_credits(hardware, args.clearance)
    except ValueError as exc:
        print(f'error: {exc}', file=sys.stderr)
        return 2

    # --- pipeline ------------------------------------------------------------
    lines = tokenize(source_text, defer_errors=True)
    try:
        symbols = collect_symbols(lines)
    except CCLSymbolError as exc:
        print(f'{args.source}:{exc.line}: {exc.args[0]}', file=sys.stderr)
        return 1

    include_dirs = [os.path.dirname(os.path.abspath(args.source))]
    include_dirs += args.include_dir
    compiler = CCLCompiler(syntax, symbols, include_dirs=include_dirs)
    try:
        pcode = compiler.compile(lines)
    except (CCLCompileError, CCLSyntaxError) as exc:
        where = args.source
        if getattr(exc, 'source', None):
            where = f'{args.source}({exc.source})'
        print(f'{where}:{exc.line}: {exc.message}', file=sys.stderr)
        return 1
    for warning in compiler.warnings:
        print(f'{args.source}: warning: {warning}', file=sys.stderr)

    # --- write the tank and its symbol file -----------------------------------
    try:
        tank_bytes = build_tank_file(pcode, hardware)
    except ValueError as exc:
        print(f'error: {exc}', file=sys.stderr)
        return 1

    with open(output_path, 'wb') as fh:
        fh.write(tank_bytes)
    sym_path = os.path.splitext(output_path)[0] + '.SYM'
    if not args.no_sym:
        with open(sym_path, 'wb') as fh:
            fh.write(compiler.sym_file(len(tank_bytes) - 128))

    # --- optional .MAP sidecar -----------------------------------------------
    #
    # Plain text: a ``# source:`` header, then one ``offset line`` record
    # (hex offset, 1-based source line) per statement that produced code.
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
        entry = symbols.entry_label.name if symbols.entry_label else '(none)'
        print(f'entry label : {entry}')
        print(f'labels      : {len(symbols.labels)}')
        print(f'variables   : {len(symbols.variables)}')
        print(f'p-code size : {len(pcode)} bytes (+4 zero bytes)')
        print(f'file size   : {len(tank_bytes)} bytes')
        print(f'wrote       : {output_path}')
        if not args.no_sym:
            print(f'wrote       : {sym_path}')
    else:
        print(f'wrote {output_path} ({len(tank_bytes)} bytes)')

    return 0


if __name__ == '__main__':
    sys.exit(main())
