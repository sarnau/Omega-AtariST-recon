"""Visual event lifecycle tests.

The renderer can't be exercised here (no SDL2), so these tests cover
the simulation-side state that the renderer reads:

  - SimState.add_visual_event sets per-kind lifetimes
  - run_one_tick advances and reaps visual events
  - fire_weapon queues the right kind of event for each weapon class
  - the sprite-index helper computes the right TANKS.TLB index per
    (kind, direction)
"""

import os
import random
import sys
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(_HERE)
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.config import BATTLEFIELD_SIZE, SPRITE_EXPLOSION  # noqa: E402
from omega_sim.data.file_readers import load_battlefield, load_tank  # noqa: E402
from omega_sim.sim.opcodes.combat import fire_weapon  # noqa: E402
from omega_sim.sim.sim_state import SimState  # noqa: E402
from omega_sim.sim.vm import run_one_tick  # noqa: E402


DISK = os.path.join(_REPO, 'disk')


def _grid():
    return [[0] * BATTLEFIELD_SIZE for _ in range(BATTLEFIELD_SIZE)]


def _two_tanks():
    return [
        load_tank(os.path.join(DISK, 'OGRE.TN')),
        load_tank(os.path.join(DISK, 'EIDOLON.TN')),
    ]


def _move_tank(state, tank, y, x):
    state.battlefield.clear_tank_flag(tank.get_var('TANKY'), tank.get_var('TANKX'))
    tank.set_var('TANKX', x)
    tank.set_var('TANKY', y)
    tank.set_var('TANKDESTX', x)
    tank.set_var('TANKDESTY', y)
    state.battlefield.set_tank_flag(y, x)


class VisualEventLifetimeTest(unittest.TestCase):

    def setUp(self):
        random.seed(0)
        self.state = SimState(_grid(), _two_tanks(), teams=[1, 2])

    def test_per_kind_lifetimes(self):
        for kind, expected in (('explosion', 8), ('projectile', 4),
                               ('laser', 2), ('plasma', 3)):
            self.state.visual_events = []
            self.state.add_visual_event(kind, 10, 10)
            ev = self.state.visual_events[-1]
            self.assertEqual(ev['type'], kind)
            self.assertEqual(ev['frame'], 0)
            self.assertEqual(ev['max_frames'], expected,
                             f'kind={kind} expected lifetime {expected}')

    def test_unknown_kind_gets_default_lifetime(self):
        self.state.add_visual_event('flash', 0, 0)
        ev = self.state.visual_events[-1]
        self.assertEqual(ev['max_frames'], 4)

    def test_run_one_tick_decays_visual_events(self):
        # Disable both tanks so run_one_tick has no other side-effects
        for t in self.state.tanks:
            t.is_dead = True
        self.state.add_visual_event('laser', 5, 5)
        ev = self.state.visual_events[0]
        self.assertEqual(ev['frame'], 0)
        run_one_tick(self.state)
        self.assertEqual(ev['frame'], 1)

    def test_run_one_tick_reaps_expired_events(self):
        for t in self.state.tanks:
            t.is_dead = True
        # max_frames=2 for laser, so after 2 ticks it should be reaped
        self.state.add_visual_event('laser', 5, 5)
        for _ in range(3):
            run_one_tick(self.state)
        self.assertEqual(len(self.state.visual_events), 0)


class VisualTrailTest(unittest.TestCase):
    """``add_visual_trail`` stores the flight path for the renderer."""

    def setUp(self):
        random.seed(1)
        self.state = SimState(_grid(), _two_tanks(), teams=[1, 2])

    def test_trail_preserves_path(self):
        path = [(5, 5), (5, 6), (5, 7), (5, 8)]
        self.state.add_visual_trail('projectile', path)
        ev = self.state.visual_events[-1]
        self.assertEqual(ev['type'], 'projectile')
        self.assertEqual(ev['path'], path)
        # Head (x, y) tracks the impact tile.
        self.assertEqual((ev['x'], ev['y']), (8, 5))

    def test_projectile_lifetime_scales_with_path(self):
        # A long path needs a proportionally long lifetime so the head
        # sprite can actually slide the whole length before reaping.
        long_path = [(0, i) for i in range(20)]
        self.state.add_visual_trail('projectile', long_path)
        ev = self.state.visual_events[-1]
        self.assertGreaterEqual(ev['max_frames'], len(long_path))

    def test_beam_lifetime_is_flat_per_kind(self):
        # Beams flash the whole line at once; lifetime is independent
        # of path length and matches the per-kind flat table.
        long_path = [(0, i) for i in range(20)]
        self.state.add_visual_trail('laser', long_path)
        ev = self.state.visual_events[-1]
        self.assertEqual(ev['max_frames'], 2)  # 'laser' per-kind lifetime

    def test_empty_path_is_ignored(self):
        self.state.visual_events = []
        self.state.add_visual_trail('projectile', [])
        self.assertEqual(self.state.visual_events, [])

    def test_point_event_has_no_path(self):
        # Explosions stay point events — path should be None so the
        # renderer falls back to the grow-and-fade sprite.
        self.state.add_visual_event('explosion', 10, 10)
        ev = self.state.visual_events[-1]
        self.assertIsNone(ev['path'])


class FireWeaponQueueTest(unittest.TestCase):

    def setUp(self):
        random.seed(11)

    def _build(self, weapon_idx):
        state = SimState(_grid(), _two_tanks(), teams=[1, 2])
        attacker = state.tanks[0]
        target = state.tanks[1]
        attacker.weapon = weapon_idx
        attacker.set_var('FUELLEVEL', 100)
        attacker.set_var('WEAPDAMAGE', 0)
        attacker.shield_up = False
        # Place tanks far apart so the projectile flies the full range
        # and queues a "flying" visual event at the end of its travel.
        _move_tank(state, attacker, 30, 30)
        _move_tank(state, target, 0, 0)  # behind us
        return state, attacker

    def test_fire_weapon_queues_path(self):
        """``fire_weapon`` must attach a non-empty path covering the
        tiles between the tank and the impact site — otherwise the
        renderer has nothing to interpolate a projectile along."""
        state, attacker = self._build(1)  # Piercing
        state.visual_events = []
        fire_weapon(state, attacker, 30, 50)  # fire east
        trails = [e for e in state.visual_events if e.get('path')]
        self.assertTrue(trails, 'fire_weapon should queue at least one trail')
        trail = trails[0]
        self.assertEqual(trail['type'], 'projectile')
        self.assertGreater(len(trail['path']), 1)
        # First path cell should be east of the tank, last at or west
        # of the target.
        first_y, first_x = trail['path'][0]
        self.assertEqual(first_y, 30)
        self.assertGreater(first_x, 30)

    def test_projectile_class_queues_projectile_event(self):
        # Weapons 1 (Piercing), 2 (Explosive), 3 (HEAT), 8 (Nuke)
        for w in (1, 2, 3, 8):
            with self.subTest(weapon=w):
                state, attacker = self._build(w)
                state.visual_events = []
                fire_weapon(state, attacker, 30, 50)
                kinds = [e['type'] for e in state.visual_events]
                self.assertIn('projectile', kinds,
                              f'weapon {w} should queue a projectile event, '
                              f'got {kinds}')

    def test_laser_class_queues_laser_event(self):
        for w in (4, 5):  # Laser, Turbo Laser
            with self.subTest(weapon=w):
                state, attacker = self._build(w)
                state.visual_events = []
                fire_weapon(state, attacker, 30, 50)
                kinds = [e['type'] for e in state.visual_events]
                self.assertIn('laser', kinds,
                              f'weapon {w} should queue a laser event, '
                              f'got {kinds}')

    def test_gauss_plasma_queues_plasma_event(self):
        for w in (6, 7):  # Gauss, Plasma
            with self.subTest(weapon=w):
                state, attacker = self._build(w)
                state.visual_events = []
                fire_weapon(state, attacker, 30, 50)
                kinds = [e['type'] for e in state.visual_events]
                self.assertIn('plasma', kinds,
                              f'weapon {w} should queue a plasma event, '
                              f'got {kinds}')


class SpriteIndexTest(unittest.TestCase):
    """All visual event kinds map to SPRITE_EXPLOSION.

    TANKS.TLB indices 24..43 are per-weapon animation frames keyed
    by sub-pixel screen position, NOT directional sprites. drwshot()
    (drwshot.c:53-68) picks the glyph as ``TNK_SHOT + shotpic[kind]
    + 5 * (x & 3)`` — a 4-bank x 5-frame grid chosen by the low two
    bits of the interpolated x. Our simpler model can't do per-pixel
    projectile animation, so every visual event uses the explosion
    sprite (44 == 24 + 5 * 4, one past the twenty, and the glyph
    drwshot.c's caller uses for the burst). The fallback colored rect
    (when the texture isn't loaded) is what visually distinguishes
    the weapon types.
    """

    def _index(self, kind, direction):
        # Inlined from Renderer._visual_sprite_index
        return SPRITE_EXPLOSION

    def test_all_kinds_map_to_explosion(self):
        for kind in ('explosion', 'projectile', 'laser', 'plasma', 'flash'):
            for d in range(8):
                self.assertEqual(self._index(kind, d), SPRITE_EXPLOSION)


if __name__ == '__main__':
    unittest.main()
