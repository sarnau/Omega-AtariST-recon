"""CCL source tokenizer — text → typed lines with per-token locations.

CCL (Cyber Command Language, Origin Systems 1989) is whitespace-sensitive
in exactly one way: **label definitions start at column 0, statements are
tab-indented**. The original Atari ST compiler relied on this to decide
whether to create a new label symbol or to dispatch into SYNTAX.DAT
state 0. We preserve the distinction by emitting two *kinds* of records
instead of a flat token stream:

* :class:`LabelLine`     — a single identifier at column 0 that becomes a
                           branch target symbol.
* :class:`StatementLine` — a tab-indented list of tokens that the pass-2
                           compiler will walk through SYNTAX.DAT.

Why typed lines and not a flat token list? Because the pass-1 symbol
collector only needs to know "is this line a label definition or not"
and "which user variables does it mention" — it walks lines, not raw
tokens. Keeping the line structure visible saves the symbol pass from
having to re-derive it from column bookkeeping.

Lexical rules (matched against the 21 ``.CAP`` files shipped in the
original game disk under ``disk/USER/``):

* Full-line comments begin with ``*`` at column 0. Inline comments are
  NOT used anywhere in the shipped corpus and we don't support them.
* Blank lines (empty or whitespace-only) are ignored.
* Identifiers are ``[A-Za-z][A-Za-z0-9.?]*`` — the ``.`` and ``?``
  characters appear in real source (``L.DAMAGE?``, ``BL.SCAN``).
* Numbers are decimal, optionally signed by a preceding ``-`` or ``+``
  token — we do NOT fold the sign into the numeric token here because
  SYNTAX.DAT treats ``+`` / ``-`` as keyword indices 1 and 2.
* Keyword matching is case-insensitive (the shipped ``BEELINEH.CAP``
  mixes ``If`` and ``IF``). After lookup the keyword text is normalized
  to its canonical uppercase form from :data:`KEYWORDS`.
* The operators ``< <= <> > >=`` require two-char lookahead; we scan
  the punctuation greedily so ``<=`` never gets mistakenly split into
  ``<`` + ``=``.
"""

from dataclasses import dataclass, field
from typing import List, Optional, Union

from .keywords import KEYWORDS, KEYWORDS_BY_NAME


# Characters legal inside an identifier (after the first letter). The
# ``.`` and ``?`` come straight from the shipped corpus — ``L.DAMAGE?``
# and ``BL.SCAN`` both appear in ``BEELINEH.CAP`` — so the tokenizer
# has to accept them as part of a single lexeme, not as punctuation.
_IDENT_TAIL = set('abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.?')
_IDENT_HEAD = set('abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ')
_DIGIT = set('0123456789')


@dataclass
class Token:
    """One lexeme with its source location.

    ``kind`` is one of:

    * ``'keyword'`` — matched a name in the 171-entry :data:`KEYWORDS`
      table or a punctuation operator that lives in that table
      (``+ - < <= <> = > >=``). ``keyword_index`` is set.
    * ``'ident'`` — a user identifier (label or variable). The raw
      source text is preserved verbatim in ``text`` (case and all)
      so the symbol collector can produce helpful error messages.
    * ``'number'`` — a decimal literal. ``value`` holds the integer.
    """

    kind: str
    text: str
    line: int           # 1-based source line number
    col: int            # 1-based source column number
    keyword_index: Optional[int] = None
    value: Optional[int] = None


@dataclass
class LabelLine:
    """A label definition — a single identifier at source column 0.

    The name is preserved in its original case for round-trip fidelity,
    but downstream symbol lookup is case-insensitive (matching the
    original compiler).
    """

    name: str
    line: int
    col: int = 1


@dataclass
class StatementLine:
    """A tab-indented statement — a flat list of tokens to parse.

    ``line`` is the source line number of the first token; useful when
    the SYNTAX.DAT walker hits a dead end and needs to point the user
    at the offending line.
    """

    tokens: List[Token]
    line: int


Line = Union[LabelLine, StatementLine]


class CCLSyntaxError(ValueError):
    """Raised when the tokenizer can't make sense of a character.

    Carries ``line`` and ``col`` so the CLI can print a clang-style
    pointer underneath the offending source line.
    """

    def __init__(self, message: str, line: int, col: int):
        super().__init__(f'line {line}, col {col}: {message}')
        self.line = line
        self.col = col


def tokenize(source: str) -> List[Line]:
    """Tokenize a CCL source string into a list of typed lines.

    Handles CRLF, LF, and bare-CR line endings the same way — the
    original .CAP files on the Atari ST used CRLF but the Python
    rebuild needs to accept whatever the user's editor produced.
    """

    # Normalize line endings so we can split on '\n' unambiguously.
    # We deliberately don't use ``str.splitlines()`` because it also
    # splits on exotic Unicode separators which CCL does not support.
    text = source.replace('\r\n', '\n').replace('\r', '\n')

    lines: List[Line] = []
    for lineno, raw in enumerate(text.split('\n'), start=1):
        # Skip blank lines. A line that is *only* whitespace is neither
        # a label nor a statement; it's just visual spacing.
        if not raw.strip():
            continue

        # Full-line comments start with '*' at column 0. We checked the
        # entire shipped corpus (21 .CAP files) and no comment ever
        # appears indented or after a statement — so this simple rule
        # is enough.
        if raw.startswith('*'):
            continue

        # Column-0 content is a label definition. We require it to
        # consist of exactly one identifier; anything else is a syntax
        # error (the original compiler would have choked too because
        # SYNTAX.DAT state 0 is not reachable without the leading tab).
        if not raw[0].isspace():
            lines.append(_tokenize_label_line(raw, lineno))
            continue

        # Tab/space-indented statement. Tokenize the whole line into a
        # flat list of Tokens and wrap it in a StatementLine.
        tokens = _tokenize_statement(raw, lineno)
        if tokens:
            lines.append(StatementLine(tokens=tokens, line=lineno))

    return lines


def _tokenize_label_line(raw: str, lineno: int) -> LabelLine:
    """Parse a column-0 line as a single-identifier label definition."""

    # Scan off the identifier. The line cannot start with whitespace
    # (already guaranteed by the caller) so ``pos=0`` is safe.
    if raw[0] not in _IDENT_HEAD:
        raise CCLSyntaxError(
            f'expected label name, got {raw[0]!r}', lineno, 1
        )

    end = 1
    while end < len(raw) and raw[end] in _IDENT_TAIL:
        end += 1

    name = raw[:end]

    # Anything past the identifier must be whitespace — we allow a
    # trailing tab or trailing spaces but not another token. The
    # original .CAP files occasionally end a label line with a stray
    # space, so we're lenient here.
    tail = raw[end:]
    if tail.strip():
        raise CCLSyntaxError(
            f'unexpected text after label name: {tail.strip()!r}',
            lineno, end + 1,
        )

    return LabelLine(name=name, line=lineno, col=1)


def _tokenize_statement(raw: str, lineno: int) -> List[Token]:
    """Tokenize one statement line into a flat list of Tokens.

    The caller has already verified that ``raw`` starts with at least
    one whitespace character, so we begin by skipping that indent and
    then loop through lexemes until we hit end-of-line.
    """

    tokens: List[Token] = []
    pos = 0
    n = len(raw)

    while pos < n:
        ch = raw[pos]

        # Whitespace between tokens — spaces and tabs both act as
        # separators. Newlines can't appear here (we already split on
        # them in ``tokenize``).
        if ch == ' ' or ch == '\t':
            pos += 1
            continue

        col = pos + 1  # 1-based column for error messages

        # Numeric literal. We do NOT accept a leading sign — the '+'
        # and '-' operators are tokenized separately so the SYNTAX.DAT
        # walker sees them as keyword indices 1 and 2.
        if ch in _DIGIT:
            end = pos + 1
            while end < n and raw[end] in _DIGIT:
                end += 1
            tokens.append(Token(
                kind='number',
                text=raw[pos:end],
                line=lineno,
                col=col,
                value=int(raw[pos:end]),
            ))
            pos = end
            continue

        # Identifier or keyword. We scan the maximal identifier lexeme,
        # then check the case-folded form against the keyword table.
        # If it matches we emit a 'keyword' token with the canonical
        # uppercase text and the wire-format index; otherwise it's a
        # user identifier (label or variable name).
        if ch in _IDENT_HEAD:
            end = pos + 1
            while end < n and raw[end] in _IDENT_TAIL:
                end += 1
            text = raw[pos:end]
            idx = KEYWORDS_BY_NAME.get(text.lower())
            if idx is not None:
                tokens.append(Token(
                    kind='keyword',
                    text=KEYWORDS[idx],
                    line=lineno,
                    col=col,
                    keyword_index=idx,
                ))
            else:
                tokens.append(Token(
                    kind='ident',
                    text=text,
                    line=lineno,
                    col=col,
                ))
            pos = end
            continue

        # Multi-char operator lookahead. Try the longest match first so
        # that ``<=`` and ``<>`` don't get misread as ``<`` followed by
        # a stray ``=`` or ``>``. After we know the matched text we
        # look it up in the keyword table to get its wire-format index.
        op_match = None
        if pos + 1 < n:
            two = raw[pos:pos + 2]
            if two in ('<=', '<>', '>='):
                op_match = two
        if op_match is None and ch in '+-<=>':
            op_match = ch

        if op_match is not None:
            idx = KEYWORDS_BY_NAME.get(op_match)
            # Sanity: every operator in the set above lives in KEYWORDS
            # at a known index — if this ever fires the KEYWORDS table
            # got out of sync with the tokenizer.
            assert idx is not None, f'operator {op_match!r} missing from KEYWORDS'
            tokens.append(Token(
                kind='keyword',
                text=op_match,
                line=lineno,
                col=col,
                keyword_index=idx,
            ))
            pos += len(op_match)
            continue

        raise CCLSyntaxError(
            f'unexpected character {ch!r}', lineno, col
        )

    return tokens
