"""Headless helpers for running one or many OMEGA battles without a renderer.

The tournament runner, trace debugger, and inspect CLIs all need the
exact same scaffolding: load tanks, build a ``SimState``, spin
``run_one_tick`` until someone wins (or a tick budget expires), then
summarize the outcome. Pulling that sequence here keeps the CLI
entry points thin and ensures every tool has identical semantics
for "winner", "timeout", and per-tank stats.

Nothing in this module touches SDL2 or PIL — a pure simulation
harness suitable for CI, scripted experiments, and tests.
"""

import random
from dataclasses import dataclass, field
from typing import Callable, List, Optional

from omega_sim.sim import rng
from omega_sim.sim.sim_state import SimState
from omega_sim.sim.vm import run_one_tick


# Tick budget used by callers that don't override it. Picked to be
# well above the longest observed campaign-tank matchup (~20k ticks
# for a slow OGRE vs EIDOLON stalemate) but low enough that a
# runaway CCL program fails loudly instead of hanging CI.
DEFAULT_MAX_TICKS = 100_000


@dataclass
class TankOutcome:
    """Final state of one tank at the end of a headless battle."""

    name: str
    team: int
    alive: bool
    fuel: int
    armor_dmg: int
    int_dmg: int
    tread_dmg: int
    scan_dmg: int
    weap_dmg: int

    @classmethod
    def from_tank(cls, tank):
        return cls(
            name=tank.name,
            team=tank.team,
            alive=not tank.is_dead,
            fuel=tank.get_var('FUELLEVEL'),
            armor_dmg=tank.get_var('ARMORDAMAGE'),
            int_dmg=tank.get_var('INTDAMAGE'),
            tread_dmg=tank.get_var('TREADDAMAGE'),
            scan_dmg=tank.get_var('SCANDAMAGE'),
            weap_dmg=tank.get_var('WEAPDAMAGE'),
        )


@dataclass
class BattleResult:
    """Outcome of one headless battle.

    ``winner_team`` follows the ``SimState.battle_winner()`` contract:

        >0   team id of the winning team
        -1   draw (no team alive)
         0   timeout — battle was still in progress when the tick
             budget expired; ``timed_out`` is True in that case too
    """

    winner_team: int
    ticks: int
    timed_out: bool
    outcomes: List[TankOutcome] = field(default_factory=list)

    @property
    def winning_tanks(self) -> List[TankOutcome]:
        if self.winner_team <= 0:
            return []
        return [o for o in self.outcomes
                if o.team == self.winner_team and o.alive]


def run_headless_battle(state: SimState, *,
                        max_ticks: int = DEFAULT_MAX_TICKS,
                        tick_hook: Optional[Callable] = None) -> BattleResult:
    """Run a ``SimState`` to completion (or timeout) with no renderer.

    Stops as soon as ``state.battle_winner() != 0``, or when
    ``max_ticks`` ticks have elapsed since the call started. Returns a
    ``BattleResult`` capturing the final winner and per-tank outcomes.

    ``tick_hook`` is called once per tick with the current state after
    it advances. A truthy return value terminates the battle early.
    The hook is useful for streaming trace output from a CLI tool
    without having to vendor a full copy of the spin loop.
    """
    start_tick = state.tick_count
    timed_out = False
    while True:
        winner = state.battle_winner()
        if winner != 0:
            break
        if state.tick_count - start_tick >= max_ticks:
            timed_out = True
            break
        run_one_tick(state)
        if tick_hook is not None and tick_hook(state):
            break

    final_winner = state.battle_winner()
    # If we exited via the timeout branch and no side had won in the
    # meantime, report winner=0 so callers can distinguish "draw" (-1)
    # from "tick budget exhausted" (0).
    if timed_out and final_winner == 0:
        winner_team = 0
    else:
        winner_team = final_winner

    return BattleResult(
        winner_team=winner_team,
        ticks=state.tick_count - start_tick,
        timed_out=timed_out,
        outcomes=[TankOutcome.from_tank(t) for t in state.tanks],
    )


def build_state(game_data, tank_names, battlefield_name, *,
                teams=None, seed=None) -> SimState:
    """Load tanks + battlefield and build a fresh ``SimState``.

    Factored out because every CLI needs this same sequence. When
    ``seed`` is given we reseed Python's global ``random`` before
    ``SimState`` construction so spawn placement (which uses
    ``random.randint``) is reproducible across runs. Tests and the
    tournament runner rely on that to get stable results. The game's
    own generator (``omega_sim.sim.rng``, rand.c) is seeded with the
    same value.
    """
    if seed is not None:
        random.seed(seed)
        rng.seed(seed)
    tank_data_list = [game_data.load_tank(name) for name in tank_names]
    battlefield = game_data.load_battlefield(battlefield_name)
    return SimState(
        battlefield,
        tank_data_list,
        teams=teams,
        scan_table=game_data.scantbl,
    )
