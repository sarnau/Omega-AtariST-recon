"""Pass-1 symbol collector for the CCL compiler.

Walks the typed-line stream produced by :mod:`omega_sim.tools.ccl.tokenizer`
and classifies every user identifier into one of two tables:

* **Label symbols** — the name of a branch target. They're identified
  structurally by appearing as a :class:`LabelLine` at source column 0.
  The *first* label in the file is the capability's entry point (its
  name is what ends up stamped into the ``.TN`` header); every
  subsequent label is an internal jump target. We stash the source
  line number so pass-2 error messages can point at the definition
  if the label turns out to be unreachable or doubly-defined.

* **Variable symbols** — any identifier token that is NOT the name of
  a known label. Slot indices are assigned in first-mention order,
  matching the behavior of the original Atari compiler (observed
  from ``SYNTAX_DAT_reader.py``: variable class markers 0xB0/0xB1/0xB2
  consume a symbol index that was allocated at parse time).

Why this has to be a two-phase walk (labels first, variables second):
label *references* (e.g. ``BRANCH TO BL.SCAN``) appear as plain
identifier tokens inside statement lines, syntactically indistinguishable
from variable references. We can only tell them apart by looking up
the name against the set of known labels. So the walker makes one pass
over the tokenized line list collecting every :class:`LabelLine` into
the label table, then a second pass over :class:`StatementLine` records
to allocate variable slots for any identifier that didn't match a label.

The compiler (pass 2, Step 5) will ultimately drive SYNTAX.DAT's class
markers (0xAF for label, 0xB0-0xB2 for variable) to check that each
identifier *reference* ends up in the right class. This pass-1 walker
is deliberately more permissive — it just builds the universe of
names so that dangling references become pass-2 errors instead of
silent symbol conjuring.
"""

from dataclasses import dataclass, field
from typing import Dict, List, Optional

from .tokenizer import LabelLine, Line, StatementLine, Token


@dataclass
class LabelSymbol:
    """A branch target.

    ``offset`` is filled in during pass 2 once the compiler knows how
    many p-code bytes precede the label's definition. It's left at
    ``None`` here so an accidental early read surfaces as an obvious
    crash instead of a silently-wrong jump.
    """

    name: str                    # original case preserved for diagnostics
    source_line: int             # 1-based source line of the definition
    is_entry: bool = False       # True for the very first label in file
    offset: Optional[int] = None # p-code byte offset (set in pass 2)


@dataclass
class VariableSymbol:
    """A user variable slot.

    ``slot`` is the index the symbol was assigned on first mention.
    The original compiler embeds this index into the p-code wherever
    the SYNTAX.DAT walker hit a 0xB0/0xB1/0xB2 class marker.
    """

    name: str                    # original case preserved for diagnostics
    slot: int
    first_seen_line: int


@dataclass
class SymbolTable:
    """Result of pass 1.

    All dict keys are lowercased names because the original compiler
    treats identifiers case-insensitively (consistent with its
    case-insensitive keyword matching). The ``entry_label`` field is
    a convenience handle for the ``.TN`` writer, which needs to know
    which label becomes the capability's name.
    """

    labels: Dict[str, LabelSymbol] = field(default_factory=dict)
    variables: Dict[str, VariableSymbol] = field(default_factory=dict)
    entry_label: Optional[LabelSymbol] = None

    def label_names(self) -> List[str]:
        """Ordered list of label names, in source-order of definition."""
        return [
            sym.name
            for sym in sorted(
                self.labels.values(), key=lambda s: s.source_line
            )
        ]

    def variable_names(self) -> List[str]:
        """Ordered list of variable names, in slot-allocation order."""
        return [
            sym.name
            for sym in sorted(self.variables.values(), key=lambda s: s.slot)
        ]


class CCLSymbolError(ValueError):
    """Raised on a duplicate label definition or other pass-1 failure."""

    def __init__(self, message: str, line: int):
        super().__init__(f'line {line}: {message}')
        self.line = line


def collect_symbols(lines: List[Line]) -> SymbolTable:
    """Walk the tokenized line list and build a :class:`SymbolTable`.

    Two passes:

    1. Scan for :class:`LabelLine` records, register each name, flag
       duplicates, and mark the first one as the capability entry.
    2. Scan for :class:`StatementLine` records, promote any ``'ident'``
       token that doesn't match a known label into a new variable slot.

    Statement tokens that match a known label are NOT touched — they
    get resolved to a label reference by the pass-2 compiler when
    SYNTAX.DAT's 0xAF class marker fires.
    """

    table = SymbolTable()

    # --- Pass 1a: collect label definitions ------------------------------
    #
    # We walk in source order so that ``entry_label`` naturally picks up
    # the first definition, which matches how the original compiler
    # laid out ``.TN`` files (the capability name is the first label).
    for line in lines:
        if not isinstance(line, LabelLine):
            continue
        key = line.name.lower()
        if key in table.labels:
            prior = table.labels[key]
            raise CCLSymbolError(
                f'duplicate label {line.name!r} '
                f'(first defined on line {prior.source_line})',
                line.line,
            )
        sym = LabelSymbol(
            name=line.name,
            source_line=line.line,
            is_entry=(table.entry_label is None),
        )
        table.labels[key] = sym
        if table.entry_label is None:
            table.entry_label = sym

    # --- Pass 1b: allocate variable slots --------------------------------
    #
    # Any identifier token inside a statement that doesn't match a label
    # becomes a user variable. We allocate slots in first-mention order,
    # which is what the original compiler appears to do (observable from
    # the way SYNTAX.DAT's var class markers consume a symbol index).
    next_slot = 0
    for line in lines:
        if not isinstance(line, StatementLine):
            continue
        for tok in line.tokens:
            if tok.kind != 'ident':
                continue
            key = tok.text.lower()
            if key in table.labels:
                # It's a label reference, not a variable. Leave it to
                # the compiler's SYNTAX.DAT walker to emit the label
                # fixup at the 0xAF class marker.
                continue
            if key in table.variables:
                # Already allocated on an earlier line — nothing to do.
                continue
            table.variables[key] = VariableSymbol(
                name=tok.text,
                slot=next_slot,
                first_seen_line=tok.line,
            )
            next_slot += 1

    return table
