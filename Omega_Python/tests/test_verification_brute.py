"""A short seeded run of verification/brute4.py, as a test.

``verification/cfull.py`` is a second, independent model of the
interpreter written straight from the byte-identical C in
``recon/omega/``; ``brute4.py`` pushes random legal battles through
both it and ``omega_sim`` and compares every register of every tank,
the wait, the call stack, the program counter, ``stalltm``, the live
counts, the roll of the dead, the key, the map and the game RNG's seed.

The full sweep is a command (see verification/README.md); this test is
the small seeded slice that runs in a couple of seconds, so a change
to a handler that moves either side apart is caught by ``pytest``.
"""

import os
import sys
import unittest

_VERIFY = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                       'verification')
if _VERIFY not in sys.path:
    sys.path.insert(0, _VERIFY)

import brute4                                            # noqa: E402
import cfull                                             # noqa: E402


def _report(stats, bad):
    lines = []
    for op, cases in sorted(bad.items(), key=lambda kv: str(kv[0])):
        lines.append(f'op {op}: {stats[op, "BAD"]} of '
                     f'{stats[op, "BAD"] + stats[op, "ok"]}  {cases[0]}')
    return '\n'.join(lines)


class BruteForceAgainstTheC(unittest.TestCase):
    """Every opcode handler, the mover, simkill() and fldok()."""

    TRIALS = 1200
    SEED = 20250923

    def test_every_handler_matches_the_c(self):
        stats, bad = brute4.run(self.TRIALS, self.SEED)
        ok = sum(v for k, v in stats.items() if k[-1] == 'ok')
        self.assertFalse(bad, _report(stats, bad))
        # Nearly every trial should reach a handler; a few are skipped
        # when the C itself would call Error() (a stray FM_TANK bit
        # with no tank under it).
        self.assertGreater(ok, self.TRIALS * 0.9)

    def test_the_steps_that_are_not_opcodes(self):
        stats, bad = brute4.run(600, self.SEED + 1, cfull.PSEUDO)
        self.assertFalse(bad, _report(stats, bad))

    def test_every_opcode_is_modelled(self):
        from omega_sim.sim.opcodes.table import OPCODE_TABLE
        self.assertEqual(cfull.OPS, list(range(len(OPCODE_TABLE))))


if __name__ == '__main__':
    unittest.main()
