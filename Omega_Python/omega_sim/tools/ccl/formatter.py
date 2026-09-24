"""Pretty-print disassembled p-code as canonical CCL source.

The :class:`PcodeDisassembler` gives you bytes-accurate opcode text
but keeps every line prefixed with the raw offset label (``L0042:``),
because it has no idea which offsets are *actually* jump targets and
which are just mid-statement bytes the walker happened to pass
through. That's useful for debugging byte layout, but it's not what
you'd want to show a human who just asked "what does OGRE.TN do?".

This module post-processes the disassembler's output into the same
shape a CCL author would type:

* **Only branch targets become labels.** If nothing in the program
  references ``L0017`` as a jump target, it disappears from the
  output — the statement at that offset just sits tab-indented
  under the nearest prior label.
* **Labels get human-friendly names.** The entry point at offset 0
  is renamed to ``ENTRY``; the remaining referenced labels become
  ``L1``, ``L2``, ``L3`` … in the order the branch targets first
  appear walking the program top-down. That's the convention the
  shipped ``.CAP`` files use (``BL.SCAN``, ``BL.MOVE``, …) and
  keeps the rewritten source visually lightweight. Offset 0 gets its
  label only when something branches there, for the same reason every
  other offset does: a label the source does not need still costs one
  of the parser's 112 symbol-table slots (``plabela.c`` MAXLABELS), and
  a program written right up to that limit will not recompile if the
  listing invents a 113th symbol. ``moretanks/rafkiss5.tnk`` is such a
  program -- 93 branch targets and 19 user variables, exactly 112.
* **The output is itself compilable CCL** -- by this package's compiler
  and by the game, since the listing is the game's own (``shwcode.c``):
  a jump is ``THEN BRANCH TO``, a call ``THEN DO``. Compiling it gives
  the original bytes whenever the program's user variables are numbered
  in first-use order, which is how the game's compiler numbers them. This is the property the
  ``.TN`` corpus round-trip test was pinned on, and is why the
  formatter is cleanly separable from the disassembler — the
  compiler round-trip is what validates the rename rules.

The canonical use case is inspection: "I have DINKY.TN, I want to
read what it does without learning the binary encoding." The CLI
wrapper (``omega_sim.tools.ccl_format_cli``) prints the pretty
source to stdout so it pipes nicely into an editor or a diff.

Out of scope for this module:

* Variable renaming (``UserVar3`` → ``L.DIR``): the disassembler
  only knows slot indices, not what each variable is used for, and
  inferring mnemonics from context is a real static-analysis task.
  We keep the ``UserVarN`` names — they're valid CCL identifiers
  and the formatter's round-trip guarantee depends on not inventing
  new names the compiler might disagree about.
* Comment insertion: the original ``.TN`` bytes carry no comments.
  The output is deliberately terse so the absence of annotation is
  obvious and the user can add their own.
"""

import re
from typing import List, Tuple

from omega_sim.tools.disasm import IllegalOpcodeError, PcodeDisassembler


# Disasm output format is ``L####: \t<statement>`` — we split on the
# first colon to peel the label prefix off the statement text.
_LABEL_REF_RE = re.compile(r'\bL[0-9a-f]{4}\b')

# Default name for the entry-point label (offset 0). ``ENTRY`` is
# the convention the authoring examples under disk/USER/ use and
# matches the style the shipped CAP snippets lean on.
ENTRY_LABEL = 'ENTRY'


def format_pcode(pcode: bytes, disasm: PcodeDisassembler,
                 *, entry_label: str = ENTRY_LABEL) -> str:
    """Return a compilable CCL source string for ``pcode``.

    Parameters
    ----------
    pcode:
        The program without the game's 4 trailing zero bytes
        (``load_tank(...).code``, or ``CCLCompiler.compile(...)``).
    disasm:
        A ready-to-use ``PcodeDisassembler`` (the caller supplies
        it so we don't have to re-load NEW_SYN.DAT on every call).
    entry_label:
        Name for the offset-0 label, emitted when the program branches
        to offset 0. Defaults to ``ENTRY``.

    Two passes over the disassembly:

    1. *Reference gathering.* Walk every statement, strip the
       ``L####:`` prefix, and collect every ``L####`` token the
       statement references. That's the full set of offsets that
       need a label definition in the output.
    2. *Rename + emit.* Map each referenced offset to a friendly
       name (offset 0 → ``entry_label``, others → ``L1``, ``L2``
       … in walking order), then stream the disassembly a second
       time, emitting a column-0 label line whenever the current
       offset is in the referenced set and an indented statement
       line with every ``L####`` token substituted for its new
       name.

    Offset 0 is not special-cased into the referenced set: a program
    nothing branches back to starts with an unlabelled statement, the
    way the game's own designs do (CONTROLL.DSN's MAIN is at offset 1).
    """
    entries: List[Tuple[int, str]] = []
    stopped = None
    offset = 0
    while offset < len(pcode):
        try:
            nxt, line = disasm.disassemble(pcode, offset, show_label=True)
        except (IndexError, IllegalOpcodeError) as exc:
            # A statement cut off by the end of the program, or a byte
            # that is no opcode: the rest cannot be listed.
            stopped = (offset, exc)
            break
        entries.append((offset, line))
        offset = nxt

    # --- pass 1: which offsets does anyone actually branch to? ----------
    referenced: set = set()
    for _off, line in entries:
        stmt = line.split(': ', 1)[1] if ': ' in line else line
        for ref in _LABEL_REF_RE.findall(stmt):
            referenced.add(int(ref[1:], 16))

    # --- renaming: walk the program top-down and assign labels ----------
    # A target at the very end of the program (the game's 4-byte pad
    # starts there) gets a label line after the last statement.
    starts = [off for off, _line in entries]
    targets = starts + [len(pcode)]
    rename: dict = {0: entry_label} if 0 in referenced else {}
    counter = 1
    for off in targets:
        if off == 0:
            continue
        if off in referenced and off not in rename:
            rename[off] = f'L{counter}'
            counter += 1

    def _rewrite_refs(stmt: str) -> str:
        """Swap every ``L####`` token for its renamed form.

        A reference to an offset that is not the start of a statement
        cannot be written as CCL; it is left as ``L####`` so the compiler
        reports it as an undefined label.
        """
        def sub(m: re.Match) -> str:
            off = int(m.group(0)[1:], 16)
            return rename.get(off, m.group(0))
        return _LABEL_REF_RE.sub(sub, stmt)

    # --- pass 2: emit ---------------------------------------------------
    out: List[str] = []
    for off, line in entries:
        if off in rename:
            if out:
                out.append('')
            out.append(rename[off])
        # ``L0012: \tSTATEMENT`` -> ``\tSTATEMENT``
        stmt = line.split(': ', 1)[1] if ': ' in line else line
        out.append(_rewrite_refs(stmt.rstrip()))
    if len(pcode) in rename and len(pcode) != 0:
        out.append('')
        out.append(rename[len(pcode)])
    if stopped is not None:
        off, exc = stopped
        kind = ('truncated statement' if isinstance(exc, IndexError)
                else 'illegal opcode')
        out.append(f'* {kind} at offset {off}: '
                   f'{bytes(pcode[off:off + 8]).hex(" ")}')

    return '\n'.join(out) + '\n'
