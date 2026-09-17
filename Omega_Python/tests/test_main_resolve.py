"""Tests for ``main._resolve_battle_setup`` and related CLI plumbing.

The CLI surface of ``main.py`` isn't exercised anywhere else: the
golden-battle tests talk straight to ``build_state`` / ``run_sim_file``,
and the tournament runner bypasses argparse entirely. This leaves the
``--sim`` / ``--tankN`` / ``--teams`` resolution and its error paths
completely untested, which is a risk because those are exactly the
code paths a human hits from the shell.

We use an argparse ``Namespace`` directly plus a tiny ``_StubGameData``
to avoid loading real .TN / .SIM / .FL files — the resolver is pure
plumbing and doesn't need any of the parsed contents, only that
``load_tank`` / ``load_sim`` return something identifiable.

Also covers:
  * ``SimConfig.name`` gets populated by ``load_sim`` (change 1)
  * ``format_sim_scoreboard`` prints the real name, not "(unnamed)"
    (change 3, regression pin for the scoreboard title fix)
"""

import argparse
import os
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

import main  # noqa: E402
from omega_sim.data.file_readers import SimConfig, load_sim  # noqa: E402


# ----------------------------------------------------------------------
# Stubs
# ----------------------------------------------------------------------


class _StubTankData:
    def __init__(self, name):
        self.name = name


class _StubGameData:
    """Just enough of ``GameData`` to satisfy ``_resolve_battle_setup``.

    ``load_tank`` and ``load_sim`` return deterministic stubs; no disk
    access happens. ``sim_fixture`` lets each test inject the exact
    ``SimConfig`` it wants to exercise.
    """

    def __init__(self, sim_fixture=None):
        self._sim = sim_fixture
        self.load_tank_calls = []
        self.load_sim_calls = []

    def load_tank(self, name):
        self.load_tank_calls.append(name)
        return _StubTankData(name)

    def load_sim(self, name):
        self.load_sim_calls.append(name)
        if self._sim is None:
            raise AssertionError(
                f'test did not install a sim fixture but load_sim({name!r}) '
                f'was called'
            )
        return self._sim


def _ns(**kwargs):
    """Build an argparse Namespace with the full set of flags filled in.

    Mirrors ``main.parse_args``'s defaults so tests only need to
    override the flags they care about.
    """
    defaults = dict(
        sim=None, tank1=None, tank2=None, tank3=None, tank4=None,
        tank5=None, tank6=None, tank7=None, tank8=None,
        teams=None, battlefield='AUSTIN',
        disk_path=None, speed=5, scale=3,
        web=False, web_host='127.0.0.1', web_port=8765,
        headless=False, max_ticks=100_000, seed=None, battles=1, eval=False,
    )
    defaults.update(kwargs)
    return argparse.Namespace(**defaults)


# ----------------------------------------------------------------------
# --tankN path
# ----------------------------------------------------------------------


class ResolveTankNTest(unittest.TestCase):

    def test_two_tanks_defaults_to_free_for_all(self):
        gd = _StubGameData()
        tdl, teams, bf, sim = main._resolve_battle_setup(
            _ns(tank1='OGRE', tank2='EIDOLON'), gd,
        )
        self.assertEqual([t.name for t in tdl], ['OGRE', 'EIDOLON'])
        self.assertEqual(teams, [0, 0])
        self.assertEqual(bf, 'AUSTIN')
        self.assertIsNone(sim)
        self.assertEqual(gd.load_tank_calls, ['OGRE', 'EIDOLON'])

    def test_explicit_teams_are_parsed(self):
        gd = _StubGameData()
        _tdl, teams, _bf, _sim = main._resolve_battle_setup(
            _ns(tank1='A', tank2='B', tank3='C', tank4='D',
                teams='1,1,2,2'),
            gd,
        )
        self.assertEqual(teams, [1, 1, 2, 2])

    def test_teams_length_mismatch_exits(self):
        gd = _StubGameData()
        with self.assertRaises(SystemExit) as cm:
            main._resolve_battle_setup(
                _ns(tank1='A', tank2='B', teams='1,1,2'), gd,
            )
        self.assertIn('--teams has', str(cm.exception))

    def test_at_least_two_tanks_required(self):
        gd = _StubGameData()
        with self.assertRaises(SystemExit) as cm:
            main._resolve_battle_setup(_ns(tank1='SOLO'), gd)
        self.assertIn('At least two tanks', str(cm.exception))

    def test_battlefield_comes_from_args(self):
        gd = _StubGameData()
        _tdl, _teams, bf, _sim = main._resolve_battle_setup(
            _ns(tank1='A', tank2='B', battlefield='EUROPE'), gd,
        )
        self.assertEqual(bf, 'EUROPE')


# ----------------------------------------------------------------------
# --sim path
# ----------------------------------------------------------------------


def _make_sim_fixture(num=2, battles=3, names=('OGRE', 'EIDOLON'),
                      teams=(1, 2), battlefield='AUSTIN', name='TESTSIM'):
    padded_names = list(names) + [''] * (15 - len(names))
    padded_teams = [(t, 0) for t in teams] + [(0, 0)] * (15 - len(teams))
    rankings = [[0] * 7 for _ in range(15)]
    return SimConfig(
        number_of_tanks=num,
        number_of_battles=battles,
        tank_names=padded_names,
        tank_teams=padded_teams,
        battlefield_name=battlefield,
        tank_rankings=rankings,
        name=name,
    )


class ResolveSimTest(unittest.TestCase):

    def test_sim_path_loads_tanks_and_teams(self):
        fixture = _make_sim_fixture()
        gd = _StubGameData(sim_fixture=fixture)
        tdl, teams, bf, sim = main._resolve_battle_setup(
            _ns(sim='TESTSIM'), gd,
        )
        self.assertEqual([t.name for t in tdl], ['OGRE', 'EIDOLON'])
        # (team, place) pairs: the place nibble becomes TANKNUM.
        self.assertEqual(teams, [(1, 0), (2, 0)])
        self.assertEqual(bf, 'AUSTIN')
        self.assertIs(sim, fixture)

    def test_sim_with_no_active_tanks_exits(self):
        fixture = _make_sim_fixture(num=0, names=())
        gd = _StubGameData(sim_fixture=fixture)
        with self.assertRaises(SystemExit) as cm:
            main._resolve_battle_setup(_ns(sim='EMPTY'), gd)
        self.assertIn('no tanks', str(cm.exception))

    def test_sim_with_missing_battlefield_exits(self):
        fixture = _make_sim_fixture(battlefield='')
        gd = _StubGameData(sim_fixture=fixture)
        with self.assertRaises(SystemExit) as cm:
            main._resolve_battle_setup(_ns(sim='NOMAP'), gd)
        self.assertIn('no battlefield', str(cm.exception))

    def test_sim_returns_the_config_object(self):
        fixture = _make_sim_fixture(num=3, battles=7,
                                    names=('A', 'B', 'C'), teams=(1, 1, 2),
                                    name='TEAMTEST')
        gd = _StubGameData(sim_fixture=fixture)
        _tdl, teams, _bf, sim = main._resolve_battle_setup(
            _ns(sim='TEAMTEST'), gd,
        )
        self.assertEqual(teams, [(1, 0), (1, 0), (2, 0)])
        # Resolver must hand the caller the SAME SimConfig instance so
        # downstream code can read number_of_battles / name without
        # having to re-load the file.
        self.assertIs(sim, fixture)
        self.assertEqual(sim.number_of_battles, 7)
        self.assertEqual(sim.name, 'TEAMTEST')


# ----------------------------------------------------------------------
# SimConfig.name regression
# ----------------------------------------------------------------------


class SimConfigNameTest(unittest.TestCase):
    """``load_sim`` must populate ``SimConfig.name`` from the filename."""

    def test_orientat_sim_populates_name(self):
        path = os.path.join(_REPO, 'disk', 'USER', 'ORIENTAT.SIM')
        if not os.path.isfile(path):
            self.skipTest(f'missing fixture: {path}')
        cfg = load_sim(path)
        self.assertEqual(cfg.name, 'ORIENTAT')

    def test_name_defaults_empty_for_direct_construction(self):
        cfg = SimConfig(
            number_of_tanks=0, number_of_battles=0,
            tank_names=[''] * 15,
            tank_teams=[(0, 0)] * 15,
            battlefield_name='',
            tank_rankings=[[0] * 7 for _ in range(15)],
        )
        self.assertEqual(cfg.name, '')


# ----------------------------------------------------------------------
# Scoreboard title pulls the real name
# ----------------------------------------------------------------------


class ScoreboardTitleTest(unittest.TestCase):
    """``format_sim_scoreboard`` must print ``sim.name`` in the header."""

    def test_scoreboard_uses_sim_name(self):
        from omega_sim.tools.sim_runner import SimRunResult, format_sim_scoreboard
        result = SimRunResult(
            sim_name='TESTSIM',
            battlefield='AUSTIN',
            battles_run=3,
        )
        header = format_sim_scoreboard(result, ['OGRE', 'EIDOLON'], [1, 2])
        self.assertIn('TESTSIM', header.splitlines()[0])
        self.assertNotIn('(unnamed)', header)


if __name__ == '__main__':
    unittest.main()
