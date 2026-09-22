"""Battle record + deterministic replay tests.

Covers ``omega_sim.tools.replay``:

* ``record_battle`` produces a populated ``BattleRecord`` whose
  outcome matches the actual ``run_headless_battle`` result
* ``save_record`` / ``load_record`` round-trip a record losslessly
* ``verify_replay`` returns success for an honest record
* ``verify_replay`` fails loudly when the RNG seed is tampered with
  (simulates "replay against a different config")
* ``verify_replay`` fails loudly when a tank's p-code hash doesn't
  match (simulates ".TN file changed on disk after record")
* ``load_record`` rejects unknown schema versions
* version 2's outcome fields — winners, placings, the stall draw, the
  HQ start squares and the rolled tank placement — are recorded, are
  each compared by ``verify_replay``, and each one fails the replay
  when tampered with
* a version-1 record still replays, with the checks it has no data
  for skipped and named in the verification's notes

These lock down the determinism contract: given identical
``(seed, battlefield, tanks, teams, max_ticks, start_squares)`` the
sim MUST produce a bit-identical ``BattleResult``. Any future change
to the VM that breaks this will fail here instead of silently
drifting campaign outcomes.
"""

import dataclasses
import json
import os
import sys
import tempfile
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.game_data import GameData  # noqa: E402
from omega_sim.tools.replay import (  # noqa: E402
    BattleRecord, RECORD_VERSION, hash_battlefield, hash_pcode, load_record,
    record_battle, save_record, verify_replay,
)


DISK = os.path.join(_REPO, 'disk')

# The fields version 1 of the format had. Everything else in
# ``BattleRecord`` arrived with version 2 and must be optional.
_V1_FIELDS = (
    'seed', 'battlefield', 'tank_names', 'teams', 'max_ticks',
    'tank_pcode_hashes', 'winner_team', 'ticks', 'timed_out', 'outcomes',
)
_V1_OUTCOME_KEYS = (
    'name', 'team', 'alive', 'fuel', 'armor_dmg', 'int_dmg', 'tread_dmg',
    'scan_dmg', 'weap_dmg',
)


def _as_v1_dict(record):
    """The version-1 JSON an old copy of this tool would have written."""
    data = {f: dataclasses.asdict(record)[f] for f in _V1_FIELDS}
    data['outcomes'] = [{k: o[k] for k in _V1_OUTCOME_KEYS}
                        for o in record.outcomes]
    data['version'] = 1
    return data


class _LazyGameData:
    """Module-level cache so every test shares one ``GameData`` load.

    GameData construction touches every TLB/BTX/SCANTBL file on disk,
    which is ~40 ms — not huge, but avoiding it across 8 test methods
    shaves a few hundred ms off the suite.
    """
    _instance = None

    @classmethod
    def get(cls):
        if cls._instance is None:
            cls._instance = GameData(DISK)
        return cls._instance


class RecordBattleTest(unittest.TestCase):

    def test_record_battle_populates_all_fields(self):
        gd = _LazyGameData.get()
        record = record_battle(
            gd,
            tank_names=['OGRE', 'EIDOLON'],
            battlefield='AUSTIN', teams=[1, 2],
            seed=42, max_ticks=20_000,
        )
        self.assertEqual(record.version, RECORD_VERSION)
        self.assertEqual(record.seed, 42)
        self.assertEqual(record.battlefield, 'AUSTIN')
        self.assertEqual(record.tank_names, ['OGRE', 'EIDOLON'])
        self.assertEqual(record.teams, [1, 2])
        self.assertEqual(record.max_ticks, 20_000)
        self.assertEqual(len(record.tank_pcode_hashes), 2)
        self.assertEqual(len(record.outcomes), 2)
        for h in record.tank_pcode_hashes:
            self.assertEqual(len(h), 64)  # sha256 hex
        # winner_team is one of {-1, 0, 1, 2}
        self.assertIn(record.winner_team, (-1, 0, 1, 2))
        self.assertGreater(record.ticks, 0)

    def test_record_battle_rejects_missing_seed(self):
        gd = _LazyGameData.get()
        with self.assertRaises(ValueError):
            record_battle(
                gd, tank_names=['OGRE', 'EIDOLON'],
                battlefield='AUSTIN', teams=[1, 2],
                seed=None, max_ticks=1_000,
            )


class RoundTripTest(unittest.TestCase):

    def test_save_then_load_preserves_every_field(self):
        gd = _LazyGameData.get()
        record = record_battle(
            gd, tank_names=['OGRE', 'EIDOLON'],
            battlefield='AUSTIN', teams=[1, 2],
            seed=7, max_ticks=10_000,
        )
        with tempfile.NamedTemporaryFile(
                suffix='.json', delete=False, mode='w') as f:
            path = f.name
        try:
            save_record(record, path)
            loaded = load_record(path)
            self.assertEqual(loaded.seed, record.seed)
            self.assertEqual(loaded.battlefield, record.battlefield)
            self.assertEqual(loaded.tank_names, record.tank_names)
            self.assertEqual(loaded.teams, record.teams)
            self.assertEqual(loaded.max_ticks, record.max_ticks)
            self.assertEqual(loaded.tank_pcode_hashes, record.tank_pcode_hashes)
            self.assertEqual(loaded.winner_team, record.winner_team)
            self.assertEqual(loaded.ticks, record.ticks)
            self.assertEqual(loaded.timed_out, record.timed_out)
            self.assertEqual(loaded.outcomes, record.outcomes)
            self.assertEqual(loaded.version, record.version)
            # Version 2 fields survive the JSON trip unchanged — the
            # pairs come back as lists, which is what the record holds.
            self.assertEqual(loaded.winners, record.winners)
            self.assertEqual(loaded.placings, record.placings)
            self.assertEqual(loaded.stalled, record.stalled)
            self.assertEqual(loaded.start_squares, record.start_squares)
            self.assertEqual(loaded.start_positions, record.start_positions)
            self.assertEqual(loaded.battlefield_hash, record.battlefield_hash)
            self.assertEqual(loaded, record)
        finally:
            os.unlink(path)

    def test_load_rejects_unknown_version(self):
        with tempfile.NamedTemporaryFile(
                suffix='.json', delete=False, mode='w') as f:
            json.dump({'version': 999}, f)
            path = f.name
        try:
            with self.assertRaises(ValueError) as cm:
                load_record(path)
            self.assertIn('version', str(cm.exception))
        finally:
            os.unlink(path)


class VerifyReplayTest(unittest.TestCase):
    """End-to-end determinism verification."""

    @classmethod
    def setUpClass(cls):
        cls.gd = _LazyGameData.get()
        cls.record = record_battle(
            cls.gd, tank_names=['OGRE', 'EIDOLON'],
            battlefield='AUSTIN', teams=[1, 2],
            seed=1234, max_ticks=20_000,
        )

    def test_honest_replay_succeeds(self):
        """Same seed, same tanks — must match byte-for-byte."""
        verification = verify_replay(self.record, self.gd)
        self.assertTrue(
            verification.success,
            msg=f'sim is nondeterministic!\n{verification.format()}',
        )
        self.assertEqual(verification.differences, [])
        self.assertIsNotNone(verification.replay_result)
        # A current-format record leaves no check unrun, so there is
        # nothing to note.
        self.assertEqual(verification.notes, [])
        self.assertEqual(verification.format(), 'REPLAY OK')

    def test_replay_result_carries_the_recorded_outcome(self):
        """The rerun really produced the fields the record compares."""
        verification = verify_replay(self.record, self.gd)
        fresh = verification.replay_result
        self.assertEqual(list(fresh.winners), self.record.winners)
        self.assertEqual(list(fresh.placings), self.record.placings)
        self.assertEqual(bool(fresh.stalled), self.record.stalled)

    def test_tampered_seed_fails(self):
        """Changing the seed must make replay fail somewhere.

        There's a theoretical risk that two different seeds happen to
        produce the same winner AND same tick count AND same per-tank
        damage. To guard against that, we pick a very different seed
        and assert the verification fails; if this ever starts passing
        unexpectedly it's a red flag that the replay check isn't
        actually looking at the state it thinks it is.
        """
        tampered = dataclasses.replace(
            self.record, seed=self.record.seed + 9999,  # different entirely
        )
        verification = verify_replay(tampered, self.gd)
        self.assertFalse(verification.success)
        self.assertTrue(verification.differences)

    def test_tampered_pcode_hash_fails_fast(self):
        """A wrong pcode hash must short-circuit before running the sim.

        The ``.TN`` file drift check exists to catch "I changed a
        campaign tank's code and my replays are now misleadingly
        passing / failing for reasons other than the bug I'm hunting".
        """
        tampered = dataclasses.replace(
            self.record, tank_pcode_hashes=['0' * 64, '0' * 64],  # bogus
        )
        verification = verify_replay(tampered, self.gd)
        self.assertFalse(verification.success)
        self.assertTrue(any('p-code hash' in d
                            for d in verification.differences),
                        verification.differences)
        # Short-circuited: the sim never ran.
        self.assertIsNone(verification.replay_result)

    def test_tampered_outcome_field_fails(self):
        """A single flipped counter must make replay loud."""
        # Pick the surviving tank's fuel and nudge it.
        outcomes = [dict(o) for o in self.record.outcomes]
        outcomes[0]['fuel'] = (outcomes[0]['fuel'] + 1) & 0xFF
        tampered = dataclasses.replace(self.record, outcomes=outcomes)
        verification = verify_replay(tampered, self.gd)
        self.assertFalse(verification.success)
        self.assertTrue(any('fuel' in d for d in verification.differences),
                        verification.differences)


class FullOutcomeRecordTest(unittest.TestCase):
    """Version 2: the record carries the whole outcome, not a summary."""

    @classmethod
    def setUpClass(cls):
        cls.gd = _LazyGameData.get()
        cls.record = record_battle(
            cls.gd, tank_names=['OGRE', 'EIDOLON'],
            battlefield='AUSTIN', teams=[1, 2],
            seed=1234, max_ticks=20_000,
        )

    def test_record_carries_winners_placings_and_stall_flag(self):
        rec = self.record
        self.assertEqual(rec.version, 2)
        self.assertIsNotNone(rec.winners)
        self.assertIsNotNone(rec.placings)
        self.assertIsNotNone(rec.stalled)
        # endbatl.c:78-82: a winner is still in the battle, so it must
        # also be one of the tanks the outcomes call alive.
        for i in rec.winners:
            self.assertTrue(rec.outcomes[i]['alive'], rec.outcomes[i])
            self.assertTrue(rec.outcomes[i]['won'])
        self.assertEqual(len(rec.placings), len(rec.tank_names))
        # endbatl.c:83-91: a survivor places 0, the dead place by the
        # killist roll.
        for o, p in zip(rec.outcomes, rec.placings):
            self.assertEqual(o['place'], p)
            if o['alive']:
                self.assertEqual(p, 0)
        self.assertIsInstance(rec.stalled, bool)
        # winner_team stays consistent with the full winner list.
        if rec.winners:
            teams = {rec.outcomes[i]['team'] for i in rec.winners}
            if len(teams) == 1:
                self.assertEqual(rec.winner_team, teams.pop())

    def test_record_carries_placement_and_the_data_hashes(self):
        rec = self.record
        # Start squares (simcpu.strty/strtx) are an input: a --tankN
        # battle has no .SIM, so both HQs are 'none' (row 0).
        self.assertEqual(rec.start_squares, [[0, 0], [0, 0]])
        # Placement is an output of fldrnd.c, one square per tank.
        self.assertEqual(len(rec.start_positions), len(rec.tank_names))
        for row, col in rec.start_positions:
            self.assertTrue(1 <= row <= 62, row)
            self.assertTrue(1 <= col <= 62, col)
        self.assertEqual(
            rec.battlefield_hash,
            hash_battlefield(self.gd.load_battlefield('AUSTIN')),
        )

    def test_outcomes_carry_the_scored_fields(self):
        for o in self.record.outcomes:
            for key in ('destroyed', 'won', 'place', 'wins'):
                self.assertIn(key, o)

    # ---------------------------------------------------------- tampering

    def _assert_fails_with(self, tampered, needle):
        verification = verify_replay(tampered, self.gd)
        self.assertFalse(verification.success, verification.format())
        self.assertTrue(
            any(needle in d for d in verification.differences),
            f'no diff mentioning {needle!r}: {verification.differences}',
        )
        return verification

    def test_tampered_winner_fails(self):
        """Flip the winner list: the replay must name it."""
        others = [i for i in range(len(self.record.tank_names))
                  if i not in self.record.winners]
        tampered = dataclasses.replace(self.record, winners=others)
        v = self._assert_fails_with(tampered, 'winners:')
        # The diff names the tanks, not just slot numbers.
        self.assertTrue(any('OGRE' in d or 'nobody' in d
                            for d in v.differences), v.differences)

    def test_tampered_placing_fails(self):
        """Nudge one finishing place: the replay must name that tank."""
        placings = list(self.record.placings)
        placings[-1] = placings[-1] + 1
        tampered = dataclasses.replace(self.record, placings=placings)
        v = self._assert_fails_with(tampered, 'placings:')
        self.assertTrue(
            any('finishing place' in d for d in v.differences), v.differences)

    def test_tampered_stall_flag_fails(self):
        tampered = dataclasses.replace(
            self.record, stalled=not self.record.stalled)
        self._assert_fails_with(tampered, 'stalled:')

    def test_tampered_start_position_fails(self):
        positions = [list(p) for p in self.record.start_positions]
        positions[0] = [positions[0][0] + 1, positions[0][1]]
        tampered = dataclasses.replace(self.record, start_positions=positions)
        self._assert_fails_with(tampered, 'start square')

    def test_tampered_battlefield_hash_fails_fast(self):
        tampered = dataclasses.replace(self.record, battlefield_hash='0' * 64)
        v = self._assert_fails_with(tampered, 'battlefield AUSTIN')
        # Like the p-code check: data drift means the sim isn't rerun.
        self.assertIsNone(v.replay_result)

    def test_start_squares_are_replayed_as_an_input(self):
        """HQ squares come from the record, not from a default.

        They are read from the .SIM (sim_runner.sim_roster, batlset.c),
        so a record that carries different ones must rebuild a
        different battle. fldok.c:77 refuses a start square to a tank,
        so putting team 1's HQ exactly where tank 0 was placed forces
        the placement to move — which only happens if the replay
        really feeds the recorded squares back in.
        """
        occupied = list(self.record.start_positions[0])
        tampered = dataclasses.replace(
            self.record, start_squares=[occupied, [0, 0]])
        verification = verify_replay(tampered, self.gd)
        self.assertFalse(verification.success, verification.format())
        self.assertTrue(
            any('start square' in d for d in verification.differences),
            verification.differences)

    def test_outcome_won_and_place_are_compared(self):
        outcomes = [dict(o) for o in self.record.outcomes]
        outcomes[0]['won'] = not outcomes[0]['won']
        outcomes[1]['place'] = outcomes[1]['place'] + 3
        tampered = dataclasses.replace(self.record, outcomes=outcomes)
        verification = verify_replay(tampered, self.gd)
        self.assertFalse(verification.success)
        self.assertTrue(any('won recorded' in d
                            for d in verification.differences),
                        verification.differences)
        self.assertTrue(any('place recorded' in d
                            for d in verification.differences),
                        verification.differences)


class OldFormatReplayTest(unittest.TestCase):
    """A version-1 record still replays, with the new checks skipped."""

    @classmethod
    def setUpClass(cls):
        cls.gd = _LazyGameData.get()
        cls.record = record_battle(
            cls.gd, tank_names=['OGRE', 'EIDOLON'],
            battlefield='AUSTIN', teams=[1, 2],
            seed=1234, max_ticks=20_000,
        )

    def _load_v1(self):
        """Write the version-1 JSON of ``self.record`` and load it back."""
        with tempfile.NamedTemporaryFile(
                suffix='.json', delete=False, mode='w') as f:
            json.dump(_as_v1_dict(self.record), f)
            path = f.name
        try:
            return load_record(path)
        finally:
            os.unlink(path)

    def test_the_version_2_fields_are_optional(self):
        """A record built with only the old arguments still constructs."""
        rec = BattleRecord(
            seed=1, battlefield='AUSTIN', tank_names=['OGRE'], teams=[0],
            max_ticks=10, tank_pcode_hashes=['0' * 64],
            winner_team=-1, ticks=0, timed_out=False, outcomes=[],
        )
        for name in ('winners', 'placings', 'stalled', 'start_squares',
                     'start_positions', 'battlefield_hash'):
            self.assertIsNone(getattr(rec, name), name)

    def test_version_1_record_loads(self):
        old = self._load_v1()
        self.assertEqual(old.version, 1)
        self.assertEqual(old.winner_team, self.record.winner_team)
        for name in ('winners', 'placings', 'stalled', 'start_squares',
                     'start_positions', 'battlefield_hash'):
            self.assertIsNone(getattr(old, name), name)

    def test_version_1_record_replays_with_notes(self):
        old = self._load_v1()
        verification = verify_replay(old, self.gd)
        self.assertTrue(verification.success, verification.format())
        self.assertEqual(verification.differences, [])
        # Every skipped check says so, and the output shows it.
        blob = ' '.join(verification.notes)
        for topic in ('battlefield hash', 'start squares',
                      'start positions', 'stalled', 'winner list',
                      'placings'):
            self.assertIn(topic, blob)
        text = verification.format()
        self.assertTrue(text.startswith('REPLAY OK'))
        self.assertIn('note:', text)

    def test_version_1_record_still_checks_what_it_has(self):
        """The old fields are not skipped along with the new ones."""
        old = self._load_v1()
        outcomes = [dict(o) for o in old.outcomes]
        outcomes[0]['fuel'] = (outcomes[0]['fuel'] + 1) & 0xFF
        tampered = dataclasses.replace(old, outcomes=outcomes)
        verification = verify_replay(tampered, self.gd)
        self.assertFalse(verification.success)
        self.assertTrue(any('fuel' in d for d in verification.differences),
                        verification.differences)

    def test_unknown_field_is_refused(self):
        """A record from a newer schema must not be half-read."""
        data = dataclasses.asdict(self.record)
        data['warp_factor'] = 9
        with tempfile.NamedTemporaryFile(
                suffix='.json', delete=False, mode='w') as f:
            json.dump(data, f)
            path = f.name
        try:
            with self.assertRaises(ValueError) as cm:
                load_record(path)
            self.assertIn('warp_factor', str(cm.exception))
        finally:
            os.unlink(path)


class HashBattlefieldTest(unittest.TestCase):

    def test_same_grid_same_hash(self):
        grid = [[1, 2, 3], [4, 5, 6]]
        self.assertEqual(hash_battlefield(grid), hash_battlefield(
            [list(row) for row in grid]))

    def test_one_changed_tile_changes_the_hash(self):
        a = hash_battlefield([[1, 2], [3, 4]])
        b = hash_battlefield([[1, 2], [3, 5]])
        self.assertNotEqual(a, b)

    def test_accepts_a_grid_or_a_battlefield_object(self):
        gd = _LazyGameData.get()
        grid = gd.load_battlefield('AUSTIN')   # a bare 64x64 grid

        class _Wrapped:
            pass

        wrapped = _Wrapped()
        wrapped.grid = grid                    # ... or a Battlefield
        self.assertEqual(hash_battlefield(grid), hash_battlefield(wrapped))
        self.assertEqual(len(hash_battlefield(grid)), 64)

    def test_a_tank_flag_would_change_the_hash(self):
        """Hash the pristine map: a SimState copy has flags painted in."""
        gd = _LazyGameData.get()
        grid = [list(row) for row in gd.load_battlefield('AUSTIN')]
        clean = hash_battlefield(grid)
        grid[10][10] |= 0x80                   # OBJECT_TYPE_TANK_FLAG
        self.assertNotEqual(clean, hash_battlefield(grid))


class HashPcodeTest(unittest.TestCase):

    def test_same_bytes_same_hash(self):
        self.assertEqual(hash_pcode(b'\x00\x01\x02'), hash_pcode(b'\x00\x01\x02'))

    def test_different_bytes_different_hash(self):
        self.assertNotEqual(hash_pcode(b'\x00'), hash_pcode(b'\x01'))

    def test_hash_is_sha256_hex(self):
        h = hash_pcode(b'')
        self.assertEqual(len(h), 64)
        # Empty input → well-known sha256 digest
        self.assertEqual(
            h,
            'e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855',
        )


if __name__ == '__main__':
    unittest.main()
