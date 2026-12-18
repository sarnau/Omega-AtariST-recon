# The in-game compiler

Authorizing a cybertank compiles the player's program into p-code. The
compiler is part of `OMEGA.PRG`: a tokenizer, a table-driven parser, a
symbol table with forward-reference fixups, and two output files.

Everything below is read out of the byte-identical C reconstruction in
[`../recon/omega/`](../recon/omega/); the C file names are the citations.
The manual calls the language CCL, the Cybertank Command Language; the
reconstruction's headers call it OCPL (`tokens.h`, `opcodes.h`), and no
string in the binary names it either way.

A reimplementation of this compiler, written from the same C, is in
`../Omega_Python/omega_sim/tools/ccl/`.

## The AUTHORIZE screen

`authscr.c` holds one function for two screens:

```c
WORD authscr(n) { return (authvfy(n, (BYTE) -1)); }   /* SCR_AUTH,   10 */
WORD vrfyscr(n) { return (authvfy(n,  0)); }          /* SCR_VERIFY, 16 */
```

`authvfy(n, save)` in order:

1. Load MAINSCR.TLB and EDIT.TLB, and `ERRORS.BTX` into text group
   `BTX_TEXT` (8).
2. Normalise the flag — `if (save) save = 1;` — so that the verify and
   authorize wordings can be picked with `+ save`.
3. `fileproc(1, "SYNTAX.DAT", 0, rdsyntx)` — the parse tables, from the
   Operations disk.
4. `parsinit()` — build the character-class table, clear the symbol table,
   the label offsets and the variable map.
5. Paint the screen, title it "Authorizing *name*" or "Verifying *name*",
   and open the scrolling text pane the errors print into.
6. Authorizing only: `crdchk()`, the budget and completeness test. A
   missing part gives `ER_NOCHASSIS`, an over-budget design `ER_BUDGET`,
   and either sends the player to the chassis screen.
7. `parsprg(save)` — compile. On failure the screen returns to the editor.
8. An empty program (`pcend <= pcbase`) gives `ER_NOAI + save` and returns
   to the editor.
9. Otherwise **four zero bytes are appended** to the program.
10. `ER_DONE + save` — "AUTHORIZATION COMPLETED" or "VERIFICATION
    COMPLETED".
11. Authorizing only: write `<name>.TNK` with `wrttnk`, and then — only if
    that write succeeded — `<name>.SYM` with `wrtsym`, both to the user's
    ID disk.
12. Re-enable the menus and run an ordinary dialog loop until the player
    leaves.

### The four zero bytes

```c
} else {
        *pcend++ = 0;
        *pcend++ = 0;
        *pcend++ = 0;
        *pcend++ = 0;
}
```

They are appended after the parse and before the writes, so they are
inside the `.TNK`'s stored length, inside its checksum, and inside the
`.SYM`'s closing offset. They are appended on the VERIFY screen too,
where nothing is written and they are simply dropped.

Zero is `OP_END`, whose handler `opresum()` returns from a `DO` or, at
depth 0, restarts the program from the beginning. Nothing in `SYNTAX.DAT`
emits opcode 0 — of the 108 opcodes it is the only one with no `SY_PCODE`
record — so these four bytes are the only way opcode 0 ever enters a
program.

### VERIFY is AUTHORIZE with `save` = 0

| | VERIFY | AUTHORIZE |
|---|---|---|
| title | "Verifying *name*" | "Authorizing *name*" |
| `crdchk()` | skipped | run |
| `INCLUDE` unwind (`prserr.c`) | not done — the parse stops at the end of the included buffer | done |
| messages | `ER_NOAI` 15, `ER_DONE` 18, `ER_CANCEL` 22 | 16, 19, 23 |
| files written | none | `.TNK`, then `.SYM` |

Everything else is identical.

## The driver

`parsprg(save)` (`prserr.c`) walks the program text a line at a time:

```c
pcend = pcbase;
prsok = pcontfl = (BYTE) -1;
prswarn = 0;
while (prsok) {
        edcopy(line, 159);
        n = ptokinp(line, strlen(line), toks);
        if (n > 0) {
                toks[n] = 0;
                len = pstmt(toks, pcend);
                if (len < 0) { prsok = 0; break; }
                pcend += len;
                if (pcend > pcbase + 2048) { txtmsg(BTX_TEXT, ER_TOOLARGE); return (0); }
        }
        if (!ednextp()) { ... }
}
if (prsok) chklbls();
return (prsok && prswarn == 0);
```

| Limit | Value | Where |
|---|---|---|
| source line | 159 characters | `edcopy(line, 159)`, a 160-byte buffer |
| tokens per line | 80 | `WORD toks[80]` |
| p-code per statement | 10 bytes | `BYTE pcode[10]` (`ptokstr.c`) |
| whole program | 2048 bytes | tested after the statement is appended → `ER_TOOLARGE` |
| symbol table | 112 names | `MAXLABELS` (`plabela.c`) |
| name length | 13 characters | `LABELSIZE` − 1 |
| user variables | 32 | `ptokstr.c`, a literal 32 → `ER_MAXVARS` |

The parse tables and the p-code buffer are all laid inside `fldmap`, the
4096-byte battlefield, which is idle while the editor runs
(`rdsyntx`: `synbuf = fldmap; synidx = synbuf + 952; pcbase = synidx + 412`).
1364 + 2048 fits in 4096 exactly with room to spare.

## Tokenizing

`parsinit()` builds a 128-entry character class table:

| Class | Characters |
|---|---|
| `TK_ILLEGAL` | everything below `!` |
| `TK_ALPHA` | `A`–`Z`, `a`–`z`, and `_`, `.`, `:` |
| `TK_DIGITS` | `0`–`9` |
| `TK_SIGN` | `+` `-` |
| `TK_COMPARE` | `<` `>` `=` |
| `TK_OTHER` | the rest of `0x21`–`0x7E` |

`ptokinp(str, len, toks)` turns one line into token words:

- A `*` **in column 0** is a comment and the line yields nothing. An
  indented `*` is a one-character name, because `*` is `TK_OTHER`.
- The first token is a **label definition** only if it starts at offset 0;
  any leading whitespace loses that status. A label followed by a second
  token is `ER_BADLABEL`.
- The label's text is copied into `gCurLbl`, which is what `ER_UNKNOWN`
  quotes.

`pfindtok()` finds the next token and its length: a sign is always one
character; a comparison is two if the next character is also `TK_COMPARE`
(`<=`, `<>`, `>=`); a run of digits that does not reach the end of the
line falls through into the name loop, so `2ND` is one token; and a name
absorbs anything that follows a `-` it has already taken, so `X-1` is one
token.

`ptokniz()` classifies it: the text is cut to 13 characters (the cut is
remembered and gives `ER_NOCOMPUTE`, or `ER_LONGLABEL` for a label),
upper-cased, and looked up in `cmdtab[]` by binary search. The result is a
word whose high byte is the class:

| Class | Value | Meaning |
|---|---|---|
| `TC_WORD` | 0x0000 | a keyword — a `cmdtab` word that is also in `gcmdlst[]` |
| `TC_SYSVAR` | 0x2000 | a system variable — a `cmdtab` word in `varword[]` |
| `TC_LABDEF` | 0x4000 | a label defined at the start of a line |
| `TC_NAME` | 0x8000 | a label or user variable, by symbol-table index |
| `TC_VALUE` | 0xB000 | a number, or a one-character name with bit 7 set |

The three vocabularies are in `txtres.c`: `cmdtab[]` has `NTOKEN` = 171
words in sorted order, `gcmdlst[]` the `NCMDWORD` = 104 of them that are
keywords, and `varword[]` `NSYSVAR` = 59 entries, one per system register,
holding that register's `cmdtab` index or 0 for the eight registers a
program cannot name. A `cmdtab` word in neither list becomes a name.

A number is 1 to 3 digits and nothing else, masked with `0x7f`
(`pascnum.c`) — so `128` becomes 0 and `1000` is not a number at all but a
name. A single printable character becomes `TC_VALUE | 0x80 | ch`
(`plabelb.c`).

## The syntax tables

`SYNTAX.DAT` is 1364 bytes read in two pieces (`rdsyntx`): 952 bytes of
syntax data, then 412 bytes of offsets — **206 big-endian words, so 205
usable entries**, because the walker needs `psynofs[idx + 1]`.

An entry is a run of **two-byte pairs**: what to match, and where to go
next. `psynfnd(idx, toks)` takes the **first pair that fits and never
backtracks**:

| First byte | Name | Meaning |
|---|---|---|
| 0x00–0xAA | — | a `cmdtab` word index: match this word |
| 0xAB | `SY_OPTIONAL` | the next word is optional; always consumes two syntax bytes |
| 0xAC | `SY_CONST8` | a value below 8 — a direction |
| 0xAD | `SY_CONST64` | a value below 64 — a field coordinate |
| 0xAF | `SY_LABEL` | a label; emits two bytes |
| 0xB0 | `SY_VARNUM` | a variable, or a value below 101, and the *next* token must not be `+` or `-` |
| 0xB1 | `SY_ASSIGN` | a **user** variable only; a system variable is refused |
| 0xB2 | `SY_VAR` | a variable, never a number |
| 0xB3 | `SY_COND` | `=` `<>` `<` `>` `>=` `<=`, emitted as 0…5 |
| 0xB4 | `SY_KEY` | a key character |
| 0xB5 | `SY_THENLAB` | `THEN` and a branch target |
| 0xEC | `SY_XYPAIR` | two values below 64; consumes two tokens |
| 0xED | `SY_END` | the statement may end here; consumes no token |
| 0xEE | `SY_PCODE` | the statement is complete — **the second byte is the opcode**, and the rest of the entry is the operand sequence |
| 0xFA | `SY_OPTSKIP` | an optional word; if absent, skip the following pair too |

`SY_NOMATCH` (0xEB) is not a file byte — it is `psynfnd`'s "nothing
fitted" answer, which `pstep` turns into `ER_UNKNOWN` (if nothing has
matched yet on this line, quoting `gCurLbl`), a pending code from a range
check, or `ER_NOCOMPUTE`.

In the shipped file the 205 entries hold 117 `SY_PCODE` pairs covering
107 distinct opcodes — every opcode but 0 — so several statements have
more than one accepted phrasing. Byte 0xAE falls inside `pisarg()`'s
accepted range but has no case in `parg()`; it does not occur in the
shipped file and its intended meaning is unknown.

`pstmt()` (`pline.c`) drives one line: a label definition is defined and
the line ends; `INCLUDE` is handled before any table walking; otherwise
`pstep()` is called repeatedly, each call consuming 0, 1 or 2 tokens,
until it reports `SY_PCODE` (success, and the opcode goes into `pcode[0]`,
which was reserved) or an error.

Range checks (`pchkprm(tok, max)` in `ptokstr.c`) give `ER_NOVALUE` when
the token is not a variable or a value, and `ER_RANGE` when a value is at
or above the limit.

The `THEN` tail (`pifthen`) accepts `THEN BRANCH TO <label>`,
`THEN GOTO <label>`, `THEN GOSUB <label>`, `THEN DO <label>`, or a bare
`THEN <label>`. `GOSUB` and `DO` set the call flag; the others do not.

## Names, labels and fixups

One table serves both labels and user variables: `symtab`, 112 records of
14 bytes, carved out of the memory pool at `mempool + 0x2800`
(`pvarset.c`). `plabeladd()` adds a name, cut to 13 characters;
`pisvlab()` finds one, case-insensitively.

`varofs[]` is one word per symbol-table slot, with three states
(`pvarset.c` initialises every word negative):

| Value | Meaning |
|---|---|
| < 0 | never used as a label |
| 0 … 3999 | **defined**: the p-code offset of the label |
| ≥ 4000 | **undefined**: `value − 4000` is the head of the forward-reference chain, 0 for none |

`plabref(tok, flag)` emits a reference:

```c
val = varofs[tok & 0xff];
if (flag) { if (val < 0 || val >= 4000) hi = 0x40; else hi = 0x80; }
else        hi = 0;
if (val >= 4000) val -= 4000;
pemit((val >> 8) | hi);
pemit(val & 0xff);
val = varofs[tok & 0xff];
if (val < 0 || val >= 4000)
        varofs[tok & 0xff] = (WORD)(pcend - pcbase) + pcount - 2 + 4000;
```

The chain is threaded **through the emitted bytes themselves**: the two
bytes just written hold the previous head, and `varofs` now points at
them. An unresolved reference is written as `0x80 0x80`, or `0xC0 0x80`
for a call, and the negative first byte is what terminates the chain walk.

`pdeflab(tok)` (`plabfix.c`) defines a label and walks the chain,
replacing each placeholder with the real offset and turning the
provisional `0x40` call flag into the final `0x80`. A second definition of
a label already defined gives `ER_DUPLABEL` — and the later definition
still wins. `pundef()`, called at the end through `chklbls()`, reports
every slot still at 4000 or above as `ER_UNDEFINED`.

**A numeric label loses all but its first digit.** `plabref` formats the
number with `sprintf` and then calls `plabeladd(buf, 1)` with a length of
1, so a reference to `99` enters the table as `"9"`.

`INCLUDE` (`pinclud`) reads `<name>.CAP` into edit buffer `EB_CLIP` and
parses on into it. One level only: an `INCLUDE` inside an included capsule
gives `ER_NESTED`.

### Numbering the user variables

`pemit()` (`ptokstr.c`) is where a name becomes an operand byte:

```c
if ((tok & 0xff00) == TC_NAME) {
        if (varmap[idx] < 0) {
                if ((varmap[idx] = numlbl++) >= 32)
                        preserr(ER_MAXVARS, (BYTE) -1, (LONG) idx * 14 + symtab);
        }
        code = varmap[idx] | 128;
} else if ((tok & 0xff00) == TC_SYSVAR)
        code = memchr(varword, NSYSVAR, idx) + (128 | VAR_SYS);
else
        code = idx;
```

A variable is numbered on **first emission**, not first mention, so a name
that only ever appears as a label never takes a slot. The 33rd variable
reports `ER_MAXVARS` quietly — no Continue/Cancel dialog — and stops the
parse.

Despite its name, `numlbl` is the **user-variable** count; the label count
is `numvar`, and `varofs[]` holds a p-code offset per label. Every file
that uses them — `wrtsym.c`, `shwcode.c`, `varshow.c` — reads them that
way, and `commons.h` and `rdsym.c` now record it at the declarations.

## Operand encoding

`operand.c` holds the interpreter's side of the contract.

**A value operand is one byte.** Bit 7 clear is a literal. Bit 7 set names
a register: the low seven bits below `VAR_SYS` (48) are user variable *n*
at `tr_reg[R_USER + n]`, and from 48 up they are system register
*n* − 48.

```c
v = *simpc++;
if (v & 0x80) {
        v &= 0x7f;
        if (v >= VAR_SYS) v = curtnk->tr_reg[v - VAR_SYS];
        else              v = curtnk->tr_reg[R_USER + v];
}
```

**A store always goes to a user variable.** `opset()` clamps the value to
0…100 and writes `tr_reg[R_USER + (reg & 31)]` whatever the operand byte
says — which is why `SY_ASSIGN` refuses a system variable at compile time.

**A branch target is two bytes, big-endian.** The low 14 bits are the
offset into the tank's program and are range-checked against its length;
the word is returned unmasked, so bit 15 survives. There are two separate
call mechanisms:

- `OP_DO` (50) always calls, whatever the target word says;
- `OP_BRANCH` (49) calls when bit 15 of the target is set, and otherwise
  jumps. That bit is the compiler's `THEN DO` / `THEN GOSUB` flag.

The return stack `tr_seg[]` is 8 deep; a ninth call slides the stack down
and drops the oldest entry.

**A relational operand is one byte**, 0…5 for `==`, `!=`, `<`, `>`, `>=`,
`<=`, and `oprel()` masks both sides to a byte, so the comparison is
unsigned.

There is no per-opcode operand-length table in the binary. The lengths are
determined twice over, and the two agree: by each handler's `opval()` /
`oplab()` calls, and by `NEW_SYN.DAT`'s token run, which `shwcode()` walks
to produce a listing — `SY_CONST8`, `SY_CONST64`, `SY_VARNUM`,
`SY_ASSIGN`, `SY_VAR`, `SY_COND` and `SY_KEY` each take one byte, `THEN`
and `SY_LABEL` take two, and a plain word takes none.

## The 108 opcodes

`opcodes.h`, numbered 0…107 with no gaps; `NOPCODE` is 108 and `optab[]`
(`operand.c`) has exactly 108 entries. The opcode number is also the
statement's entry number in `NEW_SYN.DAT`, so the two files must be
regenerated together.

| # | Name | Statement |
|---:|---|---|
| 0 | END | the byte ending a program; never emitted from source |
| 1 | MOVEFWD | `MOVE TANK FORWARD <n>` |
| 2 | MOVEBACK | `MOVE TANK BACKWARD <n>` |
| 3 | FIREOBJ | `FIRE WEAPON AT CLOSEST OBJECT` |
| 4 | SELFDESTRUCT | `SELF DESTRUCT` |
| 5 | TURNLEFT | `TURN TANK LEFT <n>` |
| 6 | TURNRIGHT | `TURN TANK RIGHT <n>` |
| 7 | TURNDIR | `TURN TANK TO <dir>` |
| 8 | TURNXY | `TURN TANK TO <x> <y>` |
| 9 | IFNOTSCANNED | `IF TANK IS NOT BEING SCANNED THEN` |
| 10 | DETECTDIR | `DETECT OBSTRUCTION AT <dir>` |
| 11 | TURNEHQ | `TURN TANK TO FACE ENEMY HQ` |
| 12 | TURNENEMY | `TURN TANK TO FACE ENEMY TANK` |
| 13 | SCANEHQ | `SCAN FOR ENEMY HQ` |
| 14 | IFTREADSOK | `IF TANK TREADS ARE FUNCTIONAL THEN` |
| 15 | IFTREADSBAD | `IF TANK TREADS ARE NOT FUNCTIONAL THEN` |
| 16 | IFFUEL | `IF FUEL IS REMAINING THEN` |
| 17 | IFNOFUEL | `IF FUEL IS EMPTY THEN` |
| 18 | IFSHIELDUP | `IF SHIELD IS UP THEN` |
| 19 | IFSHIELDDOWN | `IF SHIELD IS DOWN THEN` |
| 20 | SCANOBJ | `SCAN FOR CLOSEST OBJECT` |
| 21 | ROTLEFT | `ROTATE SCANNER LEFT <n>` |
| 22 | ROTRIGHT | `ROTATE SCANNER RIGHT <n>` |
| 23 | ROTDIR | `ROTATE SCANNER TO <dir>` |
| 24 | LOCK | `LOCK SCANNER` |
| 25 | UNLOCK | `UNLOCK SCANNER` |
| 26 | IFLOCKED | `IF SCANNER IS LOCKED THEN` |
| 27 | IFUNLOCKED | `IF SCANNER IS UNLOCKED THEN` |
| 28 | IFSCANOK | `IF SCANNER IS FUNCTIONAL THEN` |
| 29 | IFSCANBAD | `IF SCANNER IS NOT FUNCTIONAL THEN` |
| 30 | FIRETANK | `FIRE WEAPON AT ENEMY TANK` |
| 31 | IFWEAPOK | `IF WEAPON IS FUNCTIONAL THEN` |
| 32 | IFWEAPBAD | `IF WEAPON IS NOT FUNCTIONAL THEN` |
| 33 | JAM | `JAM SCANNER SIGNAL` |
| 34 | IFSCANNED | `IF TANK IS BEING SCANNED THEN` |
| 35 | LAUNCH | `LAUNCH REMOTE SCANNER` |
| 36 | DETECTTANKDIR | `DETECT OBSTRUCTION AT TANK DIRECTION` |
| 37 | DETECTSCANDIR | `DETECT OBSTRUCTION AT SCANNER DIRECTION` |
| 38 | ALIGNTANK | `ALIGN TANK WITH SCANNER` |
| 39 | IFOBSTRUCTED | `IF MOVEMENT IS OBSTRUCTED THEN` |
| 40 | IFNOTOBSTRUCTED | `IF MOVEMENT IS NOT OBSTRUCTED THEN` |
| 41 | IFALIGNED | `IF TANK IS ALIGNED WITH SCANNER THEN` |
| 42 | IFNOTALIGNED | `IF TANK IS NOT ALIGNED WITH SCANNER THEN` |
| 43 | IFFACINGENEMY | `IF TANK IS FACING ENEMY TANK THEN` |
| 44 | IFNOTFACINGENEMY | `IF TANK IS NOT FACING ENEMY TANK THEN` |
| 45 | IFREMOTE | `IF REMOTE SCANNER IS AVAILABLE THEN` |
| 46 | IFNOREMOTE | `IF REMOTE SCANNER IS UNAVAILABLE THEN` |
| 47 | IFFACINGEHQ | `IF TANK IS FACING ENEMY HQ THEN` |
| 48 | IFNOTFACINGEHQ | `IF TANK IS NOT FACING ENEMY HQ THEN` |
| 49 | BRANCH | `BRANCH TO <label>` |
| 50 | DO | `DO <label>` |
| 51 | RESUME | `RESUME` |
| 52 | SET | `<var> = <value>` |
| 53 | FIREXY | `FIRE WEAPON AT <x> <y>` |
| 54 | SETADD | `<var> = <var> + <value>` |
| 55 | SETSUB | `<var> = <var> - <value>` |
| 56 | ROTXY | `ROTATE SCANNER TO <x> <y>` |
| 57 | ROTENEMY | `ROTATE SCANNER TO FACE ENEMY TANK` |
| 58 | SCANENEMY | `SCAN FOR ENEMY TANK` |
| 59 | IFENEMYFOUND | `IF ENEMY TANK WAS FOUND THEN` |
| 60 | IFNOENEMY | `IF ENEMY TANK WAS NOT FOUND THEN` |
| 61 | COMMOFF | `SWITCH COMMLINK OFF` |
| 62 | COPYDATA | `COPY COMMLINK DATA` |
| 63 | IFOBJFOUND | `IF CLOSEST OBJECT WAS FOUND THEN` |
| 64 | IFREL | `IF <var> <rel> <value> THEN` |
| 65 | IFEHQFOUND | `IF ENEMY HQ WAS FOUND THEN` |
| 66 | IFRELADD | `IF <var> <rel> <var> + <value> THEN` |
| 67 | IFRELSUB | `IF <var> <rel> <var> - <value> THEN` |
| 68 | IFNOEHQ | `IF ENEMY HQ WAS NOT FOUND THEN` |
| 69 | IFFACINGXY | `IF TANK FACING <x> <y> THEN` |
| 70 | IFNOOBJ | `IF CLOSEST OBJECT WAS NOT FOUND THEN` |
| 71 | IFENEMYNEAR | `IF ENEMY TANK IS WITHIN WEAPON RANGE THEN` |
| 72 | IFENEMYFAR | `IF ENEMY TANK IS BEYOND WEAPON RANGE THEN` |
| 73 | IFOBJNEAR | `IF CLOSEST OBJECT IS WITHIN WEAPON RANGE THEN` |
| 74 | IFOBJFAR | `IF CLOSEST OBJECT IS BEYOND WEAPON RANGE THEN` |
| 75 | IFKIT | `IF REPAIR KIT IS AVAILABLE THEN` |
| 76 | IFNOKIT | `IF REPAIR KIT IS UNAVAILABLE THEN` |
| 77 | RAISESHIELD | `RAISE SHIELD` |
| 78 | LOWERSHIELD | `LOWER SHIELD` |
| 79 | IFNOTFACINGXY | `IF TANK NOT FACING <x> <y> THEN` |
| 80 | ALIGNSCAN | `ALIGN SCANNER WITH TANK` |
| 81 | REPINTERNAL | `REPAIR INTERNAL` |
| 82 | REPARMOR | `REPAIR ARMOR` |
| 83 | REPTREADS | `REPAIR TREADS` |
| 84 | REPSCANNER | `REPAIR SCANNER` |
| 85 | REPWEAPON | `REPAIR WEAPON` |
| 86 | TRANSMIT | `TRANSMIT CODE <value> TO TEAM` |
| 87 | COMMON | `SWITCH COMMLINK ON` |
| 88 | COMMCLEAR | `CLEAR COMMLINK DATA` |
| 89 | GETDIST | `GET DISTANCE TO <x> <y>` |
| 90 | FIRETANKDIR | `FIRE WEAPON AT TANK DIRECTION` |
| 91 | FIRESCANDIR | `FIRE WEAPON AT SCANNER DIRECTION` |
| 92 | FIREOBSTR | `FIRE WEAPON AT OBSTRUCTION` |
| 93 | IFKEY | `IF LAST KEY PRESSED THEN` |
| 94 | IFKEYEQ | `IF LAST KEY PRESSED = <key> THEN` |
| 95 | IFOBJEHQ | `IF CLOSEST OBJECT IS ENEMY HQ THEN` |
| 96 | IFOBJALLYHQ | `IF CLOSEST OBJECT IS ALLY HQ THEN` |
| 97 | IFOBSTREHQ | `IF OBSTRUCTION IS ENEMY HQ THEN` |
| 98 | IFOBSTRALLYHQ | `IF OBSTRUCTION IS ALLY HQ THEN` |
| 99 | FIREEHQ | `FIRE WEAPON AT ENEMY HQ` |
| 100 | IFEHQNEAR | `IF ENEMY HQ IS WITHIN WEAPON RANGE THEN` |
| 101 | IFEHQFAR | `IF ENEMY HQ IS BEYOND WEAPON RANGE THEN` |
| 102 | IFALLYACTIVE | `IF ALLY TANK <n> IS ACTIVE THEN` |
| 103 | IFALLYINACTIVE | `IF ALLY TANK <n> IS INACTIVE THEN` |
| 104 | GETRANDOM | `GET RANDOM` |
| 105 | GETRANDOMTO | `GET RANDOM TO <value>` |
| 106 | BEEP | `BEEP` |
| 107 | BREAK | `BREAK` |

Only 107 are reachable from source: opcode 0 has no `SY_PCODE` record in
`SYNTAX.DAT` and enters a program only as the four appended zero bytes.

## Errors

The texts are `ERRORS.BTX`, 24 entries, loaded into text group 8 for the
duration of the screen. `\` in a message is a line break.

| # | Constant | Text |
|---:|---|---|
| 0 | `ER_DUPLABEL` | `Duplicate Label Found: %s` |
| 1 | `ER_MAXLABELS` | `Fatal Error:  Maximum Number of Labels Exceeded.` |
| 2 | `ER_UNKNOWN` | `Unknown Command: %s in:\%s` |
| 3 | `ER_MAXVARS` | `User Variables Exceeded.` |
| 4 | `ER_NOCOMPUTE` | `%s does not compute in the line:\%s` |
| 5 | `ER_TOOLARGE` | `Memory overflow.  Program too large.` |
| 6 | `ER_BADLINE` | `The following line does not compute:\%s` |
| 7 | `ER_NOVALUE` | `A value is missing in the following line:\%s` |
| 8 | `ER_BADVALUE` | `Illegal value used in the following line:\%s` |
| 9 | `ER_RANGE` | `Value used is out of range in following line:\%s` |
| 10 | `ER_UNDEFINED` | `The label %s is referenced but not defined.` |
| 11 | `ER_BADLABEL` | `The following line is an illegal label:\%s` |
| 12 | `ER_LONGLABEL` | `The following label is too long: %s` |
| 13 | `ER_NOCAPSULE` | `The following capsule was not found: %s.` |
| 14 | `ER_NESTED` | `If you include a capsule, that capsule cannot include another.` |
| 15/16 | `ER_NOAI` | `Your tank must be given intelligence before it can be verified/authorized.` |
| 17 | `ER_NOCHASSIS` | `You are missing one or more items from your tank's chassis. …` |
| 18/19 | `ER_DONE` | `VERIFICATION COMPLETED` / `AUTHORIZATION COMPLETED` |
| 20 | `ER_BUDGET` | `The cost of your tank's chassis exceeds your available budget. …` |
| 21 | `ER_MALFUNC` | `Malfunction in %s` (the simulator's, not the compiler's) |
| 22/23 | `ER_CANCEL` | `Press any key to cancel verification/authorization!` |

Two of them are unreachable: nothing ever reports `ER_BADVALUE`, and
`ER_MAXLABELS` is never reported either — `plabeladd()` returns −1 when
the 113th name is added and no caller tests for it.

`preserr(code, quiet, str)` (`prserr.c`) does not report to the editor. It
prints the message into the authorize screen's text pane and, unless
`quiet`, relabels the screen's two buttons **ECM → "Continue"** and
**Design → "Cancel"** and waits:

- **Cancel** clears `pcontfl` and `prsok`: the parse stops there and the
  screen prints `ER_CANCEL + save`.
- **Continue** sets `prswarn`: parsing goes on, but `parsprg()` returns
  `prsok && prswarn == 0`, so the design is not authorized and the screen
  returns to the editor.

A `quiet` error — `ER_MAXVARS` and `ER_NESTED` — kills the parse with no
dialog at all.

`preserr` is declared with three parameters and called with four at four
sites; the fourth argument is ignored. That is legal K&R C and is the
original's shape.

## Output files

### `.TNK`, by `wrttnk` (`prserr.c`)

A 128-byte header, zeroed, then the program:

| Offset | Size | Content |
|---|---|---|
| 0 | 2 | never written; the reader forces them to zero before checksumming |
| 2 | 5 | `cybdsgn.cybpart[]`, the five chassis choices |
| 7 | 9 | `cybdsgn.cybspcl[]`, the nine special-item flags |
| 16 | 2 | the whole file's length, including the header — **little-endian** |
| 18 | 1 | the checksum byte, `-cksum` |
| 19 | 1 | version, always 1 |
| 20 | 108 | zero |
| 128 | … | the program, including the four zero bytes |

The checksum is over all 128 header bytes (with byte 18 still zero) plus
every program byte, negated, so the whole file sums to 0 mod 256.

### `.SYM`, by `wrtsym.c`

| Part | Content |
|---|---|
| byte 0 | the **user-variable** count (the C's `numlbl`) |
| byte 1 | the **label** count (the C's `numvar`) |
| next | `count + 1` big-endian words: the labels' p-code offsets in ascending order, closed by the program length |
| next | one 14-byte name per user variable, in slot order |
| next | one 14-byte name per label, in offset order |

If no label sits at offset 0, a synthetic `"START"` entry is added for it.
A variable slot with no owner is a fault: `Error("User var not found
%d/%d")`.

## The Construction Panel

The panel is the point-and-click way to write a statement, driven by
`BUTTONS.DAT` (2048 bytes: 226 four-byte index entries `{code, offset}`,
then the records' text from offset 904).

It does **not** feed the parser. It assembles a statement as *text* and
inserts it into the editor buffer; the parser sees it later, like anything
else the player typed. The two share only `cmdtab[]` and the `SY_*` byte
alphabet.

- `ButInit()` (`butinit.c`) reads `NEW_SYN.DAT` into `fldmap` and
  `BUTTONS.DAT` 1024 bytes behind it.
- A press folds a value into `butword` (`butadd.c`), which carries four
  4-bit fields — the menu path — filled in order, plus a two-bit field
  counter. `butback.c` masks the last field off again.
- `butpick.c` maps `butword` to a record: an exact code match inside the
  `BW_ADDLO`…`BW_ADDHI` window, a bucket match on `butword & ~3`
  everywhere else.
- `butnext.c` reads the record's two header bytes into `syntype` and
  `synarg` and acts on the type: `BT_VARLIST` (60) is a variable page,
  `BT_TEMPLATE` (70) previews `NEW_SYN.DAT` statement `synarg`, `BT_CMD`
  (252) commits it, and anything else is a panel of `syntype` rows by
  `synarg` columns whose labels follow in the record.
- `butgetwd.c` renders one button's label and `butmaxl.c` measures the
  widest for the layout in `butpanl.c`; an empty label is how the callers
  find the end of a run. `butcatwd.c` is the funnel they all go through,
  appending a `cmdtab` word, a digit, or the pending operand `butnum`.
- `ButEnter(cmd)` (`butenter.c`) renders `NEW_SYN.DAT` entry `cmd` into a
  line of text, appends `"\n\t"`, saves an undo checkpoint and calls
  `EdInsStr`. This is the only place the panel writes to the program.

The Edit menu's "Expanded Text" decides whether the optional words
(`SY_OPTIONAL`) are written out.

## Listing p-code back

`shwcode(pc)` (`shwcode.c`) prints the statement at a p-code address into
the test run's text pane. The opcode byte indexes `NEW_SYN.DAT`, whose
token run is the format: a plain word prints its `cmdtab` spelling, an
argument byte prints a number or a name, `SY_COND` prints the operator's
word through `relword[]`, and `THEN` prints `THEN DO` or `THEN BRANCH TO`
from bit 15 of the target and then falls through into the label case,
which masks the offset to 14 bits and looks the name up as
`symtab[(pcvar(offset) + numlbl) * 14]`.

## What the C does not determine

- The purpose of `.TNK` header bytes 0–1. Both the writer and the reader
  zero them; nothing says what they were for.
- How `SYNTAX.DAT`, `NEW_SYN.DAT` and `BUTTONS.DAT` were generated. No
  generator is in the binary; they are read-only data.
- The meaning of syntax byte 0xAE, which `pisarg()` accepts and `parg()`
  has no case for. It does not occur in the shipped file.
- Whether `ER_BADVALUE` and `ER_MAXLABELS` were ever reachable.
