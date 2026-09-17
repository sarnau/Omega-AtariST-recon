"""Shared pytest setup.

The game's random number generator (``omega_sim.sim.rng``, a port of
rand.c) is seeded from the system at import, like XBIOS ``Random()``
in the original. Reseed it before every test so results do not depend
on test order or on the host.
"""

import pytest

from omega_sim.sim import rng


@pytest.fixture(autouse=True)
def _seed_game_rng():
    rng.seed(0)
    yield
