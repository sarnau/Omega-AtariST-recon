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
  keeps the rewritten source visually lightweight.
* **The output is itself compilable CCL.** Feed the formatter's
  string back through ``CCLCompiler`` and the resulting p-code will
  match the original byte-for-byte. This is the property the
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

from omega_sim.tools.disasm import PcodeDisassembler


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
        Raw bytecode, as returned by ``load_tank(...).pcode`` or
        ``CCLCompiler.compile(...)``.
    disasm:
        A ready-to-use ``PcodeDisassembler`` (the caller supplies
        it so we don't have to re-load NEW_SYN.DAT on every call).
    entry_label:
        Name for the offset-0 label. Defaults to ``ENTRY``.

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
    """
    entries: List[Tuple[int, str]] = list(disasm.disassemble_all(pcode))

    # --- pass 1: which offsets does anyone actually branch to? ----------
    referenced: set = set()
    for _off, line in entries:
        stmt = line.split(':', 1)[1] if ':' in line else line
        for ref in _LABEL_REF_RE.findall(stmt):
            # ``L####`` tokens are hex offsets — normalize back to
            # int so we can compare against the statement offsets.
            referenced.add(int(ref[1:], 16))

    # Offset 0 is *always* a label in the pretty output, even if
    # nothing branches to it: the compiler needs a column-0
    # identifier before it'll accept the source as a standalone
    # program, and "this is where execution starts" is a useful
    # visual anchor for human readers.
    referenced.add(0)

    # --- renaming: walk the program top-down and assign labels ----------
    #
    # The order matters: we want the first target below offset 0
    # to become ``L1``, the next ``L2``, etc. Walking ``entries``
    # (which is already in offset order) and skipping offset 0
    # gives us exactly that sequence.
    rename: dict = {0: entry_label}
    counter = 1
    for off, _line in entries:
        if off == 0:
            continue
        if off in referenced and off not in rename:
            rename[off] = f'L{counter}'
            counter += 1

    def _rewrite_refs(stmt: str) -> str:
        """Swap every ``L####`` token for its renamed form.

        Tokens that point at an offset we DIDN'T mark as a label
        (shouldn't happen — the disasm only emits ``L####`` for
        branch targets — but guard it anyway) are left alone. That
        preserves round-trip semantics: a bogus reference stays a
        bogus reference and gets caught by the compiler.
        """
        def sub(m: re.Match) -> str:
            off = int(m.group(0)[1:], 16)
            return rename.get(off, m.group(0))
        return _LABEL_REF_RE.sub(sub, stmt)

    # --- pass 2: emit ---------------------------------------------------
    out: List[str] = []
    for off, line in entries:
        if off in rename:
            # Blank line before each label for readability, except
            # the very first one (no awkward leading newline).
            if out:
                out.append('')
            out.append(rename[off])
        stmt = line.split(':', 1)[1] if ':' in line else line
        out.append(_rewrite_refs(stmt.rstrip()))

    return '\n'.join(out) + '\n'
