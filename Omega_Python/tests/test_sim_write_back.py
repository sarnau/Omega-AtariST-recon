"""The .SIM goes back to disk after every battle, as the game writes it.

simidle() (simchar.c:118-151) runs one simexec() pass, asks simover()
whether the battle is over, and on yes::

    endbatl();                                        (simchar.c:123)
    if (batlcur < 99) batlcur++; else batlcur = 0;    (simchar.c:124-127)
    ...
    if (prtkind == PK_SIM && simmode != SM_TEST)
            fileact(DISK_USER, simname, FA_CREATE, wrtsim, 0);
                                                      (simchar.c:130-132)

so the file is written once per battle, not once per series.

What endbatl() changed is all that is new in it (endbatl.c:73-92):

    tkranks[i][n]++   for every tank, n its finishing place
    numbatl++

The wins pass writes R_WINS (register 40), which lives in the tank
record, not in the 272-byte image -- the .SIM carries no registers, no
map and no positions. wrtsim.c writes ``simcpu`` whole in one Fwrite,
so every other field goes back out exactly as it came in.

The write is *not* savesim() (savesim.c:23-45): that one packs the
places into the tkteams nibbles and then clears tkranks and numbatl, so
using it after a battle would throw the results away.

Covered here:

* every shipped .SIM survives load + save byte for byte;
* a real short series updates tkranks/numbatl by endbatl.c's rule and
  leaves every other byte of the file alone;
* the file is rewritten after each battle of the series, not at its end;
* ``save_path=None`` and ``eval_mode=True`` (prtkind is PK_EVAL for a
  clearance evaluation, neweval.c:22) keep the run off the disk, and so
  does a SimConfig that was never loaded from a file.
"""

import glob
import os
import shutil
import sys
import tempfile
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.data.file_readers import (  # noqa: E402
    SIM_SIZE, SimConfig, finishing_places, load_sim, save_sim, sim_bytes,
)
from omega_sim.data.game_data import GameData  # noqa: E402
from omega_sim.tools.sim_runner import (  # noqa: E402
    SAVE_TO_SOURCE, make_battle_end_hook, record_and_save,
    resolve_save_path, run_sim_file, tick_with_battle_end,
)

DISK = os.path.join(_REPO, 'disk')

# commons.h struct simcpu: the fields a battle never touches run from
# tanknam (+4) through strtx (+166); numtank is +0, numbatl +2.
FIXED_RANGE = slice(4, 167)
NUMBATL = 2
TKRANKS = 167


def _shipped_sims():
    return sorted(glob.glob(os.path.join(DISK, '**', '*.SIM'),
                            recursive=True))


class ShippedSimByteRoundTripTest(unittest.TestCase):
    """load_sim + save_sim must reproduce the file byte for byte.

    rdsim.c reads the 272 bytes as they are and wrtsim.c writes them
    back as they are, so nothing the simulator does not model may be
    lost on the way through.
    """

    def test_every_shipped_sim_round_trips(self):
        paths = _shipped_sims()
        self.assertTrue(paths, 'no .SIM files on the distribution disk')
        for path in paths:
            with self.subTest(sim=os.path.basename(path)):
                with open(path, 'rb') as fh:
                    original = fh.read()
                self.assertEqual(len(original), SIM_SIZE)
                sim = load_sim(path)
                self.assertEqual(sim_bytes(sim), original)

    def test_round_trip_through_a_file(self):
        """Saving a loaded .SIM elsewhere gives the same bytes back."""
        for path in _shipped_sims():
            with self.subTest(sim=os.path.basename(path)):
                with open(path, 'rb') as fh:
                    original = fh.read()
                with tempfile.TemporaryDirectory() as tmp:
                    out = os.path.join(tmp, os.path.basename(path))
                    save_sim(out, load_sim(path))
                    with open(out, 'rb') as fh:
                        self.assertEqual(fh.read(), original)
                    # and reloading what we wrote gives the same state
                    self.assertEqual(sim_bytes(load_sim(out)), original)

    def test_bytes_behind_a_name_are_kept(self):
        """strcpy leaves the rest of a nine-byte name field alone."""
        raw = bytearray(SIM_SIZE)
        raw[0] = 1
        raw[4:13] = b'SCOUT\x00\xAA\xBB\xCC'      # junk behind the NUL
        raw[154:163] = b'AUSTIN\x00\xDE\xAD'
        raw[1], raw[3] = 0x11, 0x22               # the two pad bytes
        with tempfile.TemporaryDirectory() as tmp:
            path = os.path.join(tmp, 'JUNK.SIM')
            with open(path, 'wb') as fh:
                fh.write(raw)
            sim = load_sim(path)
            self.assertEqual(sim.tank_names[0], 'SCOUT')
            self.assertEqual(sim.battlefield_name, 'AUSTIN')
            self.assertEqual(sim_bytes(sim), bytes(raw))


def _copy_sim(tmpdir, basename='SCOUTSTR.SIM'):
    """Copy a shipped .SIM into ``tmpdir`` and load it from there."""
    src = os.path.join(DISK, 'USER', basename)
    dst = os.path.join(tmpdir, basename)
    shutil.copyfile(src, dst)
    return dst


class SeriesWriteBackTest(unittest.TestCase):
    """A real series writes its results into the .SIM as endbatl.c does."""

    BATTLES = 3
    SEED = 7

    @classmethod
    def setUpClass(cls):
        cls.gd = GameData(DISK, load_assets=False)

    def _run(self, **kwargs):
        tmp = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, tmp, True)
        path = _copy_sim(tmp)
        with open(path, 'rb') as fh:
            before = fh.read()
        sim = load_sim(path)
        seen = []

        def progress(i, total, battle):
            with open(path, 'rb') as fh:
                seen.append(fh.read())

        result = run_sim_file(
            self.gd, sim, battles=self.BATTLES, seed=self.SEED,
            max_ticks=200_000, progress=progress, **kwargs,
        )
        return path, before, sim, result, seen

    def test_counter_and_places_follow_endbatl(self):
        path, before, sim, result, _seen = self._run()
        self.assertEqual(result.battles_run, self.BATTLES)
        self.assertFalse(any(b.timed_out for b in result.battles))

        saved = load_sim(path)
        n = sim.number_of_tanks

        # endbatl.c:91 numbatl++, a BYTE.
        self.assertEqual(saved.number_of_battles,
                         (before[NUMBATL] + self.BATTLES) & 0xFF)

        # endbatl.c:83-90 tkranks[i][place]++ -- one increment per tank
        # per battle, in the column the kill order gives it.
        expected = [list(before[TKRANKS + i * 7:TKRANKS + i * 7 + 7])
                    for i in range(15)]
        for battle in result.battles:
            self.assertEqual(len(battle.placings), n)
            for i, place in enumerate(battle.placings):
                expected[i][place] += 1
        self.assertEqual(saved.tank_rankings, expected)
        for i in range(n):
            self.assertEqual(sum(saved.tank_rankings[i]) -
                             sum(before[TKRANKS + i * 7:TKRANKS + i * 7 + 7]),
                             self.BATTLES)

        # the places themselves are endbatl.c's rule over killist: a
        # survivor scores column 0 and the j-th tank to leave the battle
        # min(6, numtank - j - 1). Which tank got which column depends on
        # the kill order, but the multiset does not, so comparing it
        # against finishing_places() pins the rule either way.
        for battle in result.battles:
            gone = [i for i, o in enumerate(battle.outcomes) if not o.alive]
            self.assertEqual(sorted(battle.placings),
                             sorted(finishing_places(n, gone)))

        # nothing else in the record moved: the roster, the team bytes,
        # the battlefield name and the two HQ squares are as they were.
        with open(path, 'rb') as fh:
            after = fh.read()
        self.assertEqual(len(after), SIM_SIZE)
        self.assertEqual(after[FIXED_RANGE], before[FIXED_RANGE])
        self.assertEqual(after[0], before[0])       # numtank
        self.assertEqual(after[1], before[1])       # the pad bytes
        self.assertEqual(after[3], before[3])

        # the image in memory and the one on disk are the same bytes
        self.assertEqual(after, sim_bytes(sim))

    def test_wins_match_the_battles_won(self):
        """R_WINS counts the battles endbatl.c awarded (endbatl.c:78-82)."""
        _path, _before, sim, result, _seen = self._run()
        n = sim.number_of_tanks
        for i in range(n):
            won = sum(1 for b in result.battles if i in b.winners)
            self.assertEqual(result.wins[i], won)
        for battle in result.battles:
            if battle.stalled:
                # a stalemate pays nobody: the STALL_MAX guard
                self.assertEqual(battle.winners, [])

    def test_written_after_every_battle(self):
        """simchar.c:130 writes inside the loop, not after it."""
        _path, before, _sim, result, seen = self._run()
        self.assertEqual(result.saves, self.BATTLES)
        self.assertEqual(len(seen), self.BATTLES)
        self.assertEqual([image[NUMBATL] for image in seen],
                         [(before[NUMBATL] + k) & 0xFF
                          for k in range(1, self.BATTLES + 1)])
        # each write is a full 272-byte record
        for image in seen:
            self.assertEqual(len(image), SIM_SIZE)

    def test_saved_path_is_the_file_it_came_from(self):
        path, _before, sim, result, _seen = self._run()
        self.assertEqual(result.saved_to, path)
        self.assertEqual(result.saved_to, sim.path)

    def test_reload_gives_the_same_state(self):
        """What the simulator wrote reads back as the state it held."""
        path, _before, sim, _result, _seen = self._run()
        again = load_sim(path)
        self.assertEqual(again.number_of_tanks, sim.number_of_tanks)
        self.assertEqual(again.number_of_battles, sim.number_of_battles)
        self.assertEqual(again.tank_names, sim.tank_names)
        self.assertEqual(again.tank_teams, sim.tank_teams)
        self.assertEqual(again.battlefield_name, sim.battlefield_name)
        self.assertEqual(again.start_rows, sim.start_rows)
        self.assertEqual(again.start_cols, sim.start_cols)
        self.assertEqual(again.tank_rankings, sim.tank_rankings)
        self.assertEqual(sim_bytes(again), sim_bytes(sim))


class SaveOptOutTest(unittest.TestCase):
    """Ways of keeping a run off the disk."""

    @classmethod
    def setUpClass(cls):
        cls.gd = GameData(DISK, load_assets=False)

    def _untouched(self, **kwargs):
        tmp = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, tmp, True)
        path = _copy_sim(tmp)
        with open(path, 'rb') as fh:
            before = fh.read()
        sim = load_sim(path)
        result = run_sim_file(self.gd, sim, battles=2, seed=3,
                              max_ticks=200_000, **kwargs)
        with open(path, 'rb') as fh:
            after = fh.read()
        self.assertEqual(after, before)
        self.assertIsNone(result.saved_to)
        self.assertEqual(result.saves, 0)
        # the in-memory image still scored the battles
        self.assertEqual(sim.number_of_battles,
                         (before[NUMBATL] + 2) & 0xFF)
        return result

    def test_save_path_none(self):
        self._untouched(save_path=None)

    def test_eval_mode_never_saves(self):
        # neweval.c:22 sets prtkind = PK_EVAL, and simchar.c:130 only
        # writes for PK_SIM.
        self._untouched(eval_mode=True)

    def test_in_memory_sim_has_nothing_to_save(self):
        sim = SimConfig(
            number_of_tanks=2, number_of_battles=0,
            tank_names=['PANDA', 'BUSTER'] + [''] * 13,
            tank_teams=[(1, 1), (2, 1)] + [(0, 0)] * 13,
            battlefield_name='AUSTIN',
            tank_rankings=[[0] * 7 for _ in range(15)],
        )
        result = run_sim_file(self.gd, sim, battles=1, seed=5,
                              max_ticks=200_000)
        self.assertIsNone(result.saved_to)
        self.assertEqual(result.saves, 0)
        self.assertEqual(sim.number_of_battles, 1)

    def test_resolve_save_path(self):
        sim = SimConfig(1, 0, [''] * 15, [(0, 0)] * 15, 'AUSTIN',
                        [[0] * 7 for _ in range(15)], path='/x/Y.SIM')
        self.assertEqual(resolve_save_path(sim), '/x/Y.SIM')
        self.assertEqual(resolve_save_path(sim, SAVE_TO_SOURCE), '/x/Y.SIM')
        self.assertIsNone(resolve_save_path(sim, None))
        self.assertIsNone(resolve_save_path(sim, eval_mode=True))
        self.assertEqual(resolve_save_path(sim, '/other.SIM'), '/other.SIM')
        sim.path = ''
        self.assertIsNone(resolve_save_path(sim))


class _FakeState:
    """The little of SimState that record_and_save touches."""

    def __init__(self, places, over_after=0):
        self._places = list(places)
        self.calls = 0
        self.ticks = 0
        self._over_after = over_after

    def endbatl(self):
        self.calls += 1
        return list(self._places)

    def simover(self):
        return self.ticks >= self._over_after


class RecordAndSaveTest(unittest.TestCase):
    """The hook the renderers call where simidle() would."""

    def _sim(self, tmp):
        path = os.path.join(tmp, 'HOOK.SIM')
        sim = SimConfig(
            number_of_tanks=2, number_of_battles=4,
            tank_names=['A', 'B'] + [''] * 13,
            tank_teams=[(1, 1), (2, 1)] + [(0, 0)] * 13,
            battlefield_name='AUSTIN',
            tank_rankings=[[0] * 7 for _ in range(15)],
            path=path,
        )
        return path, sim

    def test_records_and_writes(self):
        with tempfile.TemporaryDirectory() as tmp:
            path, sim = self._sim(tmp)
            state = _FakeState([0, 1])
            self.assertEqual(record_and_save(sim, state), path)
            self.assertEqual(sim.number_of_battles, 5)
            self.assertEqual(sim.tank_rankings[0][0], 1)
            self.assertEqual(sim.tank_rankings[1][1], 1)
            self.assertEqual(load_sim(path).number_of_battles, 5)

    def test_second_call_for_the_same_battle_is_a_no_op(self):
        with tempfile.TemporaryDirectory() as tmp:
            _path, sim = self._sim(tmp)
            state = _FakeState([0, 1])
            record_and_save(sim, state)
            self.assertIsNone(record_and_save(sim, state))
            self.assertEqual(sim.number_of_battles, 5)
            self.assertEqual(state.calls, 1)

    def test_opt_out(self):
        with tempfile.TemporaryDirectory() as tmp:
            path, sim = self._sim(tmp)
            state = _FakeState([0, 1])
            self.assertIsNone(record_and_save(sim, state, save_path=None))
            self.assertFalse(os.path.exists(path))
            self.assertEqual(sim.number_of_battles, 5)   # still scored

    def test_hook_announces_once(self):
        with tempfile.TemporaryDirectory() as tmp:
            path, sim = self._sim(tmp)
            said = []
            hook = make_battle_end_hook(sim, announce=said.append)
            state = _FakeState([0, 1])
            hook(state)
            hook(state)
            self.assertEqual(said, [path])
            self.assertEqual(sim.number_of_battles, 5)


class TickWrapperTest(unittest.TestCase):
    """The renderers tick through simidle()'s order: step, then test."""

    def test_writes_when_the_battle_ends(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = os.path.join(tmp, 'TICK.SIM')
            sim = SimConfig(
                number_of_tanks=2, number_of_battles=0,
                tank_names=['A', 'B'] + [''] * 13,
                tank_teams=[(1, 1), (2, 1)] + [(0, 0)] * 13,
                battlefield_name='AUSTIN',
                tank_rankings=[[0] * 7 for _ in range(15)],
                path=path,
            )
            state = _FakeState([0, 1], over_after=3)

            def step(st):
                st.ticks += 1

            tick = tick_with_battle_end(step, make_battle_end_hook(sim))
            for _ in range(3):
                tick(state)
                if state.ticks < 3:
                    self.assertFalse(os.path.exists(path))
            self.assertTrue(os.path.exists(path))
            self.assertEqual(load_sim(path).number_of_battles, 1)
            # a renderer that keeps ticking does not score it twice
            tick(state)
            self.assertEqual(load_sim(path).number_of_battles, 1)


if __name__ == '__main__':
    unittest.main()
