"""CCL keyword table — the 171 reserved words the parser knows about.

This is the canonical ``tokenStr`` array from the original Origin
Systems compiler, preserved in the same byte-index order the
SYNTAX.DAT parse table references. Every entry's index IS its
wire-format token byte: when the tokenizer sees ``MOVE`` in source
it emits byte 104, which is exactly what SYNTAX.DAT state 0 matches
against to branch to the MOVE-statement state.

Two entries are slightly unusual:

* ``KEYWORDS[0] == '\\t'`` — a literal TAB character. The tokenizer
  never produces it (a tab separates tokens); the game prints it for a
  system register that has no name.
* ``KEYWORDS[1..8]`` are the arithmetic / comparison operators
  ``+ - < <= <> = > >=``. The tokenizer scans these as punctuation
  with multi-char lookahead (``<`` vs ``<=`` vs ``<>``), but the
  parser sees them as ordinary keyword tokens like any other.

The list is extracted verbatim from ``Scripts/SYNTAX_DAT_reader.py``
and ``Scripts/NEW_SYN_DAT_reader.py`` which in turn match the 171
entries built into OMEGA.PRG. Do NOT reorder — the indices are
wire-format bytes referenced by SYNTAX.DAT and NEW_SYN.DAT.
"""


KEYWORDS = (
    '\t', '+', '-', '<', '<=', '<>', '=', '>', '>=', 'A', 'ACTIVE',
    'ALIGN', 'ALIGNED', 'ALIGNMENT', 'ALLY', 'ALLYCODE', 'ALLYDIR',
    'ALLYDIST', 'ALLYENEMYDIR', 'ALLYENEMYDIST', 'ALLYENEMYX',
    'ALLYENEMYY', 'ALLYHQX', 'ALLYHQY', 'ALLYNUM', 'ALLYX', 'ALLYY',
    'ANGLE', 'ARE', 'ARMOR', 'ARMORDAMAGE', 'AT', 'AVAILABLE',
    'BACKWARD', 'BEEP', 'BEING', 'BEYOND', 'BRANCH', 'BREAK', 'CLEAR',
    'CLOSEST', 'CODE', 'COMMLINK', 'CONDITIONAL', 'COORDINATES',
    'COPY', 'COPYCODE', 'COPYDIR', 'COPYDIST', 'COPYENEMYDIR',
    'COPYENEMYDIST', 'COPYENEMYX', 'COPYENEMYY', 'COPYNUM', 'COPYX',
    'COPYY', 'DATA', 'DEFENSE', 'DESTRUCT', 'DETECT', 'DIRECTION',
    'DISTANCE', 'DO', 'DOWN', 'EMPTY', 'ENEMY', 'ENEMYDIST',
    'ENEMYHQDIST', 'ENEMYHQX', 'ENEMYHQY', 'ENEMYX', 'ENEMYY',
    'ENTER', 'FACE', 'FACING', 'FIRE', 'FOR', 'FORWARD', 'FOUND',
    'FROM', 'FUEL', 'FUELLEVEL', 'FUNCTIONAL', 'GET', 'GOSUB', 'GOTO',
    'HQ', 'IF', 'INACTIVE', 'INCLUDE', 'INTDAMAGE', 'INTERNAL', 'IS',
    'JAM', 'KEY', 'KIT', 'KITSLEFT', 'LABEL', 'LAST', 'LAUNCH',
    'LEFT', 'LOCK', 'LOCKED', 'LOWER', 'MOVE', 'MOVEMENT', 'NOT',
    'OBJDIST', 'OBJECT', 'OBJTYPE', 'OBJX', 'OBJY', 'OBSTACLEDIST',
    'OBSTACLETYPE', 'OBSTACLEX', 'OBSTACLEY', 'OBSTRUCTED',
    'OBSTRUCTION', 'OFF', 'ON', 'PRESSED', 'RAISE', 'RANDOM',
    'RANDOMNUM', 'RANGE', 'REMAINING', 'REMOTE', 'REMOTESLEFT',
    'REPAIR', 'RESULT', 'RESUME', 'RETURN', 'RIGHT', 'ROTATE', 'SCAN',
    'SCANDAMAGE', 'SCANDIR', 'SCANNED', 'SCANNER', 'SEARCH', 'SELF',
    'SHIELD', 'SIGNAL', 'SPECIAL', 'SWITCH', 'TANK', 'TANKDIR',
    'TANKNUM', 'TANKX', 'TANKY', 'TEAM', 'THE', 'THEN', 'TO',
    'TRANSMIT', 'TREADDAMAGE', 'TREADS', 'TURN', 'UNAVAILABLE',
    'UNLOCK', 'UNLOCKED', 'UP', 'USER', 'VAR', 'WAS', 'WEAPDAMAGE',
    'WEAPON', 'WITH', 'WITHIN', 'XY', 'XYDIST',
)

assert len(KEYWORDS) == 171, f'KEYWORDS table has {len(KEYWORDS)} entries, expected 171'


# Case-insensitive name → index lookup. Built once at import time so
# the tokenizer can do O(1) keyword matching on uppercased input.
# We lowercase the key because the tokenizer will lowercase the token
# text before lookup — CCL is case-insensitive (see BEELINEH.CAP mixing
# ``IF`` / ``If`` and ``MOVE`` / ``Move``).
KEYWORDS_BY_NAME = {kw.lower(): i for i, kw in enumerate(KEYWORDS)}


# Meta-token bytes used inside SYNTAX.DAT state sequences (tokens.h SY_*).
# Kept under their old names for callers that import them; the SY_* names
# below are the game's. The semantics are pargs.c/pstep.c's:
META_OPT = 0xAB         # SY_OPTIONAL: the next byte is a word that may be absent
META_CONST8 = 0xAC      # SY_CONST8: a value below 8 (a direction) or a variable
META_CONST64 = 0xAD     # SY_CONST64: a value below 64 (a coordinate) or a variable
META_LABEL = 0xAF       # SY_LABEL: a label reference (2 bytes, flag 0)
META_VAR_NUM = 0xB0     # SY_VARNUM: a value below 101 or a variable, not before + or -
META_ASSIGNABLE = 0xB1  # SY_ASSIGN: a user variable (never a system variable)
META_VAR = 0xB2         # SY_VAR: a variable (user or system), never a number
META_COND = 0xB3        # SY_COND: = <> < > >= <=  -> 0..5
META_KEY = 0xB4         # SY_KEY: a one-character token, stored with bit 7 set
META_THEN_LABEL = 0xB5  # SY_THENLAB: THEN [BRANCH TO|GOTO|GOSUB|DO] label
META_XY = 0xEC          # SY_XYPAIR: two values below 64 (or variables)
META_SKIP = 0xED        # SY_END: consumes nothing
META_EMIT = 0xEE        # SY_PCODE: the opcode; the rest of the state is a sequence
META_REQ = 0xFA         # SY_OPTSKIP: "X Y" or nothing (an optional word that
                        # also skips the following syntax byte when absent)


# ---------------------------------------------------------------------------
# The game's own classification of the 171 words (recon/omega/txtres.c).
#
# Only the 104 ``gcmdlst`` words are command words (TC_WORD) and only the
# 59 ``varword`` entries are system variables (TC_SYSVAR); every other
# entry of ``cmdtab`` -- A, ALIGNMENT, CONDITIONAL, COORDINATES, DEFENSE,
# ENTER, LABEL, RESULT, SEARCH, SPECIAL, THE, USER, VAR, XY -- is an
# ordinary name to the tokenizer (ptokniz.c), and a one-character one is a
# one-character name.
# ---------------------------------------------------------------------------

def _w(name):
    return KEYWORDS.index(name)


# txtres.c gcmdlst[], in its order.
GCMDLST = tuple(_w(n) for n in (
    'ACTIVE', 'ALIGN', 'ALIGNED', 'ALLY', 'ARE', 'ARMOR', 'AT',
    'AVAILABLE', 'BACKWARD', 'BEEP', 'BEING', 'BEYOND', 'BRANCH', 'BREAK',
    'CLEAR', 'CLOSEST', 'CODE', 'COMMLINK', 'COPY', 'DATA', 'DESTRUCT',
    'DETECT', 'DIRECTION', 'DISTANCE', 'DO', 'DOWN', 'EMPTY', 'ENEMY',
    '=', 'FACE', 'FACING', 'FIRE', 'FOR', 'FORWARD', 'FOUND', 'FROM',
    'FUEL', 'FUNCTIONAL', 'GET', 'GOSUB', 'GOTO', '>=', '>', 'HQ', 'IF',
    'INACTIVE', 'INCLUDE', 'INTERNAL', 'IS', 'JAM', 'KEY', 'KIT', 'LAST',
    'LAUNCH', 'LEFT', '<=', '<', 'LOCK', 'LOCKED', 'LOWER', '-', 'MOVE',
    'MOVEMENT', 'NOT', '<>', 'OBJECT', 'OBSTRUCTED', 'OBSTRUCTION', 'OFF',
    'ON', '+', 'PRESSED', 'RAISE', 'RANDOM', 'RANGE', 'REMAINING',
    'REMOTE', 'REPAIR', 'RESUME', 'RETURN', 'RIGHT', 'ROTATE', 'SCAN',
    'SCANNED', 'SCANNER', 'SELF', 'SHIELD', 'SIGNAL', 'SWITCH', 'TANK',
    'TEAM', 'THEN', 'TO', 'TRANSMIT', 'TREADS', 'TURN', 'UNAVAILABLE',
    'UNLOCK', 'UNLOCKED', 'UP', 'WAS', 'WEAPON', 'WITH', 'WITHIN',
))
assert len(GCMDLST) == 104
COMMAND_WORDS = frozenset(GCMDLST)

# txtres.c varword[]: system register n (operand byte 0x80 | (48 + n))
# -> cmdtab index, 0 for a register without a name.
VARWORD = tuple(0 if n is None else _w(n) for n in (
    None, 'SCANDIR', None, None, 'SCANDAMAGE', 'OBJX', 'OBJY', 'OBJDIST',
    'OBJTYPE', 'ENEMYX', 'ENEMYY', 'ENEMYDIST', None, 'OBSTACLEX',
    'OBSTACLEY', 'OBSTACLEDIST', 'OBSTACLETYPE', 'INTDAMAGE', 'FUELLEVEL',
    'TANKDIR', None, None, 'TANKX', 'TANKY', 'TREADDAMAGE', 'ARMORDAMAGE',
    'TANKNUM', None, 'WEAPDAMAGE', 'ALLYX', 'ALLYY', 'ALLYDIST', 'ALLYDIR',
    'ALLYENEMYX', 'ALLYENEMYY', 'ALLYENEMYDIST', 'ALLYENEMYDIR',
    'KITSLEFT', 'REMOTESLEFT', 'ALLYCODE', None, 'XYDIST', 'ENEMYHQX',
    'ENEMYHQY', 'ENEMYHQDIST', 'RANDOMNUM', 'COPYNUM', 'ALLYNUM', 'COPYX',
    'COPYY', 'COPYDIST', 'COPYDIR', 'COPYENEMYX', 'COPYENEMYY',
    'COPYENEMYDIST', 'COPYENEMYDIR', 'COPYCODE', 'ALLYHQX', 'ALLYHQY',
))
assert len(VARWORD) == 59            # tnkrec.h NSYSVAR
SYSTEM_VARIABLE_WORDS = frozenset(w for w in VARWORD if w)

VAR_SYS = 48      # tnkrec.h: operand variable numbers from here are system
NUSERVAR = 32     # tnkrec.h: user variable slots (ptokstr.c pemit limit)
NLABELS = 112     # plabela.c MAXLABELS
LABELSIZE = 14    # plabela.c: 13 characters and a NUL
MAX_PROGRAM = 2048  # prserr.c parsprg: pcend > pcbase + 2048 is ER_TOOLARGE
MAX_LINE = 159    # prserr.c parsprg: edcopy(line, 159)

# tokens.h word numbers the parser tests by name.
W_EQ, W_NE, W_LT, W_GT, W_GE, W_LE = (
    _w('='), _w('<>'), _w('<'), _w('>'), _w('>='), _w('<='))
W_PLUS, W_MINUS = _w('+'), _w('-')
W_BRANCH, W_TO, W_GOTO, W_GOSUB, W_DO, W_THEN, W_INCLUDE = (
    _w('BRANCH'), _w('TO'), _w('GOTO'), _w('GOSUB'), _w('DO'), _w('THEN'),
    _w('INCLUDE'))

# shwcode.c relword[]: comparison code 0..5 -> its word.
RELWORD = (W_EQ, W_NE, W_LT, W_GT, W_GE, W_LE)

# tokens.h token classes: the top byte of a token word.
TC_WORD = 0x0000
TC_SYSVAR = 0x2000
TC_LABDEF = 0x4000
TC_NAME = 0x8000
TC_VALUE = 0xB000

# tokens.h syntax bytes (SYNTAX.DAT / NEW_SYN.DAT).
SY_OPTIONAL = 0xAB
SY_CONST8 = 0xAC
SY_CONST64 = 0xAD
SY_LABEL = 0xAF
SY_VARNUM = 0xB0
SY_ASSIGN = 0xB1
SY_VAR = 0xB2
SY_COND = 0xB3
SY_KEY = 0xB4
SY_THENLAB = 0xB5
SY_NOMATCH = 0xEB
SY_XYPAIR = 0xEC
SY_END = 0xED
SY_PCODE = 0xEE
SY_OPTSKIP = 0xFA

# btxres.h error numbers (ERRORS.BTX), with the file's texts.
ER_DUPLABEL = 0
ER_MAXLABELS = 1
ER_UNKNOWN = 2
ER_MAXVARS = 3
ER_NOCOMPUTE = 4
ER_TOOLARGE = 5
ER_BADLINE = 6
ER_NOVALUE = 7
ER_BADVALUE = 8
ER_RANGE = 9
ER_UNDEFINED = 10
ER_BADLABEL = 11
ER_LONGLABEL = 12
ER_NOCAPSULE = 13
ER_NESTED = 14
ER_NOAI = 15
ER_NOCHASSIS = 17
ER_BUDGET = 20

ERROR_TEXTS = {
    ER_DUPLABEL: 'Duplicate Label Found: %s',
    ER_MAXLABELS: 'Fatal Error:  Maximum Number of Labels Exceeded.',
    ER_UNKNOWN: 'Unknown Command: %s in: %s',
    ER_MAXVARS: 'User Variables Exceeded.',
    ER_NOCOMPUTE: '%s does not compute in the line: %s',
    ER_TOOLARGE: 'Memory overflow.  Program too large.',
    ER_BADLINE: 'The following line does not compute: %s',
    ER_NOVALUE: 'A value is missing in the following line: %s',
    ER_BADVALUE: 'Illegal value used in the following line: %s',
    ER_RANGE: 'Value used is out of range in following line: %s',
    ER_UNDEFINED: 'The label %s is referenced but not defined.',
    ER_BADLABEL: 'The following line is an illegal label: %s',
    ER_LONGLABEL: 'The following label is too long: %s',
    ER_NOCAPSULE: 'The following capsule was not found: %s.',
    ER_NESTED: 'If you include a capsule, that capsule cannot include another.',
    ER_NOAI: 'Your tank must be given intelligence before it can be authorized.',
    ER_NOCHASSIS: "You are missing one or more items from your tank's chassis.",
    ER_BUDGET: "The cost of your tank's chassis exceeds your available budget.",
}


def error_text(code, *args):
    """Format an ERRORS.BTX message the way preserr() does (``%s`` fields)."""
    text = ERROR_TEXTS.get(code, 'error %d' % code)
    n = text.count('%s')
    fill = tuple(str(a) for a in args[:n]) + ('',) * max(0, n - len(args))
    return text % fill
