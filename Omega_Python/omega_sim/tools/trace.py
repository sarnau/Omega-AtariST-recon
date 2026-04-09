"""VM step-tracer.

Hooks into the p-code dispatcher via ``state.trace_hook`` (set by
``_run_tank_step`` in ``omega_sim.sim.vm`` only when present) and
re-disassembles each instruction at the moment the VM is about to
execute it. The output stream is thus the exact sequence of CCL
opcodes the tank ran, in the order it ran them — invaluable for
diagnosing why a tank wandered off, got stuck, or failed to fire.

Normal runs pay zero cost: the hook is looked up via ``getattr``
with a default of ``None``, and the dispatcher only calls it when
a debugging tool has explicitly installed one.

Typical usage::

    tracer = VmTracer(game_data.newsyn, out=sys.stdout)
    state.trace_hook = tracer.hook
    run_headless_battle(state, max_ticks=200)
    # tracer.lines now holds every (tick, tank, pc, text) record.
"""

from typing import List, Optional, Set, TextIO, Tuple

from omega_sim.tools.disasm import IllegalOpcodeError, PcodeDisassembler


TraceLine = Tuple[int, str, int, str]  # (tick, tank_name, pc, disasm)


class VmTracer:
    """Collect and optionally stream a per-opcode execution trace.

    Parameters
    ----------
    newsyn:
        ``GameData.newsyn`` — the 108 opcode description byte blobs.
    tank_filter:
        Optional set of tank names. When supplied, only matching tanks
        have their instructions recorded; other tanks' dispatches are
        silently ignored. Useful for debugging one tank in a bigger
        battle without drowning in the other tanks' output.
    out:
        Optional text stream. If given, each trace line is printed
        live as it happens in addition to being appended to
        ``self.lines``. Pass ``sys.stdout`` for CLI use or ``None``
        for purely programmatic access.
    """

    def __init__(self, newsyn, *,
                 tank_filter: Optional[Set[str]] = None,
                 out: Optional[TextIO] = None):
        if newsyn is None:
            raise ValueError(
                'VmTracer needs a loaded NEW_SYN.DAT (GameData.newsyn)'
            )
        self._disasm = PcodeDisassembler(newsyn)
        self._filter = tank_filter
        self._out = out
        self.lines: List[TraceLine] = []

    def hook(self, state, tank, pc_before, opcode):
        """Dispatcher hook — matches the signature expected by vm.py.

        Called once per opcode dispatch, BEFORE the opcode handler
        runs. ``pc_before`` is the byte offset of the opcode (i.e.
        before ``read_byte`` advanced ``tank.pc``), so the
        disassembler re-decodes the exact instruction about to run.
        """
        if self._filter is not None and tank.name not in self._filter:
            return

        try:
            _, line = self._disasm.disassemble(
                tank.pcode, pc_before, show_label=False,
            )
            text = line.strip()
        except IllegalOpcodeError:
            text = f'; ILLEGAL 0x{opcode:02x}'
        except IndexError:
            text = f'; short read at pc={pc_before}'

        record: TraceLine = (state.tick_count, tank.name, pc_before, text)
        self.lines.append(record)
        if self._out is not None:
            print(
                f'T{record[0]:6d} {record[1]:<12} pc=0x{record[2]:04x}  '
                f'{record[3]}',
                file=self._out,
            )
