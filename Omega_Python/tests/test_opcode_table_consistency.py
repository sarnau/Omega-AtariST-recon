"""Regression test: OPCODE_TABLE must match NEW_SYN.DAT operand counts.

A previous version of this codebase shipped a dispatch table whose
opcode-to-handler mapping was derived from an early Ghidra pass and did
not match NEW_SYN.DAT. The VM happened to work for tanks whose p-code
used only the handful of opcodes that lined up by accident, but hit
"Invalid opcode" errors on anything else (PANDA, MIRAGE).

This test protects against that by:

1. Parsing NEW_SYN.DAT to compute the canonical operand byte count for
   every opcode (0x00–0x6B).
2. Exercising each handler in OPCODE_TABLE on a controlled TankState +
   SimState with a well-known p-code buffer, and checking that
   ``tank.pc`` advanced by the expected number of bytes.
3. Walking every campaign .TN file through the VM for a fixed number
   of ticks and asserting no "Invalid opcode" output.
"""

import io
import os
import random
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import (  # noqa: E402
    load_battlefield, load_newsyn, load_tank,
)
from omega_sim.sim.opcodes import OPCODE_TABLE  # noqa: E402
from omega_sim.sim.sim_state import SimState  # noqa: E402
from omega_sim.sim.tank import TankState  # noqa: E402
from omega_sim.sim.vm import run_one_tick  # noqa: E402


DISK = os.path.join(_REPO, 'disk')


# Tokens in a NEW_SYN.DAT opcode description that consume p-code bytes.
_ONE_BYTE_TOKENS = {0xAC, 0xAD, 0xB0, 0xB1, 0xB2, 0xB3, 0xB4}


def _operand_bytes(desc):
    """Count p-code bytes consumed by an opcode description."""
    n = 0
    for t in desc:
        if t in _ONE_BYTE_TOKENS:
            n += 1
        elif t == 0xAF:  # LABEL -> 2 bytes
            n += 2
        elif t == 0x98:  # THEN -> implicit LABEL follows -> 2 bytes
            n += 2
    return n


class _TrackedPcode:
    """Wrapper around a bytes buffer that records the highest index read.

    Used to verify each handler consumes exactly the canonical number
    of p-code bytes regardless of whether it then jumps. ``read_byte``
    only ever calls ``pcode[pc]`` so ``max_read`` is the number of
    bytes consumed from the start of the buffer.
    """

    def __init__(self, data):
        self._data = data
        self.max_read = 0

    def __getitem__(self, idx):
        if isinstance(idx, int):
            if idx + 1 > self.max_read:
                self.max_read = idx + 1
            return self._data[idx]
        return self._data[idx]

    def __len__(self):
        return len(self._data)


# The four IFs whose C handler never calls simthen() and so never reads
# its THEN label (simthen.c hasfuel/nofuel, ifops.c wpnok, ifnot.c
# nwpnok): the label bytes are run as code next.
_NO_LABEL_READ = {0x10, 0x11, 0x1F, 0x20}


class CanonicalOperandCountTest(unittest.TestCase):
    """Every handler must consume the expected number of p-code bytes."""

    @classmethod
    def setUpClass(cls):
        cls.opcodes = load_newsyn(os.path.join(DISK, 'NEW_SYN.DAT'))
        cls.operand_counts = [_operand_bytes(d) for d in cls.opcodes]
        grid = load_battlefield(os.path.join(DISK, 'AUSTIN.FL'))
        random.seed(0)
        cls.state = SimState(
            grid,
            [load_tank(os.path.join(DISK, 'OGRE.TN')),
             load_tank(os.path.join(DISK, 'EIDOLON.TN'))],
        )
        cls.fixture_tank = cls.state.tanks[0]

    def _run_opcode(self, opcode, operand_bytes):
        """Invoke ``opcode``'s handler on a controlled buffer.

        Returns ``tracked.max_read`` — the highest byte index the
        handler touched. Expected value: ``1 + operand_bytes``.
        """
        tank = self.fixture_tank
        # Pad generously so even a buggy handler reading too many bytes
        # still has data to read instead of wrapping around.
        tracked = _TrackedPcode(bytes([opcode] + [0x00] * (operand_bytes + 16)))
        tank.pcode = tracked
        tank.pc = 0
        tank.call_stack = []
        tank.needed_cycles = 0

        from omega_sim.sim.opcodes._helpers import read_byte
        op = read_byte(tank)
        self.assertEqual(op, opcode)
        OPCODE_TABLE[op](self.state, tank)
        return tracked.max_read

    def test_all_handlers_consume_canonical_bytes(self):
        _old_stdout = sys.stdout
        sys.stdout = io.StringIO()
        try:
            for opcode in range(0x6C):
                with self.subTest(opcode=f'0x{opcode:02x}'):
                    expected = self.operand_counts[opcode]
                    handler = OPCODE_TABLE[opcode]
                    if opcode in _NO_LABEL_READ:
                        self.assertEqual(expected, 2)
                        self.assertEqual(self._run_opcode(opcode, expected), 1)
                        continue
                    if handler.__name__ == 'op_nop':
                        # Unmapped slots must be empty in NEW_SYN as well.
                        self.assertEqual(
                            expected, 0,
                            f'opcode 0x{opcode:02x} is unmapped (op_nop) '
                            f'but NEW_SYN says it consumes {expected} bytes',
                        )
                        continue

                    max_read = self._run_opcode(opcode, expected)
                    self.assertEqual(
                        max_read, 1 + expected,
                        f'opcode 0x{opcode:02x} handler {handler.__name__} '
                        f'read {max_read} bytes (expected {1 + expected} = '
                        f'1 opcode + {expected} operands)',
                    )
        finally:
            sys.stdout = _old_stdout


class CampaignTankNoInvalidOpcodeTest(unittest.TestCase):
    """Every campaign tank must run for 300 ticks without VM errors."""

    TANKS = ['BUSTER', 'DINKY', 'DUCKY', 'EIDOLON',
             'INTREPID', 'MIRAGE', 'OGRE', 'PANDA']

    def test_all_pairs_no_invalid_opcode(self):
        grid = load_battlefield(os.path.join(DISK, 'AUSTIN.FL'))
        pairs = [(a, b) for i, a in enumerate(self.TANKS)
                 for b in self.TANKS[i + 1:]]
        for name_a, name_b in pairs:
            with self.subTest(pair=f'{name_a} vs {name_b}'):
                random.seed(42)
                cap = io.StringIO()
                _old = sys.stdout
                sys.stdout = cap
                try:
                    state = SimState(
                        grid,
                        [load_tank(os.path.join(DISK, name_a + '.TN')),
                         load_tank(os.path.join(DISK, name_b + '.TN'))],
                    )
                    for _ in range(300):
                        run_one_tick(state)
                finally:
                    sys.stdout = _old
                out = cap.getvalue()
                self.assertNotIn('Invalid opcode', out,
                                 f'{name_a} vs {name_b} had VM errors:\n{out}')
                self.assertNotIn('VM error', out,
                                 f'{name_a} vs {name_b} had VM errors:\n{out}')


if __name__ == '__main__':
    unittest.main()
