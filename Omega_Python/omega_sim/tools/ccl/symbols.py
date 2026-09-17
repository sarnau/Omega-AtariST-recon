"""Symbol table for the CCL compiler.

In the game (``plabela.c``, ``pisvlab.c``, ``ptokstr.c``, ``plabref.c``)
there is ONE table of up to 112 names, 14 bytes each. A name gets an entry
the first time the tokenizer meets it. Per entry the parser keeps

* ``varofs`` -- the label's code offset (``plabref``/``pdeflab``), and
* ``varmap`` -- the user variable slot (``pemit``), handed out in the order
  the variables are first *emitted*, at most 32 of them.

So the same name can be a label and a variable at once, and whether a name
is a variable is only known once the statement using it has been parsed.

:func:`collect_symbols` is the pre-pass the command-line tools use to
report label definitions early: it records every label definition (a
second definition is ER_DUPLABEL, as in ``plabfix.c`` pdeflab) and makes a
*provisional* variable list (names in statements that are not labels, in
first-mention order). :class:`~omega_sim.tools.ccl.compiler.CCLCompiler`
replaces ``variables`` with the game's real numbering and fills in the
label offsets when it compiles.

All dictionary keys are the lower-cased symbol-table form of the name
(upper case in the game, cut to 13 characters); lookups are
case-insensitive as the game's ``stricmp`` is.
"""

from dataclasses import dataclass, field
from typing import Dict, List, Optional

from .keywords import ER_DUPLABEL, error_text
from .tokenizer import LabelLine, Line, StatementLine


@dataclass
class LabelSymbol:
    """A branch target. ``offset`` is set by the compiler."""

    name: str                    # symbol-table form (upper case, <= 13 chars)
    source_line: int             # 1-based source line of the definition
    is_entry: bool = False       # True for the first label in the file
    offset: Optional[int] = None # p-code byte offset (set in pass 2)


@dataclass
class VariableSymbol:
    """A user variable: ``slot`` is the operand number (byte ``0x80|slot``)."""

    name: str
    slot: int
    first_seen_line: int


@dataclass
class SymbolTable:
    """Labels and user variables of one program."""

    labels: Dict[str, LabelSymbol] = field(default_factory=dict)
    variables: Dict[str, VariableSymbol] = field(default_factory=dict)
    entry_label: Optional[LabelSymbol] = None

    def label_names(self) -> List[str]:
        """Label names in the order they were defined."""
        return [
            sym.name
            for sym in sorted(self.labels.values(), key=lambda s: s.source_line)
        ]

    def variable_names(self) -> List[str]:
        """Variable names in slot order."""
        return [
            sym.name
            for sym in sorted(self.variables.values(), key=lambda s: s.slot)
        ]


class CCLSymbolError(ValueError):
    """A duplicate label definition (ER_DUPLABEL)."""

    def __init__(self, message: str, line: int, code: Optional[int] = None):
        super().__init__(f'line {line}: {message}')
        self.line = line
        self.code = code


def collect_symbols(lines: List[Line]) -> SymbolTable:
    """Collect label definitions and a provisional variable list."""
    table = SymbolTable()
    for line in lines:
        if not isinstance(line, LabelLine):
            continue
        key = line.key.lower()
        if key in table.labels:
            raise CCLSymbolError(
                error_text(ER_DUPLABEL, line.key), line.line, ER_DUPLABEL)
        sym = LabelSymbol(
            name=line.key,
            source_line=line.line,
            is_entry=(table.entry_label is None),
        )
        table.labels[key] = sym
        if table.entry_label is None:
            table.entry_label = sym

    next_slot = 0
    for line in lines:
        if not isinstance(line, StatementLine):
            continue
        for tok in line.tokens:
            if tok.kind != 'ident':
                continue
            key = tok.name.lower()
            if key in table.labels or key in table.variables:
                continue
            table.variables[key] = VariableSymbol(
                name=tok.name, slot=next_slot, first_seen_line=tok.line)
            next_slot += 1
    return table
