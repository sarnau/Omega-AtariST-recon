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


# Tick budget used by callers that don't override it. The game itself
# needs none: the stall rule (STALL_MAX passes without a move step or a
# shot) ends every battle a tank does not keep busy, and a busy tank
# eventually runs dry. A tank that keeps firing at a wall burns about
# one fuel unit per 2,500 ticks, so 60 units can take 150,000 ticks.
# This is only a safety net.
DEFAULT_MAX_TICKS = 1_000_000


@dataclass
class TankOutcome:
    """Final state of one tank at the end of a headless battle.

    ``alive`` means still in the battle in the game's sense: neither
    destroyed nor out of fuel (not in ``killist``). ``destroyed`` is
    R_ISDEAD; an out-of-fuel tank is out of the battle but stays on the
    map. ``won`` is endbatl.c's award, ``place`` the 0-based finishing
    place, ``wins`` R_WINS after the battle.
    """

    name: str
    team: int
    alive: bool
    fuel: int
    armor_dmg: int
    int_dmg: int
    tread_dmg: int
    scan_dmg: int
    weap_dmg: int
    destroyed: bool = False
    won: bool = False
    place: int = 0
    wins: int = 0

    @classmethod
    def from_tank(cls, tank, state=None):
        if state is not None:
            alive = state.is_live(tank)
        else:
            alive = not tank.is_dead
        return cls(
            name=tank.name,
            team=tank.team,
            alive=alive,
            fuel=tank.get_var('FUELLEVEL'),
            armor_dmg=tank.get_var('ARMORDAMAGE'),
            int_dmg=tank.get_var('INTDAMAGE'),
            tread_dmg=tank.get_var('TREADDAMAGE'),
            scan_dmg=tank.get_var('SCANDAMAGE'),
            weap_dmg=tank.get_var('WEAPDAMAGE'),
            destroyed=tank.is_dead,
            wins=tank.wins,
        )


@dataclass
class BattleResult:
    """Outcome of one headless battle.

    ``winners`` are the roster slots endbatl.c awarded a win, and
    ``placings`` their 0-based finishing places (0 for every survivor).
    ``stalled`` is the STALL_MAX draw, which pays nobody. ``timed_out``
    means the Python tick budget ran out before simover(); the battle
    was not scored then.

    ``winner_team`` summarises ``winners``:

        1, 2   every winner is on that team
        -1     the battle ended and nobody won
         0     timeout, or the winners are TEAM_NONE tanks (see
               ``winners``)
    """

    winner_team: int
    ticks: int
    timed_out: bool
    outcomes: List[TankOutcome] = field(default_factory=list)
    winners: List[int] = field(default_factory=list)
    placings: List[int] = field(default_factory=list)
    stalled: bool = False

    @property
    def winning_tanks(self) -> List[TankOutcome]:
        return [self.outcomes[i] for i in self.winners]

    @property
    def over(self) -> bool:
        return not self.timed_out


def _winner_team(state, winners):
    if not winners:
        return -1
    teams = {state.tanks[i].team for i in winners}
    if len(teams) == 1:
        return teams.pop()
    return 0


def run_headless_battle(state: SimState, *,
                        max_ticks: int = DEFAULT_MAX_TICKS,
                        tick_hook: Optional[Callable] = None) -> BattleResult:
    """Run a ``SimState`` to its end (or the tick budget) with no renderer.

    Each tick is one simexec() call followed by the simover() test, as
    simidle() (simchar.c) does. At the end endbatl() scores the battle:
    R_WINS goes up for the winners, and the placings are returned.

    ``tick_hook`` is called once per tick with the current state after
    it advances. A truthy return value stops the battle unscored.
    """
    start_tick = state.tick_count
    timed_out = False
    while not state.simover():
        if state.tick_count - start_tick >= max_ticks:
            timed_out = True
            break
        run_one_tick(state)
        if tick_hook is not None and tick_hook(state):
            timed_out = not state.simover()
            break

    if timed_out:
        winners, placings = [], []
        winner_team = 0
    else:
        winners = state.winners()
        placings = state.endbatl()
        winner_team = _winner_team(state, winners)

    outcomes = [TankOutcome.from_tank(t, state) for t in state.tanks]
    for i in winners:
        outcomes[i].won = True
    for o, p in zip(outcomes, placings):
        o.place = p
    return BattleResult(
        winner_team=winner_team,
        ticks=state.tick_count - start_tick,
        timed_out=timed_out,
        outcomes=outcomes,
        winners=winners,
        placings=placings,
        stalled=(not timed_out) and state.stalled,
    )


def build_state(game_data, tank_names, battlefield_name, *,
                teams=None, seed=None, places=None, start_squares=None,
                positions=None, wins=None, tank_data_list=None) -> SimState:
    """Load tanks + battlefield and build a fresh ``SimState``.

    ``seed`` reseeds the game's generator (rand.c ``rseed``), which also
    drives the placement (fldrnd.c). The game seeds it once at program
    start and never again, so a series of battles should seed only the
    first one. Python's ``random`` is reseeded too, for anything outside
    the battle that still uses it.
    """
    if seed is not None:
        random.seed(seed)
        rng.seed(seed)
    if tank_data_list is None:
        tank_data_list = [game_data.load_tank(name) for name in tank_names]
    battlefield = game_data.load_battlefield(battlefield_name)
    return SimState(
        battlefield,
        tank_data_list,
        teams=teams,
        scan_table=game_data.scantbl,
        places=places,
        start_squares=start_squares,
        positions=positions,
        wins=wins,
    )


def outcome_line(result: BattleResult) -> str:
    """A one-line description of a battle's end, for CLI output."""
    if result.timed_out:
        return 'TIMEOUT (tick budget exhausted, not scored)'
    names = [result.outcomes[i].name for i in result.winners]
    if result.stalled:
        return 'STALEMATE (STALL_MAX passes without action, no winner)'
    if not names:
        return 'NO WINNER'
    if result.winner_team > 0:
        return f'team {result.winner_team} wins ({", ".join(names)})'
    return f'{", ".join(names)} win{"s" if len(names) == 1 else ""}'


def score_battle(state) -> str:
    """Score an ended battle (endbatl.c) and describe it in one line.

    For the interactive renderers, which run the ticks themselves.
    """
    winners = state.winners()
    state.endbatl()
    if state.stalled:
        return 'Stalemate, no winner'
    if not winners:
        return 'No winner'
    names = ', '.join(state.tanks[i].name for i in winners)
    teams = {state.tanks[i].team for i in winners}
    if len(teams) == 1 and 0 not in teams:
        return f'Team {teams.pop()} wins: {names}'
    return f'Winner: {names}'
