"""Tests for the .SIM simulation configuration reader."""

import os
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import SimConfig, load_sim  # noqa: E402


SIM_PATH = os.path.join(_REPO, 'disk', 'USER', 'ORIENTAT.SIM')


class SimReaderTest(unittest.TestCase):

    def test_orientation_sim_loads(self):
        self.assertTrue(os.path.isfile(SIM_PATH), f'missing fixture: {SIM_PATH}')
        sim = load_sim(SIM_PATH)
        self.assertIsInstance(sim, SimConfig)
        # Structural sanity checks
        self.assertTrue(1 <= sim.number_of_tanks <= 15, sim.number_of_tanks)
        self.assertGreaterEqual(sim.number_of_battles, 0)
        self.assertEqual(len(sim.tank_names), 15)
        self.assertEqual(len(sim.tank_teams), 15)
        self.assertEqual(len(sim.tank_rankings), 15)
        for row in sim.tank_rankings:
            self.assertEqual(len(row), 7)
        # Battlefield must be a non-empty printable string
        self.assertTrue(sim.battlefield_name)
        self.assertTrue(all(32 <= ord(c) < 127 for c in sim.battlefield_name),
                        f'battlefield_name not printable: {sim.battlefield_name!r}')
        # Each tank-team byte: low nibble (team) ∈ {0,1,2}
        for team, _order in sim.tank_teams:
            self.assertIn(team, (0, 1, 2))
        # Active tanks should match the number_of_tanks count
        self.assertEqual(len(sim.active_tank_names()), sim.number_of_tanks)

    def test_wrong_size_rejected(self):
        import tempfile
        with tempfile.NamedTemporaryFile(suffix='.SIM', delete=False) as f:
            f.write(b'\x00' * 100)
            path = f.name
        try:
            with self.assertRaises(ValueError):
                load_sim(path)
        finally:
            os.unlink(path)


if __name__ == '__main__':
    unittest.main()
