"""CCL keyword table — the 171 reserved words the parser knows about.

This is the canonical ``tokenStr`` array from the original Origin
Systems compiler, preserved in the same byte-index order the
SYNTAX.DAT parse table references. Every entry's index IS its
wire-format token byte: when the tokenizer sees ``MOVE`` in source
it emits byte 104, which is exactly what SYNTAX.DAT state 0 matches
against to branch to the MOVE-statement state.

Two entries are slightly unusual:

* ``KEYWORDS[0] == '\\t'`` — a literal TAB character. CCL's line
  discipline is whitespace-sensitive: statement lines start with a
  leading tab, label-definition lines start at column 0. The
  tokenizer doesn't emit keyword 0 directly; the compiler consumes
  the leading tab as a line marker and dispatches to SYNTAX.DAT
  state 0 without needing a token for it.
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


# Meta-token bytes used inside SYNTAX.DAT state sequences — they are
# NOT valid source keywords but they share the same byte space in the
# parse table, so we reserve them here for cross-module reference.
# The tokenizer never produces these; the compiler consumes them when
# walking SYNTAX.DAT states.
META_OPT = 0xAB         # optional literal token (skip if absent)
META_CONST8 = 0xAC      # 0..7 direction literal
META_CONST64 = 0xAD     # 0..63 battlefield coordinate literal
META_LABEL = 0xAF       # label reference (16-bit pcode offset)
META_VAR_NUM = 0xB0     # user-var *number* (single byte)
META_ASSIGNABLE = 0xB1  # lvalue variable
META_VAR = 0xB2         # rvalue variable
META_COND = 0xB3        # comparison operator (= <> < <= > >=)
META_KEY = 0xB4         # IF KEY PRESSED key code
META_THEN_LABEL = 0xB5  # THEN-branch target label
META_XY = 0xEC          # XY coordinate pair follow-up
META_SKIP = 0xED        # unconditional fallthrough transition
META_EMIT = 0xEE        # emit literal byte into pcode stream
META_REQ = 0xFA         # required literal token
