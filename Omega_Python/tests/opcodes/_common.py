"""Shared synthetic-state helpers for the per-opcode-group tests.

The split files in ``tests/opcodes/`` import from here so each one only
needs to know about its own opcode group's setup details — see
``tests/opcodes/test_movement.py`` and friends.
"""

import os
import random
import sys
import types

_HERE = os.path.dirname(os.path.abspath(__file__))
_REPO = os.path.dirname(os.path.dirname(_HERE))
if _REPO not in sys.path:
    sys.path.insert(0, _REPO)

from omega_sim.config import BATTLEFIELD_SIZE  # noqa: E402
from omega_sim.sim.sim_state import SimState  # noqa: E402


def empty_grid():
    return [[0] * BATTLEFIELD_SIZE for _ in range(BATTLEFIELD_SIZE)]


def fake_tank_data(name='T', pcode=b'\x00', drive=3, weapon=1, scanner=1,
                   tank_class=1, fuel_cells=10, special_items=None):
    if special_items is None:
        special_items = [False] * 9
    return types.SimpleNamespace(
        name=name, pcode=pcode, drive_system=drive, weapon=weapon,
        scanner=scanner, tank_class=tank_class, fuel_cells=fuel_cells,
        special_items=special_items,
    )


def make_state(grid=None, n=2, **tank_kwargs):
    """Build a SimState with N synthetic tanks on an (optionally
    pre-populated) grid. Each tank is on its own side: TEAM_1 and
    TEAM_2 for one or two tanks, TEAM_NONE for all of them beyond that
    (the game has two teams only)."""
    random.seed(0)
    grid = grid or empty_grid()
    tanks = [fake_tank_data(name=f'T{i}', **tank_kwargs) for i in range(n)]
    teams = list(range(1, n + 1)) if n <= 2 else [0] * n
    return SimState(grid, tanks, teams=teams)


def place(state, idx, y, x):
    """Move a tank to a specific tile, keeping the tank flag in sync."""
    t = state.tanks[idx]
    state.battlefield.clear_tank_flag(t.get_var('TANKY'), t.get_var('TANKX'))
    t.set_var('TANKX', x)
    t.set_var('TANKY', y)
    t.set_var('TANKDESTX', x)
    t.set_var('TANKDESTY', y)
    state.battlefield.set_tank_flag(y, x)


def set_pcode(tank, payload):
    """Reset PC and install a fresh p-code chunk for an opcode handler test."""
    tank.pcode = bytes(payload)
    tank.pc = 0
