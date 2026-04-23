"""Live per-tank P-code execution trace for the renderer overlays.

The SDL2 and web renderers both support a "show code" toggle that
displays the CCL opcodes a tank is executing in real time. This module
provides the data layer that drives that overlay: a small ring buffer
per tank, fed by a ``state.trace_hook`` callback.

Design constraints:

* **Cheap when disabled** -- the VM dispatch loop only calls the hook
  when ``state.trace_hook is not None``, so battles without ``--show-code``
  pay zero cost.
* **Bounded memory** -- each tank keeps at most ``max_lines`` entries
  (default 16, which fits comfortably in the panel's vertical budget).
  Long battles won't balloon RAM the way the full ``VmTracer`` would.
* **Decode once** -- the ``PcodeDisassembler`` is re-used across all
  dispatches so the NEW_SYN.DAT walk table doesn't get rebuilt per
  opcode.

Typical usage::

    trace = LiveCodeTrace(game_data.newsyn, max_lines=15)
    state.trace_hook = trace.hook      # install into VM
    # ... later, in the renderer ...
    for tick, pc, text in trace.get_lines(tank.name):
        draw_text(f'{pc:04x}: {text}', ...)
"""

from collections import deque
from typing import Deque, Dict, List, Tuple

from omega_sim.tools.disasm import IllegalOpcodeError, PcodeDisassembler


# (tick_count, pc_before, disassembled_text)
TraceEntry = Tuple[int, int, str]


class LiveCodeTrace:
    """Per-tank ring-buffered execution trace.

    Attach via ``state.trace_hook = trace.hook``. The VM calls
    ``hook(state, tank, pc_before, opcode)`` once per opcode dispatch,
    and we record the decoded line into a deque keyed by the tank's
    name.

    Parameters
    ----------
    newsyn:
        ``GameData.newsyn`` -- the 108 opcode description byte blobs
        used by the disassembler to decode each instruction.
    max_lines:
        Maximum entries kept per tank. Older entries are dropped when
        the buffer is full. Default 16.
    """

    def __init__(self, newsyn, *, max_lines: int = 16):
        if newsyn is None:
            raise ValueError(
                'LiveCodeTrace needs a loaded NEW_SYN.DAT '
                '(GameData.newsyn). Run without --show-code if the '
                'disk image does not include it.'
            )
        self._disasm = PcodeDisassembler(newsyn)
        self._max_lines = max_lines
        self._buffers: Dict[str, Deque[TraceEntry]] = {}

    def hook(self, state, tank, pc_before: int, opcode: int) -> None:
        """VM dispatch hook. Matches the signature in ``vm.py``.

        Called BEFORE the opcode handler runs, so ``pc_before`` is the
        byte offset of the opcode (with ``tank.pc`` already advanced
        past it by ``read_byte``). The disassembler re-decodes starting
        from ``pc_before`` to emit the exact instruction about to run.
        """
        try:
            _, line = self._disasm.disassemble(
                tank.pcode, pc_before, show_label=False,
            )
            text = line.strip()
        except IllegalOpcodeError:
            text = f'; ILLEGAL 0x{opcode:02x}'
        except IndexError:
            text = f'; short read at pc={pc_before}'

        buf = self._buffers.get(tank.name)
        if buf is None:
            buf = deque(maxlen=self._max_lines)
            self._buffers[tank.name] = buf
        buf.append((state.tick_count, pc_before, text))

    def get_lines(self, tank_name: str) -> List[TraceEntry]:
        """Return a snapshot list of the most recent entries for a tank.

        Returns an empty list if the tank hasn't executed any opcodes
        yet (or isn't being traced). Callers can safely iterate the
        result without worrying about concurrent mutation by the VM --
        a fresh list is built each call.
        """
        buf = self._buffers.get(tank_name)
        if buf is None:
            return []
        return list(buf)

    def clear(self, tank_name: str = None) -> None:
        """Drop buffered entries.

        Pass a tank name to clear that tank only, or no argument to
        reset every buffer. Useful when a new battle starts and the
        previous battle's trace would otherwise linger.
        """
        if tank_name is None:
            self._buffers.clear()
        else:
            self._buffers.pop(tank_name, None)
