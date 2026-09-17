"""The CCL compiler: the game's own parser, statement for statement.

This is a port of the original OMEGA parser in ``recon/omega``:

=====================  ====================================================
game source            here
=====================  ====================================================
prserr.c parsprg       :meth:`CCLCompiler.compile` (the line loop, the
                       2048-byte limit, going back to the text after an
                       INCLUDE when authorizing)
pline.c pstmt          :meth:`CCLCompiler._pstmt`
pstep.c pstep/psynfnd  :meth:`CCLCompiler._pstmt`, :meth:`_psynfnd`
pstep.c pseq/pifthen   :meth:`_pseq`, :meth:`_pifthen`
pargs.c pmatch/parg    :meth:`_pmatch`, :meth:`_parg`, :meth:`_pkey`
ptokstr.c              :meth:`_pemit`, :meth:`_pchkprm`, :meth:`_pxypair`,
                       :meth:`_pvarnum`, :meth:`_pcond`, :meth:`_pasgvar`
plabref.c plabref      :meth:`_plabref`
plabfix.c              :meth:`_pinclud`, :meth:`_pdeflab`, :meth:`_pundef`
wrtsym.c wrtsym        :meth:`CCLCompiler.sym_file`
=====================  ====================================================

How SYNTAX.DAT is walked
------------------------

A statement starts in state 0. ``psynfnd`` looks at the state's two-byte
entries in order and takes the FIRST one that fits the current token --
it never backtracks:

* a word byte equal to the token -> go to the state in the second byte;
* an argument class ``0xAC..0xB4`` whose check accepts the token (the check
  emits the operand as a side effect) -> go to the state in the second byte;
* ``0xEC`` (SY_XYPAIR) with two acceptable coordinates -> go on, two tokens;
* ``0xED`` (SY_END) -> go to the state in the second byte, no token;
* ``0xEE`` (SY_PCODE) -> the second byte is the opcode, and the REST of the
  state is a linear sequence that ``pseq``/``pmatch`` walk: words that must
  match, argument classes, ``0xAB w`` (SY_OPTIONAL, ``w`` may be absent),
  ``0xFA w x`` (SY_OPTSKIP: ``w x`` or nothing), ``0xB5`` (SY_THENLAB),
  ``0xEC``, ``0xED`` (consumes nothing). The whole token list must be used.

Operands are written in the order they are parsed, after the opcode.

Operand checks
--------------

* CONST8 (``0xAC``): a number below 8 or a variable.
* CONST64 (``0xAD``) and both XY values: a number below 64 or a variable.
* VARNUM (``0xB0``): a number below 101 or a variable, and the NEXT token
  must not be ``+`` or ``-``.
* VAR (``0xB2``): a variable (user or system), never a number.
* ASSIGN (``0xB1``): a user variable only -- a system variable is refused.
* COND (``0xB3``): ``= <> < > >= <=`` -> 0..5.
* KEY (``0xB4``): a one-character token, stored with bit 7 set; the words
  ``+ - < = >`` are stored as plain ASCII.
* LABEL (``0xAF``): any name, command word, system variable name, number
  or single character is taken as a label name.

Numbers are 1 to 3 digits stored as ``atoi & 0x7f`` (so ``128`` is 0). A
user variable becomes ``0x80 | slot`` with slots handed out in the order
variables are first emitted; the 33rd is ER_MAXVARS. A system variable is
``0x80 | (48 + register)``.

Labels
------

A label reference is two bytes, big-endian, the target offset in the low
14 bits. ``THEN DO`` and ``THEN GOSUB`` set bit 7 of the first byte
(a call); ``THEN label``, ``THEN BRANCH TO`` and ``THEN GOTO`` leave it
clear (a jump). The DO/GOSUB and BRANCH/GOTO statements have their own
opcodes and never set it. Forward references are chained through the
placeholders and patched when the label is defined (``pdeflab``), exactly
as the game does it.

Labels and variables share the one symbol table, so a name can be both.
The game's numeric-label quirk is kept: a reference to a label spelled with
two or more digits enters only its first digit in the table, so a forward
reference to it is never resolved.

The 4 zero bytes the game appends to every program are NOT part of what
:meth:`CCLCompiler.compile` returns; :func:`~omega_sim.tools.ccl.tank_writer.build_tank_file`
adds them (``authscr.c``).
"""

import os
import struct
from typing import Callable, Dict, List, Optional, Sequence

from omega_sim.data.file_readers import SyntaxTable

from .keywords import (
    ER_BADLINE,
    ER_DUPLABEL,
    ER_MAXLABELS,
    ER_MAXVARS,
    ER_NESTED,
    ER_NOCAPSULE,
    ER_NOCOMPUTE,
    ER_NOVALUE,
    ER_RANGE,
    ER_TOOLARGE,
    ER_UNDEFINED,
    ER_UNKNOWN,
    KEYWORDS,
    KEYWORDS_BY_NAME,
    LABELSIZE,
    MAX_PROGRAM,
    NLABELS,
    NUSERVAR,
    RELWORD,
    SY_ASSIGN,
    SY_COND,
    SY_CONST8,
    SY_CONST64,
    SY_END,
    SY_KEY,
    SY_LABEL,
    SY_NOMATCH,
    SY_OPTIONAL,
    SY_OPTSKIP,
    SY_PCODE,
    SY_THENLAB,
    SY_VAR,
    SY_VARNUM,
    SY_XYPAIR,
    TC_LABDEF,
    TC_NAME,
    TC_SYSVAR,
    TC_VALUE,
    TC_WORD,
    VAR_SYS,
    VARWORD,
    W_BRANCH,
    W_DO,
    W_GOSUB,
    W_GOTO,
    W_INCLUDE,
    W_MINUS,
    W_PLUS,
    W_THEN,
    W_TO,
    error_text,
)
from .symbols import LabelSymbol, SymbolTable, VariableSymbol
from .tokenizer import (
    CCLSyntaxError,
    ErrorLine,
    LabelLine,
    Line,
    StatementLine,
    Token,
    tokenize,
)

NTOKEN = len(KEYWORDS)

# ``WORD varofs[]`` is cleared to 0x8080 (pvarset.c): negative, no offset.
_NO_OFFSET = -0x7F80
# plabref keeps an unresolved reference as its position + 4000.
_FORWARD = 4000


def _s16(v: int) -> int:
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


# --- exported tables (kept for callers of the old module) -------------------

#: ``{keyword index: operand byte}`` for the 51 named system variables.
SYSVAR_BY_KEYWORD_INDEX: Dict[int, int] = {
    w: 0x80 | (VAR_SYS + n) for n, w in enumerate(VARWORD)
    if w and VARWORD.index(w) == n
}

#: ``{comparison word index: condition code}`` (ptokstr.c pcond).
KEYWORD_INDEX_TO_COND: Dict[int, int] = {w: i for i, w in enumerate(RELWORD)}


class CCLCompileError(ValueError):
    """An error the game's parser reports (``preserr``).

    ``line`` is the 1-based line number, ``code`` the ERRORS.BTX number
    (btxres.h ER_*) and ``source`` the capsule name when the error is inside
    an included capsule (``None`` for the main text).
    """

    def __init__(self, message: str, line: int, code: Optional[int] = None,
                 source: Optional[str] = None):
        where = f'{source}: ' if source else ''
        super().__init__(f'{where}line {line}: {message}')
        self.message = message
        self.line = line
        self.code = code
        self.source = source


def find_capsule(name: str, directories: Sequence[str]) -> Optional[str]:
    """Return the path of ``<name>.CAP`` in the first directory that has it
    (the file name compared case-insensitively)."""
    want = (name + '.CAP').upper()
    for d in directories:
        if not d or not os.path.isdir(d):
            continue
        for f in sorted(os.listdir(d)):
            if f.upper() == want:
                return os.path.join(d, f)
    return None


class CCLCompiler:
    """Compile tokenized CCL into p-code the way the game does.

    Parameters
    ----------
    syntax:
        The loaded SYNTAX.DAT (:func:`omega_sim.data.file_readers.load_syntax`).
    symbols:
        Optional :class:`SymbolTable` from :func:`collect_symbols`. It is
        updated in place after a successful compile: label offsets are
        filled in and ``variables`` is replaced by the game's numbering.
    include_dirs:
        Directories searched for ``INCLUDE`` capsules (the game looks in
        the directory of the design being compiled).
    include_resolver:
        Alternatively a callable ``name -> source text/bytes or None``.
    authorize:
        True (the default) parses the way the game authorizes a tank: after
        an included capsule parsing goes on with the rest of the text. With
        False it stops at the end of the capsule, as the game's "verify"
        does (``prserr.c`` parsprg).
    """

    def __init__(self, syntax: SyntaxTable, symbols: Optional[SymbolTable] = None,
                 *, include_dirs: Sequence[str] = (),
                 include_resolver: Optional[Callable[[str], Optional[object]]] = None,
                 authorize: bool = True):
        self.syntax = syntax
        self.symbols = symbols if symbols is not None else SymbolTable()
        self.include_dirs = list(include_dirs)
        self.include_resolver = include_resolver
        self.authorize = authorize
        raw = syntax.raw
        self._syn = raw + b'\0' * 4
        self._ofs = list(struct.unpack('>206h', raw[952:952 + 412]))
        # Source map for the debugger: (pcode offset, source line) for each
        # statement that produced code. Statements from an included capsule
        # are recorded against the INCLUDE line.
        self.line_map: List[tuple] = []
        # Game behaviour that is not an error but worth knowing about.
        self.warnings: List[str] = []
        self._reset()

    # ------------------------------------------------------------------ state

    def _reset(self) -> None:
        self.symtab: List[str] = []          # symtab, upper-case names
        self.varofs: Dict[int, int] = {}     # symtab index -> offset
        self.varmap: Dict[int, int] = {}     # symtab index -> user slot
        self.numlbl = 0                      # user variables handed out
        self._var_lines: Dict[int, int] = {}
        self._label_lines: Dict[int, int] = {}
        self.out = bytearray()
        self._pcode = bytearray()
        self._perrcod = 0
        self._ptokcnt = 0
        self._line = 0
        self._text = ''
        self._source: Optional[str] = None
        self.line_map = []
        self.warnings = []

    # ------------------------------------------------------------ public API

    def compile(self, lines: List[Line]) -> bytes:
        """Compile ``lines`` and return the p-code (without the 4-byte pad)."""
        self._reset()
        main = list(lines)
        stack: List[tuple] = []
        cur = main
        pos = 0
        include_line = None
        while True:
            if pos >= len(cur):
                if stack and self.authorize:
                    cur, pos, _ = stack.pop()
                    self._source = None
                    include_line = None
                    continue
                break
            item = cur[pos]
            pos += 1
            self._line = item.line
            if isinstance(item, ErrorLine):
                exc = item.error
                raise CCLCompileError(exc.message, item.line, exc.code,
                                      self._source)
            if isinstance(item, LabelLine):
                self._text = item.name
                idx = self._intern(item.key)
                self._label_lines.setdefault(idx, item.line)
                self._pdeflab(idx)
            elif isinstance(item, StatementLine):
                self._text = ' '.join(t.text for t in item.tokens)
                toks = [self._token(t) for t in item.tokens]
                if toks[0] == W_INCLUDE:
                    capsule = self._pinclud(toks, item, nested=bool(stack))
                    stack.append((cur, pos, item.line))
                    cur, pos = capsule, 0
                    include_line = item.line
                    continue
                start = len(self.out)
                code = self._pstmt(toks)
                if code:
                    self.out += code
                    self.line_map.append(
                        (start, include_line if include_line else item.line))
            if len(self.out) > MAX_PROGRAM:
                self._error(ER_TOOLARGE)
        self._pundef()
        self._publish_symbols()
        return bytes(self.out)

    def sym_file(self, code_length: Optional[int] = None) -> bytes:
        """Return the ``.SYM`` file for the last compile (``wrtsym.c``).

        ``code_length`` is the program length the game records as the end
        of the last label; it defaults to the compiled code plus the 4
        zero bytes the game appends before writing.
        """
        if code_length is None:
            code_length = len(self.out) + 4
        varofs = [self.varofs.get(i, _NO_OFFSET) for i in range(NLABELS)]
        count = sum(1 for v in varofs if v >= 0)
        order = []
        first = next((i for i, v in enumerate(varofs) if v == 0), None)
        if first is None:
            order.append(-1)
            count += 1
        else:
            order.append(first)
        offs = [0]
        last = 0
        i = 1
        while i < count:
            best, bestval = -1, 9000
            for n, v in enumerate(varofs):
                if last < v < bestval:
                    best, bestval = n, v
            if best < 0:
                count = i
            else:
                last = bestval
                order.append(best)
                offs.append(last)
                i += 1
        offs.append(code_length)
        out = bytearray([self.numlbl & 0xFF, count & 0xFF])
        out += struct.pack('>%dh' % (count + 1), *offs[:count + 1])
        by_slot = {slot: idx for idx, slot in sorted(self.varmap.items(),
                                                     reverse=True)}
        for slot in range(self.numlbl):
            out += self._symname(by_slot[slot])
        for idx in order[:count]:
            out += (b'START'.ljust(LABELSIZE, b'\0') if idx < 0
                    else self._symname(idx))
        return bytes(out)

    # ------------------------------------------------------------ helpers

    def _symname(self, idx: int) -> bytes:
        return self.symtab[idx].encode('ascii').ljust(LABELSIZE, b'\0')

    def _error(self, code: int, *args) -> None:
        if not args:
            args = (self._text,)
        raise CCLCompileError(error_text(code, *args), self._line, code,
                              self._source)

    def _pisvlab(self, name: str) -> int:
        u = name.upper()
        for i, s in enumerate(self.symtab):
            if s.upper() == u:
                return i
        return -1

    def _plabeladd(self, name: str, length: int) -> int:
        if len(self.symtab) >= NLABELS:
            # The game's plabeladd answers -1 and carries on with a broken
            # token; its ERRORS.BTX has the message this raises instead.
            self._error(ER_MAXLABELS)
        self.symtab.append(name[:min(LABELSIZE - 1, length)])
        return len(self.symtab) - 1

    def _intern(self, name: str) -> int:
        idx = self._pisvlab(name)
        if idx < 0:
            idx = self._plabeladd(name, len(name))
        return idx

    def _token(self, tok: Token) -> int:
        """The game's token word for ``tok`` (ptokniz), entering names."""
        if tok.kind == 'keyword':
            return TC_WORD + tok.keyword_index
        if tok.kind == 'sysvar':
            return TC_SYSVAR + tok.keyword_index
        if tok.kind == 'number':
            return TC_VALUE + tok.value
        if tok.kind == 'char':
            return TC_VALUE + (tok.value | 0x80)
        return TC_NAME + self._intern(tok.name)

    def _toktxt(self, toks: List[int], i: int) -> str:
        """ptoktxt: the token's text, or the one before it at the end."""
        tok = toks[i] if i < len(toks) else 0
        if not tok and i > 0:
            tok = toks[i - 1]
        if not tok:
            return ''
        if tok < NTOKEN:
            return KEYWORDS[tok]
        c = tok & 0xFF00
        if c == TC_SYSVAR:
            return "'%s'" % KEYWORDS[tok & 0xFF]
        if c in (TC_LABDEF, TC_NAME):
            return "'%s'" % self.symtab[tok & 0xFF]
        if c == TC_VALUE:
            return '%d' % (tok & 0xFF)
        return ''

    # ------------------------------------------------------------ emitting

    def _pemit(self, tok: int) -> None:
        tok &= 0xFFFF
        idx = tok & 0xFF
        if (tok & 0xFF00) == TC_VALUE and tok & 0x80:
            lbl = self._pisvlab(chr(tok & 0x7F))
            if lbl < 0:
                lbl = self._plabeladd(chr(tok & 0x7F), 1)
            tok = lbl | TC_NAME
            idx = lbl
        if (tok & 0xFF00) == TC_NAME:
            if idx not in self.varmap:
                self.varmap[idx] = self.numlbl
                self._var_lines[idx] = self._line
                self.numlbl += 1
                if self.varmap[idx] >= NUSERVAR:
                    self._error(ER_MAXVARS)
            code = self.varmap[idx] | 0x80
        elif (tok & 0xFF00) == TC_SYSVAR:
            code = VARWORD.index(idx) + (0x80 | VAR_SYS)
        else:
            code = idx
        self._pcode.append(code & 0xFF)

    def _pchkprm(self, tok: int, limit: int) -> int:
        tok &= 0xFFFF
        if (tok & 0xFF00) == TC_VALUE and tok & 0x80:
            name = chr(tok & 0x7F)
            if self._pisvlab(name) < 0:
                self._plabeladd(name, 1)
            return 0
        err = 0
        if (tok & 0xFF00) not in (TC_SYSVAR, TC_NAME, TC_VALUE):
            err = ER_NOVALUE
        elif (tok & 0xFF00) == TC_VALUE and (tok & 0xFF) >= limit:
            err = ER_RANGE
        self._perrcod = err
        return err

    def _pxypair(self, t: List[int], i: int) -> bool:
        if not self._pchkprm(t[i], 64) and not self._pchkprm(t[i + 1], 64):
            self._pemit(t[i])
            self._pemit(t[i + 1])
            return True
        return False

    def _pvarnum(self, t: List[int], i: int) -> bool:
        if (not self._pchkprm(t[i], 101)
                and t[i + 1] != W_PLUS and t[i + 1] != W_MINUS):
            self._pemit(t[i])
            return True
        return False

    def _pcond(self, tok: int) -> bool:
        if tok & 0xFF00:
            return False
        code = KEYWORD_INDEX_TO_COND.get(tok & 0xFF)
        if code is None:
            return False
        self._pemit(code)
        return True

    def _pasgvar(self, tok: int) -> bool:
        if ((tok & 0xFF00) == TC_NAME
                or ((tok & 0xFF00) == TC_VALUE and tok & 0x80)):
            self._pemit(tok)
            return True
        return False

    def _pkey(self, tok: int) -> bool:
        if (tok & 0xFF00) == TC_VALUE and tok & 0x80:
            self._pemit(tok & 0xFF)
            return True
        if tok < NTOKEN and len(KEYWORDS[tok]) == 1:
            self._pemit(ord(KEYWORDS[tok]))
            return True
        return False

    def _plabref(self, tok: int, flag: bool) -> bool:
        tok &= 0xFFFF
        if (tok & 0xFF00) in (TC_WORD, TC_SYSVAR):
            tok = TC_NAME + self._intern(KEYWORDS[tok & 0xFF])
        if (tok & 0xFF00) == TC_VALUE:
            name = chr(tok & 0x7F) if tok & 0x80 else '%d' % (tok & 0x7F)
            val = self._pisvlab(name)
            if val < 0:
                val = self._plabeladd(name, 1)
            tok = val | TC_NAME
        if (tok & 0xFF00) != TC_NAME:
            return False
        i = tok & 0xFF
        val = self.varofs.get(i, _NO_OFFSET)
        if flag:
            hi = 0x40 if (val < 0 or val >= _FORWARD) else 0x80
        else:
            hi = 0
        if val >= _FORWARD:
            val -= _FORWARD
        self._pemit(((val >> 8) | hi) & 0xFF)
        self._pemit(val & 0xFF)
        val = self.varofs.get(i, _NO_OFFSET)
        if val < 0 or val >= _FORWARD:
            self.varofs[i] = len(self.out) + len(self._pcode) - 2 + _FORWARD
        return True

    def _pdeflab(self, lab: int) -> None:
        pos = len(self.out)
        val = self.varofs.get(lab, _NO_OFFSET)
        if val >= _FORWARD:
            val -= _FORWARD
            while val > 0:
                b0 = self.out[val]
                b0 = b0 - 256 if b0 & 0x80 else b0
                nxt = _s16((b0 << 8) + self.out[val + 1])
                if nxt & 0x4000:
                    hi = 0x80
                    nxt = _s16(nxt & 0x8FFF)
                else:
                    hi = 0
                self.out[val] = ((pos >> 8) | hi) & 0xFF
                self.out[val + 1] = pos & 0xFF
                val = nxt
        elif val >= 0:
            self._error(ER_DUPLABEL, "'%s'" % self.symtab[lab])
        self.varofs[lab] = pos

    def _pundef(self) -> None:
        for i in range(len(self.symtab)):
            if self.varofs.get(i, _NO_OFFSET) >= _FORWARD:
                self._line = self._label_lines.get(i, self._line)
                self._error(ER_UNDEFINED, "'%s'" % self.symtab[i])

    def _pinclud(self, toks: List[int], item: StatementLine, nested: bool) -> List[Line]:
        if nested:
            self._error(ER_NESTED)
        if len(toks) != 2:
            self._error(ER_NOCAPSULE, self._toktxt(toks, 0))
        tok = toks[1]
        c = tok & 0xFF00
        if c in (TC_WORD, TC_SYSVAR):
            name = KEYWORDS[tok & 0xFF][:8]
        elif c in (TC_LABDEF, TC_NAME):
            name = self.symtab[tok & 0xFF][:8]
        elif c == TC_VALUE and tok & 0x80:
            name = chr(tok & 0x7F)
        else:
            name = ''
        text = None
        if self.include_resolver is not None:
            text = self.include_resolver(name)
        if text is None:
            path = find_capsule(name, self.include_dirs)
            if path is not None:
                with open(path, 'rb') as fh:
                    text = fh.read()
        if text is None:
            self._error(ER_NOCAPSULE, self._toktxt(toks, 1))
        self._source = name + '.CAP'
        return tokenize(text, defer_errors=True)

    # ------------------------------------------------------------ parsing

    def _pisarg(self, c: int) -> bool:
        return SY_CONST8 <= c < SY_THENLAB

    def _parg(self, t: List[int], i: int, kind: int) -> bool:
        tok = t[i]
        if kind == SY_VAR:
            if not self._pchkprm(tok, 0):
                self._pemit(tok)
                return True
            return False
        if kind == SY_LABEL:
            return self._plabref(tok, False)
        if kind == SY_ASSIGN:
            return self._pasgvar(tok)
        if kind == SY_COND:
            return self._pcond(tok)
        if kind == SY_CONST8:
            if not self._pchkprm(tok, 8):
                self._pemit(tok)
                return True
            return False
        if kind == SY_VARNUM:
            return self._pvarnum(t, i)
        if kind == SY_CONST64:
            if not self._pchkprm(tok, 64):
                self._pemit(tok)
                return True
            return False
        if kind == SY_KEY:
            return self._pkey(tok)
        # 0xAE passes pisarg but parg has no case for it; SYNTAX.DAT
        # never uses it.
        return False

    def _psynfnd(self, idx: int, t: List[int], i: int):
        syn = self._syn
        off = self._ofs[idx]
        ln = self._ofs[idx + 1] - off
        lastoff = off
        while ln > 0:
            ln -= 2
            lastoff = off
            p0, p1 = syn[off], syn[off + 1]
            if p0 == SY_END:
                return p1, lastoff
            if p0 == SY_PCODE:
                return p0, lastoff
            if p0 == SY_XYPAIR:
                if self._pxypair(t, i):
                    return p1, lastoff
                off += 2
                continue
            if p0 != t[i]:
                if self._pisarg(p0) and self._parg(t, i, p0):
                    return p1, lastoff
                off += 2
            else:
                return p1, lastoff
        return SY_NOMATCH, lastoff

    def _pifthen(self, t: List[int], i: int) -> int:
        i += 1
        if t[i] == W_BRANCH:
            if t[i + 1] == W_TO:
                return 4 if self._plabref(t[i + 2], False) else 0
            return 0
        if t[i] == W_GOTO:
            return 3 if self._plabref(t[i + 1], False) else 0
        if t[i] in (W_GOSUB, W_DO):
            return 3 if self._plabref(t[i + 1], True) else 0
        return 2 if self._plabref(t[i], False) else 0

    def _pmatch(self, t: List[int], i: int, off: int):
        """Return ``(ok, syntax bytes used, tokens used)``."""
        tk = self._syn[off]
        if t[i] == tk:
            return True, 1, 1
        if tk == SY_END:
            return True, 1, 0
        if tk == SY_XYPAIR:
            if self._pxypair(t, i):
                return True, 1, 2
            self._error(self._perrcod or ER_BADLINE)
        if tk == SY_THENLAB:
            b = self._pifthen(t, i) if t[i] == W_THEN else 0
            if not b:
                self._error(ER_NOCOMPUTE, self._toktxt(t, i), self._text)
            return True, 1, b
        if tk == SY_OPTIONAL:
            return True, 2, (1 if t[i] == self._syn[off + 1] else 0)
        if tk == SY_OPTSKIP:
            if t[i] != self._syn[off + 1]:
                return True, 3, 0
            return True, 2, 1
        if tk in (SY_CONST8, SY_CONST64, SY_LABEL, SY_VARNUM, SY_ASSIGN,
                  SY_VAR, SY_KEY):
            if self._parg(t, i, tk):
                return True, 1, 1
            self._error(self._perrcod or ER_BADLINE)
        self._perrcod = 0
        return False, 1, 1

    def _pseq(self, t: List[int], i: int, off: int, ln: int) -> int:
        cnt = 0
        while ln > 0:
            ok, a, b = self._pmatch(t, i, off)
            if not ok:
                return cnt + 1
            off += a
            ln -= a
            i += b
            cnt += b
        if t[i] != 0:
            return cnt + 1
        return 0

    def _pstmt(self, toks: List[int]) -> Optional[bytes]:
        """pstmt/pstep: parse one statement, return its code or None."""
        t = list(toks) + [0] * 8
        self._pcode = bytearray([0])
        idx = 0
        i = 0
        self._ptokcnt = 0
        while True:
            tok, off = self._psynfnd(idx, t, i)
            b = self._syn[off]
            kind = 2 if b == SY_XYPAIR else (0 if b == SY_END else 1)
            if tok == SY_NOMATCH:
                if not self._ptokcnt:
                    self._error(ER_UNKNOWN, self._toktxt(t, i), self._text)
                if self._perrcod:
                    self._error(self._perrcod)
                self._error(ER_NOCOMPUTE, self._toktxt(t, i), self._text)
            if tok == SY_PCODE:
                ln = self._ofs[idx + 1] - off - 2
                r = self._pseq(t, i, off + 2, ln)
                if not r:
                    self._pcode[0] = self._syn[off + 1]
                    return bytes(self._pcode)
                j = i + r - 1
                if not self._perrcod:
                    if t[j]:
                        self._error(ER_NOCOMPUTE, self._toktxt(t, j), self._text)
                    self._error(ER_BADLINE)
                # pstep reports nothing here when an earlier check left
                # perrcod set: the game drops the statement and goes on.
                self.warnings.append(
                    f'line {self._line}: statement dropped without an error '
                    f'(the game does the same): {self._text}')
                return None
            i += kind
            self._ptokcnt += kind
            idx = tok

    # ------------------------------------------------------------ results

    def _publish_symbols(self) -> None:
        syms = self.symbols
        for idx, off in self.varofs.items():
            if off < 0:
                continue
            name = self.symtab[idx]
            key = name.lower()
            sym = syms.labels.get(key)
            if sym is None:
                sym = LabelSymbol(name=name,
                                  source_line=self._label_lines.get(idx, 0))
                syms.labels[key] = sym
            sym.offset = off
        if syms.entry_label is None and syms.labels:
            first = min(syms.labels.values(), key=lambda s: s.source_line)
            first.is_entry = True
            syms.entry_label = first
        syms.variables = {
            self.symtab[idx].lower(): VariableSymbol(
                name=self.symtab[idx], slot=slot,
                first_seen_line=self._var_lines.get(idx, 0))
            for idx, slot in sorted(self.varmap.items(), key=lambda kv: kv[1])
        }


def compile_source(source, syntax: SyntaxTable, *, include_dirs: Sequence[str] = (),
                   include_resolver=None, authorize: bool = True) -> CCLCompiler:
    """Tokenize and compile ``source``; return the compiler (``.out``,
    ``.symbols``, ``.line_map``, ``.sym_file()``).

    Reading errors are reported at their line, in order, like the game.
    """
    lines = tokenize(source, defer_errors=True)
    compiler = CCLCompiler(syntax, SymbolTable(), include_dirs=include_dirs,
                           include_resolver=include_resolver,
                           authorize=authorize)
    compiler.compile(lines)
    return compiler


__all__ = [
    'CCLCompileError',
    'CCLCompiler',
    'CCLSyntaxError',
    'KEYWORD_INDEX_TO_COND',
    'KEYWORDS_BY_NAME',
    'SYSVAR_BY_KEYWORD_INDEX',
    'compile_source',
    'find_capsule',
]
