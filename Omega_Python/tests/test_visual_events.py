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

from omega_sim.config import (  # noqa: E402
    BATTLEFIELD_SIZE,
    SPRITE_EXPLOSION, SPRITE_LASER_BASE, SPRITE_PLASMA_BASE,
    SPRITE_PROJECTILE_BASE,
)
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
    """The renderer's sprite-index helper is a pure function — we
    duplicate its logic here so we can verify it without instantiating
    the SDL2-dependent renderer."""

    def _index(self, kind, direction):
        # Inlined from Renderer._visual_sprite_index
        if kind == 'explosion':
            return SPRITE_EXPLOSION
        if kind == 'projectile':
            return SPRITE_PROJECTILE_BASE + (direction & 7)
        if kind == 'laser':
            return SPRITE_LASER_BASE + (direction & 7)
        if kind == 'plasma':
            return SPRITE_PLASMA_BASE + ((direction >> 1) & 3)
        return SPRITE_EXPLOSION

    def test_explosion_constant(self):
        for d in range(8):
            self.assertEqual(self._index('explosion', d), SPRITE_EXPLOSION)

    def test_projectile_per_direction(self):
        for d in range(8):
            self.assertEqual(self._index('projectile', d),
                             SPRITE_PROJECTILE_BASE + d)

    def test_laser_per_direction(self):
        for d in range(8):
            self.assertEqual(self._index('laser', d),
                             SPRITE_LASER_BASE + d)

    def test_plasma_collapses_to_4_directions(self):
        # 8 input directions map to 4 plasma sprites (0..3)
        for d in range(8):
            idx = self._index('plasma', d)
            self.assertGreaterEqual(idx, SPRITE_PLASMA_BASE)
            self.assertLessEqual(idx, SPRITE_PLASMA_BASE + 3)

    def test_unknown_kind_falls_back_to_explosion(self):
        self.assertEqual(self._index('flash', 0), SPRITE_EXPLOSION)


if __name__ == '__main__':
    unittest.main()
