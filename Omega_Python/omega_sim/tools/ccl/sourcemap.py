"""Loader and lookup for ``.MAP`` sidecar source-maps.

A ``.MAP`` sidecar is the plain-text table ``ccl_compile_cli``
writes next to a ``.TN`` file when invoked with ``--emit-map``.
Each entry pairs a p-code offset with the 1-based source line of
the CCL statement that emitted those bytes, and the file's header
preserves the absolute path to the ``.CCL`` source so downstream
tools can fetch the line text without having to pass the source
path around separately.

Typical usage::

    sm = SourceMap.load('disk/USER/MYTANK.MAP')
    line_no, text = sm.lookup(pc_offset)
    print(f'{line_no}: {text}')

Design notes:

* The lookup is a right-biased ``bisect_right`` on a sorted offset
  list — at runtime a live ``tank.pc`` value can fall anywhere
  inside a multi-byte statement (opcode, operand(s), label
  placeholder), so we return the *last* entry whose offset is
  ``<= pc``. That's the statement currently executing.
* Source line text is loaded eagerly so ``lookup`` never touches
  the filesystem. The ``.CCL`` files in practice are < 2 KB each,
  so the whole text fits in a ``List[str]`` without fuss.
* If the ``.CCL`` source is missing at load time we still return a
  usable ``SourceMap`` — ``lookup`` will yield the line number but
  an empty text string. This matters because the sidecar is
  portable: a user might ship ``.TN`` + ``.MAP`` to another machine
  without the original source tree.
"""

import bisect
import os
from dataclasses import dataclass, field
from typing import Dict, List, Optional, Tuple


@dataclass
class SourceMap:
    """One loaded ``.MAP`` sidecar plus its backing ``.CCL`` source.

    Attributes
    ----------
    source_path:
        Absolute path to the ``.CCL`` file the ``.MAP`` refers to,
        as recorded in the ``# source:`` header line.
    entries:
        Sorted list of ``(pcode_offset, source_line)`` tuples, one
        per statement the compiler emitted.
    source_lines:
        ``{line_number: raw_text}`` for every line in the ``.CCL``
        file (1-based keys). Empty if the ``.CCL`` file was not
        found at load time.
    """

    source_path: str
    entries: List[Tuple[int, int]] = field(default_factory=list)
    source_lines: Dict[int, str] = field(default_factory=dict)

    # Internal: parallel list of just offsets, for bisect.
    _offsets: List[int] = field(default_factory=list, repr=False)

    @classmethod
    def load(cls, map_path: str) -> 'SourceMap':
        """Load a ``.MAP`` sidecar and, if present, its ``.CCL`` source."""
        source_path = ''
        entries: List[Tuple[int, int]] = []
        with open(map_path, 'r') as fh:
            for raw in fh:
                line = raw.rstrip('\n')
                if not line:
                    continue
                if line.startswith('#'):
                    # Only the ``# source:`` header is meaningful for
                    # now, but other comments are silently tolerated
                    # so the format stays extensible.
                    if line.startswith('# source:'):
                        source_path = line[len('# source:'):].strip()
                    continue
                parts = line.split()
                if len(parts) != 2:
                    raise ValueError(
                        f'{map_path}: malformed entry {line!r}'
                    )
                off = int(parts[0], 16)
                lineno = int(parts[1])
                entries.append((off, lineno))

        entries.sort()
        offsets = [e[0] for e in entries]

        source_lines: Dict[int, str] = {}
        if source_path and os.path.isfile(source_path):
            with open(source_path, 'r') as fh:
                for i, raw in enumerate(fh, start=1):
                    # Strip only the trailing newline; keep inline
                    # indentation so traces visually align with the
                    # author's original source.
                    source_lines[i] = raw.rstrip('\n')

        return cls(
            source_path=source_path,
            entries=entries,
            source_lines=source_lines,
            _offsets=offsets,
        )

    def lookup(self, pc: int) -> Optional[Tuple[int, str]]:
        """Resolve a p-code offset to ``(source_line, source_text)``.

        Returns ``None`` if the pc falls before the first recorded
        statement (should never happen in well-formed output, but
        guarded so a malformed map can't crash a trace session).
        The text is an empty string when the ``.CCL`` source wasn't
        available at load time.
        """
        if not self._offsets:
            return None
        # bisect_right - 1 = largest index whose offset is <= pc.
        idx = bisect.bisect_right(self._offsets, pc) - 1
        if idx < 0:
            return None
        _, lineno = self.entries[idx]
        text = self.source_lines.get(lineno, '')
        return lineno, text
