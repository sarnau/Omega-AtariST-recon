"""Tests for the .SIM simulation configuration reader."""

import os
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import (  # noqa: E402
    SimConfig, load_sim, mask_sim_places, parse_sim, prepare_sim_for_save,
    save_sim, sim_bytes,
)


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

    def test_image_round_trips_byte_for_byte(self):
        with open(SIM_PATH, 'rb') as fh:
            data = fh.read()
        self.assertEqual(sim_bytes(load_sim(SIM_PATH)), data)

    def test_layout(self):
        # commons.h struct simcpu: numtank, pad, numbatl, pad, names,
        # teams (team | place << 4), fldname, strty[2], strtx[2], tkranks.
        data = bytearray(272)
        data[0] = 3
        data[2] = 200          # numbatl is an unsigned byte
        data[4:9] = b'ALPHA'
        data[139] = 0x21       # team 1, place 2
        data[140] = 0x02       # team 2, place 0
        data[154:160] = b'AUSTIN'
        data[163:167] = bytes([10, 50, 12, 52])
        data[167 + 7 + 6] = 9  # tank 1, column 6
        sim = parse_sim(bytes(data))
        self.assertEqual(sim.number_of_tanks, 3)
        self.assertEqual(sim.number_of_battles, 200)
        self.assertEqual(sim.tank_teams[0], (1, 2))
        self.assertEqual(sim.team_of(0), 1)
        self.assertEqual(sim.place_of(0), 2)
        self.assertEqual(sim.team_of(1), 2)
        self.assertEqual(sim.start_rows, [10, 50])
        self.assertEqual(sim.start_cols, [12, 52])
        self.assertEqual(sim.hq_square(1), (10, 12))
        self.assertEqual(sim.hq_square(2), (50, 52))
        self.assertEqual(sim.tank_rankings[1][6], 9)
        self.assertEqual(sim_bytes(sim), bytes(data))

    def test_no_hq_when_row_is_zero(self):
        # simstrt.c places TR_HQ only for a non-zero strty
        sim = parse_sim(bytes(272))
        self.assertIsNone(sim.hq_square(1))

    def test_editor_save_numbers_places(self):
        # loadsim.c masks the places, savesim.c numbers each team 1, 2, ...
        # and clears the rankings and numbatl.
        data = bytearray(272)
        data[0] = 5
        data[2] = 4
        data[139:144] = bytes([0x31, 0x02, 0x01, 0x00, 0x12])
        data[167] = 5
        sim = mask_sim_places(parse_sim(bytes(data)))
        self.assertEqual([t for t in sim.tank_teams[:5]],
                         [(1, 0), (2, 0), (1, 0), (0, 0), (2, 0)])
        prepare_sim_for_save(sim)
        self.assertEqual([sim.team_byte(i) for i in range(5)],
                         [0x11, 0x12, 0x21, 0x00, 0x22])
        self.assertEqual(sim.number_of_battles, 0)
        self.assertEqual(sim.tank_rankings[0][0], 0)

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
