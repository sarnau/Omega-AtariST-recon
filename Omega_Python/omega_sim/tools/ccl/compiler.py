"""SYNTAX.DAT-driven pass-2 compiler for CCL source.

This is the heart of the CCL → p-code pipeline. It takes the typed
line list produced by :mod:`omega_sim.tools.ccl.tokenizer`, the
symbol table produced by :mod:`omega_sim.tools.ccl.symbols`, and the
parser state table loaded via
:func:`omega_sim.data.file_readers.load_syntax`, and produces the raw
p-code byte buffer that a ``.TN`` file will carry.

The compiler is *data-driven*. There is no hand-written grammar — every
production comes straight from SYNTAX.DAT via the walker below. This is
deliberate: it keeps us byte-perfect with the original Atari compiler
because we're literally re-executing the same tables the original ran.

Walker model
------------

Each SYNTAX.DAT state is a sequence of *entries* that the walker
processes in order. Conceptually::

    state_bytes ::= entry+ terminator?

    entry ::= keyword_match | class_match | directive
    terminator  ::= single trailing byte (keyword or class marker)

An entry is two bytes; a terminator is a single trailing byte that
performs an action and ends the rule. The byte classes are:

* ``0x00-0xAA`` — keyword match. ``<tok> <next_state>``: if the
  current input token is keyword ``tok``, consume it and jump to
  ``next_state``. Otherwise skip this entry and try the next one.
* ``0xAB <tok>`` — OPTIONAL keyword. Consume ``tok`` if it's next;
  continue either way. Does not dispatch.
* ``0xAC <next>`` / ``0xAD <next>`` — CONST8/CONST64. Consume a
  numeric or variable operand from input, emit its 1-byte wire
  encoding, then jump to ``next``.
* ``0xAF <next>`` — LABEL. Consume an identifier that resolves to a
  label symbol, emit a 2-byte forward reference (patched in pass 2b),
  then jump to ``next``.
* ``0xB0 <next>`` / ``0xB1 <next>`` / ``0xB2 <next>`` — variable
  class markers (VAR_NUM / ASSIGNABLE / VAR). Consume a variable or
  numeric operand, emit the 1-byte encoding, jump to ``next``.
* ``0xB3 <next>`` — CONDITION. Consume a comparison keyword
  (``= <> < <= > >=``), emit its 1-byte condition index, jump.
* ``0xB4 <next>`` — KEY. Consume a single-character keyword and
  emit its ASCII byte, jump.
* ``0xB5 <next>`` — THEN_LABEL. Same as LABEL but the high bit of
  the first emitted byte distinguishes inline (``DO``) from
  branching (``BRANCH``) control flow.
* ``0xEC <next>`` — XY pair. Consume two numeric/var operands,
  emit both, jump.
* ``0xED <next>`` — SKIP. Unconditional jump to ``next`` (no input
  consumed). This is how the table encodes optional word fall-through.
* ``0xEE <byte>`` — EMIT. Append ``<byte>`` to the p-code buffer and
  continue to the next entry in the *same* state.
* ``0xFA <tok>`` — REQUIRED keyword. ``tok`` must be the next input;
  otherwise a compile error.

The terminator (final single byte) is either a keyword — meaning
"this rule is complete after consuming the given keyword" — or one
of the class markers (``0xAC``, ``0xAD``, ``0xAF``, ``0xB0-B5``,
``0xEC``), in which case the walker performs the class action and
returns. State 157 ``ee 01 ad`` is a representative example: emit
opcode 0x01, then consume a CONST64 operand as the terminator.

Operand wire format
-------------------

The layouts below come from the disassembler in
``omega_sim/tools/disasm.py`` (which is itself a direct port of the
original ``Tank_reader.py`` logic), so they're already battle-tested
against real ``.TN`` files on the decoding side.

* **Numeric literal** (``0..127``): one byte, high bit clear.
* **Variable reference**: one byte, high bit set. Low seven bits are
  the variable slot index. Slots ``0..0x2F`` are user variables
  (allocated in first-mention order by pass 1). Slots ``0x30..0x6B``
  are pre-defined system variables (``INTDAMAGE``, ``ENEMYX``, …)
  whose names happen to be CCL keywords too — so when the walker
  hits a variable class marker and the input is a sysvar-named
  keyword, we encode it as ``0x80 | (0x30 + offset)``.
* **Label reference** (``0xAF``): two big-endian bytes. The low 14
  bits are the byte offset into the p-code buffer; the top two bits
  are reserved. Because offsets aren't known until after all the
  code is laid out, the walker emits ``00 00`` placeholders and
  records a fixup; pass 2b walks the fixup list and backpatches.
* **Condition** (``0xB3``): one byte, an index into the
  ``[=, <>, <, >, >=, <=]`` tuple. Reverse lookup of the disassembler
  mapping ``[6, 5, 3, 7, 8, 4]``.
* **Key** (``0xB4``): one byte, ASCII character code.
"""

import struct
from dataclasses import dataclass, field
from typing import Dict, List, Optional, Tuple

from omega_sim.data.file_readers import SyntaxTable

from .keywords import (
    KEYWORDS,
    KEYWORDS_BY_NAME,
    META_CONST8,
    META_CONST64,
    META_EMIT,
    META_KEY,
    META_LABEL,
    META_OPT,
    META_REQ,
    META_SKIP,
    META_THEN_LABEL,
    META_VAR,
    META_VAR_NUM,
    META_ASSIGNABLE,
    META_COND,
    META_XY,
)
from .symbols import SymbolTable
from .tokenizer import LabelLine, Line, StatementLine, Token


# --- system variable lookup --------------------------------------------------
#
# Built once at import time. Maps a keyword index (for any keyword that
# also names a system variable) to the variable byte to emit. The slot
# numbers come from the ``SYSTEM_VARIABLES`` table in
# ``omega_sim/tools/disasm.py`` — we import lazily to avoid a circular
# module dependency during package initialization.


def _build_sysvar_map() -> Dict[int, int]:
    """Return ``{keyword_index: wire_byte}`` for all 51 system vars.

    Example: ``INTDAMAGE`` is keyword 0x5A and lives at system-var
    offset 0x11, so its encoded byte is ``0x80 | (0x30 + 0x11) = 0xC1``.
    """
    from omega_sim.tools.disasm import SYSTEM_VARIABLES  # local import
    out: Dict[int, int] = {}
    for offset, name in SYSTEM_VARIABLES.items():
        if not name:
            continue
        idx = KEYWORDS_BY_NAME.get(name.lower())
        if idx is None:
            # Would be a bug in the keyword table; fail loud.
            raise RuntimeError(
                f'system variable {name!r} has no matching keyword entry'
            )
        out[idx] = 0x80 | (0x30 + offset)
    return out


SYSVAR_BY_KEYWORD_INDEX: Dict[int, int] = _build_sysvar_map()


# --- condition encoding ------------------------------------------------------
#
# The disassembler turns a 1-byte condition into one of six comparison
# keywords via this table (see ``disasm.py`` line ~407):
#
#     cond_to_token = [6, 5, 3, 7, 8, 4]
#     out += TOKEN_STRINGS[cond_to_token[byte]]
#
# where keyword 6 = '=', 5 = '<>', 3 = '<', 7 = '>', 8 = '>=', 4 = '<='.
# The compiler needs the *inverse*: given a comparison keyword index,
# what condition byte should we emit? Build that dict once here.

_COND_TO_KEYWORD = [6, 5, 3, 7, 8, 4]
KEYWORD_INDEX_TO_COND: Dict[int, int] = {
    kw: i for i, kw in enumerate(_COND_TO_KEYWORD)
}


# --- errors ------------------------------------------------------------------


class CCLCompileError(ValueError):
    """Raised when the SYNTAX.DAT walker can't make progress.

    Carries a source line number so the CLI can print a pointer back
    at the offending CCL line. The message already includes the
    failure reason ("expected <kw>", "unresolved label <name>", …).
    """

    def __init__(self, message: str, line: int):
        super().__init__(f'line {line}: {message}')
        self.line = line


# --- emitter -----------------------------------------------------------------


@dataclass
class _LabelFixup:
    """One unresolved label reference recorded during pass 2a.

    ``offset`` points at the first of two placeholder bytes in the
    p-code buffer; ``high_bit`` is the flag we need to OR into the
    high bit of the first byte (BRANCH vs DO, for THEN_LABEL) when
    backpatching. ``name_key`` is the lowercased label name so the
    lookup matches the pass-1 symbol keys.
    """

    offset: int
    name_key: str
    source_line: int
    high_bit: bool = False


class _Emitter:
    """Byte accumulator shared by the walker and the fixup pass.

    Uses a two-buffer scheme because SYNTAX.DAT's walker consumes
    operand bytes BEFORE the ``EE`` directive that emits the opcode
    for the statement. For example the walker path for ``L.X = 5`` is:

      1. ``B1`` (ASSIGNABLE) consumes ``L.X`` — needs to remember
         the LHS byte 0x80
      2. ``=`` consumed
      3. ``B0`` (VAR_NUM) consumes ``5`` — needs to remember the
         RHS byte 0x05
      4. ``EE 34`` finally emits the opcode 0x34

    The final bytes on the wire are ``34 80 05`` — opcode first, then
    LHS, then RHS. So the operand bytes produced during steps 1 and
    3 can't be committed straight to the main buffer; they have to
    sit in a ``pending`` FIFO and get flushed out *after* the opcode
    each time an ``EE`` directive fires. Labels (``AF``/``B5``) are
    different: they go straight to the main buffer at their real
    offset because fixups need a stable address — we flush the
    pending queue before each label placeholder for the same reason.
    """

    def __init__(self) -> None:
        self.buf = bytearray()
        self.pending = bytearray()
        self.fixups: List[_LabelFixup] = []

    def pos(self) -> int:
        return len(self.buf)

    def emit_opcode(self, b: int) -> None:
        """Write an opcode byte, then drain any pending operand bytes.

        Called by ``EE`` directives. Drains the pending FIFO after
        the opcode so that an ``L.X = 5`` walker path that stashed
        the LHS+RHS in pending during states 0 and 200 gets the full
        ``34 80 05`` sequence on the wire with a single EE call.
        """
        assert 0 <= b <= 0xFF, f'byte out of range: {b}'
        self.buf.append(b)
        if self.pending:
            self.buf.extend(self.pending)
            self.pending.clear()

    def emit_operand(self, b: int) -> None:
        """Queue an operand byte to be flushed by the next ``EE`` / ``flush``.

        Called by class-action emitters (variables, literals, condition
        codes, keys). If a statement's walker path emits the operand
        *after* the EE (as happens for ``MOVE TANK FORWARD 1`` where
        state 157 is ``EE 01 AD`` — opcode first, then a CONST64
        terminator), the pending queue is empty at the terminator and
        we just append the byte to ``buf`` via :meth:`flush_pending`.
        """
        assert 0 <= b <= 0xFF, f'byte out of range: {b}'
        self.pending.append(b)

    def flush_pending(self) -> None:
        """Drain any operand bytes still in the pending queue into ``buf``.

        Called at the end of each statement to sweep up the
        ``EE 01 AD``-style case where the terminator fires *after*
        the opcode — the AD class action queues the operand into
        pending, and we flush it here so the final wire order is
        ``opcode, operand`` rather than the walker's parse order.
        """
        if self.pending:
            self.buf.extend(self.pending)
            self.pending.clear()

    def emit_label_placeholder(
        self, name_key: str, source_line: int, high_bit: bool
    ) -> None:
        """Reserve two bytes in ``buf`` and remember to backpatch them.

        Label placeholders bypass the pending queue: backpatching
        needs a stable byte offset in the final p-code buffer, and
        labels are the only operand class that writes two bytes, so
        we flush pending first (to push anything queued from earlier
        class actions into buf) and then commit the placeholder
        directly.
        """
        self.flush_pending()
        fx = _LabelFixup(
            offset=len(self.buf),
            name_key=name_key,
            source_line=source_line,
            high_bit=high_bit,
        )
        self.fixups.append(fx)
        self.buf.append(0x00)
        self.buf.append(0x00)

    # -- backtracking support ------------------------------------------------
    #
    # The walker at state 200 (``b0 cc b2 c9``) has two overlapping
    # class alternatives: both B0 and B2 can consume a variable. We
    # resolve the ambiguity by tentatively taking the first, checking
    # whether the subtree completes with input exhausted, and rolling
    # back to try the next if it doesn't. Rollback needs to restore
    # every mutable piece of emitter state — the three byte arrays
    # and the fixup list — back to where it was before the attempt.

    def snapshot(self) -> tuple:
        """Capture the minimum state needed to undo a tentative walk."""
        return (len(self.buf), bytes(self.pending), len(self.fixups))

    def restore(self, snap: tuple) -> None:
        """Roll ``buf``/``pending``/``fixups`` back to a prior snapshot."""
        buf_len, pending_bytes, fix_len = snap
        del self.buf[buf_len:]
        self.pending.clear()
        self.pending.extend(pending_bytes)
        del self.fixups[fix_len:]

    def backpatch(self, symbols: SymbolTable) -> None:
        """Resolve every recorded label reference against pass-1 symbols.

        Raises :class:`CCLCompileError` if a reference targets a label
        that was never defined — this is the one error we can *only*
        catch after we've walked the whole file, because CCL permits
        forward branches to labels that don't exist yet at the point
        of reference.
        """
        for fx in self.fixups:
            sym = symbols.labels.get(fx.name_key)
            if sym is None:
                raise CCLCompileError(
                    f'undefined label {fx.name_key!r}',
                    fx.source_line,
                )
            if sym.offset is None:
                # Pass 1 left this as None and we never set it during
                # pass 2a — means the label was defined but never
                # reached during code layout (shouldn't happen, but
                # be loud if it ever does).
                raise CCLCompileError(
                    f'label {fx.name_key!r} has no p-code offset',
                    fx.source_line,
                )
            target = sym.offset & 0x3FFF
            hi = (target >> 8) & 0xFF
            lo = target & 0xFF
            if fx.high_bit:
                hi |= 0x80
            self.buf[fx.offset] = hi
            self.buf[fx.offset + 1] = lo


# --- compiler ----------------------------------------------------------------


class CCLCompiler:
    """SYNTAX.DAT-driven walker that turns lines into p-code.

    Typical usage::

        syntax = load_syntax('disk/SYNTAX.DAT')
        lines  = tokenize(source_text)
        syms   = collect_symbols(lines)
        pcode  = CCLCompiler(syntax, syms).compile(lines)

    The walker walks state 0 once per statement line, then backpatches
    label references in a tail pass. The returned ``bytes`` object is
    the raw p-code body — the ``.TN`` writer (Step 6) wraps a header
    around it.
    """

    def __init__(self, syntax: SyntaxTable, symbols: SymbolTable):
        self.syntax = syntax
        self.symbols = symbols
        self.emitter = _Emitter()
        # Per-statement scratch state:
        self._tokens: List[Token] = []
        self._pos: int = 0
        self._source_line: int = 0
        # Source map for the CCL debugger: one (pcode_offset,
        # source_line) entry per emitted statement, recorded at the
        # moment the walker is about to process the statement and
        # thus pointing at the byte where the statement's opcode
        # will land. Populated by ``compile()``; consumed by the
        # ``.MAP`` sidecar writer in ``ccl_compile_cli`` and by
        # ``VmTracer`` when a trace is enriched with source lines.
        self.line_map: List[tuple] = []

    # -- public ---------------------------------------------------------------

    def compile(self, lines: List[Line]) -> bytes:
        """Lower the typed-line list to a p-code byte buffer."""
        for line in lines:
            if isinstance(line, LabelLine):
                # Patch the label's offset in the symbol table so
                # subsequent fixups can backpatch it. pass-1 left
                # ``offset`` at ``None`` precisely so that a double
                # assignment here would surface loudly.
                sym = self.symbols.labels[line.name.lower()]
                sym.offset = self.emitter.pos()
            elif isinstance(line, StatementLine):
                self._tokens = line.tokens
                self._pos = 0
                self._source_line = line.line
                # Record the source map entry BEFORE walking: at
                # this instant the pending queue is empty (the
                # previous statement ended with flush_pending) and
                # len(buf) is exactly where the opcode byte for this
                # statement will land once the walker's EMIT fires.
                # We store (pcode_offset, source_line) only — the
                # .CCL source text itself stays the source of truth
                # for the line's rendered form, so a trace tool can
                # read both files and glue them together.
                self.line_map.append((self.emitter.pos(), line.line))
                # Every CCL statement begins at parser state 0 — the
                # walker finds the right dispatch branch based on
                # the leading keyword / class of the first token.
                self._walk(0)
                # Drain any operand bytes queued by a trailing class
                # terminator (e.g. ``MOVE TANK FORWARD 1`` where state
                # 157 is ``EE 01 AD`` and the AD fires *after* the EE —
                # the operand byte for the literal sits in pending
                # until this flush pushes it out to ``buf``).
                self.emitter.flush_pending()
                # If there are leftover tokens at this point, the
                # walker reached an accept without consuming everything
                # on the line. That's a parse error the original
                # compiler would also have rejected.
                if self._pos != len(self._tokens):
                    leftover = self._tokens[self._pos]
                    raise CCLCompileError(
                        f'unexpected {leftover.text!r} after statement',
                        self._source_line,
                    )

        self.emitter.backpatch(self.symbols)
        return bytes(self.emitter.buf)

    # -- walker core ----------------------------------------------------------

    def _walk(self, state_id: int) -> None:
        """Execute one SYNTAX.DAT state against the current token cursor.

        This is intentionally iterative-plus-recursion: straight-line
        action entries (``EMIT``, ``OPT``, ``REQ``) tick through the
        ``while`` loop, and anything that dispatches to a new state
        tail-calls ``_walk(next_state)`` so that the recursion depth
        stays bounded by the grammar depth, not the statement length.

        A subtle data quirk: the byte 0xB5 serves a dual role in
        pair-argument position. In states like 176 (``41 b1 91 b3
        28 b4 6c b5``) it's the state-id 181 (``ee 14`` = ``SCAN FOR
        OBJECT``), but in IF-predicate states like 38 (``ee 43 b0
        b5``) the exact same byte means the META_THEN_LABEL
        terminator — consume THEN + optional BRANCH/DO + label.
        The distinguishing signal is whether an ``ee`` directive has
        fired earlier in the *current* state: if so, a trailing 0xB5
        arg means THEN_LABEL (the opcode has already been emitted
        and the grammar now needs the label operand). If not, 0xB5
        is a plain state dispatch. We track this with
        ``opcode_emitted`` below.
        """
        state = self.syntax[state_id]
        i = 0
        n = len(state)
        opcode_emitted = False
        while i < n:
            # A state can end on an odd-length tail byte: the final
            # single byte is a terminator (consume a class or a
            # keyword and accept). We check this before looking at
            # pairs so the two-byte loop never reads past the buffer.
            if i == n - 1:
                self._handle_terminator(state[i])
                return

            b = state[i]
            nb = state[i + 1]
            i += 2

            # Unconditional directives — execute and continue through
            # the same state.
            if b == META_EMIT:
                self.emitter.emit_opcode(nb)
                opcode_emitted = True
                continue
            if b == META_SKIP:
                return self._walk(nb)
            if b == META_OPT:
                tok = self._peek()
                if tok is not None and tok.kind == 'keyword' and tok.keyword_index == nb:
                    self._advance()
                continue
            if b == META_REQ:
                tok = self._peek()
                if tok is None or tok.kind != 'keyword' or tok.keyword_index != nb:
                    got = 'end of line' if tok is None else repr(tok.text)
                    raise CCLCompileError(
                        f'expected {KEYWORDS[nb]!r}, got {got}',
                        self._source_line,
                    )
                self._advance()
                continue

            # Class dispatches in pair-position are *conditional with
            # backtracking*. Unlike keyword entries (which are fully
            # disambiguated by the current token), multiple class
            # entries can accept the same input — state 200's
            # ``b0 cc b2 c9`` is the canonical example: both ``B0``
            # (VAR_NUM) and ``B2`` (VAR) can consume a variable
            # reference, but they lead to different subtrees. The
            # walker picks the right alternative by tentatively
            # taking each matching entry, walking its subtree, and
            # rolling back if the subtree can't consume the rest
            # of the input. Because backtracking needs to undo any
            # bytes the subtree wrote, we snapshot the emitter and
            # the token cursor before each attempt.
            if b in (META_CONST8, META_CONST64, META_VAR_NUM,
                     META_ASSIGNABLE, META_VAR, META_XY,
                     META_LABEL, META_THEN_LABEL, META_COND, META_KEY):
                if not self._class_might_match(b):
                    continue
                # Post-EMIT standalone class consume: once an opcode
                # has been emitted, a class entry whose ``nb`` byte
                # is itself a meta directive (>= 0xAB) is a standalone
                # operand consume, not a dispatch to ``nb`` as a state.
                # The ``nb`` byte starts the *next* entry in this state.
                # State 187 (TRANSMIT) is the canonical case: ``b0 ab``
                # means "consume VARNUM, then process the OPT TO / OPT
                # TEAM entries that follow." States 29 (``ad ad``), 38
                # (``b0 b5``), 100 (``b4 b5``) also land here and work
                # correctly: after the standalone consume, the loop
                # picks up ``nb`` as the next entry (or handles it as a
                # terminator if it's the final byte).
                if opcode_emitted and nb >= META_OPT:
                    self._consume_class(b)
                    self.emitter.flush_pending()
                    i -= 1          # back up to reprocess nb
                    continue
                if self._try_class_dispatch(b, nb, opcode_emitted):
                    return
                continue

            # Keyword match — conditional. If the input token matches
            # this entry's keyword, dispatch; otherwise slide to the
            # next entry in the state.
            if b <= 0xAA:
                tok = self._peek()
                if (tok is not None
                        and tok.kind == 'keyword'
                        and tok.keyword_index == b):
                    self._advance()
                    # Post-EMIT meta-byte continuation: once an opcode
                    # has been emitted, a keyword entry whose ``nb``
                    # is a meta directive (>= 0xAB) means "consume the
                    # keyword and continue processing the remaining
                    # entries in this state" — ``nb`` is the start of
                    # the next entry, not a state id. When ``nb`` is
                    # the last byte (e.g. 0xB5 in state 60), the main
                    # loop's ``i == n-1`` check handles it as a
                    # terminator. When it's mid-state (e.g. 0xAB in
                    # state 187's TO entry), we process the OPT/REQ
                    # entries that follow.
                    if opcode_emitted and nb >= META_OPT:
                        i -= 1      # back up to reprocess nb
                        continue
                    return self._walk(nb)
                continue

            raise CCLCompileError(
                f'unknown walker byte 0x{b:02x} in state {state_id}',
                self._source_line,
            )

        # Fell off the end of the state. Two cases:
        #
        # * All input has been consumed — the rule is complete and we
        #   accept. State 165 (``EE 33``) is the canonical example:
        #   a single-byte opcode like ``RESUME`` runs its unconditional
        #   ``EMIT`` entry and then falls through with nothing left.
        #
        # * There are leftover input tokens — the walker tried every
        #   conditional entry and nothing matched, so this state has
        #   no grammar branch for the current token. State 0 with an
        #   unrecognized statement starter is the canonical example.
        if self._peek() is None:
            return
        tok = self._peek()
        raise CCLCompileError(
            f'no matching grammar entry in state {state_id} (got {tok.text!r})',
            self._source_line,
        )

    def _handle_terminator(self, byte: int) -> None:
        """Execute the trailing single-byte action that ends a rule."""
        if byte in (META_CONST8, META_CONST64, META_VAR_NUM,
                    META_ASSIGNABLE, META_VAR):
            self._emit_const_or_var()
            return
        if byte == META_LABEL:
            self._emit_label_reference(high_bit=False)
            return
        if byte == META_THEN_LABEL:
            self._emit_then_label()
            return
        if byte == META_COND:
            self._emit_condition()
            return
        if byte == META_KEY:
            self._emit_key()
            return
        if byte == META_XY:
            self._emit_const_or_var()
            self._emit_const_or_var()
            return
        if byte <= 0xAA:
            # Terminal keyword — must match the next input token.
            # We use this for statements whose shape demands a
            # trailing keyword we can't drop into an earlier entry.
            tok = self._peek()
            if tok is None or tok.kind != 'keyword' or tok.keyword_index != byte:
                got = 'end of line' if tok is None else repr(tok.text)
                raise CCLCompileError(
                    f'expected {KEYWORDS[byte]!r}, got {got}',
                    self._source_line,
                )
            self._advance()
            return
        raise CCLCompileError(
            f'unhandled terminator byte 0x{byte:02x}',
            self._source_line,
        )

    # -- token cursor ---------------------------------------------------------

    def _peek(self) -> Optional[Token]:
        if self._pos < len(self._tokens):
            return self._tokens[self._pos]
        return None

    def _advance(self) -> None:
        self._pos += 1

    # -- input-class predicates & backtracking helpers -----------------------
    #
    # These are the fast-rejection checks the walker uses before
    # committing to a tentative class dispatch. They're intentionally
    # conservative — "match only if the next token could possibly
    # belong to this class" — so that the backtracking below doesn't
    # thrash on entries that obviously can't apply.

    def _class_might_match(self, cls: int) -> bool:
        """Fast lookahead predicate for one SYNTAX.DAT class byte.

        ``ASSIGNABLE``/``VAR`` require a variable-shaped input;
        ``CONST8``/``CONST64``/``VAR_NUM``/``XY`` accept either a
        numeric literal or a variable reference; ``LABEL``/``THEN_LABEL``
        need an identifier that's already in the pass-1 label table;
        ``COND`` needs a comparison keyword; ``KEY`` needs a single-
        character keyword.
        """
        tok = self._peek()
        if tok is None:
            return False
        if cls in (META_CONST8, META_CONST64, META_VAR_NUM, META_XY):
            return self._is_number_or_variable(tok)
        if cls in (META_ASSIGNABLE, META_VAR):
            return self._is_variable(tok)
        if cls in (META_LABEL, META_THEN_LABEL):
            # Label tokens can be either identifiers or keywords
            # that happen to collide with a declared label name
            # (see _emit_label_reference for the rationale).
            name_key = tok.text.lower() if tok.kind in ('ident', 'keyword') else None
            return name_key is not None and name_key in self.symbols.labels
        if cls == META_COND:
            return tok.kind == 'keyword' and tok.keyword_index in KEYWORD_INDEX_TO_COND
        if cls == META_KEY:
            return tok.kind == 'keyword' and len(tok.text) == 1 and tok.text.isalpha()
        return False

    def _is_number_or_variable(self, tok: Token) -> bool:
        if tok.kind == 'number':
            return True
        return self._is_variable(tok)

    def _is_variable(self, tok: Token) -> bool:
        if tok.kind == 'ident':
            return tok.text.lower() in self.symbols.variables
        if tok.kind == 'keyword':
            return tok.keyword_index in SYSVAR_BY_KEYWORD_INDEX
        return False

    def _try_class_dispatch(
        self, cls: int, next_state: int, opcode_emitted: bool
    ) -> bool:
        """Tentatively take a conditional class entry and walk its subtree.

        Snapshots the token cursor and emitter state, consumes the
        operand for the given class, tail-walks into ``next_state``,
        and then checks whether the entire remaining input has been
        consumed. If it has, commit and return True. If not (either
        the subtree left tokens behind or it raised a compile error),
        restore everything and return False so the walker can slide
        to the next entry in the current state.

        Note: the caller in ``_walk`` now handles the post-EMIT
        standalone consume case (``next_state >= META_OPT``) before
        reaching this method, so ``next_state`` here is always a real
        state id.
        """
        saved_pos = self._pos
        saved_emitter = self.emitter.snapshot()
        try:
            self._consume_class(cls)
            self._walk(next_state)
        except CCLCompileError:
            self._pos = saved_pos
            self.emitter.restore(saved_emitter)
            return False
        if self._pos != len(self._tokens):
            # Subtree walked cleanly but the outer statement still
            # has tokens left — this wasn't the right alternative.
            self._pos = saved_pos
            self.emitter.restore(saved_emitter)
            return False
        return True

    def _consume_class(self, cls: int) -> None:
        """Consume the operand(s) for one class action and queue them."""
        if cls == META_XY:
            self._emit_const_or_var()
            self._emit_const_or_var()
        elif cls in (META_CONST8, META_CONST64, META_VAR_NUM,
                     META_ASSIGNABLE, META_VAR):
            self._emit_const_or_var()
        elif cls == META_LABEL:
            self._emit_label_reference(high_bit=False)
        elif cls == META_THEN_LABEL:
            self._emit_then_label()
        elif cls == META_COND:
            self._emit_condition()
        elif cls == META_KEY:
            self._emit_key()
        else:
            raise CCLCompileError(
                f'unhandled class byte 0x{cls:02x}', self._source_line
            )

    # -- operand emitters -----------------------------------------------------

    def _emit_const_or_var(self) -> None:
        """Queue one numeric-or-variable operand into the pending FIFO.

        Accepts three input shapes:

        * a numeric literal token (encoded directly, 0..127),
        * an identifier resolving to a user-variable slot (high bit set),
        * a keyword naming a system variable (high bit set, sysvar slot).

        Everything goes through :meth:`_Emitter.emit_operand` so the
        bytes sit in the pending queue until an ``EE`` directive (or
        end-of-statement flush) writes them out *after* the opcode.
        """
        tok = self._peek()
        if tok is None:
            raise CCLCompileError(
                'expected numeric or variable, got end of line',
                self._source_line,
            )
        if tok.kind == 'number':
            value = tok.value or 0
            if not (0 <= value <= 127):
                raise CCLCompileError(
                    f'numeric literal {value} out of range (0..127)',
                    self._source_line,
                )
            self.emitter.emit_operand(value)
            self._advance()
            return

        if tok.kind == 'ident':
            sym = self.symbols.variables.get(tok.text.lower())
            if sym is None:
                raise CCLCompileError(
                    f'undefined variable {tok.text!r}',
                    self._source_line,
                )
            self.emitter.emit_operand(0x80 | sym.slot)
            self._advance()
            return

        if tok.kind == 'keyword':
            # System-variable-named keyword? If so emit its sysvar byte.
            sv = SYSVAR_BY_KEYWORD_INDEX.get(tok.keyword_index)
            if sv is not None:
                self.emitter.emit_operand(sv)
                self._advance()
                return

        raise CCLCompileError(
            f'expected numeric or variable, got {tok.text!r}',
            self._source_line,
        )

    # Keyword indices for the control words the THEN_LABEL terminator
    # consumes. They're pinned here rather than computed at import
    # time because the walker hits this path for every IF predicate
    # in the grammar and we want the constants obvious at the point
    # of use.
    _KW_THEN = 0x98
    _KW_BRANCH = 0x25
    _KW_DO = 0x3E
    _KW_TO = 0x99

    def _emit_then_label(self) -> None:
        """Consume ``THEN [BRANCH [TO] | DO] <label>`` and emit placeholder.

        This is the terminator fired by META_THEN_LABEL (byte 0xB5)
        at the end of every IF predicate. The CCL source can spell
        the action three ways:

        * ``IF X = 0 THEN L.Y``            — implicit (default)
        * ``IF X = 0 THEN DO L.Y``         — explicit DO
        * ``IF X = 0 THEN BRANCH TO L.Y``  — explicit BRANCH (with
          required ``TO`` as a separator, mirroring standalone
          ``BRANCH TO L.Y`` syntax)

        The encoded label's high bit distinguishes the two runtime
        actions: set = BRANCH (unconditional jump), clear = DO
        (gosub-style, returns on RESUME). The shipped tanks I've
        sampled (PANDA.TN, BUSTER.TN, DINKY.TN) overwhelmingly use
        the clear-bit ``DO`` form even for the implicit spelling,
        so that's our default.
        """
        # 1) Required THEN keyword.
        tok = self._peek()
        if (tok is None or tok.kind != 'keyword'
                or tok.keyword_index != self._KW_THEN):
            got = 'end of line' if tok is None else repr(tok.text)
            raise CCLCompileError(
                f'expected THEN, got {got}', self._source_line,
            )
        self._advance()

        # 2) Optional BRANCH or DO keyword. Implicit form leaves the
        #    high bit clear (disassembles as "DO" — which is what
        #    the shipped PANDA.TN uses for all its IF predicates).
        high_bit = False
        tok = self._peek()
        if tok is not None and tok.kind == 'keyword':
            if tok.keyword_index == self._KW_BRANCH:
                self._advance()
                high_bit = True
                # Optional ``TO`` separator after BRANCH, matching
                # the standalone ``BRANCH TO L.Y`` statement shape.
                tok2 = self._peek()
                if (tok2 is not None and tok2.kind == 'keyword'
                        and tok2.keyword_index == self._KW_TO):
                    self._advance()
            elif tok.keyword_index == self._KW_DO:
                self._advance()
                high_bit = False

        # 3) Required label identifier.
        self._emit_label_reference(high_bit=high_bit)

    def _emit_label_reference(self, *, high_bit: bool) -> None:
        """Emit a 2-byte label placeholder and record a fixup.

        ``high_bit`` is the THEN_LABEL flag: when set, pass 2b ORs it
        into bit 15 of the first emitted byte so the disassembler's
        ``BRANCH`` vs ``DO`` detection still lights up correctly.

        A mildly surprising disambiguation: CCL lets authors pick
        label names like ``SEARCH`` or ``LEFT`` or ``FIRE`` that
        happen to collide with real language keywords. The
        tokenizer knows nothing about the symbol table so it
        classifies ``SEARCH`` as ``keyword`` (index 0x8B). Here in
        pass 2 we can finally tell the difference: if the token is
        a keyword whose lowercased spelling matches an entry in
        the pass-1 label table, treat it as a label. Otherwise the
        only acceptable shape is a plain identifier.
        """
        tok = self._peek()
        if tok is None:
            raise CCLCompileError(
                'expected label name, got end of line',
                self._source_line,
            )
        name_key = tok.text.lower()
        if tok.kind == 'ident' or (
            tok.kind == 'keyword' and name_key in self.symbols.labels
        ):
            self.emitter.emit_label_placeholder(
                name_key=name_key,
                source_line=self._source_line,
                high_bit=high_bit,
            )
            self._advance()
            return
        raise CCLCompileError(
            f'expected label name, got {tok.text!r}',
            self._source_line,
        )

    def _emit_condition(self) -> None:
        """Encode a comparison operator as a 1-byte condition index."""
        tok = self._peek()
        if tok is None or tok.kind != 'keyword':
            got = 'end of line' if tok is None else repr(tok.text)
            raise CCLCompileError(
                f'expected comparison operator, got {got}',
                self._source_line,
            )
        cond = KEYWORD_INDEX_TO_COND.get(tok.keyword_index)
        if cond is None:
            raise CCLCompileError(
                f'expected comparison operator, got {tok.text!r}',
                self._source_line,
            )
        self.emitter.emit_operand(cond)
        self._advance()

    def _emit_key(self) -> None:
        """Encode a single-character keyword (``A`` is the shipped example)."""
        tok = self._peek()
        if tok is None or tok.kind != 'keyword' or len(tok.text) != 1:
            got = 'end of line' if tok is None else repr(tok.text)
            raise CCLCompileError(
                f'expected single-character key, got {got}',
                self._source_line,
            )
        self.emitter.emit_operand(ord(tok.text))
        self._advance()
