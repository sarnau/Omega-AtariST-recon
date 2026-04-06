"""Opcode handlers for the OMEGA CCL p-code virtual machine.

Split into one module per opcode group. The dispatch table is built in
``table.py`` from the handlers defined in the sibling modules.

Public surface:
    OPCODE_TABLE  -- 108-slot list[callable(state, tank)]
"""

from omega_sim.sim.opcodes.table import OPCODE_TABLE

__all__ = ['OPCODE_TABLE']
