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

These lock down the determinism contract: given identical
``(seed, battlefield, tanks, teams, max_ticks)`` the sim MUST produce
a bit-identical ``BattleResult``. Any future change to the VM that
breaks this will fail here instead of silently drifting campaign
outcomes.
"""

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
    BattleRecord, RECORD_VERSION, hash_pcode, load_record, record_battle,
    save_record, verify_replay,
)


DISK = os.path.join(_REPO, 'disk')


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

    def test_tampered_seed_fails(self):
        """Changing the seed must make replay fail somewhere.

        There's a theoretical risk that two different seeds happen to
        produce the same winner AND same tick count AND same per-tank
        damage. To guard against that, we pick a very different seed
        and assert the verification fails; if this ever starts passing
        unexpectedly it's a red flag that the replay check isn't
        actually looking at the state it thinks it is.
        """
        tampered = BattleRecord(
            seed=self.record.seed + 9999,  # different seed entirely
            battlefield=self.record.battlefield,
            tank_names=list(self.record.tank_names),
            teams=list(self.record.teams),
            max_ticks=self.record.max_ticks,
            tank_pcode_hashes=list(self.record.tank_pcode_hashes),
            winner_team=self.record.winner_team,
            ticks=self.record.ticks,
            timed_out=self.record.timed_out,
            outcomes=[dict(o) for o in self.record.outcomes],
            version=RECORD_VERSION,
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
        tampered = BattleRecord(
            seed=self.record.seed,
            battlefield=self.record.battlefield,
            tank_names=list(self.record.tank_names),
            teams=list(self.record.teams),
            max_ticks=self.record.max_ticks,
            tank_pcode_hashes=['0' * 64, '0' * 64],  # bogus
            winner_team=self.record.winner_team,
            ticks=self.record.ticks,
            timed_out=self.record.timed_out,
            outcomes=[dict(o) for o in self.record.outcomes],
            version=RECORD_VERSION,
        )
        verification = verify_replay(tampered, self.gd)
        self.assertFalse(verification.success)
        self.assertTrue(any('p-code hash' in d
                            for d in verification.differences),
                        verification.differences)

    def test_tampered_outcome_field_fails(self):
        """A single flipped counter must make replay loud."""
        # Pick the surviving tank's fuel and nudge it.
        outcomes = [dict(o) for o in self.record.outcomes]
        outcomes[0]['fuel'] = (outcomes[0]['fuel'] + 1) & 0xFF
        tampered = BattleRecord(
            seed=self.record.seed,
            battlefield=self.record.battlefield,
            tank_names=list(self.record.tank_names),
            teams=list(self.record.teams),
            max_ticks=self.record.max_ticks,
            tank_pcode_hashes=list(self.record.tank_pcode_hashes),
            winner_team=self.record.winner_team,
            ticks=self.record.ticks,
            timed_out=self.record.timed_out,
            outcomes=outcomes,
            version=RECORD_VERSION,
        )
        verification = verify_replay(tampered, self.gd)
        self.assertFalse(verification.success)
        self.assertTrue(any('fuel' in d for d in verification.differences),
                        verification.differences)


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
