"""Run a ``.SIM`` line-up headlessly, as the game's SIMULATE does.

A ``.SIM`` holds the roster (1-15 tanks with team bytes), the
battlefield, the two HQ start squares, the finishing-place table
(tkranks) and the count of battles fought so far (numbatl). How many
battles to run is not in the file: it is the user's setting, 1 by
default (login.c:73, setbatl.c), and 10 for a clearance evaluation
(runsim.c:103, ``batltot = (mode == SM_EVAL) ? 10 : nbattle``).

The series follows simidle() (simchar.c:117-145): after each battle
endbatl() scores it (R_WINS, tkranks, numbatl++), and the next battle
starts from a freshly loaded map with every register reset except
R_WINS (rstbatl.c, batlset.c). The game's generator is seeded once
(rand.c) and runs on through the whole series.

``main.py --sim NAME --headless`` dispatches through here.
"""

from dataclasses import dataclass, field
from typing import Dict, List, Optional

from omega_sim.data.file_readers import SimConfig
from omega_sim.tools.battle import (
    DEFAULT_MAX_TICKS, BattleResult, build_state, run_headless_battle,
)

# runsim.c:103
EVAL_BATTLES = 10
DEFAULT_BATTLES = 1


@dataclass
class SimRunResult:
    """Aggregate outcome of a series of battles."""

    sim_name: str
    battlefield: str
    battles_run: int
    team_wins: Dict[int, int] = field(default_factory=dict)
    tank_wins: Dict[str, int] = field(default_factory=dict)
    tank_deaths: Dict[str, int] = field(default_factory=dict)
    draws: int = 0
    timeouts: int = 0
    stalemates: int = 0
    battles: List[BattleResult] = field(default_factory=list)
    wins: List[int] = field(default_factory=list)   # R_WINS per roster slot

    def winning_team(self) -> int:
        """Return the team with the most wins, or 0 if no clear winner."""
        if not self.team_wins:
            return 0
        best = max(self.team_wins.values())
        winners = [t for t, w in self.team_wins.items() if w == best]
        if len(winners) != 1:
            return 0
        return winners[0]


def sim_roster(sim: SimConfig):
    """``(names, teams, start_squares)`` of a .SIM, as batlset.c reads them.

    ``teams`` holds ``(team, place)`` pairs (the tkteams nibbles);
    ``start_squares`` is ``((strty[0], strtx[0]), (strty[1], strtx[1]))``.
    """
    n = sim.number_of_tanks
    names = list(sim.tank_names[:n])
    teams = []
    for entry in sim.tank_teams[:n]:
        if isinstance(entry, (tuple, list)):
            teams.append((entry[0] & 15, entry[1] & 15))
        else:
            teams.append((entry & 15, (entry >> 4) & 15))
    rows = list(getattr(sim, 'start_rows', None) or [0, 0])
    cols = list(getattr(sim, 'start_cols', None) or [0, 0])
    start_squares = ((rows[0], cols[0]), (rows[1], cols[1]))
    return names, teams, start_squares


def _load_roster(game_data, sim, names):
    loader = getattr(game_data, 'load_roster_tank', None)
    tanks = []
    for name in names:
        td = None
        if loader is not None and getattr(sim, 'path', ''):
            try:
                td = loader(sim, name)
            except (FileNotFoundError, OSError):
                td = None
        if td is None:
            td = game_data.load_tank(name)
        tanks.append(td)
    return tanks


def run_sim_file(game_data, sim: SimConfig, *,
                 battles: int = DEFAULT_BATTLES,
                 max_ticks: int = DEFAULT_MAX_TICKS,
                 seed: Optional[int] = None,
                 progress=None) -> SimRunResult:
    """Run ``battles`` battles of the ``sim`` line-up and score them.

    ``sim.tank_rankings`` and the battles-fought counter are updated in
    place after every battle, as endbatl.c does; saving the file is the
    caller's business. ``seed`` seeds the game's generator once, before
    the first battle. ``progress`` is an optional
    ``(battle_idx, total, result)`` callback.
    """
    names, teams, start_squares = sim_roster(sim)
    if any(not n for n in names) or not names:
        raise ValueError(f'{sim!r}: no active tanks declared')
    if len(names) < 2:
        raise ValueError(
            f'{sim!r}: needs at least 2 tanks (got {len(names)})'
        )
    if not sim.battlefield_name:
        raise ValueError(f'{sim!r}: no battlefield declared')
    if battles < 1:
        raise ValueError(f'battles must be >= 1, got {battles}')

    tank_data_list = _load_roster(game_data, sim, names)
    result = SimRunResult(
        sim_name=getattr(sim, 'name', '') or '(unnamed)',
        battlefield=sim.battlefield_name,
        battles_run=0,
    )
    wins = [0] * len(names)

    for i in range(battles):
        state = build_state(
            game_data, names, sim.battlefield_name,
            teams=teams, start_squares=start_squares,
            seed=seed if i == 0 else None,
            wins=wins, tank_data_list=tank_data_list,
        )
        battle = run_headless_battle(state, max_ticks=max_ticks)
        _fold_battle(result, state, battle)
        if not battle.timed_out:
            update_sim_rankings(sim, state, battle)
        wins = [t.wins for t in state.tanks]
        result.battles.append(battle)
        result.battles_run += 1
        if progress is not None:
            progress(i + 1, battles, battle)

    result.wins = wins
    return result


def _fold_battle(result: SimRunResult, state, battle: BattleResult) -> None:
    """Accumulate one ``BattleResult`` into the running aggregate."""
    if battle.timed_out:
        result.timeouts += 1
    elif battle.stalled:
        result.stalemates += 1
    elif not battle.winners:
        result.draws += 1
    elif battle.winner_team > 0:
        result.team_wins[battle.winner_team] = (
            result.team_wins.get(battle.winner_team, 0) + 1
        )

    for i, outcome in enumerate(battle.outcomes):
        if outcome.destroyed:
            result.tank_deaths[outcome.name] = (
                result.tank_deaths.get(outcome.name, 0) + 1
            )
        if i in battle.winners:
            result.tank_wins[outcome.name] = (
                result.tank_wins.get(outcome.name, 0) + 1
            )


def rank_tanks_from_battle(state, battle: BattleResult) -> List[int]:
    """Finishing places (0 = first) per roster slot, endbatl.c:83-90.

    Every tank still in the battle finishes first. The j-th tank to
    leave it -- destroyed or out of fuel, in ``killist`` order --
    finishes ``numtank - j - 1``, capped at 6.
    """
    if battle.placings:
        return list(battle.placings)
    return state.endbatl()


def _bump_battle_counter(sim) -> None:
    """endbatl.c:91 ``simcpu.numbatl++`` (a BYTE)."""
    for attr in ('battles_fought', 'number_of_battles'):
        if hasattr(sim, attr):
            setattr(sim, attr, (getattr(sim, attr) + 1) & 0xFF)
            return


def update_sim_rankings(sim: SimConfig, state, battle: BattleResult) -> None:
    """endbatl.c:83-91: ``tkranks[i][place]++`` and ``numbatl++``."""
    placements = rank_tanks_from_battle(state, battle)
    n = min(len(placements), sim.number_of_tanks, 15)
    for i in range(n):
        sim.tank_rankings[i][placements[i]] += 1
    _bump_battle_counter(sim)


def format_sim_scoreboard(result: SimRunResult, names: List[str],
                          teams: List[int]) -> str:
    """Render a plain-text scoreboard for one ``SimRunResult``."""
    lines = []
    lines.append(f'=== {result.sim_name} ({result.battlefield}) — '
                 f'{result.battles_run} battle(s) ===')
    lines.append('')
    lines.append(f'{"Tank":<14}{"Team":>6}{"Wins":>8}{"Deaths":>10}'
                 f'{"Win%":>8}')
    lines.append('-' * 46)

    # Deduplicate names so a tank that appears multiple times in the
    # lineup shows a single aggregate row.
    seen = {}
    for name, team in zip(names, teams):
        seen.setdefault(name, team)

    for name, team in seen.items():
        if isinstance(team, (tuple, list)):
            team = team[0]
        wins = result.tank_wins.get(name, 0)
        deaths = result.tank_deaths.get(name, 0)
        pct = (100.0 * wins / result.battles_run) if result.battles_run else 0.0
        resolved_team = team if team > 0 else 0
        team_label = str(resolved_team) if resolved_team else 'FFA'
        lines.append(f'{name:<14}{team_label:>6}{wins:>8}{deaths:>10}'
                     f'{pct:>7.1f}%')

    lines.append('')
    if getattr(result, 'stalemates', 0):
        lines.append(f'Stalemates: {result.stalemates}')
    if result.team_wins:
        team_summary = ', '.join(
            f'team {t}: {w}' for t, w in sorted(result.team_wins.items())
        )
        lines.append(f'Team wins: {team_summary}')
    if result.draws:
        lines.append(f'Draws: {result.draws}')
    if result.timeouts:
        lines.append(f'Timeouts: {result.timeouts}')
    winner = result.winning_team()
    if winner:
        lines.append(f'Overall winner: team {winner}')
    else:
        lines.append('Overall winner: (none — tied or no-decision)')
    return '\n'.join(lines)


def format_sim_rankings(sim: SimConfig) -> str:
    """Render the cumulative placement grid from a ``.SIM`` file.

    Mirrors the original game's "Simulation Statistics" display
    (Manual, Diagram 1.2): a table showing how many times each tank
    placed 1st through 7th across all simulations.
    """
    names = sim.active_tank_names()
    if not names:
        return '(no active tanks)'

    # Header
    lines = [f'{"Tank":<14}' + ''.join(f'{p:>6}' for p in
                                        ['1st', '2nd', '3rd', '4th',
                                         '5th', '6th', '7th'])]
    lines.append('-' * (14 + 7 * 6))

    for i, name in enumerate(names):
        row = sim.tank_rankings[i] if i < len(sim.tank_rankings) else [0] * 7
        cells = ''.join(f'{v:>6}' for v in row[:7])
        lines.append(f'{name:<14}{cells}')

    return '\n'.join(lines)
