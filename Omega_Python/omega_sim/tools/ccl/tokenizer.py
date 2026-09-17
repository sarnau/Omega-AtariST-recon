"""CCL source tokenizer -- the game's line reader and token classifier.

This follows the original parser in ``recon/omega`` exactly:

* **Reading the text** (``editscr.c`` rdsrc, ``edsel.c`` edcopy,
  ``prserr.c`` parsprg). Every byte that is not printable ASCII (32..126),
  a newline or a tab is dropped -- carriage returns included, so a CRLF
  file reads like an LF file. Each line is cut to 159 characters and its
  tabs are then expanded to the next multiple of 4.
* **Comments** (``ptokinp.c``). A line whose first character is ``*`` is a
  comment. An indented ``*`` is not a comment; it is a one-character name.
* **Finding tokens** (``pfindtok.c`` with ``parsinit.c``'s class table).
  Everything up to and including the space is a separator. ``+`` and ``-``
  are one-character tokens; ``<``, ``=``, ``>`` are one character, or two
  when another of those three follows. A run of digits that reaches the end
  of the line is a number; otherwise it carries on as a name, so ``2ND`` is
  one token. A name takes letters, digits, ``_ . :``, every other printable
  punctuation character, and ``-`` (so ``X-1`` is one name).
* **Labels** (``ptokinp.c``). A token that starts in column 0 is a label
  definition -- whatever it looks like, a number or a command word included.
  A label line must not contain a second token (ER_BADLABEL).
* **Classifying** (``ptokniz.c``). The token is cut to 13 characters and
  folded to upper case. Only the 104 command words of ``gcmdlst`` are
  keywords and only the 59 ``varword`` names are system variables. One to
  three digits and nothing else is a number, stored as ``atoi & 0x7f``
  (``pascnum.c``). A single printable character that is neither is a
  one-character name (``plabelb.c``); everything else is a name. A name
  longer than 13 characters is ER_NOCOMPUTE in a statement and
  ER_LONGLABEL as a label.

The result is a list of typed lines: :class:`LabelLine` and
:class:`StatementLine`. With ``defer_errors=True`` a line the game rejects
while reading it becomes an :class:`ErrorLine`, so the compiler reports it
only when it reaches that line, as the game does.
"""

from dataclasses import dataclass
from typing import List, Optional, Union

from .keywords import (
    COMMAND_WORDS,
    ER_BADLABEL,
    ER_LONGLABEL,
    ER_NOCOMPUTE,
    KEYWORDS,
    LABELSIZE,
    MAX_LINE,
    SYSTEM_VARIABLE_WORDS,
    error_text,
)

# parsinit.c: gParserTokenTable
TK_ILLEGAL, TK_ALPHA, TK_DIGITS, TK_COMPARE, TK_SIGN, TK_OTHER = range(6)

_CLASS = [TK_ILLEGAL] * 128
for _c in range(0x21, 0x21 + 0x5E):
    _CLASS[_c] = TK_OTHER
for _c in range(26):
    _CLASS[0x61 + _c] = TK_ALPHA
    _CLASS[0x41 + _c] = TK_ALPHA
for _c in range(10):
    _CLASS[0x30 + _c] = TK_DIGITS
for _c in '_.:':
    _CLASS[ord(_c)] = TK_ALPHA
for _c in '+-':
    _CLASS[ord(_c)] = TK_SIGN
for _c in '<>=':
    _CLASS[ord(_c)] = TK_COMPARE

_KEYWORD_INDEX = {kw: i for i, kw in enumerate(KEYWORDS)}

MAX_NAME = LABELSIZE - 1   # 13


def _cls(ch: str) -> int:
    return _CLASS[ord(ch) & 0x7F]


@dataclass
class Token:
    """One token with its source location.

    ``kind`` is the class ptokniz gives it:

    * ``'keyword'`` -- a command word (TC_WORD); ``keyword_index`` is set.
    * ``'sysvar'``  -- a system variable name (TC_SYSVAR); ``keyword_index``
      is set.
    * ``'number'``  -- one to three digits (TC_VALUE); ``value`` is
      ``atoi(text) & 0x7f``.
    * ``'char'``    -- a one-character name (TC_VALUE with bit 7);
      ``value`` is the upper-case character code.
    * ``'ident'``   -- a name (TC_NAME); ``name`` is the upper-case,
      13-character form the symbol table keeps.

    ``text`` is the source text as written, except that a keyword or
    system variable carries its canonical upper-case spelling.
    """

    kind: str
    text: str
    line: int           # 1-based source line number
    col: int            # 1-based column (after tab expansion)
    keyword_index: Optional[int] = None
    value: Optional[int] = None
    name: Optional[str] = None


@dataclass
class LabelLine:
    """A label definition: a token that starts in column 0.

    ``name`` is the source text; ``key`` is the symbol-table form (upper
    case, at most 13 characters).
    """

    name: str
    line: int
    col: int = 1
    key: str = ''

    def __post_init__(self) -> None:
        if not self.key:
            self.key = self.name[:MAX_NAME].upper()


@dataclass
class StatementLine:
    """A statement: the tokens of one line that does not start in column 0."""

    tokens: List[Token]
    line: int


@dataclass
class ErrorLine:
    """A line the game rejects while reading it (``defer_errors=True``)."""

    error: 'CCLSyntaxError'
    line: int


Line = Union[LabelLine, StatementLine, ErrorLine]


class CCLSyntaxError(ValueError):
    """A line the game's tokenizer rejects.

    ``code`` is the ERRORS.BTX number (btxres.h ER_*).
    """

    def __init__(self, message: str, line: int, col: int, code: Optional[int] = None):
        super().__init__(f'line {line}, col {col}: {message}')
        self.message = message
        self.line = line
        self.col = col
        self.code = code


# ---------------------------------------------------------------------------
# reading the text
# ---------------------------------------------------------------------------

def source_lines(source) -> List[str]:
    """Return the lines the game's parser sees for ``source``.

    ``source`` may be ``str`` or ``bytes``. Bytes other than 32..126, tab
    and newline are dropped (rdsrc); each line is cut to 159 characters and
    its tabs expanded to 4-column stops (parsprg's ``edcopy(line, 159)``).
    """
    if isinstance(source, str):
        data = source.encode('utf-8', 'replace')
    else:
        data = bytes(source)
    data = bytes(c for c in data if 32 <= c <= 126 or c in (9, 10))
    out = []
    for raw in data.split(b'\n'):
        raw = raw[:MAX_LINE].decode('ascii')
        s = []
        for ch in raw:
            if ch == '\t':
                s.append(' ')
                while len(s) % 4:
                    s.append(' ')
            else:
                s.append(ch)
        out.append(''.join(s))
    return out


def find_token(s: str, pos: int):
    """pfindtok: return ``(start, length)`` of the next token at or after
    ``pos``, or ``None`` when only separators are left."""
    n_total = len(s)
    start = pos
    while start < n_total and _cls(s[start]) == TK_ILLEGAL:
        start += 1
    if start >= n_total:
        return None
    cls = _cls(s[start])
    if cls == TK_SIGN:
        return start, 1
    if cls == TK_COMPARE:
        if start + 1 < n_total and _cls(s[start + 1]) == TK_COMPARE:
            return start, 2
        return start, 1
    p = start
    if cls == TK_DIGITS:
        while p < n_total and _cls(s[p]) == TK_DIGITS:
            p += 1
        if p >= n_total:
            return start, p - start
    # TK_ALPHA / TK_OTHER, and a digit run that did not reach the end
    while p < n_total:
        c = s[p]
        k = _cls(c)
        if k in (TK_ALPHA, TK_DIGITS, TK_OTHER) or c == '-':
            p += 1
        else:
            break
    return start, p - start


def _is_number(buf: str) -> bool:
    """pascnum.c parsnum: one to three digits and nothing else."""
    return 1 <= len(buf) <= 3 and all('0' <= c <= '9' for c in buf)


def classify(text: str, line: int, col: int) -> Token:
    """ptokniz for a token that does not start a line."""
    ovfl = len(text) > MAX_NAME
    buf = text[:MAX_NAME].upper()
    idx = _KEYWORD_INDEX.get(buf)
    single = len(buf) == 1 and 32 < ord(buf) < 127
    if idx is not None:
        if idx in COMMAND_WORDS:
            return Token('keyword', buf, line, col, keyword_index=idx)
        if idx in SYSTEM_VARIABLE_WORDS:
            return Token('sysvar', buf, line, col, keyword_index=idx)
        if single:
            return Token('char', text, line, col, value=ord(buf))
    else:
        if _is_number(buf):
            return Token('number', text, line, col, value=int(buf) & 0x7F)
        if single:
            return Token('char', text, line, col, value=ord(buf))
    if ovfl:
        raise CCLSyntaxError(error_text(ER_NOCOMPUTE, buf, text), line, col,
                             ER_NOCOMPUTE)
    return Token('ident', text, line, col, name=buf)


def tokenize_line(raw: str, lineno: int) -> Optional[Line]:
    """ptokinp for one line already read by :func:`source_lines`."""
    if raw.startswith('*'):
        return None
    tokens: List[Token] = []
    label: Optional[LabelLine] = None
    pos = 0
    is_line_start = True
    while True:
        found = find_token(raw, pos)
        if found is None:
            break
        start, length = found
        if is_line_start and (tokens or label is not None):
            raise CCLSyntaxError(error_text(ER_BADLABEL, raw), lineno,
                                 start + 1, ER_BADLABEL)
        if start > pos:
            is_line_start = False
        text = raw[start:start + length]
        if is_line_start:
            if len(text) > MAX_NAME:
                raise CCLSyntaxError(
                    error_text(ER_LONGLABEL, text[:MAX_NAME].upper()),
                    lineno, 1, ER_LONGLABEL)
            label = LabelLine(name=text, line=lineno, col=1)
        else:
            tokens.append(classify(text, lineno, start + 1))
        pos = start + length
    if label is not None:
        return label
    if tokens:
        return StatementLine(tokens=tokens, line=lineno)
    return None


def tokenize(source, *, defer_errors: bool = False) -> List[Line]:
    """Tokenize CCL source into a list of typed lines.

    Blank lines and comments produce nothing. With ``defer_errors`` a line
    the game's reader rejects is returned as an :class:`ErrorLine` instead
    of raising :class:`CCLSyntaxError` at once.
    """
    lines: List[Line] = []
    for lineno, raw in enumerate(source_lines(source), start=1):
        try:
            item = tokenize_line(raw, lineno)
        except CCLSyntaxError as exc:
            if not defer_errors:
                raise
            lines.append(ErrorLine(error=exc, line=lineno))
            continue
        if item is not None:
            lines.append(item)
    return lines
